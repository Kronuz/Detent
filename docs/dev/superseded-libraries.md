# Superseded Kronuz libraries

Which unarchived Kronuz C++ libraries something else supersedes, what supersedes them, who still
uses them, and what each user must change before the repository is archived (D73). A library is
archivable when its Users column is empty (D72's first condition); the other D72 conditions
(a separate replacement, proven better on every current use) are tracked by their own quests.

Swept 2026-12-08 against the main checkouts under `~/code/Kronuz/*`: Xapiand
(`Kronuz/Xapiand:6d1ffbe06`), logger (`Kronuz/logger:bb4876d`), prism (`Kronuz/prism:5487d43`),
http-log (`Kronuz/http-log:5d440ca`), Detent (`Kronuz/Detent:04a2ce6c`), and every other main
checkout.

## Superseded

| Library | Successor | Evidence | Users | Migration still needed |
|---|---|---|---|---|
| cluster | Kronuz/consensus for the Raft half only (see the caveat) | `cluster/README.md:89-90` ("Durable consensus: ... Use consensus"); `cpp-libraries/AGENTS.md`, cluster entry ("The durable storage and consensus that grew here moved to completion, journal, consensus, and metrics"; "otherwise use `consensus`"); `cluster/AGENTS.md:69-71`. No PLAN decision. | None | Nothing: no repository pulls or includes it. |

cluster is a row at the owner's request (D73 says "likely"), and it is a partial supersession.
Its `cluster::Raft` is volatile (terms and votes live in memory) and `consensus` replaces it
wherever durability matters, which is every current consumer: Detent pins `consensus`, and its
`docs/status/post-w2.md` records the cluster pin as the one it did not move. Its `cluster::Bus`
(UDP-multicast typed frames scoped by a cluster token) and `LivenessTracker` have no successor
in any library; only Xapiand's discovery frames are wire-compatible with them, and Xapiand does
not pull the repository. The owner decides whether archiving cluster also retires the multicast
bus (see Proposed).

## Proposed

Nothing here has a decision or a README statement; the owner decides.

1. **cluster's multicast bus.** If archiving cluster should retire `cluster::Bus` and
   `LivenessTracker` too, it needs a stated successor (none exists) or a statement that
   multicast discovery is out of scope; until then cluster is superseded for Raft only. Reason
   to retire: no repository pulls it, and Xapiand's discovery does not use it. Reason to keep:
   it is the only multicast bus and the one wire-compatible with Xapiand's discovery frames.
2. **fantasyname** (`Kronuz/fantasyname`, a fork of skeeto/fantasyname in JavaScript, TypeScript,
   C++, Elisp and Perl, last pushed 2026-06-29). Its C++ implementation lives on in the family
   as `namegen`, whose AGENTS entry calls `fantasyname::fantasyname` an alias "for the fork's
   CMakeLists". No repository fetches `Kronuz/fantasyname` (the only hit is a comment in `namegen/CMakeLists.txt:16`). It is not in the
   cpp-libraries index, so it is outside D73's scope as written; archiving it would also freeze
   the non-C++ implementations.

## Already archived

`stash` and `scheduler`, archived 2026-12-08 by the owner's decision (D187(4), after
`docs/design/stash-fit.md`: stash wins no measured shape; the wheel is 4.5x to 5.5x faster).
Their successor is `Kronuz/wheel` (D70, D72; `wheel/README.md`: "The successor to stash and the
timer side of scheduler"). No build pins either: logger, Xapiand, prism, http-log and Detent left
them. The only remaining fetch is Detent's historical comparison harness,
`docs/design/async-drivers-bench/CMakeLists.txt:22` and `:41`; a pin on an archived repository
keeps resolving (D73).

`server` (libev prototype; `cpp-libraries/README.md:214`, AGENTS entry `### server`). Nothing
pulls `Kronuz/server`: the two hits are comments in `http/CMakeLists.txt:40` and
`Xapiand/CMakeLists.txt:1194`, both saying it is no longer used.

## Checked and judged current

Method: every library's README, plus the cpp-libraries README and AGENTS.md, searched for
"supersed", "successor", "deprecated", "replaced by", "archived", "retired" and "use ... instead".
The only hits are the rows above, `server`, and the sentences that name Elysian (prospect,
strata: successor of Xapiand, not of a library). No decision other than D70-D73 supersedes a library.

- Foundations: char-classify, static-string, strings, split, repr, escape, stringified,
  strict-stox, utype, math, endian, iterators, lazy.
- Compile time, hashing, identifiers, containers: constexpr-phf, ctrie, fst, termdict, hashes,
  crc32c, enum-reflection, uinteger_t, base-x, cuuid, md5, sha256, random, bloom-filter,
  fusefilter, lru-cache, generation-cache (wholesale invalidation, not a duplicate of lru-cache),
  btree, flat-map, persistent-map.
- Concurrency, time, OS: task, workpool, queue, atomic-shared-ptr, allocators, nanosleep, epoch,
  time-point, times, datetime, residency, io, fs, completion, system, wheel (work in progress; its
  first release lands with wheel-lib).
- Networking, serialization, storage: reactor, http, http-parser, http-log, radix-router,
  url-parser, compressors, varint, sortable, bitpack, docset, bkd, flume, storage, msgpack,
  journal, consensus, prism, pki.
- Domain: cartesian, htm, double-metaphone, soundex, string-similarity, namegen, unicode,
  snowball, analysis, boolean-parser, queryparser, automata (new 2026-11-10, no users yet),
  logger (current; it runs on the wheel), term-color, traceback,
  located-exception, errno-names, metrics.
- Search and storage engines: prospect, strata, strata-oracle.

Not in the family and not judged: `Kronuz/stacktraces` (Python, last pushed 2020), forks and
mirrors of other projects (fmt, xapian, cpython and similar), the dotfiles and editor-theme
repositories, and `Xapiand`, `Detent` and `agent-campaign` themselves.

## Reproduce the users lists

From `~/code/Kronuz`, per main checkout (skip `*-wt` and build directories); `git grep` reads
tracked files only:

```sh
git grep -n -I -E 'Kronuz/(stash|scheduler|cluster)([^A-Za-z0-9_-]|$)|include[ ]*[<"](stash|scheduler|debouncer|bus|raft|liveness)\.(h|hh)[>"]' \
  -- '*CMakeLists.txt' '*.cmake' '*dependencies.json' '*.h' '*.hh' '*.cc' '*.cpp'
git grep -n -I -E 'Kronuz/logger|logger::logger' -- '*CMakeLists.txt' '*.cmake' 'cmake/dependencies.json'
git grep -n -I -E 'Kronuz/(fantasyname|automata)' -- '*CMakeLists.txt' '*.cmake' '*dependencies.json'
```

The first grep finds, outside the three libraries themselves, only Detent's
`docs/design/async-drivers-bench/` harness (stash and scheduler, archived) and task's own
`scheduler.hh` (not Kronuz/scheduler). It finds no `Kronuz/cluster` user in any repository.
