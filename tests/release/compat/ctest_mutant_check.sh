#!/usr/bin/env bash
# tests/ctest_mutant.sh's verdicts, on a small CMake project of its own: a mutant is killed only by a
# test that ran and failed; a test whose executable is not built, whose fixture's setup failed, that
# failed on harness setup lines only, or that ctest does not have gives no verdict (exit 126).
# Exits 77 (skipped) without ctest_mutant.sh's compilers.
#   ctest_mutant_check.sh
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/../services/scratch.sh"
runner=$here/../../ctest_mutant.sh
[ -x /usr/bin/clang ] && [ -x /usr/bin/clang++ ] || { echo "SKIP ctest-mutant: no /usr/bin/clang"; exit 77; }
root=$(scratch_root ctest-mutant-check)
trap 'rm -rf "$root"' EXIT
project=$root/project
mkdir "$project"
cat >"$project/CMakeLists.txt" <<'EOF'
cmake_minimum_required(VERSION 3.20)
project(ctest_mutant_check C)
enable_testing()
foreach(name t_runs t_not_built t_other t_fixtured t_setup_lines t_untested)
  add_executable(${name} t.c)
endforeach()
add_test(NAME t_runs COMMAND t_runs)
add_test(NAME t_not_built COMMAND t_other) # t_other is not built by --target t_not_built
add_test(NAME t_fixtured COMMAND t_fixtured)
add_test(NAME t_fixture_setup COMMAND sh -c "exit 1")
set_tests_properties(t_fixture_setup PROPERTIES FIXTURES_SETUP broken)
set_tests_properties(t_fixtured PROPERTIES FIXTURES_REQUIRED broken)
add_test(NAME t_setup_lines COMMAND sh -c "echo 'FAIL check: setup: no certificates'; exit 1")
EOF
printf '#define RESULT 0\nint main(void) { return RESULT; }\n' >"$project/t.c"
cat >"$root/killing.patch" <<'EOF'
--- a/t.c
+++ b/t.c
@@ -1,2 +1,2 @@
-#define RESULT 0
+#define RESULT 1
 int main(void) { return RESULT; }
EOF
cat >"$root/harmless.patch" <<'EOF'
--- a/t.c
+++ b/t.c
@@ -1,2 +1,3 @@
+/* the same program */
 #define RESULT 0
 int main(void) { return RESULT; }
EOF
git -C "$project" init -q
git -C "$project" add -A
git -C "$project" -c user.name=check -c user.email=check@localhost commit -q -m project
failures=0
cases=0
# Each case builds in its own directory: in a shared one, a make that compares whole-second mtimes
# can keep the previous case's objects, and a harmless patch then reads as killed.
expect() { # CASE PATCH TARGET STATUS WORDS: the runner's exit status and its verdict line
	local case=$1 patch=$2 target=$3 want=$4 words=$5 out status
	cases=$((cases + 1))
	out=$(cd "$project" && CTEST_MUTANT_BUILD="$root/build-$cases" bash "$runner" "$root/$patch" "$target" 2>&1)
	status=$?
	if [ "$status" -ne "$want" ] || ! grep -q -F "$words" <<<"$out"; then
		echo "FAIL ctest-mutant: $case: exit $status, wanted $want and \"$words\""
		tail -n 5 <<<"$out" | sed 's/^/  /'
		failures=$((failures + 1))
	elif ! git -C "$project" diff --quiet; then
		echo "FAIL ctest-mutant: $case: the patch was not reverted"
		failures=$((failures + 1))
	else
		echo "PASS ctest-mutant: $case: exit $status, $words"
	fi
}
expect killed killing.patch t_runs 1 "MUTANT KILLED"
expect survived harmless.patch t_runs 0 "MUTANT SURVIVED"
expect "test not built" harmless.patch t_not_built 126 "did not run to a verdict"
expect "fixture setup failed" harmless.patch t_fixtured 126 "did not run to a verdict"
expect "setup lines only" harmless.patch t_setup_lines 126 "failed on setup only"
expect "no such test" harmless.patch t_untested 126 "ctest has no test t_untested"
[ "$failures" -eq 0 ] || exit 1
