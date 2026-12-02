#!/bin/sh
# Wind-down 2026-12-02 to the 12-07 05:00 UTC reset: keeps the in-review quests' evidence and the night soaks queued.
cd "$(dirname "$0")/../.." || exit 1
OUTAGE_NAME=detent . "$HOME/.scratch/campaign/outage/lib.sh"
for q in multi-voter-idle-wake consensus-lazy-noop-close journal-found-power-atomic consensus-seeds-rate-flake-2; do
	step "w1202-verify-$q" -- campaign verify "$q"
done
step w1202-lazy-suite60 -- campaign job rerun 261202-114630-761120 --commit b2c59c52d458 --minutes 60
# multi-voter-idle-wake r4 evidence (Detent:7d9cfa92).
for j in 100608-7a040e 100613-633f6b 100618-1131d1 100623-7276f6 100628-60d7d2 100632-40e062 100637-b81a27 100641-aa32b9 100658-e1ba02 100703-33a994; do
	step "w1202-mv-$j" -- campaign job rerun "261202-$j"
done
# consensus-lazy-noop-close evidence at consensus:b2c59c5.
for j in 105124-a6addb 105124-89e742 105125-91cbc3; do
	step "w1202-lazy-$j" -- campaign job rerun "261202-$j"
done
# journal-found-power-atomic r2 evidence at journal:1f719b0, cost benches included.
for j in 075234-dc3fe9 095325-4c0c88 095327-f78ca2 095329-ed20c7 095331-d86ad1 095333-40c11c 095335-13eefc 095347-8ea167 095349-d7ab6d 095406-9debc9 095408-76110c 095412-f360c4; do
	step "w1202-found-$j" -- campaign job rerun "261202-$j"
done
# Before benches at their own commit (rerun would move them to the quest head).
step w1202-found-before-full -- campaign job rerun 261202-105539-473d69 --commit 5453ae8c6f6d97fc875ddc714a64b191be9678f3
step w1202-found-before-plain -- campaign job rerun 261202-105541-7e6c80 --commit 5453ae8c6f6d97fc875ddc714a64b191be9678f3
# consensus-seeds-rate-flake-2 evidence and review probes.
for j in 070749-7f052c 070753-4d8865 070757-d0cba5 070803-4e2578 071805-4bbfc2 071810-72cdf2; do
	step "w1202-seeds-$j" -- campaign job rerun "261202-$j"
done
step w1202-seeds-main-probe -- campaign job rerun 261202-105543-08091a --commit 854507bdbf5e
# completion-darwin-aio-wake A2 exclusive arms.
step w1202-aio-before -- campaign job rerun 261202-063629-aaf8a5 --commit bdc77baa3549
step w1202-aio-after -- campaign job rerun 261202-063617-c450ab --commit 56b18aa
# Night soaks (light, --long).
step w1202-soak-seeds-forged -- campaign job rerun 261202-105159-05781e
step w1202-soak-daemon-stop -- campaign job rerun 261202-105201-0bc207

# ---- Backlog (msg-637): machine work that never had host time. No --quest; repeats get RUN=i.
LLVM='-DCMAKE_C_COMPILER=/usr/local/opt/llvm/bin/clang -DCMAKE_CXX_COMPILER=/usr/local/opt/llvm/bin/clang++'
# Decides D184 (2): is the macOS completion handoff gap within trial spread? 3 more exclusive pairs, before and after.
A2B='cmake -S . -B build-ab -G Ninja -DCMAKE_BUILD_TYPE=Release -DCOMPLETION_BUILD_BENCH=ON -DCOMPLETION_ASIO=ON >/dev/null && cmake --build build-ab -j4 --target completion_write_latency_probe && build-ab/completion_write_latency_probe build-ab/probe-state 6 500 500 4096'
for i in 1 2 3; do
	step "w1202-bk-aio-before-$i" -- campaign job submit --repo ../completion --commit bdc77baa3549 --level exclusive --minutes 10 --priority 0 --force --env AB_ARM=before --env RUN=$i --what "D184(2) handoff gap: write latency before (bdc77ba), trial $i of 3 more" -- sh -c "$A2B"
	step "w1202-bk-aio-after-$i" -- campaign job submit --repo ../completion --commit 56b18aa --level exclusive --minutes 10 --priority 0 --force --env AB_ARM=after --env RUN=$i --what "D184(2) handoff gap: write latency after (56b18aa), trial $i of 3 more" -- sh -c "$A2B"
done
# Fuzz on main (deferred): finds decoder and framing defects before RC; each 25 min of libFuzzer under ASan+UBSan.
fz() { # repo flag target corpus env label
	step "w1202-bk-fuzz-$6" -- campaign job submit --repo "../$1" --level light --minutes 30 --priority -1 --force --env "$5" --what "backlog fuzz $1 $3 ($6): a crash is a defect to file" -- sh -c "cmake -S . -B build-fuzz -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo $LLVM -D$2=ON >/dev/null && ninja -C build-fuzz $3 && OUT=\$HOME/.scratch/detent/fuzz-$6 && mkdir -p \$OUT/corpus && { cp $4/* \$OUT/corpus/ 2>/dev/null || true; } && build-fuzz/$3 -fork=2 -max_total_time=1500 -timeout=10 -rss_limit_mb=2048 -artifact_prefix=\$OUT/ \$OUT/corpus"
}
for i in 1 2 3; do
	fz consensus CONSENSUS_FUZZ consensus_fuzz_decoders fuzz/corpus/decoders RUN=$i decoders-$i
	fz consensus CONSENSUS_FUZZ consensus_fuzz_rpc fuzz/corpus/rpc RUN=$i rpc-$i
	fz consensus CONSENSUS_FUZZ consensus_fuzz_seeds fuzz/seeds_corpus RUN=$i seeds-$i
	fz journal JOURNAL_FUZZ journal_fuzz fuzz/corpus RUN=$i turnlog-$i
	fz journal JOURNAL_FUZZ journal_fuzz_framing fuzz/corpus RUN=$i framing-$i
done
# Flake hunts on main (deferred): each suite 3 times; any failure is a flake to file with its job id.
for i in 1 2 3; do
	step "w1202-bk-suite-consensus-$i" -- campaign job submit --repo ../consensus --level light --minutes 60 --priority -1 --force --env RUN=$i --what "backlog flake hunt: consensus suite on main, run $i of 3" -- sh -c 'cmake -S . -B .scratch/flake -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null && cmake --build .scratch/flake -j4 && ctest --test-dir .scratch/flake --output-on-failure -j4'
	step "w1202-bk-suite-journal-$i" -- campaign job submit --repo ../journal --level light --minutes 60 --priority -1 --force --env RUN=$i --what "backlog flake hunt: journal suite on main, run $i of 3" -- sh -c 'cmake -S . -B .scratch/flake -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null && cmake --build .scratch/flake -j4 && ctest --test-dir .scratch/flake --output-on-failure -j4'
	step "w1202-bk-suite-detent-$i" -- campaign job submit --level light --minutes 90 --priority -1 --force --env RUN=$i --what "backlog flake hunt: Detent suite on main, run $i of 3" -- sh -c 'cmake -S . -B .scratch/flake -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null && cmake --build .scratch/flake -j4 && ctest --test-dir .scratch/flake --output-on-failure -j4'
done
