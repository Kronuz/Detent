# cpp-libraries-intel-llvm: journal

State: ready for review
Quest: .campaign/detent/quests/cpp-libraries-intel-llvm.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

cpp-libraries quest branch pushed (conda-forge micromamba clang/clangxx/libcxx/libcxx-devel/lld on X64; brew on arm64; LLVM_PREFIX env). Detent scratch run 49330902011 (49328102464 cancelled, superseded) (workflow_dispatch; push does not trigger scratch/**) waiting on macos runners. tools.yml dispatched on the quest branch for A3 (cmake.yml changes trigger no cpp-libraries workflow).

## Next

1. Read run 49330902011 (49328102464 cancelled, superseded) whole (grep FAIL/error; macos-x86_64 LLVM step time, build, tests); fix libc++/flat-map issues if any. 2. Record A1-A3 rows, delete scratch branch (remote) and worktree .scratch/detent/cpp-libraries-intel-llvm/wt.

## Blocked on

<What, and who decides. "Nothing" when nothing.>

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | Detent run 49330902011 (scratch branch, cmake.yml@quest head 7f3ca09 plus quoting fix), macos-x86_64 success: Tools (macOS x86_64) 30 s, ccache 1 s, configure 1m48s, build 22m21s, tests 13m47s. Read whole: only probe/echo "Failed" lines. |
| A2 | same run: macos-arm64, linux-x86_64-gcc/clang, linux-arm64-gcc, asan-ubsan, tsan all success. Run "failure" is bindings-macos-15 only: cancelled after 3.5 h, 0 steps, never got a runner, does not use cmake.yml. |
| A3 | cmake.yml is workflow_call only: no cpp-libraries workflow runs on it. tools.yml dispatch 49328164775: python and shell-ubuntu success, shell-macos-15 cancelled with no runner after 2h10m (tools/ untouched by this quest). cmake push run 49330774561 failure is the superseded YAML-colon commit, fixed by the next commit. |
| A4 | .github/workflows/cmake.yml, comment above the LLVM (macOS) run |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

arm64 keeps Homebrew LLVM: brew still has arm64 bottles and it is unchanged risk.

Lead msg (ccache/ninja trap): one micromamba env on X64 now supplies ccache, ninja and, with macos_llvm, clang/libc++ (step "Tools (macOS x86_64)"); brew_packages stays brew (documented trap: callers keep it empty on x86_64). A1's 10 minutes covers all setup steps together; read per-step times from run 49330902011.
