// detent set (design D5; docs/mechanisms/producer-state.md): one publish through the publisher API,
// its session and the request in flight kept in S/producer/<cluster>, reached through the door.
#include "producer.hh"

#include "../detent_cli/config.hh"
#include "detent_local/directory.hh"

#include <http_client_tls.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <fcntl.h>
#include <signal.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>

namespace detent_agent::producer {
namespace {

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

// The whole command's bound: a request whose outcome is still unknown then is kept (exit 75).
constexpr auto kDeadline = 30s;
constexpr auto kAttempt = 10s; // one exchange's bound, within the deadline
constexpr std::size_t kReplyBytes = 64 * 1024;

#ifdef DETENT_SET_HOOK
// Test-only twin (tests/detent_agent/CMakeLists.txt, test_set): DETENT_SET_STOP_AT=PHASE kills the
// process at PHASE; DETENT_SET_HOLD_AT=PHASE with DETENT_SET_HOLD_FILE=PATH writes the pid to
// PATH.held and waits until PATH exists; DETENT_SET_DEADLINE_MS shortens the deadline.
void stop_at(const char* phase) {
	if (const char* want = std::getenv("DETENT_SET_STOP_AT"); want && !std::strcmp(want, phase)) ::raise(SIGKILL);
}
void hold_at(const char* phase) {
	const char *want = std::getenv("DETENT_SET_HOLD_AT"), *file = std::getenv("DETENT_SET_HOLD_FILE");
	if (!want || !file || std::strcmp(want, phase)) return;
	const auto held = std::string(file) + ".held", writing = held + ".new";
	if (std::FILE* out = std::fopen(writing.c_str(), "w")) {
		std::fprintf(out, "%d\n", int(::getpid()));
		std::fclose(out);
		std::rename(writing.c_str(), held.c_str());
	}
	while (::access(file, F_OK)) std::this_thread::sleep_for(5ms);
}
Clock::duration deadline() {
	if (const char* text = std::getenv("DETENT_SET_DEADLINE_MS")) return std::chrono::milliseconds(std::atoll(text));
	return kDeadline;
}
// DETENT_SET_SYNC_LOG=PATH appends one line per sync call or rename that succeeded: "CALL TARGET".
void log_sync(const char* call, const char* target) {
	if (const char* path = std::getenv("DETENT_SET_SYNC_LOG"))
		if (std::FILE* out = std::fopen(path, "a")) {
			std::fprintf(out, "%s %s\n", call, target);
			std::fclose(out);
		}
}
#else
void stop_at(const char*) {}
void hold_at(const char*) {}
Clock::duration deadline() { return kDeadline; }
void log_sync(const char*, const char*) {}
#endif

[[noreturn]] void system_failure(const std::string& what) {
	throw std::system_error(errno, std::generic_category(), what);
}

int plain_sync(int descriptor, const char* target) {
	int result;
	do result = ::fsync(descriptor);
	while (result && errno == EINTR);
	if (!result) log_sync("fsync", target);
	return result;
}

// Durable at return: fsync, a full one on macOS (F_FULLFSYNC), as founding's PosixIO syncs.
int synchronize(int descriptor, const char* target) {
#ifdef __APPLE__
	if (!::fcntl(descriptor, F_FULLFSYNC)) {
		log_sync("full", target);
		return 0;
	}
#endif
	return plain_sync(descriptor, target);
}

// Ordered ahead of every later write: F_BARRIERFSYNC on macOS, the full flush where the filesystem
// lacks it (completion's PosixIO barrier); fsync elsewhere, which is durable.
int order(int descriptor, const char* target) {
#ifdef __APPLE__
	int result;
	do result = ::fcntl(descriptor, F_BARRIERFSYNC);
	while (result < 0 && errno == EINTR);
	if (result >= 0) {
		log_sync("barrier", target);
		return 0;
	}
	if (errno != ENOTSUP && errno != EOPNOTSUPP && errno != ENOTTY) return result;
	return synchronize(descriptor, target);
#else
	return plain_sync(descriptor, target);
#endif
}

struct Descriptor {
	int value = -1;
	Descriptor() = default;
	explicit Descriptor(int descriptor) : value(descriptor) {}
	Descriptor(Descriptor&& other) noexcept : value(std::exchange(other.value, -1)) {}
	Descriptor& operator=(Descriptor&& other) noexcept {
		if (this != &other) {
			reset();
			value = std::exchange(other.value, -1);
		}
		return *this;
	}
	~Descriptor() { reset(); }
	void reset() {
		if (value >= 0) ::close(std::exchange(value, -1));
	}
};

// What the state file holds: the session (generation 0 before the first open), the last sequence
// the authority consumed, an open in flight (its expected generation and nonce, saved before it is
// sent) and a transaction in flight (its sequence and exact body, saved before it is sent).
struct State {
	std::uint64_t generation = 0, sequence = 0;
	struct Open {
		std::uint64_t expected = 0;
		std::string nonce;
	};
	struct Request {
		std::uint64_t sequence = 0;
		std::string body;
	};
	std::optional<Open> open;
	std::optional<Request> request;
};

using Writer = rapidjson::Writer<rapidjson::StringBuffer>;
void put(Writer& w, const char* key, std::string_view value) {
	w.Key(key);
	w.String(value.data(), static_cast<rapidjson::SizeType>(value.size()));
}
void put(Writer& w, const char* key, std::uint64_t value) {
	w.Key(key);
	w.Uint64(value);
}

std::string encode(const State& state) {
	rapidjson::StringBuffer buffer;
	Writer w(buffer);
	w.StartObject();
	put(w, "generation", state.generation);
	put(w, "sequence", state.sequence);
	if (state.open) {
		w.Key("open");
		w.StartObject();
		put(w, "expected_generation", state.open->expected);
		put(w, "nonce", state.open->nonce);
		w.EndObject();
	}
	if (state.request) {
		w.Key("request");
		w.StartObject();
		put(w, "sequence", state.request->sequence);
		put(w, "body", state.request->body);
		w.EndObject();
	}
	w.EndObject();
	return {buffer.GetString(), buffer.GetSize()};
}

// The state file S/producer/<cluster>, opened relative to producer's descriptor (which is relative to
// the door's) and held under an exclusive lock. A save writes NAME.new, locks it, syncs it and renames
// it over NAME, then keeps the new descriptor: a waiter that locked the replaced file sees NAME name
// another file and opens again, so the lock follows the name.
class StateFile {
  public:
	StateFile(int directory, std::string name, std::filesystem::path path)
		: directory_(directory), name_(std::move(name)), path_(std::move(path)) {
		for (;;) {
			Descriptor file(::openat(directory_, name_.c_str(), O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC, 0600));
			if (file.value < 0) system_failure("open producer state " + path_.string());
			while (::flock(file.value, LOCK_EX))
				if (errno != EINTR) system_failure("lock producer state " + path_.string());
			struct stat opened{}, named{};
			if (::fstat(file.value, &opened)) system_failure("inspect producer state " + path_.string());
			if (!::fstatat(directory_, name_.c_str(), &named, AT_SYMLINK_NOFOLLOW) && named.st_dev == opened.st_dev &&
				named.st_ino == opened.st_ino) {
				private_file(opened);
				file_ = std::move(file);
				return;
			}
		}
	}

