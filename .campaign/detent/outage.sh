#!/bin/sh
# Wind-down 2026-12-02 to the 12-07 05:00 UTC reset: keeps the in-review quests' evidence and the night soaks queued.
cd "$(dirname "$0")/../.." || exit 1
OUTAGE_NAME=detent . "$HOME/.scratch/campaign/outage/lib.sh"
for q in multi-voter-idle-wake consensus-lazy-noop-close journal-found-power-atomic consensus-seeds-rate-flake-2; do
	step "w1202-verify-$q" -- campaign verify "$q"
done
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
