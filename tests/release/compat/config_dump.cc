// A4's test-only configuration dumper (tests/release/compat/README.md): links each loader and prints
// the configuration it parsed from a file, flags and the environment, one `key=value` line per
// setting, defaults included. The daemons' process settings (`process.` keys) come from each
// main.cc's own process namespace, the code the binary runs, compiled here without the rest of
// main.cc; `inputs ROLE` lists every entry of that namespace's tables a reader can take. Every run
// also prints what the strict loaders report through detent::internal::input_observer: `observe<TAB>key
// <TAB>SCOPE<TAB>ACCEPTED<TAB>PRESENT` for each key list a loader runs on. The command line, key
// names and value formats are release 1's frozen surface: a later release's dumper runs under PREV's
// config_dump.py (cross_version.sh).
//   release_config_dump authority|relay|agent|get|set|managed|producer FILE|- [ARGS...]   (- passes no --config)
// managed: detent-agent's arguments (`- --managed FILE` as an operator names the file), through its
// configure and the function its run_agent calls (process::managed_run), into the managed loader.
// producer: detent set's arguments, the credential DETENT_PRODUCER_CONFIG names (as an operator names
// it), through detent-agent set's configure into the credential loader, cmd_set's own call.
//   release_config_dump inputs authority|relay|agent|get|set
// service.hh comes first: node.hh's SHA256 member must precede OpenSSL's SHA256 function.
#include "detent_authority/service.hh"

#include "detent_agent/config.hh"
#include "detent_agent/managed_host.hh"
#include "detent_agent/producer.hh"
#include "detent_agent/reader_capacity.hh"
#include "detent_delivery/configuration.hh"
#include "detent_relay/configuration.hh"
#include "detent/json_fields_internal.hh"

#define DETENT_PROCESS_SETTINGS_ONLY 1
#include "detent_agent/main.cc"
#include "detent_authority/main.cc"
#include "detent_relay/main.cc"
#include "detent_cli/testing.hh"

#include <openssl/evp.h>
#include <openssl/ssl.h>
#include <openssl/x509.h>

#include <collapse.hh>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

namespace {
template <class T> struct is_duration : std::false_type {};
template <class R, class P> struct is_duration<std::chrono::duration<R, P>> : std::true_type {};
template <class T> struct is_optional : std::false_type {};
template <class T> struct is_optional<std::optional<T>> : std::true_type {};

std::string hex(const unsigned char *data, std::size_t size) {
	std::string out;
	for (std::size_t i = 0; i != size; ++i) {
		char digits[3];
		std::snprintf(digits, sizeof digits, "%02x", static_cast<unsigned>(data[i]));
		out += digits;
	}
	return out;
}

template <class T> std::string show(const T &value) {
	if constexpr (std::is_same_v<T, bool>)
		return value ? "true" : "false";
	else if constexpr (std::is_integral_v<T> || std::is_enum_v<T>)
		return std::to_string(static_cast<unsigned long long>(value));
	else if constexpr (is_duration<T>::value)
		return std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(value).count());
	else if constexpr (is_optional<T>::value)
		return value ? show(*value) : "none";
	else if constexpr (std::is_same_v<T, std::filesystem::path>)
		return value.string();
	else if constexpr (std::is_same_v<T, asio::ip::address>)
		return value.to_string();
	else if constexpr (std::is_same_v<T, asio::ip::tcp::endpoint>)
		return value.address().to_string() + ":" + std::to_string(value.port());
	else if constexpr (requires { value.size(); value.data(); } && !std::is_convertible_v<T, std::string>)
		return hex(reinterpret_cast<const unsigned char *>(value.data()), value.size()); // a byte array
	else
		return std::string(value);
}
template <class T> void put(const std::string &key, const T &value) { std::cout << key << '=' << show(value) << '\n'; }
template <class List> std::string joined(const List &list) {
	std::string out;
	for (const auto &item : list)
		out += (out.empty() ? "" : ",") + show(item);
	return out;
}
// What the pinned logger makes of the settings on a terminal: term_color's policy (NO_COLOR gates
// the mode, COLORTERM and TERM pick the automatic tier) and a fixed instant's timestamp (TZ).
term_color::policy terminal_policy(const detent_logging::Settings &logging) {
	const auto m = logging.color == LogColorMode::always  ? term_color::mode::always
				   : logging.color == LogColorMode::never ? term_color::mode::never
														  : term_color::mode::automatic;
	const auto t = logging.color_depth == LogColorDepth::ansi16	   ? term_color::target::ansi16
				   : logging.color_depth == LogColorDepth::ansi256	   ? term_color::target::ansi256
				   : logging.color_depth == LogColorDepth::truecolor ? term_color::target::truecolor
				   : logging.color_depth == LogColorDepth::stacked   ? term_color::target::stacked
																	   : term_color::target::automatic;
	return term_color::resolve(m, t, true);
}
void put_logging(const detent_logging::Settings &logging) {
	const auto &[level, color, color_depth] = fields(logging);
	const auto policy = terminal_policy(logging);
	put("process.log_level", level);
	put("process.color", color);
	put("process.color_depth", color_depth);
	put("process.color_terminal", policy.color);
	put("process.color_tier", policy.stacked ? std::string("stacked") : std::to_string(static_cast<int>(policy.tier)));
	auto stamp = logger_detail::default_timestamp(std::chrono::system_clock::from_time_t(1000000000));
	stamp.erase(stamp.find_last_not_of(' ') + 1); // the formatter's trailing separator
	put("process.log_timestamp", stamp);
}