	State load() const {
		std::string bytes;
		char chunk[4096];
		for (off_t offset = 0;;) {
			const auto count = ::pread(file_.value, chunk, sizeof chunk, offset);
			if (count < 0 && errno == EINTR) continue;
			if (count < 0) system_failure("read producer state " + path_.string());
			if (!count) break;
			bytes.append(chunk, static_cast<std::size_t>(count));
			offset += count;
		}
		State state;
		if (bytes.empty()) return state; // created now, or never saved: no session
		rapidjson::Document document;
		document.Parse<rapidjson::kParseIterativeFlag | rapidjson::kParseValidateEncodingFlag>(bytes.data(), bytes.size());
		const auto refuse = [&] { return std::runtime_error("producer state " + path_.string() + " is not a state file"); };
		if (document.HasParseError() || !document.IsObject()) throw refuse();
		const auto number = [&](const rapidjson::Value& object, const char* key) {
			if (!object.IsObject() || !object.HasMember(key) || !object[key].IsUint64()) throw refuse();
			return object[key].GetUint64();
		};
		const auto text = [&](const rapidjson::Value& object, const char* key) {
			if (!object.HasMember(key) || !object[key].IsString()) throw refuse();
			return std::string(object[key].GetString(), object[key].GetStringLength());
		};
		state.generation = number(document, "generation");
		state.sequence = number(document, "sequence");
		if (document.HasMember("open")) state.open = State::Open{number(document["open"], "expected_generation"), text(document["open"], "nonce")};
		if (document.HasMember("request"))
			state.request = State::Request{number(document["request"], "sequence"), text(document["request"], "body")};
		return state;
	}

