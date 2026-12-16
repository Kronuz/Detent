// The checkpoint of one seeded authority state, whose maps take sets, erases and namespace drops
// (range erasure). With a directory argument it writes checkpoint.bin there, for a byte comparison
// across builds.
#include "state.hh"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace a = detent::authority;
namespace {
void check(bool value, const char *what) {
	if (!value)
		throw std::runtime_error(what);
}
a::Context context() {
	a::Context c;
	c.cluster[0] = 'c';
	c.group[0] = 'g';
	c.epoch[0] = 'e';
	return c;
}
void write(const std::string &directory, const char *name, const std::string &bytes) {
	std::ofstream file(directory + "/" + name, std::ios::binary);
	file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
	check(bool(file), "capture write");
}
} // namespace
int main(int argc, char **argv) {
	try {
		a::State state(context());
		std::uint64_t index = 0;
		a::Command command;
		command.context = context();
		command.producer = "writer";
		command.kind = a::Kind::Open;
		command.nonce[0] = 'n';
		check(state.apply(++index, command).status == a::Status::Applied, "open");
		command.kind = a::Kind::Transaction;
		command.nonce = {};
		command.generation = 1;
		auto transact = [&](std::string name, std::vector<a::Mutation> mutations) {
			command.name_space = std::move(name);
			command.mutations = std::move(mutations);
			++command.sequence;
			check(state.apply(++index, command).status == a::Status::Applied, "transaction");
		};
		auto name = [](unsigned n) { return "ns" + std::to_string(n % 24); };
		auto key = [&](unsigned n) { return name(n) + ":service/feature_" + std::to_string(n); };
		auto definition = [](unsigned n) {
			detent::KnobDef value{static_cast<std::int64_t>(n)};
			if (n % 3 == 0) {
				value.rollout_pct = static_cast<std::uint8_t>(n % 101);
				value.rollout_value = 1;
				value.overrides.emplace("group" + std::to_string(n % 7), detent::GroupRollout{5});
				value.overrides.emplace("beta", std::int64_t(n % 2));
			}
			return value;
		};
		for (unsigned n = 0; n < 2400; n += 240) { // Ten keys of each of the 24 namespaces per round.
			for (unsigned space = 0; space < 24; ++space) {
				std::vector<a::Mutation> rows;
				for (unsigned i = n + space; i < n + 240; i += 24)
					rows.push_back({key(i), definition(i), {}, {}});
				transact(name(space), std::move(rows));
			}
		}
		for (unsigned n = 0; n < 1200; n += 24) // ns0: half its keys rewritten, the other half erased.
			transact(name(n), {{key(n), definition(n + 1), {}, {}}, {key(n + 24 * 50), std::nullopt, {}, {}}});
		a::AdministrativeCommand enable{context(), a::AdministrativeKind::EnablePositions, {}, {}, {}};
		enable.nonce[0] = 'p';
		check(state.administer(++index, enable).status == a::Status::Applied, "enable positions");
		for (unsigned dropped : {3u, 11u, 17u}) {
			auto entry = state.namespace_entry(name(dropped));
			check(entry && entry->live, "drop target");
			a::AdministrativeCommand drop{context(), a::AdministrativeKind::DropNamespace, {}, name(dropped),
										  entry->incarnation};
			check(state.administer(++index, drop).status == a::Status::Applied, "drop");
		}
		transact(name(11), {{key(11), definition(11), {}, {}}}); // A new incarnation.
		check(state.size() == 2400 - 50 - 3 * 100 + 1, "record count");

		const auto image = state.checkpoint();
		check(a::State::restore(image, context()).checkpoint() == image, "checkpoint round trip");
		if (argc > 1)
			write(argv[1], "checkpoint.bin", image);
		std::cout << "checkpoint " << image.size() << " bytes\n";
		return 0;
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
