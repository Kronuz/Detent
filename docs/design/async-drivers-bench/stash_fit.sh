#!/usr/bin/env bash
# The stash-fit rows of docs/design/stash-fit.md (stash_fit.cc): stash (b, its A/A twin b2, bp with a
# peep-driven consumer) against Kronuz/wheel (w), an inbox plus 4-ary heap (h) and a mutex plus binary
# heap (m). The libraries are the job's pinned checkouts: --ref wheel=PATH@REF --ref stash=PATH@REF
# ($JOB_REF_WHEEL, $JOB_REF_STASH).
#   stash_fit.sh --smoke            every arm in every mode, small, configuration and validity asserted
#   stash_fit.sh --test             the checks under ASan+UBSan and TSan
#   stash_fit.sh --fit S1|S2 [R]    R interleaved rounds (default 40) of the fill-then-drain rows
#   stash_fit.sh --live "P..." [R]  R rounds (default 10) of the overlap row at each P in the list
#   stash_fit.sh --mem              (counting build) bytes per key, S1 and S2 at P = 1 and 14
set -euo pipefail
here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
build_root=${BUILD_DIR:-$here/build-stash-fit}
mkdir -p "$build_root"
mode=${1:?mode}
# Without --ref (the quest's gate check) the libraries are the pinned commits, exported from $KRONUZ.
pin() { # NAME PIN: exports $KRONUZ/NAME at PIN into the build root, once; prints the directory
	local dir=$build_root/pin-$1-$2
	if [ ! -d "$dir" ]; then
		rm -rf "$dir.tmp" && mkdir -p "$dir.tmp"
		git -C "${KRONUZ:-$HOME/code/Kronuz}/$1" archive "$2" | tar -x -C "$dir.tmp" && mv "$dir.tmp" "$dir"
	fi
	echo "$dir"
}
JOB_REF_WHEEL=${JOB_REF_WHEEL:-$(pin wheel 075a40a)}
JOB_REF_STASH=${JOB_REF_STASH:-$(pin stash 5288b9b)}

echo "host=$(uname -sm) cpu=\"$(sysctl -n machdep.cpu.brand_string 2>/dev/null || sed -n 's/^model name\t*: //p' /proc/cpuinfo | head -1)\" hw_threads=$(getconf _NPROCESSORS_ONLN) compiler=\"$(c++ --version | head -1)\""
pinned() { if [ -e "$1/.git" ]; then echo "$1@$(git -C "$1" rev-parse --short HEAD)"; else echo "$1"; fi; }
echo "pin wheel=$(pinned "$JOB_REF_WHEEL") stash=$(pinned "$JOB_REF_STASH")"