	void save(const State& state) {
		const auto bytes = encode(state);
		const auto staged = name_ + ".new";
		if (::unlinkat(directory_, staged.c_str(), 0) && errno != ENOENT) system_failure("remove " + staged);
		Descriptor file(::openat(directory_, staged.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600));
		if (file.value < 0) system_failure("create producer state " + path_.string() + ".new");
		if (::flock(file.value, LOCK_EX | LOCK_NB)) system_failure("lock producer state " + path_.string() + ".new");
		for (std::size_t offset = 0; offset < bytes.size();) {
			const auto count = ::write(file.value, bytes.data() + offset, bytes.size() - offset);
			if (count < 0 && errno == EINTR) continue;
			if (count < 0) system_failure("write producer state " + path_.string());
			offset += static_cast<std::size_t>(count);
		}
		// The file ordered ahead of the rename, then one flush of the directory makes both durable.
		if (order(file.value, "file") || ::renameat(directory_, staged.c_str(), directory_, name_.c_str()))
			system_failure("save producer state " + path_.string());
		log_sync("rename", "file");
		if (synchronize(directory_, "directory")) system_failure("save producer state " + path_.string());
		file_ = std::move(file);
	}

  private:
	void private_file(const struct stat& status) const {
		if (!S_ISREG(status.st_mode) || status.st_uid != ::geteuid() || (status.st_mode & 077) || status.st_nlink != 1)
			throw std::runtime_error("producer state " + path_.string() +
									 " must be a regular single-link file of the caller's with no group or other access");
	}
	int directory_;
	std::string name_;
	std::filesystem::path path_;
	Descriptor file_;
};

// S/producer: created 0700 or opened relative to the door's descriptor, which passed R2, and itself
// the caller's own with no group or other write, before anything is written in it.
Descriptor producer_directory(const detent::local::ProvisionedDirectory& state, const std::filesystem::path& path) {
	const int parent = state.descriptor();
	const bool created = ::mkdirat(parent, kStateName, 0700) == 0;
	if (!created && errno != EEXIST) system_failure("create " + path.string());
	Descriptor directory(::openat(parent, kStateName, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC));
	if (directory.value < 0) system_failure("open " + path.string());
	struct stat status{};
	if (::fstat(directory.value, &status)) system_failure("inspect " + path.string());
	if (status.st_uid != ::geteuid() || (status.st_mode & 022))
		throw std::runtime_error(path.string() + " must be the caller's own with no group or other write");
	if (created && (synchronize(directory.value, "directory") || synchronize(parent, "parent")))
		system_failure("synchronize " + path.string());
	return directory;
}

template <std::size_t N> std::string hex(const unsigned char (&bytes)[N]) {
	static constexpr char digits[] = "0123456789abcdef";
	std::string text;
	for (const auto b : bytes) text += {digits[b >> 4], digits[b & 15]};
	return text;
}

std::string nonce() {
	unsigned char bytes[16];
	do
		if (RAND_bytes(bytes, sizeof bytes) != 1) throw std::runtime_error("producer nonce entropy unavailable");
	while (std::all_of(std::begin(bytes), std::end(bytes), [](unsigned char b) { return !b; }));
	return hex(bytes);
}

// A request's identity at the authority: the SHA-256 of its body, which its receipt keeps.
std::string digest(std::string_view body) {
	unsigned char bytes[32];
	if (EVP_Digest(body.data(), body.size(), bytes, nullptr, EVP_sha256(), nullptr) != 1)
		throw std::runtime_error("producer request digest unavailable");
	return hex(bytes);
}

// What an answer does with its request (producer-state.md's Answers table): consumed (the authority
// took its sequence) and diverged or refused (it never will) clear it, diverged with the session; retry
// sends the same bytes again until the deadline, then keeps it (exit 75); kept ends the run (exit 1)
// keeping it. ask, a 4xx without a status, refuses only this attempt: /result answers for the request,
// by its sequence and digest.
enum class Outcome { consumed, diverged, refused, retry, kept, ask };

struct Answer {
	Outcome outcome = Outcome::retry;
	std::string status, detail;
	std::uint64_t revision = 0, generation = 0;
};

// The publisher API's statuses (state.cc): those that make the request's sequence the authority's
// high-water mark, and those that leave the mark where it was. Any other status is kept.
constexpr std::pair<std::string_view, Outcome> kStatuses[] = {
	{"applied", Outcome::consumed},
	{"no_change", Outcome::consumed},
	{"conflict", Outcome::consumed},
	{"capacity", Outcome::consumed},
	{"exhausted", Outcome::consumed},
	{"unknown_session", Outcome::diverged},
	{"session_fenced", Outcome::diverged},
	{"out_of_order", Outcome::diverged},
	{"result_unavailable", Outcome::diverged},
	{"identity_conflict", Outcome::diverged},
};

Outcome with_status(std::string_view status) {
	for (const auto& [name, outcome] : kStatuses)
		if (name == status) return outcome;
	return Outcome::kept;
}

// An answer without a status: 409 (busy), 429 and 5xx retry; any other 4xx asks /result; the rest is
// no publisher API answer.
Outcome without_status(int code) {
	if (code == 409 || code == 429 || (code >= 500 && code < 600)) return Outcome::retry;
	return code >= 400 && code < 500 ? Outcome::ask : Outcome::kept;
}

// A transport failure: trust, framing and limit repeat until the CA or the endpoint changes; any
// other (connect, write, read, the attempt's deadline) leaves the outcome unknown.
Outcome transport(http::client::Failure failure) {
	using http::client::Failure;
	return failure == Failure::trust || failure == Failure::framing || failure == Failure::limit ? Outcome::kept
																								  : Outcome::retry;
}

class Publisher {
  public:
	Publisher(const Credential& credential)
		: credential_(credential), context_(asio::ssl::context::tls),
		  endpoint_(endpoint(credential)) {
		reactor::tls::configure(context_, {"", "", credential.ca.string()}, reactor::tls::Role::Client);
	}

