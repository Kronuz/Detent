"""Every test target that links faultlab compiles with FAULTLAB_CHECK_COUNTS=1.

usage: python3 -I check_faultlab_counts.py SOURCE_ROOT BUILD_DIR

BUILD_DIR is configured with -DCMAKE_EXPORT_COMPILE_COMMANDS=ON (the check reads compile_commands.json,
which configuring writes). Each target SOURCE_ROOT's CMakeLists name as linking faultlab::faultlab must
have compile commands, and each must define the count check; the root CMakeLists sets it once on faultlab.
"""

import json
import pathlib
import re
import shlex
import sys

DEFINE = "-DFAULTLAB_CHECK_COUNTS=1"


def linked_targets(source: pathlib.Path) -> list[str]:
    targets: list[str] = []
    for lists in sorted(source.glob("tests/**/CMakeLists.txt")):
        text = lists.read_text()
        for call in re.finditer(r"target_link_libraries\(\s*(\S+)([^)]*)\)", text):
            if "faultlab::faultlab" in call.group(2):
                targets.append(call.group(1))
    return targets


def main() -> int:
    source, build = (pathlib.Path(argument) for argument in sys.argv[1:3])
    commands = json.loads((build / "compile_commands.json").read_text())
    targets = linked_targets(source)
    if not targets:
        print("no target links faultlab::faultlab")
        return 1
    failed = 0
    for target in targets:
        marker = f"/CMakeFiles/{target}.dir/"
        own = [entry for entry in commands if marker in entry.get("output", "")]
        missing = [entry["file"] for entry in own if DEFINE not in shlex.split(entry["command"])]
        status = "ok" if own and not missing else "FAIL"
        failed += status != "ok"
        print(f"{status}: {target}: {len(own)} compile commands, {len(missing)} without {DEFINE}")
        for file in missing:
            print(f"  {file}")
    print(f"{len(targets)} targets link faultlab::faultlab, {failed} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
