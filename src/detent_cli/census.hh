#pragma once

// The census of a program's table (docs/mechanisms/operator-input-freeze.md, "Doors"): one line for
// every entry of every list of the table and of each table its hands_to lists, unfiltered, through
// detail::each, the enumeration the tokens read. A line is `KIND NAME`; a table two tables hand their
// words to gives its lines twice, and a reader takes the set. start (main.hh) holds the record of the
// table it runs in the image's DETENT_CENSUS_SECTION, which tests/release/compat/census_read.py reads.

#include "args.hh"

#include <cstddef>
#include <string_view>
#include <type_traits>

#if defined(__APPLE__)
#define DETENT_CENSUS_SECTION "__TEXT,__detent_census"
#else
#define DETENT_CENSUS_SECTION ".detent_census"
#endif

namespace detent_cli {

// Counts the census's bytes (no data) or writes them.
struct CensusOut {
	char* data = nullptr;
	std::size_t size = 0;
	constexpr void put(std::string_view text) {
		for (const char c : text) {
			if (data) data[size] = c;
			++size;
		}
	}
	constexpr void line(std::string_view kind, std::string_view name, std::string_view suffix = {}) {
		put(kind);
		put(" ");
		put(name);
		put(suffix);
		put("\n");
	}
};

namespace detail {
// The line kind of LIST's entry of KIND: a refused entry is a removed one.
constexpr std::string_view census_kind(List list, Kind kind) {
	switch (list) {
	case List::all: return kind == Kind::refused ? "removed-flag" : "flag";
	case List::commands: return "command";
	case List::positionals: return "positional";
	case List::variables: return kind == Kind::refused ? "removed-env" : "env";
	case List::locations: return "env";
	}
	return "";
}
} // namespace detail

// TABLE's lines, then those of each table its hands_to lists. The logging group's are its spellings as
// take_logging matches them: -v to the clamp, and each value flag alone and with `=`.
template <ListedTable Table> constexpr void census_lines(CensusOut& out);
template <class... Listed> constexpr void census_handed(Tables<Listed...>*, CensusOut& out) {
	(census_lines<Listed>(out), ...);
}
template <ListedTable Table> constexpr void census_lines(CensusOut& out) {
	detail::each<Table>([&](detail::List list, const Entry<Table>* entry) {
		const auto kind = detail::census_kind(list, entry->kind());
		if constexpr (std::is_same_v<Table, LoggingInputs>) {
			if (entry == &LoggingInputs::verbose) {
				out.line(kind, "-v");
				out.line(kind, "-vv");
				out.line(kind, "-vvv");
				return;
			}
			if (entry->kind() == Kind::value) out.line(kind, entry->flag(), "=");
		}
		out.line(kind, entry->flag());
	});
	if constexpr (requires { typename Table::hands_to; })
		census_handed(static_cast<typename Table::hands_to*>(nullptr), out);
}

// The record an image holds for the table it starts: a frame a reader finds, the table's program (one
// word) and its census.
template <ProgramTable Table> constexpr void census_record(CensusOut& out) {
	static_assert(detail::word_name(Table::kProgram));
	out.put("DETENT-CENSUS 1\n");
	out.line("table", Table::kProgram);
	census_lines<Table>(out);
	out.put("end\n");
}
template <ProgramTable Table> consteval std::size_t census_size() {
	CensusOut out;
	census_record<Table>(out);
	return out.size;
}
template <std::size_t Size> struct CensusRecord {
	char bytes[Size];
};
template <ProgramTable Table> consteval CensusRecord<census_size<Table>()> census() {
	CensusRecord<census_size<Table>()> record{};
	CensusOut out{record.bytes};
	census_record<Table>(out);
	return record;
}

// The image's record of the table it starts. start takes its address: GCC 13 folds a use of the bytes to
// a copy in .rodata and never emits the variable.
template <ProgramTable Table> struct Census {
	static constexpr auto record [[gnu::used, gnu::section(DETENT_CENSUS_SECTION)]] = census<Table>();
};

#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ == 13
// EXPERIMENT (GCC 13 ELF): where each form lands; removed with the result.
template <ProgramTable Table> struct CensusV2 {
	static inline const auto record __attribute__((used, section(".detent_v2"))) = census<Table>();
};
template <ProgramTable Table>
inline constexpr auto census_v3 __attribute__((used, section(".detent_v3"))) = census<Table>();
template <ProgramTable Table>
inline const auto census_v4 __attribute__((used, section(".detent_v4"))) = census<Table>();
#endif

} // namespace detent_cli