	std::string body(const std::function<void(Writer&)>& fields) const {
		rapidjson::StringBuffer buffer;
		Writer w(buffer);
		w.StartObject();
		put(w, "cluster", credential_.cluster);
		put(w, "group", credential_.group);
		put(w, "epoch", credential_.epoch);
		fields(w);
		w.EndObject();
		return {buffer.GetString(), buffer.GetSize()};
	}

	// PATH's BODY, sent again after each unknown outcome until a terminal one or the deadline.
	Answer send(const char* path, const std::string& body, Clock::time_point until) {
		auto pause = 100ms;
		for (;;) {
			auto answer = attempt(path, body, std::min(until, Clock::now() + kAttempt));
			if (answer.outcome != Outcome::retry || Clock::now() + pause >= until) return answer;
			std::this_thread::sleep_for(pause);
			pause = std::min<std::chrono::milliseconds>(pause * 2, 1s);
		}
	}

  private:
	static asio::ip::tcp::endpoint endpoint(const Credential& credential) {
		asio::error_code error;
		const auto address = asio::ip::make_address(credential.address, error);
		if (error) throw std::invalid_argument("producer credential: address must be an IP address");
		return {address, credential.port};
	}

	Answer attempt(const char* path, const std::string& body, Clock::time_point until) {
		http::Request request;
		request.method = "POST";
		request.target = path;
		request.headers = {{"Host", credential_.hostname},
						   {"Authorization", "Bearer " + credential_.token},
						   {"Content-Type", "application/json"}};
		request.keep_alive = false;
		request.body = body;
		const auto wire = request.serialize();
		http::ResponseParser parser({.body_bytes = kReplyBytes});
		task::cancel_source never;
		Answer answer;
		try {
			http::client::run<void>(until, never.token(), [&](task::asio_scheduler& scheduler, task::cancel_token token) -> task::task<void> {
				auto socket = co_await http::client::connect(scheduler.executor(), endpoint_, token);
				auto stream = co_await http::client::handshake(std::move(socket), context_, credential_.hostname, token);
				co_await http::client::exchange(stream, wire, parser, token);
			});
		} catch (const http::client::Error& error) {
			answer.outcome = transport(error.failure());
			answer.detail = error.what();
			return answer;
		} catch (const asio::system_error& error) { // connect, handshake, write: retry
			answer.detail = error.what();
			return answer;
		}
		auto response = parser.take();
		rapidjson::Document reply;
		reply.Parse(response.body.data(), response.body.size());
		const bool parsed = !reply.HasParseError() && reply.IsObject();
		answer.detail = "HTTP " + std::to_string(int(response.status)) + " " + response.body.substr(0, 256);
		while (answer.detail.ends_with('\n') || answer.detail.ends_with('\r')) answer.detail.pop_back();
		if (parsed && reply.HasMember("status") && reply["status"].IsString()) {
			answer.status = reply["status"].GetString();
			answer.outcome = with_status(answer.status);
			if (reply.HasMember("revision") && reply["revision"].IsUint64()) answer.revision = reply["revision"].GetUint64();
			if (reply.HasMember("generation") && reply["generation"].IsUint64()) answer.generation = reply["generation"].GetUint64();
		} else {
			answer.outcome = without_status(int(response.status));
		}
		return answer;
	}

