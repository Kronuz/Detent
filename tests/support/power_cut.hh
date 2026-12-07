// One power-cut model for the store tests. A store runs on a real PosixIO; its sync seam and its
// primitives' labels stop the run at each event, and the real directory is mirrored into a faultlab
// faultfs `filesystem` (the recorder's shadow: an event is a label and a snapshot of it). A power cut
// after an event is that snapshot crashed with a fixed policy, a process kill is its current state,
// and a restart opens a real directory holding either (faultlab's `load` models one as durable).
// faultfs decides what a sync made durable: its file sync, directory sync and crash(), so a defect
// in the store's sync order surfaces as a state the model allows.
#pragma once

#include <algorithm>
#include <completion/posix.h>
#include <faultlab/faultfs.h>
#include <faultlab/recorder.h>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace power_cut {
namespace fl = kronuz::faultlab;
namespace cio = kronuz::journal;
using Files = std::map<std::string, std::string>;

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
// A real directory holding exactly `files`, private to its owner as a store requires.
inline void restore(const std::filesystem::path &root, const Files &files) {
	std::filesystem::remove_all(root);
	std::filesystem::create_directories(root);
	if (::chmod(root.c_str(), 0700) != 0)
		throw std::runtime_error("power_cut: chmod " + root.string());
	for (const auto &[name, bytes] : files) {
		const auto path = root / name;
		{
			std::ofstream out(path, std::ios::binary | std::ios::trunc);
			out.write(bytes.data(), std::streamsize(bytes.size()));
			out.close();
			if (!out)
				throw std::runtime_error("power_cut: write " + path.string());
		}
		if (::chmod(path.c_str(), 0644) != 0)
			throw std::runtime_error("power_cut: chmod " + path.string());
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
// alive at a time; the store's sync calls (attach) and primitives (hook) report to it.
class Recording {
public:
	// `length_only` names the files whose words never decide a recovery: the model keeps their length.
	Recording(std::filesystem::path root, fl::filesystem start, std::set<std::string> length_only = {})
		: root_(std::move(root)), fs_(std::move(start)), io_(fs_), length_only_(std::move(length_only)) {
		if (current)
			throw std::logic_error("power_cut: one recording at a time");
		struct stat status{};
		if (::stat(root_.c_str(), &status) != 0)
			throw std::runtime_error("power_cut: stat " + root_.string());
		directory_ = key(status);
		for (const auto &entry : std::filesystem::directory_iterator(root_)) {
			const auto name = entry.path().filename().string();
			struct stat file{};
			if (::lstat(entry.path().c_str(), &file) != 0)
				throw std::runtime_error("power_cut: lstat " + name);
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
	~Recording() { current = nullptr; }
	Recording(const Recording &) = delete;
	Recording &operator=(const Recording &) = delete;

	std::vector<Event> events;
	std::vector<std::string> trace; // every label, and the name of each fsynced file just before its label
	Seam seam;
	std::uint64_t served = 0;
	inline static Recording *current = nullptr;

	// Brings the model level with the real directory and records an event.
	void note(std::string label) {
		reconcile();
		trace.push_back(label);
		events.push_back({std::move(label), fs_.snapshot(), served});
	}
	// The model now, for a run's end.
	fl::filesystem snapshot() { return fs_.snapshot(); }

	int fsynced(int fd) {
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
			note("fsync directory");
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
		note("fsync file");
		return 0;
	}
#ifdef __APPLE__
	// A device flush makes what fsync staged durable.
	int flushed(int command) {
		if (command != F_FULLFSYNC && command != F_BARRIERFSYNC)
			throw std::logic_error("power_cut: unexpected fcntl");
		reconcile();
		for (const auto &id : staged_)
			if (const auto node = nodes_.find(id); node != nodes_.end())
				node->second.file->sync();
		staged_.clear();
		if (directory_staged_)
			io_.sync_directory();
		directory_staged_ = false;
		++seam.flushes;
		note("device flush");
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
	std::uint64_t life(const Key &inode) const {
		const auto at = lives_.find(inode);
		return at == lives_.end() ? 0 : at->second;
	}

	// The model's names and bytes follow the real directory's: a renamed inode is a replace, an added name
	// a link, a new inode a create, a missing name a remove, and changed bytes a write.
	void reconcile() {
		std::map<std::string, Id> now;
		std::map<Id, std::string> bytes;
		for (const auto &entry : std::filesystem::directory_iterator(root_)) {
			const auto name = entry.path().filename().string();
			struct stat status{};
			if (::lstat(entry.path().c_str(), &status) != 0 || !S_ISREG(status.st_mode))
				throw std::runtime_error("power_cut: " + name + " is not a regular file");
			// Every file the store creates starts as a new `.tmp-` name: a new life of its inode number.
			if (name.starts_with(".tmp-") && !names_.contains(name))
				lives_[key(status)] = ++life_;
			const Id id{key(status), life(key(status))};
			now[name] = id;
			if (!bytes.contains(id))
				bytes[id] = length_only_.contains(name) ? std::string(std::size_t(status.st_size), '\0')
														  : slurp(entry.path());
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
	fl::filesystem fs_;
	fl::io io_;
	std::set<std::string> length_only_;
	Key directory_{};
	std::map<std::string, Id> names_;
	std::map<Id, Node> nodes_;
	std::map<Key, std::uint64_t> lives_;
	std::uint64_t life_ = 0;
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
