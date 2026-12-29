// One power-cut model for the store tests. A store runs on a real PosixIO; its sync seam and its
// primitives' labels stop the run at each event, and the real directory is mirrored into a faultlab
// faultfs `filesystem` (the recorder's shadow: an event is a label and a snapshot of it). A power cut
// after an event is that snapshot crashed with a fixed policy, a process kill is its current state,
// and a restart opens a real directory holding either (faultlab's `load` models one as durable).
// faultfs decides what a sync made durable: its file sync, directory sync and crash(), so a defect
// in the store's sync order surfaces as a state the model allows.
#pragma once

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <completion/posix.h>
#include <dirent.h>
#include <faultlab/faultfs.h>
#include <faultlab/recorder.h>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <vector>

namespace power_cut {
namespace fl = kronuz::faultlab;
namespace cio = kronuz::journal;
using Files = std::map<std::string, std::string>;

// Wall and thread CPU seconds spent in one kind of work, and its calls: a test's progress lines show
// what a phase waits on (wall above CPU is time off the CPU: a queue for it, or a blocked call).
struct Spent {
	double wall = 0, cpu = 0;
	std::uint64_t calls = 0;
};
inline Spent operator-(const Spent &a, const Spent &b) { return {a.wall - b.wall, a.cpu - b.cpu, a.calls - b.calls}; }
inline double thread_cpu() {
	struct timespec now{};
	::clock_gettime(CLOCK_THREAD_CPUTIME_ID, &now);
	return double(now.tv_sec) + double(now.tv_nsec) * 1e-9;
}
inline std::mutex spent_mutex; // every Spent's, for threads that time their work into one
class Timed {
public:
	explicit Timed(Spent &into) : into_(into), wall_(std::chrono::steady_clock::now()), cpu_(thread_cpu()) {}
	~Timed() {
		const std::lock_guard lock(spent_mutex);
		into_.wall += std::chrono::duration<double>(std::chrono::steady_clock::now() - wall_).count();
		into_.cpu += thread_cpu() - cpu_;
		++into_.calls;
	}
	Timed(const Timed &) = delete;
	Timed &operator=(const Timed &) = delete;

private:
	Spent &into_;
	std::chrono::steady_clock::time_point wall_;
	double cpu_;
};
inline Spent restoring, scanning, cutting; // restore(), Recording's scans of the real directory, after_power_cut()
// A recorded store's work before each primitive's label (fsyncs and device flushes by kind), wall and CPU.
inline std::map<std::string, Spent> primitives;

inline std::string slurp(const std::filesystem::path &path) {
	std::ifstream in(path, std::ios::binary);
	return {std::istreambuf_iterator<char>(in), {}};
}
// What a store directory holds in the model now: every name and its current bytes.
inline Files files(const fl::filesystem &state) {
	Files out;
	for (const auto &name : state.list())
		out[name] = std::string(state.view(name));
	return out;
}
// Writes `bytes` to `fd` at `offset`, or throws naming `path`.
inline void write_at(int fd, std::string_view bytes, std::size_t offset, const std::string &path) {
	for (std::size_t at = 0; at < bytes.size();) {
		const auto wrote = ::pwrite(fd, bytes.data() + at, bytes.size() - at, off_t(offset + at));
		if (wrote < 0 && errno == EINTR)
			continue;
		if (wrote <= 0)
			throw std::runtime_error("power_cut: write " + path);
		at += std::size_t(wrote);
	}
}
// The bytes of the file `fd`, `size` long by its fstat (a longer file reads one byte more).
inline std::string read_all(int fd, std::size_t size) {
	std::string out(size + 1, '\0');
	std::size_t have = 0;
	for (;;) {
		const auto got = ::pread(fd, out.data() + have, out.size() - have, off_t(have));
		if (got < 0 && errno == EINTR)
			continue;
		if (got <= 0)
			break;
		have += std::size_t(got);
		if (have == out.size())
			out.resize(out.size() * 2);
	}
	out.resize(have);
	return out;
}
// restore()'s work by kind: reading the directory and its files, unlinks, creates, rewrites in place.
inline Spent restore_reads, restore_unlinks, restore_creates, restore_rewrites;
// A real directory holding exactly `files`, private to its owner as a store requires: the directory 0700,
// each name its own regular file 0644. A name already holding its bytes alone is kept, one holding other
// bytes is rewritten in place where it differs (a size change truncates it), and the rest are unlinked or
// created, so a restore over the last one changes only what differs.
inline void restore(const std::filesystem::path &root, const Files &files) {
	const Timed timed(restoring);
	const auto mask = ::umask(0); // the directory is created 0700 and each file 0644 whatever the caller's umask
	struct Restore {
		mode_t mask;
		~Restore() { ::umask(mask); }
	} restore{mask};
	struct stat status{};
	if (::lstat(root.c_str(), &status) != 0 || !S_ISDIR(status.st_mode) || (status.st_mode & 07777) != 0700) {
		const Timed unlinks(restore_unlinks);
		std::filesystem::remove_all(root);
		std::filesystem::create_directories(root.parent_path());
		if (::mkdir(root.c_str(), 0700) != 0)
			throw std::runtime_error("power_cut: mkdir " + root.string());
	}
	const int dir = ::open(root.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (dir < 0)
		throw std::runtime_error("power_cut: open " + root.string());
	struct Close {
		int fd;
		~Close() { ::close(fd); }
	} close_dir{dir};
	struct Present {
		std::string name;
		struct stat status;
	};
	std::vector<Present> present; // read whole before any change: a listing does not follow its own unlinks
	{
		const Timed reads(restore_reads);
		DIR *listing = ::fdopendir(::dup(dir));
		if (!listing)
			throw std::runtime_error("power_cut: opendir " + root.string());
		while (const auto *entry = ::readdir(listing))
			if (std::string_view name = entry->d_name; name != "." && name != "..")
				present.push_back({std::string(name), {}});
		::closedir(listing);
		for (auto &[name, file] : present)
			if (::fstatat(dir, name.c_str(), &file, AT_SYMLINK_NOFOLLOW) != 0)
				throw std::runtime_error("power_cut: lstat " + (root / name).string());
	}
	std::set<std::string> kept;
	for (const auto &[name, file] : present) {
		const auto path = (root / name).string();
		const auto wanted = files.find(name);
		if (wanted != files.end() && S_ISREG(file.st_mode) && file.st_nlink == 1 && (file.st_mode & 07777) == 0644) {
			kept.insert(name);
			const auto &bytes = wanted->second;
			const int fd = ::openat(dir, name.c_str(), O_RDWR | O_CLOEXEC);
			if (fd < 0)
				throw std::runtime_error("power_cut: open " + path);
			struct Close file_fd{fd};
			std::string held;
			{
				const Timed reads(restore_reads);
				held = read_all(fd, std::size_t(file.st_size));
			}
			if (held == bytes)
				continue;
			const Timed rewrites(restore_rewrites);
			if (held.size() != bytes.size() && ::ftruncate(fd, off_t(bytes.size())) != 0)
				throw std::runtime_error("power_cut: truncate " + path);
			std::size_t first = 0;
			while (first < std::min(held.size(), bytes.size()) && held[first] == bytes[first])
				++first;
			std::size_t last = bytes.size();
			if (held.size() == bytes.size())
				while (last > first && held[last - 1] == bytes[last - 1])
					--last;
			write_at(fd, std::string_view(bytes).substr(first, last - first), first, path);
			continue;
		}
		const Timed unlinks(restore_unlinks);
		if (S_ISDIR(file.st_mode))
			std::filesystem::remove_all(path);
		else if (::unlinkat(dir, name.c_str(), 0) != 0)
			throw std::runtime_error("power_cut: unlink " + path);
	}
	for (const auto &[name, bytes] : files) {
		if (kept.contains(name))
			continue;
		const Timed creates(restore_creates);
		const auto path = (root / name).string();
		const int fd = ::openat(dir, name.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0644);
		if (fd < 0)
			throw std::runtime_error("power_cut: create " + path);
		struct Close file_fd{fd};
		write_at(fd, bytes, 0, path);
	}
}
// A real directory holding `files`, and its model with every byte and name durable, as a restart finds it.
inline fl::filesystem durable(const std::filesystem::path &root, const Files &files) {
	restore(root, files);
	return fl::load(root);
}
// A real directory holding what a process kill left of `state`; its model is `state`, whose unsynced
// bytes and names stay unsynced.
inline void killed(const std::filesystem::path &root, const fl::filesystem &state) { restore(root, files(state)); }

// Resurrected: every name applied, and each durable name an unsynced unlink removed back beside them.
enum class Entries { Durable, All, Resurrected };
enum class Data { Truncate, Zeros };
inline constexpr Entries all_entries[] = {Entries::Durable, Entries::All, Entries::Resurrected};
// What a power cut leaves after `state`: the durable names (or every name, when the metadata reached the
// disk first) holding only durable bytes (cut short, or zero-filled to their current size). Not modeled:
// a macOS file fsynced but not yet device-flushed is forgotten by a kill restart (stricter than the disk).
inline Files after_power_cut(const fl::filesystem &state, Entries entries, Data data) {
	const Timed timed(cutting);
	auto copy = state.snapshot();
	copy.crash(0, {.names = entries == Entries::Durable ? fl::name_pick::durable : fl::name_pick::all,
				   .size = data == Data::Zeros ? fl::size_pick::current : fl::size_pick::durable,
				   .sectors = fl::sector_pick::old});
	auto out = files(copy);
	if (entries == Entries::Resurrected) {
		auto durable = state.snapshot();
		durable.crash(0, {.names = fl::name_pick::durable, .size = fl::size_pick::durable, .sectors = fl::sector_pick::old});
		for (auto &[name, bytes] : files(durable))
			out.try_emplace(name, std::move(bytes));
	}
	return out;
}

// The syncs the real store made, as the seam saw them.
struct Seam {
	std::uint64_t files = 0, directories = 0, flushes = 0;
};
inline Seam operator-(const Seam &a, const Seam &b) {
	return {a.files - b.files, a.directories - b.directories, a.flushes - b.flushes};
}

struct Event {
	std::string label;
	fl::filesystem state;
	std::uint64_t served; // the newest table the test was told of
};

// Records one store's run over the real directory `root`, whose files `start` models. Only one is
// alive on a thread at a time; the sync calls (attach) and primitives (hook) of a store on that thread
// report to it.
class Recording {
public:
	// `length_only` names the files whose words never decide a recovery: the model keeps their length.
	Recording(std::filesystem::path root, fl::filesystem start, std::set<std::string> length_only = {})
		: root_(std::move(root)), fs_(std::move(start)), io_(fs_), length_only_(std::move(length_only)) {
		if (current)
			throw std::logic_error("power_cut: one recording at a time on a thread");
		struct stat status{};
		if (::stat(root_.c_str(), &status) != 0)
			throw std::runtime_error("power_cut: stat " + root_.string());
		directory_ = key(status);
		listing_ = ::opendir(root_.c_str());
		if (!listing_)
			throw std::runtime_error("power_cut: opendir " + root_.string());
		while (const auto *entry = ::readdir(listing_)) {
			const std::string name = entry->d_name;
			if (name == "." || name == "..")
				continue;
			struct stat file{};
			if (::lstat((root_ / name).c_str(), &file) != 0)
				throw std::runtime_error("power_cut: lstat " + name);
			if (key(file) != Key{directory_.first, entry->d_ino}) // a scan names inodes by readdir
				throw std::runtime_error("power_cut: readdir and lstat disagree on " + name);
			const Id id{key(file), 0};
			names_[name] = id;
			auto &node = nodes_[id];
			if (node.file)
				continue; // a hard link: one node, several names
			node.file = io_.open_existing(name);
			node.bytes = std::string(fs_.view(name));
		}
		note("start");
		current = this;
	}
	~Recording() {
		current = nullptr;
		for (const auto &[inode, fd] : held_)
			::close(fd);
		if (listing_)
			::closedir(listing_);
	}
	Recording(const Recording &) = delete;
	Recording &operator=(const Recording &) = delete;

	std::vector<Event> events;
	std::vector<std::string> trace; // every label, and the name of each fsynced file just before its label
	Seam seam;
	std::uint64_t served = 0;
	inline static thread_local Recording *current = nullptr; // the one alive on this thread

	// Brings the model level with the real directory and records an event.
	void note(std::string label, bool reconciled = false) {
		if (!reconciled) {
			arrived(label);
			reconcile();
		}
		trace.push_back(label);
		events.push_back({std::move(label), fs_.snapshot(), served});
		since_ = {std::chrono::steady_clock::now(), thread_cpu()};
	}
	// The model now, for a run's end.
	fl::filesystem snapshot() { return fs_.snapshot(); }

	int fsynced(int fd) {
		arrived("fsync");
		struct stat status{};
		if (::fstat(fd, &status) != 0)
			throw std::runtime_error("power_cut: fstat");
		reconcile();
		if (key(status) == directory_) {
			++seam.directories;
#ifdef __APPLE__
			directory_staged_ = true; // durable at the next device flush
#else
			io_.sync_directory();
#endif
			note("fsync directory", true);
			return 0;
		}
		const Id id{key(status), life(key(status))};
		const auto node = nodes_.find(id);
		if (node == nodes_.end())
			throw std::logic_error("power_cut: fsync of a file the model does not hold");
		++seam.files;
		for (const auto &[name, owner] : names_)
			if (owner == id)
				trace.push_back("file " + name);
#ifdef __APPLE__
		staged_.insert(id);
#else
		node->second.file->sync();
#endif
		note("fsync file", true);
		return 0;
	}
#ifdef __APPLE__
	// A device flush makes what fsync staged durable.
	int flushed(int command) {
		if (command != F_FULLFSYNC && command != F_BARRIERFSYNC)
			throw std::logic_error("power_cut: unexpected fcntl");
		arrived("device flush");
		reconcile();
		for (const auto &id : staged_)
			if (const auto node = nodes_.find(id); node != nodes_.end())
				node->second.file->sync();
		staged_.clear();
		if (directory_staged_)
			io_.sync_directory();
		directory_staged_ = false;
		++seam.flushes;
		note("device flush", true);
		return 0;
	}
#endif

private:
	using Key = std::pair<dev_t, ino_t>;
	using Id = std::pair<Key, std::uint64_t>; // an inode number, and which life of it
	struct Node {
		std::unique_ptr<kronuz::journal::File> file;
		std::string bytes; // what the model holds
	};
	static Key key(const struct stat &status) { return {status.st_dev, status.st_ino}; }
	// Charges the store's work since the last event to the primitive `label` ends.
	void arrived(const std::string &label) const {
		const std::lock_guard lock(spent_mutex);
		auto &into = primitives[label];
		into.wall += std::chrono::duration<double>(std::chrono::steady_clock::now() - since_.wall).count();
		into.cpu += thread_cpu() - since_.cpu;
		++into.calls;
	}
	std::uint64_t life(const Key &inode) const {
		const auto at = lives_.find(inode);
		return at == lives_.end() ? 0 : at->second;
	}

	// The model's names and bytes follow the real directory's: a renamed inode is a replace, an added name
	// a link, a new inode a create, a missing name a remove, and changed bytes a write.
	void reconcile() {
		const Timed timed(scanning);
		std::map<std::string, Id> now;
		std::map<Id, std::string> bytes;
		::rewinddir(listing_);
		std::map<Key, int> kept; // the descriptors still wanted
		while (const auto *entry = ::readdir(listing_)) {
			const std::string name = entry->d_name;
			if (name == "." || name == "..")
				continue;
			if (entry->d_type != DT_REG)
				throw std::runtime_error("power_cut: " + name + " is not a regular file");
			const Key inode{directory_.first, entry->d_ino};
			// Every file the store creates starts as a new `.tmp-` name: a new life of its inode number.
			if (name.starts_with(".tmp-") && !names_.contains(name))
				lives_[inode] = ++life_;
			const Id id{inode, life(inode)};
			now[name] = id;
			if (!bytes.contains(id))
				bytes[id] = read(inode, name, length_only_.contains(name));
			kept.emplace(inode, held_.at(inode));
		}
		for (auto at = held_.begin(); at != held_.end();) {
			if (kept.contains(at->first)) {
				++at;
				continue;
			}
			::close(at->second);
			at = held_.erase(at);
		}
		std::map<Id, std::set<std::string>> before, after;
		for (const auto &[name, id] : names_)
			before[id].insert(name);
		for (const auto &[name, id] : now)
			after[id].insert(name);
		for (const auto &[id, wanted] : after) {
			if (!before.contains(id))
				continue;
			std::vector<std::string> gone, added;
			std::set_difference(before[id].begin(), before[id].end(), wanted.begin(), wanted.end(), std::back_inserter(gone));
			std::set_difference(wanted.begin(), wanted.end(), before[id].begin(), before[id].end(), std::back_inserter(added));
			while (!gone.empty() && !added.empty()) {
				io_.replace(gone.back(), added.back());
				names_.erase(gone.back());
				names_[added.back()] = id;
				gone.pop_back();
				added.pop_back();
			}
		}
		for (const auto &[id, wanted] : after) {
			for (const auto &name : wanted) {
				if (names_.contains(name) && names_.at(name) == id)
					continue;
				if (names_.contains(name)) {
					io_.remove(name);
					names_.erase(name);
				}
				if (const auto at = std::find_if(names_.begin(), names_.end(), [&](const auto &each) { return each.second == id; });
					at != names_.end())
					io_.link(at->first, name);
				else
					nodes_[id].file = io_.create_exclusive(name);
				names_[name] = id;
			}
		}
		for (auto at = names_.begin(); at != names_.end();) {
			if (now.contains(at->first) && now.at(at->first) == at->second) {
				++at;
				continue;
			}
			io_.remove(at->first);
			at = names_.erase(at);
		}
		for (auto at = nodes_.begin(); at != nodes_.end();) {
			if (after.contains(at->first)) {
				++at;
				continue;
			}
			at->second.file->close();
			at = nodes_.erase(at);
		}
		for (auto &[id, node] : nodes_)
			write(node, bytes.at(id));
	}
	// The bytes of the inode named `name` (or only its length, as zeros), through a descriptor kept open
	// across scans: one fstat and one pread for a file already held. A held descriptor whose file was
	// unlinked is dropped, so a reused inode number is read afresh.
	std::string read(const Key &inode, const std::string &name, bool length_only) {
		struct stat status{};
		auto at = held_.find(inode);
		if (at != held_.end() && (::fstat(at->second, &status) != 0 || status.st_nlink == 0)) {
			::close(at->second);
			held_.erase(at);
			at = held_.end();
		}
		if (at == held_.end()) {
			const auto path = (root_ / name).string();
			const int fd = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
			if (fd < 0 || ::fstat(fd, &status) != 0)
				throw std::runtime_error("power_cut: open " + path);
			at = held_.emplace(inode, fd).first;
		}
		if (length_only)
			return std::string(std::size_t(status.st_size), '\0');
		std::string out(std::size_t(status.st_size) + 1, '\0'); // one more byte than the file holds: a read short of it is the end
		std::size_t have = 0;
		for (;;) {
			const auto got = ::pread(at->second, out.data() + have, out.size() - have, off_t(have));
			if (got < 0 && errno == EINTR)
				continue;
			if (got < 0)
				throw std::runtime_error("power_cut: read " + name);
			have += std::size_t(got);
			if (got == 0 || have < out.size())
				break;
			out.resize(out.size() * 2);
		}
		out.resize(have);
		return out;
	}
	// Writes the span in which `bytes` differs from the model's.
	static void write(Node &node, const std::string &bytes) {
		auto &held = node.bytes;
		if (bytes.size() < held.size()) {
			node.file->truncate(bytes.size());
			held.resize(bytes.size());
		}
		std::size_t first = 0;
		while (first < held.size() && held[first] == bytes[first])
			++first;
		std::size_t last = bytes.size();
		if (bytes.size() == held.size())
			while (last > first && held[last - 1] == bytes[last - 1])
				--last;
		for (auto at = first; at < last;)
			at += node.file->write_at(at, std::string_view(bytes).substr(at, last - at));
		held = bytes;
	}

	std::filesystem::path root_;
	DIR *listing_ = nullptr;
	std::map<Key, int> held_; // a descriptor for each inode of the directory
	fl::filesystem fs_;
	fl::io io_;
	std::set<std::string> length_only_;
	Key directory_{};
	std::map<std::string, Id> names_;
	std::map<Id, Node> nodes_;
	std::map<Key, std::uint64_t> lives_;
	std::uint64_t life_ = 0;
	struct {
		std::chrono::steady_clock::time_point wall;
		double cpu;
	} since_{std::chrono::steady_clock::now(), thread_cpu()};
#ifdef __APPLE__
	std::set<Id> staged_;
	bool directory_staged_ = false;
#endif
};

// The store's primitives report here (AgentStoreTesting::install(&power_cut::hook, nullptr)).
inline void hook(void *, const char *label) noexcept {
	if (Recording::current)
		Recording::current->note(label);
}
inline int record_fsync(int fd) { return Recording::current ? Recording::current->fsynced(fd) : 0; }
inline int skip_fsync(int) { return 0; }
#ifdef __APPLE__
inline int record_fcntl(int, int command) { return Recording::current ? Recording::current->flushed(command) : 0; }
inline int skip_fcntl(int, int) { return 0; }
#elif defined(__linux__)
inline int skip_writeback(int) { return 0; }
#endif
// Points a store's PosixIO at the live recording, or at no syncs at all when none is alive.
inline void attach(cio::PosixIO &io) noexcept {
	const bool recording = Recording::current;
#ifdef __APPLE__
	io.replace_sync_calls(recording ? &record_fsync : &skip_fsync, recording ? &record_fcntl : &skip_fcntl);
#elif defined(__linux__)
	io.replace_sync_calls(recording ? &record_fsync : &skip_fsync, nullptr, &skip_writeback);
#else
	io.replace_sync_calls(recording ? &record_fsync : &skip_fsync);
#endif
}
} // namespace power_cut