	const Credential& credential_;
	asio::ssl::context context_;
	asio::ip::tcp::endpoint endpoint_;
};

bool success(const Answer& answer) {
	return answer.outcome == Outcome::consumed && (answer.status == "applied" || answer.status == "no_change");
}

// What the command prints for an answer that is not success, naming the request.
int refusal(const Answer& answer, const std::string& what, const std::filesystem::path& state) {
	switch (answer.outcome) {
	case Outcome::retry:
		std::fprintf(stderr, "detent: %s: the outcome is unknown at the deadline (%s); it is kept in %s and sent first by the next detent set\n",
			what.c_str(), answer.detail.c_str(), state.c_str());
		return kTempFail;
	case Outcome::ask:
	case Outcome::kept:
		std::fprintf(stderr, "detent: %s: %s; it is kept in %s and sent first by the next detent set\n", what.c_str(),
			answer.detail.c_str(), state.c_str());
		return 1;
	case Outcome::refused:
		std::fprintf(stderr, "detent: %s: refused%s: %s\n", what.c_str(),
			answer.detail.starts_with("HTTP 413 ") ? " (larger than the authority's request_bytes)" : "",
			answer.detail.c_str());
		return 1;
	case Outcome::diverged:
		std::fprintf(stderr,
			"detent: %s: %s: %s holds no session the authority accepts (the state was lost, or another state "
			"publishes with this credential); give the credential a new producer name in the authority's secrets "
			"file and restart the authority\n",
			what.c_str(), answer.status.c_str(), state.c_str());
		return 1;
	case Outcome::consumed:
		break;
	}
	std::fprintf(stderr, "detent: %s: %s revision=%llu\n", what.c_str(), answer.status.c_str(),
		static_cast<unsigned long long>(answer.revision));
	return 1;
}

// An answer that clears the request: the authority took it, or it never will.
bool settled(const Answer& answer) {
	return answer.outcome == Outcome::consumed || answer.outcome == Outcome::diverged || answer.outcome == Outcome::refused;
}

} // namespace

int set(const detent_cli::Host& host, bool system, const Credential& credential, std::string_view name,
	std::string_view definition) {
	const auto colon = name.find(':');
	if (colon == std::string_view::npos || !colon || colon + 1 == name.size())
		throw std::invalid_argument("set requires NAME as NAMESPACE:KEY");
	rapidjson::Document value;
	value.Parse<rapidjson::kParseIterativeFlag | rapidjson::kParseValidateEncodingFlag>(definition.data(), definition.size());
	if (value.HasParseError() || !(value.IsObject() || value.IsNull()))
		throw std::invalid_argument("DEFINITION must be a knob definition (a JSON object) or null");
	Publisher publisher(credential); // the CA and the endpoint, before any write
	const std::string key(name), name_space(name.substr(0, colon));
	const auto transaction = [&](std::uint64_t generation, std::uint64_t sequence) {
		return publisher.body([&](Writer& w) {
			put(w, "generation", generation);
			put(w, "sequence", sequence);
			put(w, "namespace", name_space);
			w.Key("operations");
			w.StartArray();
			w.StartObject();
			put(w, "key", key);
			w.Key("value");
			value.Accept(w);
			w.EndObject();
			w.EndArray();
		});
	};
	// The bound, at the widest generation and sequence, before S is touched: the authority refuses a larger
	// body at its headers with a 413, before reading it.
	if (const auto bytes = transaction(UINT64_MAX, UINT64_MAX).size(); bytes > kRequestBytes)
		throw std::invalid_argument("set " + key + ": the request takes up to " + std::to_string(bytes) +
									" bytes, over the authority's default request_bytes (" +
									std::to_string(kRequestBytes) + "); nothing was saved or sent");
	// What set creates is private to its owner whatever the operator's umask: S/producer 0700, its files 0600.
	::umask(077);
	hold_at("door");
	auto state = detent_cli::provision_state_dir(host, system);
	const auto location = detent_cli::locate_state_dir(host, system) / kStateName;
	const auto directory = producer_directory(state, location);
	const auto path = location / credential.cluster;
	StateFile file(directory.value, credential.cluster, path);
	auto saved = file.load();
	const auto until = Clock::now() + deadline();
	// The request's answer; after a 4xx without a status, /result's for its (generation, sequence,
	// digest): its receipt or a diverged status (identity_conflict: another request's receipt) settles
	// it, out_of_order refuses it, no status keeps it.
	const auto publish = [&](const State::Request& request) {
		auto answer = publisher.send("/transactions", request.body, until);
		if (answer.outcome != Outcome::ask) return answer;
		const auto asked = publisher.send("/result", publisher.body([&](Writer& w) {
			put(w, "generation", saved.generation);
			put(w, "sequence", request.sequence);
			put(w, "digest", digest(request.body));
		}), until);
		if (asked.status == "out_of_order") {
			answer.outcome = Outcome::refused;
			return answer;
		}
		if (asked.outcome == Outcome::consumed || asked.outcome == Outcome::diverged) return asked;
		answer.outcome = asked.outcome == Outcome::retry ? Outcome::retry : Outcome::kept;
		answer.detail += "; /result: " + asked.detail;
		return answer;
	};
	// A settled answer clears the request: consumed takes its sequence, diverged forgets the session (no
	// session the authority accepts), so the next set opens one, as from a lost state file.
	const auto settle = [&](const Answer& answer) {
		if (answer.outcome == Outcome::consumed) saved.sequence = saved.request->sequence;
		if (answer.outcome == Outcome::diverged) saved.generation = saved.sequence = 0;
		saved.request.reset();
		file.save(saved);
	};

	// The request a killed or timed-out set left in flight goes first, byte for byte.
	if (saved.request) {
		const auto what = "the request left in flight (sequence " + std::to_string(saved.request->sequence) + ")";
		const auto answer = publish(*saved.request);
		if (!settled(answer)) return refusal(answer, what, path);
		stop_at("resent");
		settle(answer);
		if (success(answer))
			std::fprintf(stderr, "detent: %s: %s revision=%llu\n", what.c_str(), answer.status.c_str(),
				static_cast<unsigned long long>(answer.revision));
		else
			refusal(answer, what, path);
	}

	// No session yet: open one, its expected generation and nonce saved before it is sent.
	if (!saved.generation) {
		if (!saved.open) {
			saved.open = State::Open{saved.generation, nonce()};
			file.save(saved);
		}
		const auto open = publisher.body([&](Writer& w) {
			put(w, "expected_generation", saved.open->expected);
			put(w, "nonce", saved.open->nonce);
		});
		auto answer = publisher.send("/open", open, until);
		if (answer.outcome == Outcome::ask) answer.outcome = Outcome::kept; // the saved nonce is its identity
		if (!settled(answer)) return refusal(answer, "the session open", path);
		saved.open.reset();
		if (success(answer) && answer.generation) {
			saved.generation = answer.generation;
			saved.sequence = 0;
		}
		file.save(saved);
		if (!saved.generation) return refusal(answer, "the session open", path);
	}

	// The transaction: saved, then sent.
	const auto sequence = saved.sequence + 1;
	saved.request = State::Request{sequence, transaction(saved.generation, sequence)};
	file.save(saved);
	stop_at("persisted");
	const auto answer = publish(*saved.request);
	const auto what = "set " + key;
	if (!settled(answer)) return refusal(answer, what, path);
	stop_at("answered");
	settle(answer);
	if (!success(answer)) return refusal(answer, what, path);
	std::printf("%s revision=%llu\n", answer.status.c_str(), static_cast<unsigned long long>(answer.revision));
	return 0;
}

} // namespace detent_agent::producer