# NAME FLAGS: builds $build_root/NAME/stash_fit with C++ flags FLAGS; prints them and the binary's file line.
build() {
	local dir=$build_root/$1
	mkdir -p "$dir"
	# shellcheck disable=SC2086
	c++ -std=c++20 $2 -I"$JOB_REF_WHEEL" -I"$JOB_REF_STASH" "$here/stash_fit.cc" -o "$dir/stash_fit" -lpthread
	echo "build=$1 flags=\"$2\" $(file -b "$dir/stash_fit" | cut -d, -f1)"
}
timing=$build_root/timing/stash_fit
count=$build_root/count/stash_fit
round() {
	local limit
	limit=$(pmset -g therm 2>/dev/null | awk '/CPU_Speed_Limit/ {print $3}')
	echo "round=$1 load=\"$(sysctl -n vm.loadavg 2>/dev/null || cut -d' ' -f1-3 /proc/loadavg)\" speed_limit=${limit:-na}"
}
log=$build_root/stash-fit-${mode#--}.log
: >"$log"
run() { "$@" | tee -a "$log"; }
# The summary statistics are the wheel's (D77), loaded by path from the pinned checkout.
summary() { python3 "$here/stash_fit_summary.py" "$JOB_REF_WHEEL/bench/wheel_bench_summary.py" "$log"; }
# A run's result line must be valid and carry every field the summary reads.
assert_rows() {
	local want=$1 rows
	rows=$(grep -c "^row=" "$log" || true)
	[ "$rows" -eq "$want" ] || { echo "smoke: $rows result rows, want $want" >&2; exit 1; }
	if grep "^row=fit \|^row=live " "$log" | grep -v " valid=1"; then echo "smoke: an invalid run" >&2; exit 1; fi
	for arm in b bp w h m; do grep -q "^config row=fit arm=$arm " "$log" || { echo "smoke: arm $arm did not run" >&2; exit 1; }; done
	grep -q '^config row=fit arm=bp consumer=wake ' "$log" && grep -q '^config row=fit arm=b consumer=walk ' "$log" ||
		{ echo "smoke: bp or b ran with the wrong consumer" >&2; exit 1; }
}

echo "start=$(date -u +%FT%TZ)"
case $mode in
--smoke)
	build timing "-O2 -DNDEBUG"
	build count "-O2 -DNDEBUG -DCOUNT_HEAP"
	round 0 | tee -a "$log"
	for dist in uniform tail cluster; do
		for arm in b b2 bp w h m; do run "$timing" fit "$arm" 4 2000 "$dist"; done
	done
	for arm in b b2 w h m; do run "$timing" live "$arm" 4 20000 100000; done
	for arm in b w h m; do run "$count" fitmem "$arm" 4 2000 uniform; done
	assert_rows $((3 * 6 + 5 + 4))
	summary
	;;
--test)
	build test-asan "-O1 -g -UNDEBUG -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all"
	build test-tsan "-O1 -g -UNDEBUG -fsanitize=thread"
	echo "sanitize=address,undefined"
	"$build_root/test-asan/stash_fit" fittest
	echo "sanitize=thread"
	if [ "$(uname -s)" = Linux ]; then setarch "$(uname -m)" -R "$build_root/test-tsan/stash_fit" fittest; else "$build_root/test-tsan/stash_fit" fittest; fi
	;;
--fit)
	set_=${2:?S1 or S2}
	rounds=${3:-40}
	build timing "-O2 -DNDEBUG"
	case $set_ in
	S1) configs=("1000 uniform" "10000 uniform" "100000 uniform") ;;
	S2) configs=("100000 tail" "100000 cluster") ;;
	*) echo "unknown set $set_" >&2; exit 2 ;;
	esac
	arms=(b b2 bp w h m)
	for ((r = 0; r < rounds; ++r)); do
		round "$r" | tee -a "$log"
		for cfg in "${configs[@]}"; do
			read -r n dist <<<"$cfg"
			for ((k = 0; k < ${#arms[@]}; ++k)); do
				arm=${arms[$(((k + r) % ${#arms[@]}))]}
				for p in 1 4 14; do run "$timing" fit "$arm" "$p" "$n" "$dist"; done
			done
		done
	done
	summary
	;;
--live)
	read -ra producers <<<"${2:?producer counts}"
	rounds=${3:-10}
	build timing "-O2 -DNDEBUG"
	arms=(b b2 w h m)
	for ((r = 0; r < rounds; ++r)); do
		round "$r" | tee -a "$log"
		for ((k = 0; k < ${#arms[@]}; ++k)); do
			arm=${arms[$(((k + r) % ${#arms[@]}))]}
			for p in "${producers[@]}"; do run "$timing" live "$arm" "$p" 500000 500000; done
		done
	done
	summary
	;;
--mem)
	build count "-O2 -DNDEBUG -DCOUNT_HEAP"
	for rep in 0 1; do
		for cfg in "1000 uniform" "10000 uniform" "100000 uniform" "100000 tail" "100000 cluster"; do
			read -r n dist <<<"$cfg"
			for p in 1 14; do
				for arm in b w h m; do run "$count" fitmem "$arm" "$p" "$n" "$dist"; done
			done
		done
	done
	summary
	;;
*)
	echo "unknown mode $mode" >&2
	exit 2
	;;
esac
echo "end=$(date -u +%FT%TZ)"
