#include "founding.hh"

#include "../detent_cli/config.hh"
#include "detent_local/directory.hh"

#include <completion/posix.h>
#include <consensus/transport/founding.h>
#include <openssl/rand.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <memory>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <system_error>
#include <thread>
#include <unistd.h>
#include <utility>
#include <vector>

namespace detent::authority::founding {

using detent_cli::kFounded;
using detent_cli::kFoundedMain;
namespace {
using detent_cli::config_error;
namespace transport = kronuz::consensus::transport;

constexpr char kTls[] = "tls";
constexpr const char* kStores[] = {"authority", "authority.history"};
constexpr std::chrono::milliseconds kLockRetry{100};
// Step 3's tries at a S/.founding its path reaches: each other start that renames or removes it costs one.
constexpr int kStagingAttempts = 50;

void at(Hook hook, const char* phase) {
	if (hook) hook(phase);
}

[[noreturn]] void system_failure(const std::string& what) { throw std::system_error(errno, std::generic_category(), what); }

class Descriptor {
  public:
	explicit Descriptor(int fd = -1) noexcept : fd_(fd) {}
	Descriptor(Descriptor&& other) noexcept : fd_(std::exchange(other.fd_, -1)) {}
	Descriptor& operator=(Descriptor&& other) noexcept {
		std::swap(fd_, other.fd_);
		return *this;
	}
	~Descriptor() {
		if (fd_ >= 0) ::close(fd_);
	}
	int get() const noexcept { return fd_; }

