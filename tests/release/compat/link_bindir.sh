#!/usr/bin/env bash
# Links a build's four binaries into BINDIR, and into PREV_BINDIR the same but for a detent-relay whose
# --help also names --removed-flag: a PREV that HEAD's CLI rule must refuse (cli_flags.sh).
#   link_bindir.sh BINDIR PREV_BINDIR BINARY...
set -euo pipefail
bin=$1 prev=$2
shift 2
rm -rf "$bin" "$prev"
mkdir -p "$bin" "$prev"
for file in "$@"; do
	ln -s "$file" "$bin/"
	ln -s "$file" "$prev/"
done
rm "$prev/detent-relay"
cat >"$prev/detent-relay" <<SCRIPT
#!/bin/sh
if [ "\$1" = --help ]; then "$bin/detent-relay" --help; echo "  --removed-flag"; exit 0; fi
exec "$bin/detent-relay" "\$@"
SCRIPT
chmod +x "$prev/detent-relay"
