# freebsd-storage-policy: storage_backend on every platform; FreeBSD's daemon_stop row under the fallback backend

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status freebsd-storage-policy`.

## Outcome

The authority's `storage_backend` (`auto`, `native`, `fallback`) selects completion's
`CompletionPolicy` on every platform, not only Linux: FreeBSD's POSIX AIO queue honours `native`
and `fallback`, and a platform with no native backend (macOS) refuses `native` at startup with a
named error. Detent pins completion at completion:c4d6fab or newer (one `CompletionPolicy`, no
`LinuxCompletionPolicy`). FreeBSD's `test_authority_daemon_stop` passes in release-platforms.yml's
FreeBSD suite with no exclusion: its RLIMIT_FSIZE row runs the daemon under `fallback`, since
FreeBSD's aio daemons never see the process's file-size limit (rc5-platforms R17).

## Acceptance criteria

- A1 `storage_backend` maps to `CompletionPolicy` on Linux and FreeBSD (`auto` Automatic, `native`
  RequireNative, `fallback` Fallback) and `native` is refused at startup where no native backend
  exists: unit cases by value per platform (the options parse and the queue the runtime builds,
  e.g. its `native_available()` and fallback counters after one append), failing without the
  mapping (--fails-without); the suite passes.
- A2 `test_authority_daemon_stop` passes on FreeBSD in release-platforms.yml's FreeBSD suite with
  rc5-platforms' exclusion removed: the gh_run job at the head, and a --fails-without at a mutant
  that leaves FreeBSD on the native backend.
- A3 The pin check passes with completion at completion:c4d6fab or newer, and every
  `LinuxCompletionPolicy` use in Detent is gone (service_runtime.cc, test_transport_peers.cc):
  the pins check job.
- A5 `test_authority_daemon_stop`'s `failure` row (the restart under RLIMIT_FSIZE must fail its
  election append) is deterministic on macOS: it failed 3 times on macos-x86_64 CI (hunt row;
  job 152576947850: the node became leader and listened). Name the cause (the limit against the
  data file's size or preallocation, or the backend) and pass 20 of 20 as a job, with a
  fails-without where the cause can be forced.
- A4 [artifact] `docs/LINUX_COMPLETION.md`: "storage_backend" states the policy on every
  platform, FreeBSD's fallback included, and that macOS refuses `native`.

## Contracts

Consumes completion's `CompletionPolicy { Automatic, RequireNative, Fallback }`
(completion:c4d6fab, `include/completion/completion.h`); `BsdCompletionQueue(CompletionPolicy)`
with `native_available()` and `setup_error()`.

## Decisions

- Lead (2026-12-15): split from rc5-platforms (its R17, Blocked on) because the change needs
  `cmake/dependencies.json` (rc5-install's) and `service_runtime.cc` (voter-read-freshness's,
  parked); it starts after rc5-install and rc5-platforms land. At start the lead parked
  voter-read-freshness until this lands (Release first, D193), which frees `service.cc` and
  `service_runtime.cc`; no file set was narrowed. completion:c4d6fab landed on completion main as a
  library fix (CI run 49511145936 green, FreeBSD included).

## May land early

None.

## Tasks

None.
