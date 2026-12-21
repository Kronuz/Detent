#!/usr/bin/env bash
# The tap push bottles.yml runs, for the publish step and for its dry run alike: pushes TAP_DIR's HEAD
# to Kronuz/homebrew-tap master with HOMEBREW_TAP_TOKEN, given to git through a credential helper and
# to curl on stdin, so it is never in a URL, an argument or a log. First prints the token's expiry, as
# GitHub reports it for a fine-grained token (D227).
#   push.sh TAP_DIR [--dry-run]
set -euo pipefail
tap=${1:?usage: push.sh TAP_DIR [--dry-run]}
dry=${2:-}
[ -z "$dry" ] || [ "$dry" = --dry-run ] || { echo "usage: push.sh TAP_DIR [--dry-run]"; exit 2; }
[ -n "${HOMEBREW_TAP_TOKEN:-}" ] || { echo "HOMEBREW_TAP_TOKEN is not set"; exit 1; }
expiry=$(printf 'Authorization: Bearer %s\n' "$HOMEBREW_TAP_TOKEN" |
	curl -sS -o /dev/null -D - -H @- https://api.github.com/repos/Kronuz/homebrew-tap |
	tr -d '\r' | sed -n 's/^[Gg]ithub-[Aa]uthentication-[Tt]oken-[Ee]xpiration: *//p')
echo "HOMEBREW_TAP_TOKEN expires: ${expiry:-never (no expiration reported)}"
git -C "$tap" -c credential.helper= \
	-c 'credential.helper=!f() { echo username=x-access-token; echo "password=$HOMEBREW_TAP_TOKEN"; }; f' \
	push $dry --porcelain https://github.com/Kronuz/homebrew-tap.git HEAD:master
if [ -n "$dry" ]; then
	echo "HOMEBREW_TAP_TOKEN can push Kronuz/homebrew-tap master (dry run: nothing pushed)"
fi
