#!/usr/bin/env bash
# diagnostic: the old (main) model under the owners-unsynced mutant, dumping the failing cut's files
set -u
build=.scratch/power-cut-mutant-build
log=.scratch/power-cut-diag-old.log
trap 'git checkout -- src tests' EXIT
git show 5a6e4ba3:tests/detent_local/test_paged_publication_artifacts.cc > tests/detent_local/test_paged_publication_artifacts.cc 2>/dev/null || git show main:tests/detent_local/test_paged_publication_artifacts.cc > tests/detent_local/test_paged_publication_artifacts.cc
python3 - <<'PY'
p='tests/detent_local/test_paged_publication_artifacts.cc'
s=open(p).read()
old="""	} catch (const std::exception &error) {
		throw std::runtime_error(where + ": " + error.what());
	}
}
// A store whose files are all durable"""
new="""	} catch (const std::exception &error) {
		std::string line = "FAILED " + where + " served=" + std::to_string(served) + " :";
		for (const auto &[name, bytes] : files)
			line += " " + name.substr(0, 14) + "=" + std::to_string(bytes.size()) + (bytes.find_first_not_of('\\0') == std::string::npos ? "z" : "d");
		std::fprintf(stderr, "%s\\n", line.c_str());
		throw std::runtime_error(where + ": " + error.what());
	}
}
// A store whose files are all durable"""
assert old in s
open(p,'w').write(s.replace(old,new))
PY
perl -0pi -e 's/\t\ts\.sync_group\(group\);\n(\t\tprimitive\("sync owner records"\);)/$1/' src/detent_local/agent_store.cc
git diff --quiet -- src && { echo nomutant; exit 126; }
mkdir -p .scratch
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/usr/bin/clang++ -DCMAKE_C_COMPILER=/usr/bin/clang \
	-DCMAKE_OSX_SYSROOT= -DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_EXAMPLES=OFF \
	-DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_TESTS=ON >/dev/null || exit 126
cmake --build "$build" -j4 --target test_local_paged_publication_artifacts 2>&1 | tail -15 || exit 126
"$build/tests/detent_local/test_local_paged_publication_artifacts" >"$log" 2>&1
echo status $?
grep -A2 FAILED "$log" | cut -c1-2500
tail -c 500 "$log"