// The strict loaders' key lists (detent::internal::input_observer), printed as they come.

// D4: the dumper's host. Its system locations are under $RELEASE_DUMP_ROOT, its effective UID is 60123 and
// it knows the system publisher (60124) and detent-row-user (60125). No row value is one of these UIDs;
// nothing here reads the host's own state. Bound whole: a host input more has no value here until it is given one.
detent_cli::Host dump_host() {
	const char *root = std::getenv("RELEASE_DUMP_ROOT");
	if (!root || !*root)
		throw std::runtime_error("RELEASE_DUMP_ROOT is unset");
	const detent_cli::Host host{root, 60123, [](const std::string &name) -> std::uint32_t {
		if (name == "_detent" || name == "detent")
			return 60124;
		if (name == "detent-row-user")
			return 60125;
		throw std::runtime_error("cannot resolve publisher user: " + name);
	}};
	[[maybe_unused]] const auto &[host_root, uid, account] = fields(host);
	return host;
}
void observed(std::string_view kind, std::string_view scope, std::span<const std::string_view> accepted,
			  std::span<const std::string_view> present) {
	std::cout << "observe\t" << kind << '\t' << scope << '\t';
	for (std::size_t i = 0; i != accepted.size(); ++i)
		std::cout << (i ? "," : "") << accepted[i];
	std::cout << '\t';
	for (std::size_t i = 0; i != present.size(); ++i)
		std::cout << (i ? "," : "") << present[i];
	std::cout << '\n';
}

void put_tls(const std::string &key, const reactor::tls::Options &tls) {
	put(key + ".certificate", tls.certificate);
	put(key + ".key", tls.private_key);
	put(key + ".ca", tls.certificate_authority);
}

// A TLS context by what it holds: the SHA-256 of its certificate's DER, of its key's public key
// (the SPKI pin) and of each certificate its store trusts, sorted.
std::string certificate_sha256(X509 *certificate) {
	unsigned char digest[EVP_MAX_MD_SIZE];
	unsigned size = 0;
	X509_digest(certificate, EVP_sha256(), digest, &size);
	return hex(digest, size);
}
void put_context(const std::string &key, const std::shared_ptr<asio::ssl::context> &context) {
	SSL_CTX *native = context ? context->native_handle() : nullptr;
	X509 *certificate = native ? SSL_CTX_get0_certificate(native) : nullptr;
	put(key + ".certificate", certificate ? certificate_sha256(certificate) : "none");
	std::string spki = "none";
	if (EVP_PKEY *private_key = native ? SSL_CTX_get0_privatekey(native) : nullptr) {
		unsigned char *der = nullptr;
		const int size = i2d_PUBKEY(private_key, &der);
		unsigned char digest[EVP_MAX_MD_SIZE];
		unsigned digest_size = 0;
		EVP_Digest(der, static_cast<std::size_t>(size), digest, &digest_size, EVP_sha256(), nullptr);
		OPENSSL_free(der);
		spki = hex(digest, digest_size);
	}
	put(key + ".key", spki);
	std::vector<std::string> trusted;
	if (native) {
		const auto *objects = X509_STORE_get0_objects(SSL_CTX_get_cert_store(native));
		for (int i = 0; i < sk_X509_OBJECT_num(objects); ++i)
			if (X509 *ca = X509_OBJECT_get0_X509(sk_X509_OBJECT_value(objects, i)))
				trusted.push_back(certificate_sha256(ca));
	}
	std::sort(trusted.begin(), trusted.end());
	put(key + ".ca", trusted.empty() ? std::string("none") : joined(trusted));
}

