# http-early-reply-drain: http's server drains a refused body before closing, so an early 413 reaches its client

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status http-early-reply-drain`.

## Outcome

When http's server refuses a request before reading its body (413 at headers-complete, `connection.h`'s `parse_failed`, or any other early final response), it writes the reply, half-closes its write side and reads and discards the rest of the body, bounded by a byte cap and the request deadline, before it closes. So the client reads the reply instead of a connection reset, as a lingering close does elsewhere. A request whose body was read in full closes as it does today.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 A client that sends a body far over the server's body cap (1 MiB against a 256 KiB cap, plain TCP and TLS, on macOS and Linux) reads the 413 every time, not a reset: a test with a fails-without job on the drain removed, tagged `--for A1`.
- A2 The drain is bounded: a client that keeps sending past the byte cap, or stalls, is closed at the cap or the deadline, and the server's connection count returns to its idle value: a test tagged `--for A2`.
- A3 The suite passes, TSan included in CI: the suite check.
- A4 [ci] CI is green at the landed commit.

## Contracts

Provides http:server: a refusal sent before the body is read reaches the client. No API change. Detent's cli-set bumps its http_lib pin to the landed commit (cmake/dependencies.json).

## Decisions

D253 (lead): the cause of cli-set review F4 is fixed in the server, not worked around in each client. Byte cap and deadline: the contributor picks them from the server's existing limits and documents them.

## May land early

None.

## Tasks

None planned; one contributor.
