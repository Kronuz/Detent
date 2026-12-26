# operator-input-doors: journal history

Doing entries trimmed from the journal, oldest first.

- Round 1, the import list (A2's linker half): tests/release/imports/imports.py relinks each image
  (`ninja -t commands TARGET`, last line) into the build's imports/ with a linker map (ld64
  `-map`, GNU ld/lld `-Map`), names each object in it (`TARGET:OBJECT`, `LIB:MEMBER`, a pinned
  dependency's as `DEP@PIN12/LIB:MEMBER`, `toolchain:` outside the build), and checks the image's
  `nm -u` (ELF `-D`) against tests/release/imports/imports.txt: `c NAME`, `c++ NAME` (demangled,
  inline namespaces, ABI tags, templates, parameters and return type stripped; constructors keep
  parameters), `door NAME OWNER...`. Probe 261226-084307-eaf114 (unversioned, census.sh in the
  worktree's .scratch) harvests macOS's list from an empty one.

- The census (261226-085942-ceec0f) named `std::exception_ptr::operator=` as `const`: imports.py's
  operator pattern took `=(...` as the name. Fixed (OPERATOR: symbolic operators, new/delete,
  conversions), census rerun locally on the job's build (~/.scratch/detent/operator-input-doors/
  census2): 355 C, 194 C++ symbols, 52 doors (write_list.py beside it); `check` passes on all five
  images at Detent:13b94079 (185/461/550/494/367 undefined, 51/108/63/81/55 objects).

- The control 261226-085224-65981b: auth-none's one mismatch was not a race: the vector starts the
  authority's service, a host process (cliproxyapi) holds 127.0.0.1:8317 here, so both sides end at
  bind, printing a fresh authority id and timestamps. differential.sh now holds 8317 itself for
  section A and normalizes the id and timestamps (auth-none.m/.h of that job compare identical
  under the new sed). Merged main (canonical-digest-removal: removals only in src).

- Round 1's jobs at Detent:64f2f889 ended: suite a17dfd passed; the five mutants 035b2c, a6f871,
  1da972, be029b, 4994cc each failed as they should (exit 1); the control c65b6e passed (section A
  identical). CI at Detent:64f2f889 (run 51974915713) failed only test_release_imports, the
  branch's own: Linux gcc/clang/arm64 and macOS x86_64 named 171 symbols the arm64 census lacked,
  and gcc's builds reference geteuid from five more objects. Folded in (Detent:7773ae1c); macOS
  arm64 was cancelled with 0 steps (runner starvation).

- msg-1 (Detent:57ac9fc5): test_set.py's checks read the case root's path. Class: a check reads only
  the words the program wrote, never a path the run chose. Sites: Case.run and sibling's three
  bare runs (now run()), planted_state's held Popen (now finish()), the four expectations naming a
  path (:202 set_then_get, :299 no_credential, :337 planted_state, :1154 sibling, now message()).
  message() replaces the scratch root with SCRATCH and the programs' directories with BIN; the
  root is named `set.refused.applied.*`, so any check that still reads a path fails on every run.
  Per-site value tests: the exact checks at :299 (run), :337 (finish), :1154 (sibling's run) fail
  unless their site normalizes, the expectation being message()'s; :594/:759/:794 and the
  "applied" negatives fail unless run() does. Checked, outside the class: test_set_container.sh
  (fixed container paths), test_agent_default_source.sh (anchored or whole-phrase matches).

- Round 1's increment jobs ended: suite 209d68 passed (270/270), test_set at the head in the slot
  named "refused" b4f778 passed. The base fails-without 6e6617 was cancelled by the tool: "the
  code its mutation reverts, or its test, changed by 75ab0175" (the fix is in the test itself, so
  a revert-the-fix run cannot hold). In its place, one mutant per site, run `--fails-without` at
  the head (Detent:cbc4ada5): message_identity (every path reaches the checks: the scratch root's
  "refused"/"applied" fail them), run_raw (run() unnormalized: no_credential, sibling,
  set_then_get), finish_raw (the held Popen unnormalized: planted_state); and probe 44700d, the
  base itself in the refused slot (must fail, as relay's 261226-093333-d807cf and
  261226-121004-56e9ec did).