// FILE and ARGS as the binary's arguments: `--config FILE` first, none for `-`.
std::vector<std::string> arguments(const std::string &file, const std::vector<std::string> &args) {
	std::vector<std::string> out;
	if (file != "-")
		out = {"--config", file};
	out.insert(out.end(), args.begin(), args.end());
	return out;
}

// The row's words as a program's Args.
template <class Table> detent_cli::Args<Table> words(const std::string &file, const std::vector<std::string> &args) {
	return detent_cli::testing::args<Table>(arguments(file, args));
}

void authority(const std::string &file, const std::vector<std::string> &args) {
	const auto configured =
		detent::authority::process::configure(dump_host(), words<detent::authority::process::Inputs>(file, args));
	// One binding per struct: a field without its line does not compile. The host is the dumper's own.
	const auto *start = std::get_if<detent::authority::process::Configured>(&configured);
	if (!start)
		throw std::runtime_error("the authority answered before reading its inputs");
	const auto &[host, request, settings] = fields(*start);
	[[maybe_unused]] const auto &[location, detach, status, logging_words, values, variables] = fields(request);
	const auto &[config, system] = fields(location);
	const auto &[log_level, verbosity, color, verbose] = fields(logging_words);
	const auto &[configuration, config_path, logging, port, reactors, max_clients, max_in_flight, max_clients_explicit,
				 idle_timeout, shutdown_timeout, runtime_dir, upstream_ca] = fields(settings);
	put("process.config", configuration);
	put("process.config_path", config_path);
	put("process.system", system);
	put("process.daemonize", detach);
	put("process.status", status);
	put_logging(logging);
	put("process.runtime_dir", runtime_dir);
	put("process.port", port);
	put("process.reactors", reactors);
	put("process.max_clients", max_clients);
	put("process.max_clients_explicit", max_clients_explicit);
	put("process.max_in_flight", max_in_flight);
	put("process.idle_timeout_ms", idle_timeout);
	put("process.shutdown_timeout_ms", shutdown_timeout);
	put("process.upstream_ca", upstream_ca);
	// The words settings() reads again after founding.
	put("request.config", config);
	for (const auto &[entry, word] : {std::pair{&detent_cli::LoggingInputs::log_level, &log_level},
			 std::pair{&detent_cli::LoggingInputs::verbosity, &verbosity}, std::pair{&detent_cli::LoggingInputs::color, &color}})
		if (*word)
			put("request.logging." + std::string(entry->flag()), **word);
	put("request.logging.-v", verbose);
	for (const auto &[flag, word] : values)
		put("request." + flag, word);
	const auto o = detent::authority::load_service_options(configuration);
	const auto &node = o.node;
	put("cluster", node.context.cluster);
	put("group", node.context.group);
	put("configuration", node.configuration.configuration);
	put("epoch", node.context.epoch);
	put("directory", o.directory);
	put("node", node.configuration.local);
	put("voters", joined(node.configuration.voters));
	if (o.peers) {
		put_tls("peer_tls", o.peers->tls);
		put("peers.listen", o.peers->listen);
		for (const auto &[id, address] : o.peers->addresses)
			put("voters." + std::to_string(id) + ".address", address.host + ":" + std::to_string(address.port));
		for (const auto &[id, pin] : o.peers->pins)
			put("voters." + std::to_string(id) + ".spki_sha256", pin);
		put("peers.fetch_bytes", o.peers->fetch_bytes);
	}
	if (o.publisher_tls)
		put_tls("publisher_tls", *o.publisher_tls);
	put("publisher_bind", o.publisher_bind);
	put("publisher_name", o.publisher_name);
	put("storage_backend", o.storage_backend);
	const auto &a = node.application;
	put("application_limits.keys", a.keys);
	put("application_limits.namespaces", a.namespaces);
	put("application_limits.producers", a.producers);
	put("application_limits.mutations", a.mutations);
	put("application_limits.request_bytes", a.request_bytes);
	put("application_limits.state_bytes", a.state_bytes);
	put("application_limits.image_bytes", a.image_bytes);
	put("application_limits.definition_bytes", a.definition_bytes);
	put("application_limits.overrides", a.overrides);
	put("application_limits.results", a.results);
	put("application_limits.layout.seal_transactions", a.layout.seal_transactions);
	put("application_limits.layout.seal_bytes", a.layout.seal_bytes);
	put("application_limits.layout.period", a.layout.period);
	put("application_limits.layout.carry_bytes", a.layout.carry_bytes);
	put("application_limits.layout.carry_count", a.layout.carry_count);
	put("application_limits.layout.ratio", a.layout.ratio);
	put("application_limits.layout.alpha_num", a.layout.alpha_num);
	put("application_limits.layout.alpha_den", a.layout.alpha_den);
	put("application_limits.layout.cap", a.layout.cap);
	const auto &retained = node.scheduling.retained;
	put("retained_state.command_bytes", retained.command_bytes);
	put("retained_state.log_bytes", retained.log_bytes);
	put("retained_state.log_entries", retained.log_entries);
	put("retained_state.batch_bytes", retained.batch_bytes);
	put("retained_state.batch_entries", retained.batch_entries);
	put("journal_limits.hard_bytes", node.storage.hard.logical_bytes);
	put("journal_limits.hard_entries", node.storage.hard.entries);
	put("journal_limits.control_bytes", node.storage.control_pool.logical_bytes);
	put("journal_limits.control_entries", node.storage.control_pool.entries);
	put("journal_limits.replacement_bytes", node.storage.replacement_pool.logical_bytes);
	put("journal_limits.replacement_entries", node.storage.replacement_pool.entries);
	put("subscription_limits.sessions", o.subscriptions.sessions);
	put("subscription_limits.per_principal", o.subscriptions.per_principal);
	put("subscription_limits.idle_ms", o.subscriptions.idle_lifetime);
	put("subscription_limits.maximum_ms", o.subscriptions.maximum_lifetime);
	put("subscription_limits.opens", o.subscription_requests.opens);
	put("subscription_limits.polls", o.subscription_requests.polls);
	put("subscription_limits.closes", o.subscription_requests.closes);
	put("subscription_limits.per_principal_controls", o.subscription_requests.per_principal_controls);
	put("subscription_limits.per_principal_polls", o.subscription_requests.per_principal_polls);
	put("subscription_limits.open_bytes", o.subscription_requests.open_bytes);
	put("subscription_limits.control_bytes", o.subscription_requests.control_bytes);
	put("subscription_limits.wait_ms", o.subscription_wait);
	put("delivery_limits.heap_bytes", o.delivery_heap_bytes);
	put("delivery_limits.wire_bytes", o.delivery.bytes);
	put("delivery_limits.namespaces", o.delivery.namespaces);
	put("delivery_limits.timeout_ms", o.delivery_timeout);
	put("consensus_limits.log_entries", node.consensus.log_entries);
	put("consensus_limits.log_bytes", node.consensus.log_bytes);
	put("timing.heartbeat", node.timing.heartbeat);
	put("timing.rpc_timeout", node.timing.rpc_timeout);
	put("timing.election_min", node.timing.election_min);
	put("timing.election_max", node.timing.election_max);
	for (const auto &c : o.credentials) {
		const auto key = "credentials." + c.producer;
		put(key + ".token", c.token);
		put(key + ".namespaces", joined(c.namespaces));
		put(key + ".principal", c.principal);
		put(key + ".policy_epoch", c.policy_epoch);
		put(key + ".publish", c.publish);
	}
}

