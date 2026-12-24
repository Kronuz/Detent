#!/bin/sh
# One NFSv4 ACL leg (docs: README.md here). Run as root:
#   acl_leg.sh NAME DIR AGENT
# DIR is on the file system under test; AGENT is a built detent-agent. The leg first proves that uid
# 2001's write to a mode-0644 file succeeds through a named-user ACE, then that Detent refuses that
# file and accepts an identical one without the ACE, and one at mode 0600. Each failure prints `FAIL <what>`.
set -u
name=$1 dir=$2 agent=$3
foreign=2001
refusal='private configuration ownership, permissions or size'
failures=0
fail() { echo "FAIL $name: $*"; failures=$((failures + 1)); }

mode_of() { stat -c %a "$1" 2>/dev/null || stat -f %Lp "$1"; }
size_of() { stat -c %s "$1" 2>/dev/null || stat -f %z "$1"; }
# The named-user write ACE, on whichever side holds the ACL: FreeBSD's setfacl, or a Linux NFSv4 client.
grant() {
	case $(uname -s) in
	FreeBSD) setfacl -a 0 "u:$foreign:rwp::allow" "$1" ;;
	Linux) nfs4_setfacl -a "A::$foreign:rwa" "$1" ;;
	esac
}
show_acl() {
	case $(uname -s) in
	FreeBSD) getfacl "$1" ;;
	Linux) nfs4_getfacl "$1"; echo "system.nfs4_acl: $(getfattr --only-values -n system.nfs4_acl "$1" 2>/dev/null | wc -c | tr -d ' ') bytes" ;;
	esac
}
as_foreign() {
	case $(uname -s) in
	FreeBSD) su -m "$(id -nu "$foreign")" -c "$1" ;;
	Linux) setpriv --reuid "$foreign" --regid "$foreign" --clear-groups sh -c "$1" ;;
	esac
}
fresh() { rm -f "$1" && printf '{}\n' >"$1" && chown 0:0 "$1" && chmod 0644 "$1"; }
status() { "$agent" --config "$1" --status --runtime-dir "$dir/runtime-absent" 2>&1; }

echo "--- leg $name: $dir"
subject=$dir/acl-leg-subject.json control=$dir/acl-leg-control.json secret=$dir/acl-leg-secret.json
fresh "$control" || fail "cannot create $control"
{ fresh "$secret" && chmod 0600 "$secret"; } || fail "cannot create $secret"
show_acl "$secret"
fresh "$subject" || fail "cannot create $subject"
grant "$subject" || fail "cannot add the ACE for uid $foreign"
show_acl "$subject"

# 1. The condition: the foreign write succeeds while the mode shows no group or other write.
mode=$(mode_of "$subject")
echo "mode $mode"
case $mode in
*[2367]? | *[2367]) fail "mode $mode shows group or other write: the leg cannot show the condition" ;;
esac
before=$(size_of "$subject")
if as_foreign "printf ' ' >> '$subject'"; then
	after=$(size_of "$subject")
	[ "$after" -gt "$before" ] || fail "uid $foreign's write reported success but the file did not grow"
	echo "uid $foreign write: succeeds"
else
	fail "uid $foreign's write is denied: the ACE grants nothing here"
fi
mode=$(mode_of "$subject")
[ "$mode" = 644 ] || fail "the write changed the mode to $mode"
as_foreign "printf ' ' >> '$control'" 2>/dev/null && fail "uid $foreign can write the control file"

# 2. Detent refuses the file the ACE opens, and accepts the same bytes without it.
out=$(status "$control")
echo "control: $out"
case $out in *"$refusal"*) fail "Detent refuses the control file" ;; esac
case $out in *"not running"*) ;; *) fail "the control file did not reach --status" ;; esac
# The secrets file's mode, 0600: the server's trivial ACL there grants group and other nothing the mode hides.
out=$(status "$secret")
echo "0600 control: $out"
case $out in *"$refusal"*) fail "Detent refuses the 0600 control file" ;; esac
case $out in *"not running"*) ;; *) fail "the 0600 control file did not reach --status" ;; esac
out=$(status "$subject")
echo "subject: $out"
case $out in *"$refusal"*) echo "Detent refuses the file" ;; *) fail "Detent accepted a file uid $foreign can write" ;; esac

rm -f "$subject" "$control" "$secret"
[ "$failures" = 0 ] && echo "PASS $name"
[ "$failures" = 0 ]
