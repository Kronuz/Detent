# Production operating contract

Release 1 of Detent delivers runtime knobs from one durable authority to every host. This page states what the release promises, what it leaves to the operator and what it does not establish. The surfaces it ships are frozen; [Upgrading](../site/src/content/docs/operations/upgrading.md) and [the upgrade and rollback contract](DEPENDENCY_UPGRADES.md#upgrade-and-rollback) say how they change.

The first run, an authority of one founded with no configuration and read from the shell in three commands, is the [Quick-start](../site/src/content/docs/quickstart.md); it is a single-host deployment, not the topology below.

## Topology

1. One regional authority of a fixed set of three voters (five are accepted). Membership is fixed: expanding or replacing a voter set in place is outside the contract.
2. Zero or more durable relays that mirror the authority's namespaces for agents ([relay](RELAY.md)).
3. One host-local agent per host, publishing immutable generations on disk.
4. Applications and `detent get` read those generations through `libdetent_reader`, whose ABI is frozen at SOVERSION 1.

Voters authenticate each other with mutual TLS and a per-voter SPKI pin. An agent consuming a relay uses a single relay endpoint; a pool holds authority endpoints only.

## Writes and retries

Transactions are atomic within one namespace. Producers authenticate under configured credentials and use generations with contiguous sequence numbers. Persist the exact request until its outcome is known. Retry an unknown outcome with the same generation, sequence and contents; generating a new sequence can perform a second mutation.

The default result window retains the latest 256 results in a producer generation. It has no wall-clock retention promise. A result that leaves the window is unavailable and cannot be executed again under the old sequence. Conflicts and logical capacity rejections consume sequence numbers and retain their deterministic outcomes. Admission rejection and transport uncertainty need separate handling. See the [authority protocol](AUTHORITY_ARCHITECTURE.md) for the complete state machine.

Quorum-backed reads and result lookups require a functioning majority. A minority cannot accept successful writes. Membership is fixed; expanding or replacing a voter set in place is outside the supported contract.

## Delivery and local reads

Applications read their agent's selected local generation and configured defaults. They can continue reading last-known-good state while upstream is unavailable. This provides local availability with potentially stale values; applications requiring an upper bound on staleness must enforce one separately.

Authority identity, authorized scope and revisions bind each delivered update. Changing endpoints does not authorize identity reset or revision regression. Authorization denial fences further distribution, but it cannot erase bytes already mapped by a reader. Use a separate secret-management system for data that requires revocation to erase application access.

A single managed endpoint does not provide automatic leader failover. The [managed failover component](MANAGED_FAILOVER_ARCHITECTURE.md) implements bounded authority endpoint pools and periodic quorum revalidation; component checks pass native, sanitizer, Linux and FreeBSD qualification. Fleet capacity remains unqualified. Relay readiness proves recovered storage and authenticated upstream availability at its last successful interaction, rather than continuous authority quorum availability.

## Staleness

A read is answered from the agent's selected local generation and never waits on the network. How old that generation can be:

1. While the authority is reachable, an agent that follows a leader reads the leader's current state. A follower's answer holds every write acknowledged more than about 1 second (988 ms) before it; a session never moves backwards (see [managed authority endpoint pools](USAGE.md#managed-authority-endpoint-pools)).
2. A voter cut off from the majority stops answering sessions within about 1 second (976 ms) of its last leader contact.
3. While no authority or relay is reachable, the agent keeps serving the last-known-good generation without a bound. Detent publishes no maximum age; an application that needs one enforces it itself.

## Capacity profile

Numbers in this section are measured on one development host (Intel Core i9-9980HK, macOS 15) with the jobs and commits named; they are functional measurements of one machine, not a fleet qualification. [Limits](../site/src/content/docs/reference/limits.md#measured) lists each with its source.

1. Warm lookup in the reader core: about 460 ns p50, clock read included (job `261119-045435-27840a`, `Detent:e77b31d`).
2. First read in a fresh process: 29 of 31 in-process cases meet 1 ms at p50 and p99; a first read after page-cache eviction without the agent's residency takes 1.87 ms p50 (`docs/perf/last-mile-reads.md`, `Detent:2712cdd6`).
3. A cold agent joining a warm mirror relay selects the revision in 0.58 s at 100K records, 2.79 s at 1M and 13.90 s at 5M (`docs/perf/warm-relay-agent-boot.md`, jobs listed there, `Detent:e5fdf9c`).
4. A 500,000-key image is about 117 MB mapped (`benchmarks/paged-delivery-measurements.json`); budget that per retained generation.

Capacity settings are finite admission ceilings. The sustainable operating point comes from the workload and topology being deployed.

## Storage and upgrades

Keep durable authority, relay and managed-agent generations outside runtime directories. Runtime files can disappear at boot. Service managers own foreground process lifecycle and logging; use the [service templates](SERVICES.md) and private credential permissions.

Managed writers publish paged generations. Applications authenticate the publisher and read prepared metadata and the required tree path; the daemon performs full semantic validation before publication. Invalid metadata fences startup and remains available for diagnosis. A store written in an earlier layout is refused once with one status, and the agent bootstraps a fresh copy. Reader `reader_validation: "full"` supports untrusted deployments. Retained mappings and generations need coexistence capacity during transitions.

Upgrade readers before writers: the SDK, then agents, then relays, then the voters in one coordinated restart, then producers; rollback runs in reverse and adjacent components are at most one release apart. Each store refuses a layout it does not read, once and without changing it ([refusals](DEPENDENCY_UPGRADES.md#upgrade-and-rollback)).

Process-kill and injected-I/O checks qualify their stated failure boundaries. They do not simulate device power loss or establish the guarantees of every filesystem and storage controller. Mapping, admitted heap, disk accounting and process RSS measure different resources; budget and observe each separately.

## Restore and audit

Restore creates a new authority epoch and fences requests carrying the old identity. Provision the new fixed voter set and grant agent reset explicitly. Offline import requires one voter; export replays one stopped voter's durable committed cut without leadership or quorum contact. Restoration into a fresh three-voter group remains a Stage 6 implementation gate. Do not describe that tool as a complete clustered disaster-recovery procedure.

Retained producer results support bounded retry reconciliation. They are not an unlimited audit log. Operators needing complete change history must retain it independently. Back up and verify authority recovery artifacts together with their identity, configuration and credentials; copying a live runtime directory is not a backup protocol.

## Qualification limits

The measured 500,000-key image is roughly 117 MB before coexistence (`benchmarks/paged-delivery-measurements.json`). Ten thousand complete copies alone require roughly 1.17 TB; transport-only subscribers do not establish durable-agent storage capacity. Two local VMs also provide only two VM failure domains, even when they host three voter processes. Independent-machine, device-power-loss and physical-fleet certification require the corresponding hardware.

Use the [measurement records](../benchmarks/paged-delivery-measurements.json) and [implementation ledger](IMPLEMENTATION.md) for exact source revisions and test boundaries. Capacity settings are finite admission ceilings. Sustainable operating points must come from the workload and topology being deployed.