void relay(const std::string &file, const std::vector<std::string> &args) {
	const auto configured = detent::relay::process::configure(dump_host(), words<detent::relay::process::Inputs>(file, args));
	// One binding per struct: a field without its line does not compile.
	const auto *settings = std::get_if<detent::relay::process::Settings>(&configured);
	if (!settings)
		throw std::runtime_error("the relay answered before reading its inputs");
	const auto &[host, logging, system, status, max_clients_explicit, runtime_dir, config_path] = fields(*settings);
	const auto &[configuration, detach, reactors, max_clients, max_in_flight, idle_timeout, shutdown_timeout] = fields(host);
	put("process.config", configuration);
	put("process.config_path", config_path);
	put("process.system", system);
	put("process.daemonize", detach);
	put("process.status", status);
	put_logging(logging);
	put("process.runtime_dir", runtime_dir);
	put("process.reactors", reactors);
	put("process.max_clients", max_clients);
	put("process.max_clients_explicit", max_clients_explicit);
	put("process.max_in_flight", max_in_flight);
	put("process.idle_timeout_ms", idle_timeout);
	put("process.shutdown_timeout_ms", shutdown_timeout);
	const auto o = detent::relay::load_host_options(configuration);
	put("endpoint", o.endpoint);
	put("hostname", o.hostname);
	put("ca", o.certificate_authority);
	put_context("tls", o.tls_context);
	put("control_bytes", o.control_bytes);
	put("baseline_bytes", o.baseline_bytes);
	put("heap_bytes", o.heap_bytes);
	put("max_clients", o.connections);
	put("service_limits.opens", o.service_limits.opens);
	put("service_limits.polls", o.service_limits.polls);
	put("service_limits.closes", o.service_limits.closes);
	const auto &mirror = o.mirror;
	put("mirror.directory", mirror.service.directory);
	put("mirror.cluster", mirror.service.cluster);
	put("mirror.namespaces", joined(mirror.service.namespaces));
	put("mirror.interval_ms", mirror.service.interval);
	put("mirror.reconnect_maximum_ms", mirror.service.reconnect_maximum);
	put("mirror.sessions", mirror.service.sessions);
	put("mirror.answer_bytes", mirror.answer_bytes);
	put("mirror.upstreams", joined(mirror.upstream.endpoints));
	put("mirror.hostname", mirror.upstream.hostname);
	put("mirror.timeout_ms", mirror.upstream.timeout);
	put("mirror.compression", mirror.upstream.compression);
	put_context("mirror.tls", mirror.upstream.tls);
	put("secrets.upstream_token", mirror.upstream.token);
	for (std::size_t i = 0; i != o.credentials.size(); ++i) { // in the loader's order, by token hash
		const auto &c = o.credentials[i];
		const auto key = "credentials." + std::to_string(i);
		put(key + ".principal", c.principal.identity);
		put(key + ".token_sha256", c.token_hash);
		put(key + ".policy_epoch", c.principal.policy_epoch);
		for (const auto &name : mirror.service.namespaces)
			put(key + ".namespaces.allows." + name, c.namespaces->allows(name));
	}
}

