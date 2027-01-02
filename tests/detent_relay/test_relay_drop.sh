#!/bin/sh
# Builds tests/detent_relay/test_relay_drop.cc beside test_relay_chain (same flags and libraries; the
# target is not in CMakeLists.txt) and runs it: MODE is "test" (fails at main) or "probe".
# Usage: test_relay_drop.sh BUILD MODE   (BUILD: a configured Ninja directory, DETENT_BUILD_TESTS=ON)
set -eu
build=$1 mode=$2
ninja -C "$build" test_relay_chain >/dev/null
cd "$build"
dir=tests/detent_relay
mkdir -p "$dir/CMakeFiles/test_relay_drop.dir"
ninja -t commands test_relay_chain | grep -E 'test_relay_chain\.cc|-o tests/detent_relay/test_relay_chain ' |
  sed -e 's#test_relay_drop#TMP#g' -e 's#test_relay_chain#test_relay_drop#g' >"$dir/build_drop.sh"
test "$(wc -l <"$dir/build_drop.sh")" -eq 2
sh "$dir/build_drop.sh"
rm -rf "$dir/relay-drop"
case $mode in
probe) "$dir/test_relay_drop" "$dir/relay-drop" --probe ;;
test) "$dir/test_relay_drop" "$dir/relay-drop" || { echo "FAIL: test_relay_drop (exit $?)"; exit 1; } ;;
esac
