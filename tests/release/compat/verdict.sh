# shellcheck shell=bash
# fail_verdict: a subject's output on stdin, judged by its FAIL lines (mutant.sh's rule). "setup LINE"
# when any is a harness setup line (`FAIL [LEG: ]setup: `): the subject did not run whole, so nothing it
# printed is a verdict; else "named LINE", its first FAIL line; else "none". Sourced.
SETUP_LINE='^FAIL ([^ ]+: )?setup: '
fail_verdict() {
	local lines setup
	lines=$(grep '^FAIL' || true)
	setup=$(grep -E "$SETUP_LINE" <<<"$lines" | head -n 1 || true)
	if [ -n "$setup" ]; then
		echo "setup $setup"
	elif [ -n "$lines" ]; then
		echo "named $(head -n 1 <<<"$lines")"
	else
		echo none
	fi
}