// detent-agent's settings: configure's --status or daemon mode, each struct bound whole (the host is
// the dumper's own). One binding per struct: a field without its line does not compile.
const detent_agent::process::Settings<detent_agent::process::AgentInputs> &
agent_settings(const detent_agent::process::AgentConfiguration &configured) {
	if (const auto *status = std::get_if<detent_agent::process::Status>(&configured)) {
		const auto &[host, settings] = fields(*status);
		return settings;
	}
	if (const auto *daemon = std::get_if<detent_agent::process::Daemon>(&configured)) {
		const auto &[host, settings] = fields(*daemon);
		return settings;
	}
	throw std::runtime_error("detent-agent answered before reading its inputs");
}

// The managed loader as detent-agent runs it: its arguments through configure, handed on by
// process::managed_run, run_agent's own call.
void managed(const std::string &file, const std::vector<std::string> &extra) {
	const auto configured =
		detent_agent::process::configure(dump_host(), words<detent_agent::process::AgentInputs>(file, extra));
	const auto &settings = agent_settings(configured);
	put("process.config_path", settings.config_path);
	const auto run = detent_agent::process::managed_run(settings);
	const auto o = detent::delivery::load_managed_options(run.configuration, run.directory, run.mode, run.system);
	const auto &c = o.coordinator;
	put("directory", c.directory);
	put("open_mode", o.disk.mode);
	put("cluster", c.cluster);
	put("namespaces", c.all ? std::string("all") : joined(c.namespaces));
	put("token", c.source.token);
	put("endpoint", c.source.endpoint);
	put("authority_endpoints", joined(c.authority_endpoints));
	put("quorum_refresh_ms", c.quorum_refresh);
	put("hostname", c.source.hostname);
	put_context("tls", c.source.tls_context);
	put("heap_bytes", o.heap_bytes);
	put("mapping_bytes", o.mapping_bytes);
	put("residency_bytes", o.disk.residency_cap.bytes);
	put("residency_files", o.disk.residency_cap.files);
	put("artifact_mode", o.disk.artifact_mode);
	put("disk_bytes", o.disk.limits.bytes);
	put("disk_entries", o.disk.limits.entries);
	put("disk_generations", o.disk.limits.generations);
	put("retry_interval_ms", c.retry_interval);
	put("reconnect_maximum_ms", c.reconnect_maximum);
	put("compaction_interval_ms", c.compaction_interval);
	put("scrub_bytes_per_second", c.scrub_bytes_per_second);
	put("timeout_ms", c.source.timeout);
	put("compression", c.source.compression);
	put("image_limits.records", c.source.limits.records);
	put("image_limits.namespaces", c.source.limits.namespaces);
	put("image_limits.wire_bytes", c.source.limits.bytes);
	put("image_limits.string_bytes", c.source.limits.string_bytes);
	put("image_limits.decoded_bytes", c.source.limits.storage_bytes);
	put("image_limits.overrides", c.source.limits.overrides_per_definition);
	put("image_limits.definition_bytes", c.source.limits.definition_bytes);
	put("image_limits.image_bytes", c.view_limits.bytes);
	put("image_limits.pages", c.view_limits.pages);
	put("image_limits.segments", c.view_limits.segments);
	put("view_limits.records", c.view_limits.records);
	put("view_limits.namespaces", c.view_limits.namespaces);
	put("view_limits.strings", c.view_limits.strings);
	put("view_limits.overrides", c.view_limits.overrides);
}


