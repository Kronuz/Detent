// T5 (reader.md): `detent get` prints the same stdout and exit status as the binary before it moved onto
// the reader core. Replay: test_get_identity replay DETENT get_identity.json get_identity.tsv.
// Record: test_get_identity record DETENT get_identity.json OUT.tsv NOTE, run once by the pre-S7 tree's own
// build over a store its own libdetent_testing wrote. Only the C face of the writer is used, so one source
// builds in both trees.
#include "detent_testing/generation_writer.h"
#include <rapidjson/document.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

namespace {
[[noreturn]] void fail(const std::string &what) { throw std::runtime_error(what); }

namespace fs = std::filesystem;

constexpr const char *kAbsent = "\\N";

struct Row {
	std::string scenario, name, hash, switch_value, fallback; // an absent flag holds kAbsent
	int exit_status = 0;
	std::string out; // stdout, escaped
};

std::string escape(const std::string &text) {
	std::string out;
	for (const char c : text)
		out += c == '\\' ? "\\\\" : c == '\n' ? "\\n" : std::string(1, c);
	return out;
}

std::vector<std::string> split_tabs(const std::string &line) {
	std::vector<std::string> fields;
	std::size_t from = 0;
	for (;;) {
		const auto tab = line.find('\t', from);
		fields.push_back(line.substr(from, tab == line.npos ? tab : tab - from));
		if (tab == line.npos)
			return fields;
		from = tab + 1;
	}
}

// Every request, in a fixed order, from the knob JSON alone.
std::vector<Row> requests(const rapidjson::Document &knobs) {
	std::vector<Row> rows;
	auto add = [&](const char *scenario, const std::string &name, const std::string &hash, const std::string &sw,
	               const std::string &fallback) { rows.push_back({scenario, name, hash, sw, fallback, 0, ""}); };
	const std::string none = kAbsent;
	std::vector<std::string> names;
	for (const auto &member : knobs["knobs"].GetObject())
		names.emplace_back(member.name.GetString(), member.name.GetStringLength());
	for (std::size_t i = 0; i < names.size(); ++i) {
		const auto &name = names[i];
		const auto hash = [&](std::size_t k) { return "user-" + std::to_string((i + k) * 37 % 1000); };
		static const char *const switches[]{"sw_a", "sw_b", "sw_c", "sw_none"};
		add("ok", name, none, none, none);
		add("ok", name, none, none, "7");
		add("ok", name, hash(0), switches[i % 4], none);
		add("ok", name, hash(1), switches[(i + 1) % 4], "7");
		add("ok", name, hash(2), none, none);
		add("ok", name, none, switches[(i + 2) % 4], "-3");
	}
	// Missing and invalid names, with and without a default.
	const std::vector<std::string> bad{"n0:missing", "zz:k1", "k1", "", ":", "n0:", ":k1", "n0:k0:extra", "n0:K0",
	                                   "N0:k0", "n0: k0", "n0:k0 ", "n0:k-0", "n1:k0", "n0:" + std::string(300, 'x'),
	                                   std::string(300, 'y'), "n0:k\xff", "n0:k.0", "n0:k0/", "n0:../k0", "-x", "--hash"};
	for (const auto &name : bad)
		for (const auto &fallback : {none, std::string("7"), std::string("abc"), std::string("")})
			add("ok", name, none, none, fallback);
	for (const auto &hash : {std::string(""), std::string("user-1"), std::string(300, 'h')})
		for (const auto &sw : {std::string(""), std::string("sw_a")})
			for (const char *name : {"n4:k4", "n6:k6", "n7:k7", "n0:missing"}) {
				add("ok", name, hash, sw, none);
				add("ok", name, hash, sw, "7");
			}
	// A store the publisher does not own (untrusted), an empty store and an absent one.
	for (std::size_t i = 0; i < names.size(); i += 40)
		for (const char *scenario : {"foreign", "empty", "absent"}) {
			add(scenario, names[i], none, none, none);
			add(scenario, names[i], none, none, "7");
			add(scenario, names[i], "user-5", "sw_a", "7");
		}
	return rows;
}

struct Context {
	std::string detent;
	fs::path root;
};

// Runs `detent get` for the row: its stdout and exit status.
void run(const Context &context, Row &row) {
	std::string store = context.root / "store";
	std::string uid = std::to_string(::getuid());
	if (row.scenario == "foreign")
		uid = std::to_string(::getuid() + 1);
	else if (row.scenario == "empty")
		store = context.root / "empty";
	else if (row.scenario == "absent")
		store = context.root / "absent";
	std::vector<std::string> args{context.detent, "get", row.name, "--config", (context.root / "agent.json").string(),
	                              "--generation-dir", store, "--publisher-user", uid};
	for (const auto &[flag, value] : {std::pair<const char *, const std::string &>{"--hash", row.hash},
	                                  {"--switch", row.switch_value},
	                                  {"--default", row.fallback}})
		if (value != kAbsent) {
			args.emplace_back(flag);
			args.push_back(value);
		}
	std::vector<char *> argv;
	for (auto &arg : args)
		argv.push_back(arg.data());
	argv.push_back(nullptr);
	int out[2];
	if (::pipe(out) != 0)
		fail("pipe");
	posix_spawn_file_actions_t actions;
	posix_spawn_file_actions_init(&actions);
	posix_spawn_file_actions_adddup2(&actions, out[1], 1);
	posix_spawn_file_actions_addclose(&actions, out[0]);
	posix_spawn_file_actions_addclose(&actions, out[1]);
	posix_spawn_file_actions_addopen(&actions, 2, "/dev/null", O_WRONLY, 0);
	pid_t child = 0;
	const int spawned = ::posix_spawn(&child, argv[0], &actions, nullptr, argv.data(), environ);
	posix_spawn_file_actions_destroy(&actions);
	::close(out[1]);
	if (spawned != 0)
		fail("cannot run " + context.detent);
	std::string printed;
	char buffer[512];
	for (ssize_t n; (n = ::read(out[0], buffer, sizeof buffer)) > 0;)
		printed.append(buffer, std::size_t(n));
	::close(out[0]);
	int status = 0;
	::waitpid(child, &status, 0);
	row.exit_status = WIFEXITED(status) ? WEXITSTATUS(status) : 1000 + (WIFSIGNALED(status) ? WTERMSIG(status) : 0);
	row.out = escape(printed);
}

void run_all(const Context &context, std::vector<Row> &rows) {
	std::atomic<std::size_t> next{0};
	std::vector<std::thread> workers;
	for (unsigned t = 0; t < 4; ++t)
		workers.emplace_back([&] {
			for (std::size_t i; (i = next++) < rows.size();)
				run(context, rows[i]);
		});
	for (auto &worker : workers)
		worker.join();
}

// Each run writes its own store from the committed JSON: the layout moves between trees.
Context prepare(const std::string &detent, const std::string &json_path, rapidjson::Document &knobs,
                std::string &text) {
	std::ifstream in(json_path);
	std::stringstream contents;
	contents << in.rdbuf();
	text = contents.str();
	knobs.Parse(text.c_str());
	if (knobs.HasParseError())
		fail(json_path + " does not parse");
	Context context{detent, fs::current_path() / ".scratch" / ("get-identity-" + std::to_string(::getpid()))};
	fs::remove_all(context.root);
	fs::create_directories(context.root / "empty");
	std::ofstream(context.root / "agent.json") << "{}\n";
	auto *writer = detent_testing_open((context.root / "store").c_str());
	if (!writer)
		fail(std::string("detent_testing_open: ") + detent_testing_open_error());
	if (detent_testing_publish(writer, text.data(), text.size(), nullptr) != 0)
		fail(std::string("detent_testing_publish: ") + detent_testing_error(writer));
	detent_testing_close(writer);
	return context;
}
} // namespace

