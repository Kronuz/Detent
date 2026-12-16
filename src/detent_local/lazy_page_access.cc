#include "detent_local/read_counters.hh"
#include "lazy_page_access.hh"
#include "detent_local/paged_definition.hh"
#include "generation_file_access.hh"
#include "paged_limits.hh"
#include "generation_mapping.hh"
#include "paged_navigation.hh"
#include "paged_node_step.hh"
#include "segment_names.hh"
#include "verified_pages.hh"
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <bit>
#include <cstring>
#include <sys/mman.h>
#include <sys/stat.h>
#include <system_error>
#include <thread>
#include <vector>

namespace detent::local::detail {
namespace d = distribution;
namespace p = paged;
namespace {
std::atomic<void (*)(LazyPageWindow, void *) noexcept> window_hook{nullptr};
std::atomic<void *> window_context{nullptr};
void window(LazyPageWindow at) noexcept {
	if (auto hook = window_hook.load(std::memory_order_relaxed))
		hook(at, window_context.load(std::memory_order_relaxed));
}
std::size_t slot_count(std::uint64_t segments) {
	return std::bit_ceil(std::max<std::size_t>(2, std::size_t(std::min<std::uint64_t>(segments, 1u << 20)) * 2));
}
// A resource the process lacks now (descriptors, memory), not a damaged file: raised as a
// `system_error`, which leaves the generation usable so a later lookup retries the miss.
bool transient(int error) noexcept {
	return error == EMFILE || error == ENFILE || error == ENOMEM || error == EAGAIN || error == EINTR;
}
std::size_t identity_hash(const SegmentId &identity) noexcept {
	std::uint64_t low, high;
	std::memcpy(&low, identity.data(), 8);
	std::memcpy(&high, identity.data() + 8, 8);
	return std::size_t((low ^ (high * 0x9e3779b97f4a7c15ull)) * 0xff51afd7ed558ccdull >> 17);
}
} // namespace
void LazyPageTesting::install(void (*hook)(LazyPageWindow, void *) noexcept, void *context) noexcept {
	window_context.store(context, std::memory_order_relaxed);
	window_hook.store(hook, std::memory_order_relaxed);
}
// A read-only private mapping of one segment, charged to the mapped-bytes account.
struct Mapping {
	std::span<const char> bytes;
	d::StorageLedger::Ticket ticket;
	std::uint64_t device = 0, inode = 0; // the file mapped, checked again before another table adopts it
	Mapping() = default;
	Mapping(Mapping &&other) noexcept
	    : bytes(std::exchange(other.bytes, {})), ticket(std::move(other.ticket)), device(other.device),
	      inode(other.inode) {}
	~Mapping() {
		if (!bytes.empty())
			::munmap(const_cast<char *>(bytes.data()), bytes.size());
	}
};
struct PageTable::State {
	// A mapped segment and its verified-page bitmap; immutable once published except for the bits and
	// `holders`: one per slot and offer holding it, across the handle's tables (reader-core.md).
	struct Segment {
		SegmentId identity;
		Mapping mapping;
		std::span<const char> bytes;
		VerifiedPages verified;
		std::atomic<std::uint32_t> holders{1};
		Segment(const SegmentId &id, Mapping held, const std::shared_ptr<d::StorageLedger> &account)
		    : identity(id), mapping(std::move(held)), bytes(mapping.bytes),
		      verified(bytes.size(), account) {}
	};
	using Slot = std::atomic<Segment *>;
	int directory;
	uid_t publisher;
	p::Root root;
	ViewLimits limits;
	std::shared_ptr<d::StorageLedger> heap, mapping_account;
	mutable std::vector<Slot, d::StorageAllocator<Slot>> slots;
	// The previous generation's segments this table may adopt, sorted by identity; fixed once built.
	std::vector<Segment *, d::StorageAllocator<Segment *>> offers;
	mutable std::atomic<std::uint64_t> mapped_bytes{0}, published{0}, verifications{0};
	mutable std::atomic<bool> failed{false};
	mutable std::atomic<bool> frozen{false};
	mutable std::atomic<std::uint64_t> preparing{0};
	struct Preparation {
		const State &state;
		explicit Preparation(const State &value) : state(value) {
			for (;;) {
				while (state.frozen.load(std::memory_order_seq_cst))
					std::this_thread::yield();
				window(LazyPageWindow::BeforePreparation);
				state.preparing.fetch_add(1, std::memory_order_seq_cst);
				window(LazyPageWindow::PreparationCounted);
				if (!state.frozen.load(std::memory_order_seq_cst))
					return;
				state.preparing.fetch_sub(1, std::memory_order_seq_cst);
				window(LazyPageWindow::PreparationBlocked);
			}
		}
		~Preparation() { state.preparing.fetch_sub(1, std::memory_order_seq_cst); }
	};
	std::size_t retired = 0;
	State(int fd, uid_t uid, p::Root selected, ViewLimits bounds,
	      std::shared_ptr<d::StorageLedger> account, std::shared_ptr<d::StorageLedger> mappings)
	    : directory(fd), publisher(uid), root(selected), limits(bounds),
	      heap(std::move(account)), mapping_account(std::move(mappings)),
	      slots(slot_count(root.segments), d::StorageAllocator<Slot>(heap)), offers(d::StorageAllocator<Segment *>(heap)) {
		if (directory < 0 || !heap || !mapping_account)
			throw std::invalid_argument("lazy reader requires pinned resources");
		p::encode_root(root, paged_limits(limits, p::root_bytes));
	}
	~State() {
		while (release_one())
			;
	}
	// Offers this table `donor`'s published segments when a mark there answers here: same files and
	// ledgers, the same identity at a position and override bound at or past the donor's. The donor's
	// unadopted offers are carried while the directory names their files, so a segment stays offered
	// while the store holds it (reader-core.md, shared segments).
	void offer_from(const State &donor) noexcept {
		if (donor.directory != directory || donor.publisher != publisher || donor.heap != heap ||
		    donor.mapping_account != mapping_account || !root.cursor.same_identity(donor.root.cursor) ||
		    root.cursor.position < donor.root.cursor.position || limits.overrides < donor.limits.overrides)
			return;
		const auto by_identity = [](const Segment *a, const Segment *b) { return a->identity < b->identity; };
		try {
			offers.reserve(donor.published.load(std::memory_order_acquire) + donor.offers.size());
			for (const auto &slot : donor.slots)
				if (auto segment = slot.load(std::memory_order_acquire); segment && offers.size() != offers.capacity()) {
					segment->holders.fetch_add(1, std::memory_order_relaxed);
					offers.push_back(segment);
				}
			std::sort(offers.begin(), offers.end(), by_identity);
			const auto mapped = offers.size();
			for (auto *segment : donor.offers)
				if (offers.size() != offers.capacity() &&
				    !std::binary_search(offers.begin(), offers.begin() + std::ptrdiff_t(mapped), segment, by_identity) &&
				    named(*segment)) {
					segment->holders.fetch_add(1, std::memory_order_relaxed);
					offers.push_back(segment);
				}
		} catch (...) {
			// Fewer offers is always correct: every miss not offered opens its segment.
		}
		std::sort(offers.begin(), offers.end(), by_identity);
	}
	// Whether the directory still names the file `segment` maps: device, inode and size as at its open.
	bool named(const Segment &segment) const noexcept {
		const SegmentNames names(segment.identity);
		struct stat entry{};
		return ::fstatat(directory, names.payload.data(), &entry, AT_SYMLINK_NOFOLLOW) == 0 &&
		       std::uint64_t(entry.st_dev) == segment.mapping.device &&
		       std::uint64_t(entry.st_ino) == segment.mapping.inode && entry.st_size >= 0 &&
		       std::uint64_t(entry.st_size) == segment.bytes.size();
	}
	// Drops one holder; the last unmaps the segment and returns its charge.
	void release(Segment *segment) const noexcept {
		if (segment->holders.fetch_sub(1, std::memory_order_acq_rel) != 1)
			return;
		d::StorageAllocator<Segment> allocator(heap);
		std::destroy_at(segment);
		allocator.deallocate(segment, 1);
	}
	bool release_one() noexcept {
		for (; retired != slots.size(); ++retired)
			if (auto segment = slots[retired].exchange(nullptr, std::memory_order_acquire)) {
				release(segment);
				return true;
			}
		if (!offers.empty()) {
			release(offers.back());
			offers.pop_back();
			return true;
		}
		return false;
	}
	// The offer of `identity` whose directory entry still names the file it maps, else null.
	Segment *offered(const SegmentId &identity) const {
		const auto at = std::lower_bound(offers.begin(), offers.end(), identity,
		                                 [](const Segment *segment, const SegmentId &key) { return segment->identity < key; });
		if (at == offers.end() || (*at)->identity != identity || !named(**at))
			return nullptr;
		return *at;
	}
	const char *excess(std::uint64_t segments, std::uint64_t bytes, std::size_t length) const noexcept {
		if (segments > root.segments)
			return "local generation exceeds its pack count";
		if (bytes > limits.bytes - p::root_bytes || length > limits.bytes - p::root_bytes - bytes)
			return "local generation exceeds its physical extent";
		return nullptr;
	}
	// Refuses a new segment past the pack count or the mapped-bytes cap before mapping it. The
	// counts include segments published since this thread's probe, so one of those is not new.
	// Acquire pairs with the winner's release increments, so a counted segment's slot is visible
	// to the re-probe below.
	const Segment *admit(const SegmentId &identity, std::size_t probe, std::size_t length) const {
		const auto refusal = excess(published.load(std::memory_order_acquire) + 1,
		                            mapped_bytes.load(std::memory_order_acquire), length);
		if (!refusal)
			return nullptr;
		if (auto raced = find(identity, probe))
			return raced;
		throw ReadSourceFailure(refusal);
	}
	Mapping open_mapping(const SegmentId &identity, std::size_t probe, const Segment *&raced) const {
		if ((raced = admit(identity, probe, 0)))
			return {};
		const SegmentNames names(identity);
		DETENT_COUNT(segment_opens, 1);
		RecoveryFile payload(::openat(directory, names.payload.data(), O_RDONLY | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW));
		if (payload.fd < 0 && transient(errno))
			throw std::system_error(errno, std::generic_category(), "segment payload open");
		struct stat held{};
		if (payload.fd >= 0 && ::fstat(payload.fd, &held) != 0)
			throw std::system_error(errno, std::generic_category(), "segment payload fstat");
		if (payload.fd < 0 || held.st_size < p::minimum_page_bytes ||
		    std::uint64_t(held.st_size) > p::segment_bytes)
			throw ReadSourceFailure("local pack has an invalid extent");
		const auto length = static_cast<std::size_t>(held.st_size);
		check_generation_file(payload.fd, publisher, length);
		if ((raced = admit(identity, probe, length)))
			return {};
		Mapping mapped;
		mapped.ticket = mapping_account->admit(rounded_mapping_bytes(length));
		const auto address = ::mmap(nullptr, length, PROT_READ, MAP_PRIVATE, payload.fd, 0);
		if (address == MAP_FAILED)
			throw std::system_error(errno, std::generic_category(), "segment payload mmap");
		mapped.bytes = {static_cast<const char *>(address), length};
		struct stat named{};
		if (::fstatat(directory, names.payload.data(), &named, AT_SYMLINK_NOFOLLOW) != 0 ||
		    named.st_dev != held.st_dev || named.st_ino != held.st_ino)
			throw ReadSourceFailure("segment payload changed during attachment");
		mapped.device = std::uint64_t(held.st_dev);
		mapped.inode = std::uint64_t(held.st_ino);
		return mapped;
	}
	// Slots publish with a release compare-and-swap and are read with acquire loads, so a reader
	// sees a segment's mapping, extent and zeroed bitmap; relaxed here is a data race on them.
	// Probes from `probe`; sets `probe` to the first empty slot when the identity is absent.
	const Segment *find(const SegmentId &identity, std::size_t &probe) const {
		const auto mask = slots.size() - 1;
		for (std::size_t n = 0; n != slots.size(); probe = (probe + 1) & mask, ++n) {
			const auto found = slots[probe].load(std::memory_order_acquire);
			if (!found || found->identity == identity)
				return found;
		}
		throw ReadSourceFailure("local generation exceeds its pack count");
	}
	const Segment &segment(const SegmentId &identity) const {
		auto probe = identity_hash(identity) & (slots.size() - 1);
		if (auto found = find(identity, probe))
			return *found;
		return publish(identity, probe);
	}
	const Segment &publish(const SegmentId &identity, std::size_t probe) const {
		Preparation preparation(*this);
		d::StorageAllocator<Segment> allocator(heap);
		window(LazyPageWindow::Miss);
		const Segment *raced = nullptr;
		Segment *mine = offered(identity);
		if (mine) {
			// Adopted: this table's bounds admit it as a mapping of its own; no open, check or map.
			if ((raced = admit(identity, probe, mine->bytes.size())))
				return *raced;
			mine->holders.fetch_add(1, std::memory_order_relaxed);
		} else {
			auto mapping = open_mapping(identity, probe, raced);
			if (raced)
				return *raced;
			mine = allocator.allocate(1);
			try {
				std::construct_at(mine, identity, std::move(mapping), heap);
			} catch (...) {
				allocator.deallocate(mine, 1);
				throw;
			}
		}
		window(LazyPageWindow::Publish);
		const auto mask = slots.size() - 1;
		for (std::size_t n = 0; n != slots.size(); probe = (probe + 1) & mask, ++n) {
			Segment *found = nullptr;
			if (slots[probe].compare_exchange_strong(found, mine, std::memory_order_release,
			                                         std::memory_order_acquire)) {
				const auto length = mine->bytes.size();
				// Release orders the slot store before the counts admit() reads.
				if (auto refusal = excess(published.fetch_add(1, std::memory_order_release) + 1,
				                          mapped_bytes.fetch_add(length, std::memory_order_release), length))
					throw ReadSourceFailure(refusal);
				return *mine;
			}
			if (found->identity == identity) {
				release(mine);
				return *found;
			}
		}
		release(mine);
		throw ReadSourceFailure("local generation exceeds its pack count");
	}
	std::span<const char> resolve(const p::Reference &reference) const {
		if (failed.load(std::memory_order_relaxed))
			throw ReadSourceFailure("local generation failed verification");
		try {
			const auto bounds = paged_limits(limits, p::root_bytes);
			// A page marked under an earlier table answers for this one within this one's bounds.
			if (reference.length > bounds.bytes || reference.keys > std::uint64_t(bounds.records) + bounds.namespaces)
				throw ReadSourceFailure("local page reference exceeds its generation's bounds");
			const auto &mapped = segment(reference.segment);
			const auto bytes = verified_page_bytes(
			    mapped.bytes, &mapped.verified, reference, bounds,
			    [&](std::span<const char> page, const p::PageHeader &header) {
				    DETENT_COUNT(pages_verified, 1);
				    const auto nodes_end = p::nodes_end(header);
				    for (p::NodeAt at; at.offset() < nodes_end;) {
					    const auto node = at.decode(page, nodes_end, bounds);
					    if (node.kind == p::PageKind::Definition)
						    p::validate_definition(node.body, root.cursor.position, limits.overrides);
					    else if (node.kind == p::PageKind::Namespace &&
					             read_integer(node.body, 0, 8) > root.cursor.position)
						    throw ReadSourceFailure("local namespace exceeds selected revision");
					    at = p::NodeAt::after(node);
				    }
				    verifications.fetch_add(1, std::memory_order_relaxed);
				    window(LazyPageWindow::Mark);
			    });
			return bytes;
		} catch (const d::StoragePressure &) {
			throw ReadAdmissionRefused("local reader admission exhausted");
		} catch (const std::bad_alloc &) {
			throw ReadAdmissionRefused("local reader allocation failed");
		} catch (const std::system_error &) {
			throw;
		} catch (...) {
			failed.store(true, std::memory_order_relaxed);
			throw ReadSourceFailure("local page failed verification");
		}
	}
};
PageTable::PageTable(int fd, uid_t publisher, p::Root root, ViewLimits limits,
                     std::shared_ptr<d::StorageLedger> heap, std::shared_ptr<d::StorageLedger> mappings,
                     const PageTable *donor)
    : state_(d::make_storage_owner<State>(heap, std::malloc, std::free, fd, publisher, root, limits,
                                          heap, std::move(mappings))) {
	if (donor && donor->state_)
		state_->offer_from(*donor->state_);
}
PageTable::~PageTable() = default;
PageTable::PageTable(PageTable &&) noexcept = default;
std::span<const char> PageTable::resolve(const p::Reference &reference) const { return state_->resolve(reference); }
std::uint32_t PageTable::maximum_overrides() const noexcept { return state_->limits.overrides; }
bool PageTable::available() const noexcept { return !state_->failed.load(std::memory_order_relaxed); }
std::size_t PageTable::mapped_segments() const { return state_->published.load(std::memory_order_relaxed); }
std::uint64_t PageTable::page_verifications() const noexcept {
	return state_->verifications.load(std::memory_order_relaxed);
}
void PageTable::prepare_fork() noexcept {
	state_->frozen.store(true, std::memory_order_seq_cst);
	while (state_->preparing.load(std::memory_order_seq_cst) != 0) {
		window(LazyPageWindow::ForkWaiting);
		std::this_thread::yield();
	}
}
void PageTable::parent_after_fork() noexcept {
	state_->frozen.store(false, std::memory_order_seq_cst);
}
void PageTable::child_after_fork() noexcept {
	state_->preparing.store(0, std::memory_order_seq_cst);
	state_->frozen.store(false, std::memory_order_seq_cst);
}
bool PageTable::release_one() noexcept { return state_ && state_->release_one(); }

LazyPageAccess::LazyPageAccess(std::shared_ptr<const void> owner, int fd, uid_t publisher,
                               p::Root root, ViewLimits limits, std::shared_ptr<d::StorageLedger> heap,
                               std::shared_ptr<d::StorageLedger> mappings)
    : lease_(std::move(owner)) {
	if (!lease_)
		throw std::invalid_argument("lazy reader requires pinned resources");
	table_.emplace(fd, publisher, root, limits, std::move(heap), std::move(mappings));
}
LazyPageAccess::~LazyPageAccess() = default;
std::span<const char> LazyPageAccess::resolve(const p::Reference &reference) const {
	return table_->resolve(reference);
}
std::uint32_t LazyPageAccess::maximum_overrides() const noexcept { return table_->maximum_overrides(); }
bool LazyPageAccess::available() const noexcept { return table_->available(); }
std::size_t LazyPageAccess::mapped_segments() const { return table_->mapped_segments(); }
std::uint64_t LazyPageAccess::page_verifications() const noexcept { return table_->page_verifications(); }
bool LazyPageAccess::retire_step() noexcept {
	for (std::size_t i = 0; i != ValidationBudget{}.rows; ++i)
		if (!table_->release_one()) {
			table_.reset();
			lease_.reset();
			return true;
		}
	return false;
}
} // namespace detent::local::detail