struct Owner final : allocators::RetirementNode {};

// The reader's owner limit, by what its retirement domain admits (none without reader_* settings).
std::string reader_owners(const detent::local::ViewLimits &limits) {
	if (!limits.retirement_domain)
		return "none";
	std::vector<allocators::RetirementHandle<Owner>> owners;
	try {
		while (owners.size() < (std::size_t(1) << 22))
			owners.push_back(limits.retirement_domain->make<Owner>());
	} catch (const allocators::ResourcePressure &pressure) {
		if (std::string_view(pressure.what()) != "retirement owner pressure")
			return std::string("refused: ") + pressure.what();
	}
	return std::to_string(owners.size());
}

// The account publisher_uid resolves when neither --publisher-user nor publisher_user names one under
// --system: the dumper's own derivation of publisher_uid's condition.
template <class Table> void put_system_publisher(const detent_agent::process::Settings<Table> &settings) {
	if (settings.system && !detent_agent::process::setting(settings, Table::publisher_user))
		put("process.system_publisher", std::string(detent_agent::kSystemAccount));
}

void agent(const std::string &file, const std::vector<std::string> &extra) {
	const auto host = dump_host();
	const auto configured = detent_agent::process::configure(host, words<detent_agent::process::AgentInputs>(file, extra));
	const auto &p = agent_settings(configured);
	// The words and the file's values are held by the settings they give, each a line below.
	const auto &[system, daemonize, status, initialize_managed, request, variables, values, config_path, logging,
				 runtime_dir, managed, generation_dir, default_store] = fields(p);
	put("process.config_path", config_path);
	put("process.system", system);
	put("process.daemonize", daemonize);
	put("process.status", status);
	put("process.initialize_managed", initialize_managed);
	put_logging(logging);
	put("process.runtime_dir", detent_agent::process::runtime_dir(host, p));
	put("process.managed", managed);
	put("process.generation_dir", generation_dir);
	put("process.default_store", default_store);
	// What run_agent hands run_managed. Without a managed source main refuses here, and the role prints
	// that refusal in place of the three lines; any other refusal fails the row, as main fails.
	try {
		const auto run = detent_agent::process::managed_run(p);
		const auto &[run_configuration, run_directory, run_mode, run_system, run_default_store, daemon] = fields(run);
		const auto &[detach, shutdown_timeout] = fields(daemon);
		put("process.detach", detach);
		put("process.shutdown_timeout_ms", shutdown_timeout);
		put("process.managed_run.default_store", run_default_store);
	} catch (const std::runtime_error &refused) {
		if (managed)
			throw;
		put("process.managed_run", std::string("refused: ") + refused.what());
	}
	const bool prepared = detent_agent::process::prepared_reader(p);
	put("process.reader_validation", prepared ? "prepared" : "full");
	put("process.publisher_uid", detent_agent::process::publisher(host, p));
	put_system_publisher(p);
	const detent_agent::ReaderCapacity capacity(
		[&](const detent_agent::ReaderLimit &limit) {
			return detent_agent::process::setting(p, limit.entry, &limit.variable);
		},
		prepared);
	const auto &limits = capacity.limits();
	put("process.reader.bytes", limits.bytes);
	put("process.reader.strings", limits.strings);
	put("process.reader.namespaces", limits.namespaces);
	put("process.reader.records", limits.records);
	put("process.reader.overrides", limits.overrides);
	put("process.reader.pages", limits.pages);
	put("process.reader.segments", limits.segments);
	put("process.reader.heap_bytes", limits.retirement_domain
										 ? std::to_string(limits.retirement_domain->storage_account()->limit())
										 : std::string("none"));
	put("process.reader.mapping_bytes",
		limits.mapping_account ? std::to_string(limits.mapping_account->limit()) : std::string("none"));
	put("process.reader.owners", reader_owners(limits));
}

