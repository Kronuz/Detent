# cpp-libraries-intel-llvm: macOS x86_64 CI gets LLVM and libc++ without building from source

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status cpp-libraries-intel-llvm`.

## Outcome

The shared `cmake.yml` workflow's macOS x86_64 leg with `macos_llvm: true` gets a prebuilt LLVM clang and libc++ (recent enough for Detent's flat-map library, which needs libc++'s newer headers) in minutes, instead of `brew install llvm` compiling llvm and about ten dependencies from source because Homebrew no longer ships Intel bottles (since about 2026-12-09; the step now hits the job's 60-minute limit on every Detent CI run, e.g. runs 49271439807 and 49267448347). arm64 keeps Homebrew LLVM unless the same source works there too and is simpler (one mechanism on both is preferred). Candidates: conda-forge clang/libcxx via micromamba, or an LLVM release tarball if one exists for x86_64 macOS. The leg is kept: dropping macOS x86_64 is the owner's call.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 [ci] A Detent CI run whose cmake.yml comes from the quest branch (a temporary `uses: ...@quest/detent/cpp-libraries-intel-llvm` on a scratch Detent branch, never main) completes its macos-x86_64 leg (configure, build and tests) inside the job limit, its LLVM step under 10 minutes: the run id in the journal, read whole (grep FAIL).
- A2 [ci] The same run's macos-arm64 and Linux legs pass unchanged.
- A3 [ci] cpp-libraries' own CI is green at the quest head.
- A4 [artifact] `.github/workflows/cmake.yml` says in a one-line comment why the x86_64 leg gets LLVM the way it does.

## Contracts

The `macos_llvm` input keeps its meaning (LLVM clang and libc++, the SDK sysroot); callers change nothing.

## Decisions

Lead: keep the leg and replace its LLVM source (rc5-platforms msg-1 diagnosis, Detent:ef0a5f79 journal). Switching x86_64 to the Apple toolchain was not chosen: Detent enabled macos_llvm for the flat-map library (Detent:79e37d01).

## May land early

None.

## Tasks

None.
