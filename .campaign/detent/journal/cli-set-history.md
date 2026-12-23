# cli-set: journal history

Doing entries trimmed from the journal, oldest first.

- Rounds 1-2, fix rounds 1-2: `detent set` in detent-agent (D252), F1-F4, N1-N8, the bound (D253)
  (cli-set:5dcee0be through cli-set:9b16d641; their tables in git at cli-set:9b16d641's journal).

- Fix round 4. Invariant: every refused request is answered by /result, on every platform, at
  every body size: a body over request_bytes gets its 413 read, /result's out_of_order clears it
  (`refused`, naming request_bytes), and the next set publishes; never kept at exit 75.

- Sites (the class sweep table below): each body size class against the cap, the resend, the
  producer's own bound, the stand-in's lingering close, /result's branches, plain vs TLS, each
  platform CI runs.