// detent get's settings: `get`, a knob name and its arguments through detent's configure. The launch's
// words are launch.sh's record (D5); the name and the read's own words are operator.sh's get cases.
void get(const std::string &file, const std::vector<std::string> &extra) {
	auto words = arguments(file, extra);
	words.insert(words.begin(), {"get", "svc:feature"});
	const auto host = dump_host();
	const auto configured = detent_agent::process::configure(host, detent_cli::testing::args<detent_agent::process::GetInputs>(words));
	const auto *read = std::get_if<detent_agent::process::Get>(&configured);
	if (!read)
		throw std::runtime_error("detent answered before reading its inputs");
	const auto &[read_host, name, p, launch] = fields(*read);
	const auto &[system, daemonize, status, initialize_managed, request, variables, values, config_path, logging,
				 runtime_dir, managed, generation_dir, default_store] = fields(p);
	put("process.config_path", config_path);
	put("process.system", system);
	put("process.runtime_dir", detent_agent::process::runtime_dir(host, p));
	put("process.managed", managed);
	put("process.generation_dir", generation_dir);
	put("process.default_store", default_store);
	put("process.publisher_uid", detent_agent::process::publisher(host, p));
	put_system_publisher(p);
	put("process.mapping_bytes", detent_agent::process::mapping_bytes(p));
}

// detent set's settings: `set`, a knob name, a definition and its arguments through detent-agent's
// configure, whose set mode detent set runs.
const detent_agent::process::SetSettings &produce_settings(const detent_agent::process::AgentConfiguration &configured) {
	const auto *produce = std::get_if<detent_agent::process::Produce>(&configured);
	if (!produce)
		throw std::runtime_error("detent-agent set answered before reading its inputs");
	const auto &[host, name, definition, settings] = fields(*produce);
	return settings;
}
detent_agent::process::AgentConfiguration set_configured(const std::string &file, const std::vector<std::string> &extra) {
	auto words = arguments(file, extra);
	words.insert(words.begin(), {"set", "svc:feature", "{\"default\":1}"});
	// detent set's configure forwards these words, untouched, to the agent's set mode read below.
	const auto forwarded = detent_agent::process::configure(dump_host(), detent_cli::testing::args<detent_agent::process::GetInputs>(words));
	const auto *exec_set = std::get_if<detent_agent::process::ExecSet>(&forwarded);
	if (!exec_set)
		throw std::runtime_error("detent set answered before reading its inputs");
	[[maybe_unused]] const auto &[set_words] = fields(*exec_set);
	return detent_agent::process::configure(dump_host(), detent_cli::testing::args<detent_agent::process::AgentInputs>(words));
}
void set_settings(const std::string &file, const std::vector<std::string> &extra) {
	const auto configured = set_configured(file, extra);
	const auto &[system, credential, state, config_path] = fields(produce_settings(configured));
	put("process.config_path", config_path);
	put("process.system", system);
	put("process.credential", credential);
	put("process.state_dir", state);
}

