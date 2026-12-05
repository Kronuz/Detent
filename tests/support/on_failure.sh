# Sourced by a test script after it sets `root` (the directory its logs go to): when an error ends the
# script under `set -e`, prints the line and command that failed, then the tail of every log under
# $root, so a failure in CI says where it stopped instead of exiting with no output.
on_failure() {
    local rc=$1 line=$2 cmd=$3 log
    printf '%s: line %s exited %s: %s\n' "${0##*/}" "$line" "$rc" "$cmd" >&2
    for log in "$root"/*.log "$root"/*/*.log; do
        [[ -f "$log" ]] || continue
        printf -- '--- %s (last 40 lines)\n' "${log#"$root"/}" >&2
        tail -n 40 "$log" >&2
    done
}
set -E
trap 'on_failure "$?" "$LINENO" "$BASH_COMMAND"' ERR