  private:
	int fd_;
};

// A directory entry of `parent`, opened without following a link; -1 with errno when it is none.
int open_directory_at(int parent, const char* name) {
	return ::openat(parent, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
}

// The names in the directory open at `fd`, sorted, without `.` and `..`.
std::vector<std::string> entries(int fd) {
	const int copy = ::dup(fd);
	if (copy < 0) system_failure("list a directory");
	DIR* directory = ::fdopendir(copy);
	if (!directory) {
		::close(copy);
		system_failure("list a directory");
	}
	::rewinddir(directory);
	std::vector<std::string> names;
	errno = 0;
	while (const dirent* entry = ::readdir(directory)) {
		if (std::strcmp(entry->d_name, ".") && std::strcmp(entry->d_name, "..")) names.emplace_back(entry->d_name);
		errno = 0;
	}
	const int error = errno;
	::closedir(directory);
	if (error) throw std::system_error(error, std::generic_category(), "list a directory");
	std::sort(names.begin(), names.end());
	return names;
}

// Removes every entry beneath the directory open at `fd`, deepest first, following no link.
void remove_entries(int fd) {
	for (const auto& name : entries(fd)) {
		struct stat status{};
		if (::fstatat(fd, name.c_str(), &status, AT_SYMLINK_NOFOLLOW)) system_failure("inspect " + name);
		if (S_ISDIR(status.st_mode)) {
			const Descriptor child(open_directory_at(fd, name.c_str()));
			if (child.get() < 0) system_failure("open " + name);
			remove_entries(child.get());
		}
		if (::unlinkat(fd, name.c_str(), S_ISDIR(status.st_mode) ? AT_REMOVEDIR : 0)) system_failure("remove " + name);
	}
}

bool same_inode(const struct stat& a, const struct stat& b) { return a.st_dev == b.st_dev && a.st_ino == b.st_ino; }

// Empties the locked staging directory `held` and removes S/.founding while that name is still it.
// Only the lock's holder renames or removes the name, so it cannot change between the check and the unlink.
void remove_held(int state, int held) {
	remove_entries(held);
	struct stat locked{}, named{};
	if (::fstat(held, &locked)) system_failure(std::string("inspect ") + kStaging);
	if (::fstatat(state, kStaging, &named, AT_SYMLINK_NOFOLLOW)) {
		if (errno == ENOENT) return;
		system_failure(std::string("inspect ") + kStaging);
	}
	if (same_inode(locked, named) && ::unlinkat(state, kStaging, AT_REMOVEDIR))
		system_failure(std::string("remove ") + kStaging);
}

// Makes the directory's entries durable: F_FULLFSYNC on macOS, PosixIO's full flush.
void sync_directory(int fd, const std::filesystem::path& path) {
#ifdef __APPLE__
	if (::fcntl(fd, F_FULLFSYNC) == 0) return;
#endif
	if (::fsync(fd)) system_failure("sync " + path.string());
}

// D1's rows past the main file, read with no lock and no write: what a start does.
struct Row {
	enum class Kind { run, found, refuse } kind;
	std::filesystem::path main;
	std::string refusal;
};

// Whether `name` in S is absent or an empty directory; anything else holds an entry.
bool absent_or_empty(int state, const char* name) {
	struct stat status{};
	if (::fstatat(state, name, &status, AT_SYMLINK_NOFOLLOW)) return errno == ENOENT;
	if (!S_ISDIR(status.st_mode)) return false;
	const Descriptor directory(open_directory_at(state, name));
	return directory.get() >= 0 && entries(directory.get()).empty();
}

// The table (D1), in the read order N17 fixes: S/authority and S/authority.history, then the
// lookup's main file, then S/founded by lstat and its entries. `state` is -1 for an absent S.
Row read_table(int state, const std::filesystem::path& path, const std::function<std::filesystem::path()>& lookup,
	Hook hook) {
	const char* lost = nullptr;
	if (state >= 0)
		for (const char* name : kStores)
			if (!absent_or_empty(state, name)) {
				lost = name;
				break;
			}
	at(hook, "founding-stores");
	if (auto main = lookup(); !main.empty()) return {Row::Kind::run, std::move(main), {}};
	if (lost)
		return {Row::Kind::refuse, {},
			(path / lost).string() + " holds an authority's state, and no configuration names it: restore the "
			"configuration, or remove " + (path / kStores[0]).string() + " and " + (path / kStores[1]).string()};
	if (state < 0) return {Row::Kind::found, {}, {}};
	const auto founded = path / kFounded;
	const auto unfit = [&](const std::filesystem::path& entry, const std::string& reason) {
		return Row{Row::Kind::refuse, {},
			entry.string() + ": " + reason + "; founding needs " + founded.string() + " absent or an empty directory"};
	};
	struct stat status{};
	if (::fstatat(state, kFounded, &status, AT_SYMLINK_NOFOLLOW)) {
		if (errno == ENOENT) return {Row::Kind::found, {}, {}};
		return unfit(founded, std::strerror(errno));
	}
	if (S_ISLNK(status.st_mode)) return unfit(founded, "a symbolic link");
	if (!S_ISDIR(status.st_mode)) return unfit(founded, "not a directory");
	const Descriptor directory(open_directory_at(state, kFounded));
	if (directory.get() < 0) return unfit(founded, std::strerror(errno));
	const auto names = entries(directory.get());
	if (std::find(names.begin(), names.end(), kFoundedMain) != names.end()) {
		// The lookup answers a regular file only: a regular one here was published after it, by a founding.
		if (::fstatat(directory.get(), kFoundedMain, &status, AT_SYMLINK_NOFOLLOW))
			return unfit(founded / kFoundedMain, std::strerror(errno));
		if (S_ISREG(status.st_mode)) return {Row::Kind::run, founded / kFoundedMain, {}};
		return unfit(founded / kFoundedMain, S_ISLNK(status.st_mode) ? "a symbolic link" : "not a regular file");
	}
	if (!names.empty())
		return unfit(founded / names.front(), std::string("an entry with no ") + kFoundedMain + " beside it");
	return {Row::Kind::found, {}, {}};
}

std::string hex(const unsigned char* bytes, std::size_t size) {
	static constexpr char digits[] = "0123456789abcdef";
	std::string out;
	for (std::size_t i = 0; i < size; ++i) {
		out += digits[bytes[i] >> 4];
		out += digits[bytes[i] & 15];
	}
	return out;
}

// A bearer token: 32 bytes from RAND_bytes, as 64 hex characters.
std::string token() {
	unsigned char bytes[32];
	if (RAND_bytes(bytes, sizeof bytes) != 1) throw std::runtime_error("founding: a token");
	return hex(bytes, sizeof bytes);
}

template <class Write> std::string json(Write&& write) {
	rapidjson::StringBuffer buffer;
	rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(buffer);
	writer.SetIndent(' ', 2);
	write(writer);
	return std::string(buffer.GetString(), buffer.GetSize()) + "\n";
}

using Writer = rapidjson::PrettyWriter<rapidjson::StringBuffer>;
void field(Writer& w, const char* key, const std::string& value) {
	w.Key(key);
	w.String(value.data(), rapidjson::SizeType(value.size()));
}

// The files an operator writes (D2, First run), named relative to the main file but `directory`.
struct Configuration {
	std::string main, secrets, managed, producer;
};
Configuration configuration(const std::string& cluster, const std::string& group, const std::string& epoch,
	const std::filesystem::path& store) {
	const auto producer = token(), agent = token();
	const auto identity = [&](Writer& w) {
		field(w, "cluster", cluster);
		field(w, "group", group);
		field(w, "epoch", epoch);
	};
	Configuration files;
	files.main = json([&](Writer& w) {
		w.StartObject();
		identity(w);
		field(w, "directory", store.string());
		w.Key("publisher_tls");
		w.StartObject();
		field(w, "certificate", "tls/node.pem");
		field(w, "key", "tls/node.key");
		field(w, "ca", "tls/ca.pem");
		w.EndObject();
		field(w, "secrets", "authority-secrets.json");
		w.EndObject();
	});
	const auto all = [](Writer& w) {
		w.Key("namespaces");
		w.StartArray();
		w.String("*");
		w.EndArray();
	};
	files.secrets = json([&](Writer& w) {
		w.StartObject();
		w.Key("credentials");
		w.StartArray();
		w.StartObject();
		field(w, "token", producer);
		field(w, "producer", "cli");
		all(w);
		w.EndObject();
		w.StartObject();
		field(w, "token", agent);
		field(w, "producer", "agent");
		field(w, "principal", "agent");
		w.Key("publish");
		w.Bool(false);
		all(w);
		w.EndObject();
		w.EndArray();
		w.EndObject();
	});
	files.managed = json([&](Writer& w) {
		w.StartObject();
		field(w, "cluster", cluster);
		field(w, "token", agent);
		field(w, "ca", "tls/ca.pem");
		w.EndObject();
	});
	files.producer = json([&](Writer& w) {
		w.StartObject();
		identity(w);
		field(w, "token", producer);
		field(w, "ca", "tls/ca.pem");
		w.EndObject();
	});
	return files;
}

using kronuz::journal::PosixIO;
constexpr kronuz::journal::PosixIOOptions kFullFlush{kronuz::journal::FlushMode::full};

// A PosixIO on `path`, which must be the directory `parent` holds as `name`: the IO opens by path,
// and this ties it to the descriptor the door checked.
std::unique_ptr<PosixIO> io_at(int parent, const char* name, const std::filesystem::path& path) {
	auto io = std::make_unique<PosixIO>(path, kFullFlush, 0600);
	struct stat opened{}, named{};
	if (::fstat(io->native_directory_handle(), &opened)) system_failure("inspect " + path.string());
	if (::fstatat(parent, name, &named, AT_SYMLINK_NOFOLLOW)) system_failure("inspect " + path.string());
	if (!same_inode(opened, named)) throw std::runtime_error(path.string() + " changed while it was opened");
	return io;
}

// Steps 6 and 7: the identity in S/.founding/tls, then the configuration in S/.founding.
std::string stage(PosixIO& staging, const std::filesystem::path& path, const std::filesystem::path& store, Hook hook) {
	const int directory = staging.native_directory_handle();
	if (::mkdirat(directory, kTls, 0700)) system_failure("create " + (path / kTls).string());
	at(hook, "founding-tls");
	const auto cluster = transport::fresh_identity(), group = transport::fresh_identity(), epoch = transport::fresh_identity();
	const auto ca = transport::found_ca(cluster, "Detent authority", kCaLifetime);
	const auto ca_end = transport::not_after(ca.certificate.get());
	const auto until = kLeafLifetime >= kCaLifetime ? ca_end : std::chrono::system_clock::now() + kLeafLifetime;
	const auto node = transport::found_node(ca.certificate.get(), ca.key.get(), transport::node_prefix(cluster, "detent"), 1,
		{{"localhost"}, {"127.0.0.1", "::1"}}, std::min(until, ca_end));
	const auto ca_key = transport::key_pem(ca.key.get());
	{
		const auto tls = io_at(directory, kTls, path / kTls);
		const transport::IdentityFile identity[] = {
			{"ca.key", ca_key, true}, {"node.key", node.key, true}, {"ca.pem", node.ca, false}, {"node.pem", node.certificate, false}};
		transport::publish(*tls, identity);
	}
	at(hook, "founding-identity");
	const auto files = configuration(transport::identity_hex(cluster), transport::identity_hex(group),
		transport::identity_hex(epoch), store);
	const transport::IdentityFile configuration[] = {{"authority-secrets.json", files.secrets, true},
		{"managed.json", files.managed, true}, {"producer.json", files.producer, true},
		{kFoundedMain, files.main, true}};
	transport::publish(staging, configuration);
	at(hook, "founding-configuration");
	return transport::identity_hex(cluster);
}

// Founding creates every name with its mode whatever the caller's umask: 0700 directories, 0600 files.
class Umask {
  public:
	Umask() : saved_(::umask(077)) {}
	~Umask() { ::umask(saved_); }
	Umask(const Umask&) = delete;
	Umask& operator=(const Umask&) = delete;

  private:
	mode_t saved_;
};

} // namespace

void settle(const detent_cli::Host& host, bool system, const std::filesystem::path& main) {
	const auto path = detent_cli::locate_state_dir(host, system);
	const auto absolute = [](const std::filesystem::path& name) {
		return std::filesystem::absolute(name).lexically_normal();
	};
	if (path.empty() || absolute(main) != absolute(path / kFounded / kFoundedMain)) return;
	if (const auto state = detent_cli::read_state_dir(host, system); state.own()) sync_directory(state.descriptor(), path);
}

Start start(const detent_cli::Host& host, bool system, const std::function<std::filesystem::path()>& lookup, Hook hook) {
	// Step 1, with no lock and before any write: S through the door again (process::parse refused
	// root, R1), then the table.
	const auto state = detent_cli::read_state_dir(host, system);
	const auto& path = state.path();
	if (state.foreign()) throw config_error(state.refusal());
	if (!state.own()) {
		// Absent for a read: founding creates S only where nothing is (an S it cannot search is not absent).
		struct stat status{};
		if (path.empty() || ::lstat(path.c_str(), &status) == 0 || errno != ENOENT)
			return {Start::Answer::no_configuration, {}, {}};
	}
	auto row = read_table(state.descriptor(), path, lookup, hook);
	if (row.kind == Row::Kind::refuse) throw config_error(row.refusal);
	if (row.kind == Row::Kind::run) {
		if (state.own()) sync_directory(state.descriptor(), path);
		return {Start::Answer::run, std::move(row.main), {}};
	}
	at(hook, "founding-read");

	// Step 2: the door's provisioning call; R2 holds on the descriptor every later step names S by.
	const auto provisioned = detent_cli::provision_state_dir(host, system);
	const int directory = provisioned.descriptor();
	const Umask umask;
	const auto staging = path / kStaging;
	const auto failed = [&](const std::exception& error) {
		return config_error("cannot found an authority in " + staging.string() + ": " + error.what());
	};
	std::unique_ptr<PosixIO> io;
	std::unique_ptr<kronuz::journal::OwnerLock> lock;
	bool held = false, renamed = false; // held: `lock` is on the inode S names .founding
	// Step 8's failure: S/.founding is removed and S synced before the lock is released, so no start
	// takes the lock on an inode being emptied. A start that never held it changes nothing.
	const auto abandon = [&] {
		at(hook, "founding-failed");
		if (held && !renamed) try {
				remove_held(directory, io->native_directory_handle());
				sync_directory(directory, path);
			} catch (const std::exception&) { // a failing device: the next start empties it
			}
		lock.reset();
		io.reset();
	};
	try {
		// Step 3: S/.founding, created or a leftover, locked; still the one S names, or again.
		for (int attempt = 0; !held; ++attempt) {
			if (attempt == kStagingAttempts)
				throw std::runtime_error(staging.string() + " by its path is not the state directory's after " +
					std::to_string(kStagingAttempts) + " tries");
			if (attempt) std::this_thread::sleep_for(kLockRetry);
			if (::mkdirat(directory, kStaging, 0700) && errno != EEXIST) system_failure("create " + staging.string());
			at(hook, "founding-staging");
			try {
				io = std::make_unique<PosixIO>(staging, kFullFlush, 0600);
			} catch (const std::system_error& error) {
				if (error.code() == std::errc::no_such_file_or_directory) continue; // removed by a start that ran
				throw;
			}
			at(hook, "founding-opened");
			for (;;) {
				try {
					lock = io->acquire_directory_owner();
					break;
				} catch (const std::system_error& error) {
					if (error.code() != std::errc::operation_would_block) throw;
				}
				std::this_thread::sleep_for(kLockRetry);
			}
			struct stat locked{}, named{};
			if (::fstat(io->native_directory_handle(), &locked)) system_failure("inspect " + staging.string());
			held = ::fstatat(directory, kStaging, &named, AT_SYMLINK_NOFOLLOW) == 0 && same_inode(locked, named);
			if (!held) {
				lock.reset();
				io.reset();
			}
		}
		at(hook, "founding-locked");
		// Step 4: the table again, under the lock.
		row = read_table(directory, path, lookup, hook);
		if (row.kind != Row::Kind::found) {
			remove_held(directory, io->native_directory_handle());
			sync_directory(directory, path);
			held = false;
			if (row.kind == Row::Kind::refuse) throw config_error(row.refusal);
			return {Start::Answer::run, std::move(row.main), {}};
		}
		// Step 5: a leftover's entries are a killed founding's own; it publishes at founding's mode.
		remove_entries(io->native_directory_handle());
		if (::fchmod(io->native_directory_handle(), 0700)) system_failure("set the mode of " + staging.string());
		at(hook, "founding-emptied");
		// Steps 6 and 7.
		auto cluster = stage(*io, staging, std::filesystem::absolute(path) / kStores[0], hook);
		// Step 8: one rename publishes every file at once, durable once S is synced.
		if (::renameat(directory, kStaging, directory, kFounded))
			system_failure("rename " + staging.string() + " onto " + (path / kFounded).string());
		renamed = true;
		at(hook, "founding-renamed");
		sync_directory(directory, path);
		at(hook, "founding-synced");
		return {Start::Answer::run, path / kFounded / kFoundedMain, std::move(cluster)};
	} catch (const config_error&) {
		abandon();
		throw;
	} catch (const std::exception& error) {
		abandon();
		throw failed(error);
	}
}

} // namespace detent::authority::founding
