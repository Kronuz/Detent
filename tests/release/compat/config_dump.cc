// A4's test-only configuration dumper (tests/release/compat/README.md): links each loader and prints
// the configuration it parsed, one `key=value` line per configuration key, defaults included. The
// daemons' process settings (`process.` keys) come from each main.cc's own process namespace, the
// code the binary runs, compiled here without the rest of main.cc.
//   release_config_dump authority FILE | relay FILE | managed FILE GENERATION_DIR | agent FILE
// service.hh comes first: node.hh's SHA256 member must precede OpenSSL's SHA256 function.
#include "detent_authority/service.hh"

#include "detent_agent/config.hh"
#include "detent_agent/managed_host.hh"
#include "detent_agent/reader_capacity.hh"
#include "detent_delivery/configuration.hh"
#include "detent_relay/configuration.hh"

#define DETENT_PROCESS_SETTINGS_ONLY 1
#include "detent_agent/main.cc"
#include "detent_authority/main.cc"
#include "detent_relay/main.cc"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace {
template <class T> struct is_duration : std::false_type {};
template <class R, class P> struct is_duration<std::chrono::duration<R, P>> : std::true_type {};
template <class T> struct is_optional : std::false_type {};
template <class T> struct is_optional<std::optional<T>> : std::true_type {};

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
	else if constexpr (requires { value.size(); value.data(); } && !std::is_convertible_v<T, std::string>) {
		std::string out; // a byte array: hex
		for (const auto byte : value) {
			char digits[3];
			std::snprintf(digits, sizeof digits, "%02x", static_cast<unsigned>(static_cast<unsigned char>(byte)));
			out += digits;
		}
		return out;
	} else
		return std::string(value);
}
template <class T> void put(const std::string &key, const T &value) { std::cout << key << '=' << show(value) << '\n'; }
template <class List> std::string joined(const List &list) {
	std::string out;
	for (const auto &item : list)
		out += (out.empty() ? "" : ",") + show(item);
	return out;
}
void put_logging(const detent_logging::Settings &logging) {
	put("process.log_level", logging.level);
	put("process.color", logging.color);
	put("process.color_depth", logging.color_depth);
}

void put_tls(const std::string &key, const reactor::tls::Options &tls) {
	put(key + ".certificate", tls.certificate);
	put(key + ".key", tls.private_key);
	put(key + ".ca", tls.certificate_authority);
}

void authority(const std::filesystem::path &file) {
	const auto p = detent::authority::process::parse({"--config", file.string()});
	put_logging(p.logging);
	put("process.runtime_dir", p.runtime_dir);
	put("process.port", p.port);
	put("process.reactors", p.reactors);
	put("process.max_clients", p.max_clients);
	put("process.max_in_flight", p.max_in_flight);
	put("process.idle_timeout_ms", p.idle_timeout);
	put("process.shutdown_timeout_ms", p.shutdown_timeout);
	put("process.upstream_ca", p.upstream_ca);
	const auto o = detent::authority::load_service_options(file);
	const auto &node = o.node;
	put("cluster", node.context.cluster);
	put("group", node.context.group);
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

void relay(const std::filesystem::path &file) {
	const auto p = detent::relay::process::parse({"--config", file.string()});
	put_logging(p.logging);
	put("process.runtime_dir", p.runtime_dir);
	put("process.reactors", p.host.reactors);
	put("process.max_clients", p.host.max_clients);
	put("process.max_in_flight", p.host.max_in_flight);
	put("process.idle_timeout_ms", p.host.idle_timeout);
	put("process.shutdown_timeout_ms", p.host.shutdown_timeout);
	const auto o = detent::relay::load_host_options(file);
	put("endpoint", o.endpoint);
	put("hostname", o.hostname);
	put("ca", o.certificate_authority);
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
	put("secrets.upstream_token", mirror.upstream.token);
	for (const auto &c : o.credentials) {
		const auto key = "credentials." + show(c.principal.identity); // the token's hash is the run's
		put(key + ".token_sha256", c.token_hash);
		put(key + ".policy_epoch", c.principal.policy_epoch);
		for (const auto &name : mirror.service.namespaces)
			put(key + ".namespaces.allows." + name, c.namespaces->allows(name));
	}
}

void managed(const std::filesystem::path &file, const std::filesystem::path &directory) {
	const auto o = detent::delivery::load_managed_options(file, directory, detent::local::StoreOpenMode::ExistingManaged,
														  false);
	const auto &c = o.coordinator;
	put("cluster", c.cluster);
	put("namespaces", c.all ? std::string("all") : joined(c.namespaces));
	put("token", c.source.token);
	put("endpoint", c.source.endpoint);
	put("authority_endpoints", joined(c.authority_endpoints));
	put("quorum_refresh_ms", c.quorum_refresh);
	put("hostname", c.source.hostname);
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
}

void agent(const std::filesystem::path &file) {
	std::vector<std::string> args{"--config", file.string()};
	const auto p = detent_agent::process::load(args);
	for (const auto &[flag, value] : p.config)
		put(flag, value);
	put_logging(p.logging);
	put("process.runtime_dir", detent_agent::process::runtime_dir(p));
	put("process.managed", p.managed);
	put("process.generation_dir", p.generation_dir);
	put("process.shutdown_timeout_ms",
		detent_agent::process::shutdown_timeout(p, args).value_or(detent_agent::ManagedSettings{}.shutdown_timeout));
	const bool prepared = detent_agent::process::prepared_reader(p, args);
	put("process.reader_validation", prepared ? "prepared" : "full");
	const detent_agent::ReaderCapacity capacity(
		[&](const std::string &flag, const char *env) { return detent_agent::process::setting(p, args, flag, env); },
		prepared);
	const auto &limits = capacity.limits();
	put("process.reader.bytes", limits.bytes);
	put("process.reader.strings", limits.strings);
	put("process.reader.namespaces", limits.namespaces);
	put("process.reader.records", limits.records);
	put("process.reader.overrides", limits.overrides);
	put("process.reader.pages", limits.pages);
	put("process.reader.segments", limits.segments);
}
} // namespace

int main(int argc, char **argv) {
	const std::string role = argc > 2 ? argv[1] : "";
	try {
		if (role == "authority" && argc == 3)
			authority(argv[2]);
		else if (role == "relay" && argc == 3)
			relay(argv[2]);
		else if (role == "managed" && argc == 4)
			managed(argv[2], argv[3]);
		else if (role == "agent" && argc == 3)
			agent(argv[2]);
		else {
			std::cerr << "usage: release_config_dump authority FILE | relay FILE | managed FILE GENERATION_DIR | agent FILE\n";
			return 2;
		}
	} catch (const std::exception &error) {
		std::cerr << "release_config_dump " << role << ": " << error.what() << '\n';
		return 1;
	}
	return 0;
}
