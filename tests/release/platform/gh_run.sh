#!/bin/bash
# Waits for release-platforms.yml's run at this checkout's commit (the push's, else a dispatch) and prints the
# named jobs' logs whole:
#   gh_run.sh [--no-suite] [--mutant] JOB...
#   gh_run.sh --same-tree COMMIT HEAD   (exits 0 when HEAD differs from COMMIT only under .campaign/)
# The commit must be a pushed branch's head, or that head may add only .campaign/ commits (the campaign's journal),
# whose run then counts too; --no-suite applies to a dispatch. --mutant keeps `FAIL` only on a leg's refusal check
# ("Detent accepted"): it prints only the leg's precondition lines and that FAIL, so a mutant run passes as
# fails-without only when that check caught it.
# Exits 0 when every named job succeeded. gh needs a token that can dispatch workflows (GH_TOKEN).
set -uo pipefail
repo=${DETENT_GH_REPO:-Kronuz/Detent}
workflow=release-platforms.yml
suite=true mutant=false
# HEAD descends from COMMIT and changes nothing outside .campaign/ (GitHub's compare, so neither need be local):
# a rename counts its old name too, and a compare at GitHub's 300-file cap may hide files, so it refuses.
same_tree() { # COMMIT HEAD
	[[ $1 == "$2" ]] && return 0
	local out
	out=$(gh api "repos/$repo/compare/$1...$2" --jq '.status, (.files | length), (.files[] | .filename, (.previous_filename // empty))') || return 1
	[[ $(sed -n 1p <<<"$out") == ahead ]] || return 1
	(($(sed -n 2p <<<"$out") < 300)) || return 1
	! tail -n +3 <<<"$out" | grep -qv '^\.campaign/'
}
while [[ ${1:-} == --* ]]; do
	case $1 in
	--no-suite) suite=false ;;
	--mutant) mutant=true ;;
	--same-tree) same_tree "$2" "$3"; exit ;;
	*) echo "FAIL gh_run: unknown option $1"; exit 2 ;;
	esac
	shift
done
(($#)) || { echo "FAIL gh_run: name the jobs"; exit 2; }
commit=$(git rev-parse HEAD)
# The branch: one whose head is the commit, else one that a run at the commit names and whose head only adds
# .campaign/ commits to it.
branch=$(gh api "repos/$repo/commits/$commit/branches-where-head" --jq '.[0].name // empty')
head=$commit
if [[ -z $branch ]]; then
	for candidate in $(gh api "repos/$repo/actions/runs?head_sha=$commit&per_page=50" --jq '[.workflow_runs[].head_branch] | unique | .[]'); do
		tip=$(gh api "repos/$repo/branches/$candidate" --jq .commit.sha 2>/dev/null) || continue
		if same_tree "$commit" "$tip"; then
			branch=$candidate head=$tip
			break
		fi
	done
fi
[[ -n $branch ]] || { echo "FAIL gh_run: no branch of $repo has $commit at its head, nor only .campaign/ commits over it"; exit 1; }
# The run a push of the commit (or the head) started, else a dispatched one (workflow_dispatch needs the workflow on
# main; it runs at the head).
find_run() { # EVENT SINCE
	gh run list -R "$repo" --workflow "$workflow" --branch "$branch" --event "$1" --limit 20 \
		--json databaseId,headSha,createdAt \
		--jq "[.[] | select((.headSha == \"$commit\" or .headSha == \"$head\") and .createdAt >= \"$2\")] | sort_by(.createdAt) | .[-1].databaseId // empty"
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
echo "run https://github.com/$repo/actions/runs/$run at $branch $commit (branch head $head)"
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
		job_log "$id" | grep -a -E '^(--- leg |mode [0-9]+$|uid [0-9]+ write: succeeds$|FAIL [^ ]+: Detent accepted )'
	else
		job_log "$id"
	fi
	[[ $conclusion == success ]] || status=1
done
exit $status