int main(int argc, char **argv) {
	try {
		if (argc < 5)
			fail("usage: test_get_identity replay|record DETENT get_identity.json TABLE.tsv [NOTE]");
		const std::string mode = argv[1];
		rapidjson::Document knobs;
		std::string text;
		const auto context = prepare(argv[2], argv[3], knobs, text);
		struct Cleanup {
			fs::path path;
			~Cleanup() { fs::remove_all(path); }
		} cleanup{context.root};
		auto rows = requests(knobs);
		if (mode == "record") {
			run_all(context, rows);
			std::ofstream out(argv[4]);
			out << "# detent get on get_identity.json: scenario, name, hash, switch, default, exit, stdout (\\N absent)\n";
			if (argc > 5)
				out << "# recorded: " << argv[5] << "\n";
			for (const auto &row : rows)
				out << row.scenario << '\t' << row.name << '\t' << row.hash << '\t' << row.switch_value << '\t'
				    << row.fallback << '\t' << row.exit_status << '\t' << row.out << '\n';
			std::cout << "recorded " << rows.size() << " rows\n";
			return 0;
		}
		if (mode != "replay")
			fail("mode is replay or record");
		std::vector<Row> table;
		std::ifstream in(argv[4]);
		for (std::string line; std::getline(in, line);) {
			if (line.empty() || line[0] == '#')
				continue;
			const auto f = split_tabs(line);
			if (f.size() != 7)
				fail("a table row does not have 7 fields: " + line);
			table.push_back({f[0], f[1], f[2], f[3], f[4], std::atoi(f[5].c_str()), f[6]});
		}
		if (table.size() != rows.size())
			fail("the table has " + std::to_string(table.size()) + " rows, the JSON asks for " +
			     std::to_string(rows.size()));
		for (std::size_t i = 0; i < rows.size(); ++i)
			if (table[i].scenario != rows[i].scenario || table[i].name != rows[i].name || table[i].hash != rows[i].hash ||
			    table[i].switch_value != rows[i].switch_value || table[i].fallback != rows[i].fallback)
				fail("table row " + std::to_string(i) + " is not the request the JSON generates");
		run_all(context, rows);
		std::size_t bad = 0;
		for (std::size_t i = 0; i < rows.size(); ++i)
			if (rows[i].exit_status != table[i].exit_status || rows[i].out != table[i].out) {
				if (bad++ < 20)
					std::cerr << "row " << i << " " << rows[i].scenario << " " << rows[i].name << " hash=" << rows[i].hash
					          << " switch=" << rows[i].switch_value << " default=" << rows[i].fallback << ": want exit "
					          << table[i].exit_status << " '" << table[i].out << "', got exit " << rows[i].exit_status
					          << " '" << rows[i].out << "'\n";
			}
		if (bad)
			fail(std::to_string(bad) + " of " + std::to_string(rows.size()) + " rows differ");
		std::cout << "ok: " << rows.size() << " rows\n";
		return 0;
	} catch (const std::exception &error) {
		std::cerr << "FAIL: " << error.what() << "\n";
		return 1;
	}
}