// The credential loader as detent set runs it: the credential configure finds, read by load_credential.
void producer(const std::string &file, const std::vector<std::string> &extra) {
	const auto configured = set_configured(file, extra);
	const auto &p = produce_settings(configured);
	put("process.config_path", p.config_path);
	if (!p.credential)
		throw std::runtime_error(detent_agent::process::no_credential(p));
	const auto c = detent_agent::producer::load_credential(*p.credential);
	put("cluster", c.cluster);
	put("group", c.group);
	put("epoch", c.epoch);
	put("token", c.token);
	put("address", c.address);
	put("port", c.port);
	put("hostname", c.hostname);
	put("ca", c.ca);
}

// TABLE's inputs and those of each table its hands_to lists, once each: every entry of each list a
// token accepts and ConfigInputs' locations. Every flag of `all` (a refused one is no input), every
// word of `commands`, every positional, every variable and location variable, and the logging group's
// spellings as take_logging matches them (each value flag with its value after it or after `=`,
// --no-color, the -v counts to the clamp and past it).
template <class Table> void closure(std::set<std::string> &out);
template <class... Listed> void closure_of(detent_cli::Tables<Listed...>, std::set<std::string> &out) {
	(closure<Listed>(out), ...);
}
template <class Table> void closure(std::set<std::string> &out) {
	using L = detent_cli::LoggingInputs;
	for (const auto *entry : Table::all) {
		const auto flag = std::string(entry->flag());
		if constexpr (std::is_same_v<Table, L>) {
			if (entry == &L::verbose)
				out.insert({"flag -v", "flag -vv", "flag -vvv"});
			else
				out.insert("flag " + flag);
			if (entry->kind() == detent_cli::Kind::value)
				out.insert("flag " + flag + "=");
		} else if (entry->kind() != detent_cli::Kind::refused)
			out.insert("flag " + flag);
	}
	if constexpr (requires { Table::commands; })
		for (const auto *entry : Table::commands)
			out.insert("command " + std::string(entry->flag()));
	if constexpr (requires { Table::positionals; })
		for (const auto *entry : Table::positionals)
			out.insert("positional " + std::string(entry->flag()));
	if constexpr (requires { Table::variables; })
		for (const auto *entry : Table::variables)
			if (entry->kind() == detent_cli::Kind::variable)
				out.insert("env " + std::string(entry->flag()));
	if constexpr (requires { Table::locations; })
		for (const auto *entry : Table::locations)
			out.insert("env " + std::string(entry->flag()));
	if constexpr (requires { typename Table::hands_to; })
		closure_of(typename Table::hands_to{}, out);
}

// Each role's table, as its image's program starts it; set's is the table detent-agent's hands its
// set mode's words to.
static_assert(detent_cli::lists<detent_agent::process::AgentInputs::hands_to, detent_agent::process::SetInputs>);
int inputs(const std::string &role) {
	std::set<std::string> out;
	if (role == "authority")
		closure<detent::authority::process::Inputs>(out);
	else if (role == "relay")
		closure<detent::relay::process::Inputs>(out);
	else if (role == "set")
		closure<detent_agent::process::SetInputs>(out);
	else if (role == "agent")
		closure<detent_agent::process::AgentInputs>(out);
	else if (role == "get") {
		closure<detent_agent::process::GetInputs>(out);
		out.insert("env PATH"); // execvp's lookup of the agent it starts: operator.sh's launch record
	} else
		return 2;
	for (const auto &line : out)
		std::cout << line << '\n';
	return 0;
}
} // namespace

int main(int argc, char **argv) {
	const std::string role = argc > 2 ? argv[1] : "";
	const std::vector<std::string> args(argv + std::min(argc, 3), argv + argc);
	detent::internal::input_observer = observed;
	try {
		if (role == "inputs" && argc == 3 && inputs(argv[2]) == 0)
			return 0;
		if (role == "authority")
			authority(argv[2], args);
		else if (role == "relay")
			relay(argv[2], args);
		else if (role == "managed")
			managed(argv[2], args);
		else if (role == "agent")
			agent(argv[2], args);
		else if (role == "get")
			get(argv[2], args);
		else if (role == "set")
			set_settings(argv[2], args);
		else if (role == "producer")
			producer(argv[2], args);
		else {
			std::cerr << "usage: release_config_dump authority|relay|agent|get|set|managed|producer FILE|- [ARGS...] | inputs ROLE\n";
			return 2;
		}
	} catch (const std::exception &error) {
		std::cerr << "release_config_dump " << role << ": " << error.what() << '\n';
		return 1;
	}
	return 0;
}
