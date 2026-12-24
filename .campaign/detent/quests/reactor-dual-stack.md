# reactor-dual-stack: A listener bound to :: accepts IPv4 and IPv6 on every OS

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status reactor-dual-stack`.

## Outcome

A reactor acceptor bound to an IPv6 wildcard (`::`) accepts IPv4 clients (as v4-mapped peers) and IPv6 clients on Linux, macOS and FreeBSD alike: both accept paths in `reactor.h` (`accept_loop`, `shared_accept_loop`) clear `IPV6_V6ONLY` (`asio::ip::v6_only(false)`) on a v6 acceptor before bind, and a bound specific v6 address keeps its default. FreeBSD defaults `net.inet6.ip6.v6only=1`, so today Detent's relay and authority bound to `::` refuse IPv4 there (rc5-platforms finding F1: Detent `tests/detent_system/test_dual_stack.py` fails in the FreeBSD suite of run 49230588471). Same check for `reactor_udp.h` if it binds wildcards. Then Detent's reactor pin moves (`campaign pin --push`, the lead).

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 A test by value in reactor's suite: an acceptor bound to `::` with the socket's IPV6_V6ONLY forced on before reactor's setup (simulating FreeBSD's default on Linux/macOS) accepts a connection from 127.0.0.1 and one from ::1 on both accept paths (reuse_port and shared); skipped with a printed reason only where the host has no ::1. Its fails-without job (the option line removed) fails.
- A2 The suite passes at the head (`campaign verify reactor-dual-stack`).
- A3 [ci] reactor's CI is green at the head, FreeBSD leg included if the workflow has one.
- A4 [artifact] reactor's docs (ARCHITECTURE.md or docs/) state that a wildcard v6 bind is dual-stack on every OS.

## Contracts

`BindOptions` is unchanged; only the wildcard v6 bind's socket option changes.

## Decisions

Lead (2026-12-14): fix in reactor, not per caller in Detent, so every reactor user gets one behavior.

## May land early

None.

## Tasks

None.
