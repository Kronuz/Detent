#!/bin/bash
# Waits for release-platforms.yml's run at this checkout's commit (the push's, else a dispatch) and prints the
# named jobs' logs whole:
#   gh_run.sh [--no-suite] [--mutant] JOB...
# The commit must be the head of a pushed branch; --no-suite applies to a dispatch. --mutant keeps `FAIL` only on
# a leg's refusal check ("Detent accepted"), so a mutant run passes as fails-without only when that check caught it.
# Exits 0 when every named job succeeded. gh needs a token that can dispatch workflows (GH_TOKEN).
set -uo pipefail
repo=${DETENT_GH_REPO:-Kronuz/Detent}
workflow=release-platforms.yml
suite=true mutant=false
while [[ ${1:-} == --* ]]; do
	case $1 in
	--no-suite) suite=false ;;
	--mutant) mutant=true ;;
	*) echo "FAIL gh_run: unknown option $1"; exit 2 ;;
	esac
	shift
done
(($#)) || { echo "FAIL gh_run: name the jobs"; exit 2; }
commit=$(git rev-parse HEAD)
branch=$(gh api "repos/$repo/commits/$commit/branches-where-head" --jq '.[0].name // empty')
[[ -n $branch ]] || { echo "FAIL gh_run: no branch of $repo has $commit at its head"; exit 1; }
# The run a push of this commit started, else a dispatched one (workflow_dispatch needs the workflow on main).
find_run() { # EVENT SINCE
	gh run list -R "$repo" --workflow "$workflow" --branch "$branch" --event "$1" --limit 20 \
		--json databaseId,headSha,createdAt \
		--jq "[.[] | select(.headSha == \"$commit\" and .createdAt >= \"$2\")] | sort_by(.createdAt) | .[-1].databaseId // empty"
}
run=$(find_run push 0)
if [[ -z $run ]]; then
	since=$(date -u +%Y-%m-%dT%H:%M:%SZ)
	gh workflow run "$workflow" -R "$repo" --ref "$branch" -f "suite=$suite" || { echo "FAIL gh_run: dispatch"; exit 1; }
	for _ in $(seq 60); do
		run=$(find_run workflow_dispatch "$since")
		[[ -n $run ]] && break
		sleep 10
	done
fi
[[ -n $run ]] || { echo "FAIL gh_run: no run at this commit"; exit 1; }
echo "run https://github.com/$repo/actions/runs/$run at $branch $commit"
gh run watch "$run" -R "$repo" -i 120 >/dev/null 2>&1
# A job's log, each line as its step printed it (gh prefixes "job<TAB>step<TAB>timestamp ").
job_log() { gh run view -R "$repo" --job "$1" --log | cut -f3- | sed -E 's/^[0-9]{4}-[0-9-]+T[0-9:.]+Z ?//'; }
status=0
for job in "$@"; do
	id=$(gh run view "$run" -R "$repo" --json jobs --jq ".jobs[] | select(.name == \"$job\") | .databaseId")
	conclusion=$(gh run view "$run" -R "$repo" --json jobs --jq ".jobs[] | select(.name == \"$job\") | .conclusion")
	echo "=== job $job: ${conclusion:-missing}"
	[[ -n $id ]] || { status=1; continue; }
	if $mutant; then
		job_log "$id" | sed -E '/Detent accepted/!s/FAIL/MISS/g'
	else
		job_log "$id"
	fi
	[[ $conclusion == success ]] || status=1
done
exit $status
