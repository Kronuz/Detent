#!/bin/sh
# Runs run_agent_build_sites.py in a fresh directory under .scratch; extra arguments go to the script.
# Usage: test_agent_build_sites.sh PYTHON AUTHORITY AGENT ORACLE REPOSITORY BUILD RELAY [ARG ...]
set -eu
python=$1 authority=$2 agent=$3 oracle=$4 repository=$5 build=$6 relay=$7
shift 7
mkdir -p "$repository/.scratch/stage6"
output=$(mktemp -d "$repository/.scratch/stage6/agent-build-sites-XXXXXX")
rmdir "$output"
"$python" "$repository/tests/detent_system/run_agent_build_sites.py" --binary "$authority" --agents "$agent" \
  --relays "$relay" --local-oracle "$oracle" --certificates "$build/tests/detent_authority/tls-fixture" \
  --output "$output" "$@"
rm -rf "$output" # a failed run keeps its directory, which CI uploads
