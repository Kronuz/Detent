---
title: "Quick-start"
---

This guide installs Detent, starts a durable authority and a managed agent on
your own machine, publishes a knob and reads it from the shell. The authority
listens only on 127.0.0.1. **DON'T PANIC**, it takes a few minutes.

Run the commands in order, in one terminal. The next pages continue in the
same shell, with the same helpers and variables.

---

## Installing and Running

### Using Homebrew under macOS

```sh
brew install Kronuz/tap/detent
```

### Using the RPM under Linux

Each release attaches a portable RPM per architecture:

```sh
sudo dnf install ./detent-<version>-1.x86_64.rpm
```

### Building from Source

Without a package, build the programs from a clone and put them on your `PATH`:

```sh
git clone https://github.com/Kronuz/Detent.git
cd Detent
cmake -B build -DDETENT_BUILD_TESTS=OFF -DDETENT_BUILD_EXAMPLES=OFF -DDETENT_BUILD_BENCHMARKS=OFF
cmake --build build -j 4
export PATH="$PWD/build/src:$PATH"
```

The [Installation](/Detent/installation/) section covers compiler requirements,
build options and platform notes.

### The programs

Every route installs the three programs the guide runs: `detent-authority`, the
authority; `detent-agent`, the managed agent; and `detent`, the shell reader.
Ask each for its version:

```sh
detent-authority --version
detent-agent --version
detent --version
# detent-authority 1.0.0 (3f9a1c2)
# detent-agent 1.0.0 (3f9a1c2)
# detent 1.0.0 (3f9a1c2)
```

<!-- e2e:begin
stdout-matches: ^detent-authority \d+\.\d+\.\d+ \(
stdout-matches: ^detent-agent \d+\.\d+\.\d+ \(
stdout-matches: ^detent \d+\.\d+\.\d+ \(
e2e:end -->

The packages also install service units for systemd and launchd. The guide
starts nothing through them: it runs the daemons from your shell, in a scratch
directory.

---

## Certificates and Credentials

The agent verifies the authority's TLS certificate, so the authority needs one.
Make a throwaway CA, valid for one day, in `build/quickstart`, the directory the
guide works in. Its extensions come from `certs/ca.cnf` alone, never from the
system's OpenSSL configuration:

```sh
mkdir -p build/quickstart/certs && cd build/quickstart
printf '[req]\ndistinguished_name=dn\n[dn]\n[ca]\nbasicConstraints=critical,CA:TRUE\nkeyUsage=critical,keyCertSign,cRLSign\nsubjectKeyIdentifier=hash\n' > certs/ca.cnf
openssl req -x509 -config certs/ca.cnf -extensions ca -newkey rsa:2048 -nodes -sha256 -days 1 \
  -subj /CN=Detent-Quickstart-CA -keyout certs/ca.key -out certs/ca.pem
```

<!-- e2e:begin
stdout:
run: test -f certs/ca.pem && test -f certs/ca.key && test "$(basename "$PWD")" = quickstart
e2e:end -->

Then issue the authority's certificate: a key and request for `localhost`, signed
by the CA, with a `subjectAltName` naming `localhost`, the name the agent checks.
The authority refuses a key that others can read, so the last command locks it:

```sh
openssl req -new -newkey rsa:2048 -nodes -sha256 -subj /CN=localhost \
  -keyout certs/authority-key.pem -out certs/authority.csr
printf 'subjectAltName=DNS:localhost\nextendedKeyUsage=serverAuth,clientAuth\nauthorityKeyIdentifier=keyid\n' > certs/leaf.ext
openssl x509 -req -sha256 -days 1 -in certs/authority.csr -CA certs/ca.pem -CAkey certs/ca.key \
  -CAcreateserial -extfile certs/leaf.ext -out certs/authority.pem
chmod 600 certs/authority-key.pem
```

<!-- e2e:begin
stdout:
run: test -s certs/authority-key.pem && openssl verify -CAfile certs/ca.pem certs/authority.pem
e2e:end -->

Then pick an authority identity and two tokens: one for the publisher, one for
the agent. Identities are 32 hexadecimal characters; tokens are at least 32
characters:

```sh
CLUSTER=$(openssl rand -hex 16)
IDENTITY="\"cluster\":\"$CLUSTER\",\"group\":\"$(openssl rand -hex 16)\",\"epoch\":\"$(openssl rand -hex 16)\""
WRITER_TOKEN=$(openssl rand -hex 24)
READER_TOKEN=$(openssl rand -hex 24)
```

<!-- e2e:begin
stdout:
run: test ${#IDENTITY} -gt 90 && test ${#WRITER_TOKEN} -eq 48 && test ${#READER_TOKEN} -eq 48
e2e:end -->

:::hint[Development only]{.caution}
These certificates and tokens are for a local tutorial. A real deployment
issues its own; see [Security](/Detent/operations/security/).
:::

---

## Starting the Authority

```sh
cat > authority-secrets.json <<EOF
{
  "credentials": [
    { "token": "$WRITER_TOKEN", "producer": "writer",
      "namespaces": ["search", "checkout", "payments"] },
    { "token": "$READER_TOKEN", "producer": "agent", "principal": "agent-reader",
      "publish": false, "namespaces": ["search", "checkout", "payments"] }
  ]
}
EOF
cat > detent-authority.json <<EOF
{
  $IDENTITY,
  "directory": "authority-data",
  "publisher_tls": {
    "certificate": "certs/authority.pem", "key": "certs/authority-key.pem", "ca": "certs/ca.pem"
  },
  "secrets": "authority-secrets.json"
}
EOF
chmod 600 detent-authority.json authority-secrets.json
detent-authority --config detent-authority.json --runtime-dir run --daemonize
```

<!-- e2e:begin
stdout:
run: test -s run/detent-authority-8317.pid
e2e:end -->

With no `voters`, the authority is a single voter. It listens on 127.0.0.1
port 8317 and keeps its durable store in `authority-data`. The `writer`
credential publishes to the three namespaces; the `agent` credential reads them,
as principal `agent-reader`. The credentials sit in
`authority-secrets.json`, which the authority refuses unless it is private
([File Permissions](/Detent/reference/configuration/#file-permissions)).

---

## Publishing

Every request carries the writer's token and the authority identity. Define a
helper and open a publishing session. The helper prints each reply and fails
when the authority refuses the request:

```sh
api() {
  code=$(curl -sS -o reply.json -w '%{http_code}' --cacert certs/ca.pem \
    -H "Authorization: Bearer $WRITER_TOKEN" -H 'Content-Type: application/json' \
    --data "{$IDENTITY,$2}" "https://localhost:8317/$1") || return
  cat reply.json && echo && test "$code" -lt 400
}
api open '"expected_generation":0,"nonce":"00000000000000000000000000000001"'
```

<!-- e2e:begin
stdout-matches: ^\{"authority":\{.*\},"status":"applied","revision":0,"namespace_revision":0,"generation":1,"sequence":0\}$
e2e:end -->

`--daemonize` returns once the authority has a leader, so the open succeeds on
its first attempt. The reply looks like this, with the identity elided:

```text
{"authority":{...},"status":"applied","revision":0,"namespace_revision":0,"generation":1,"sequence":0}
```

The reply's `"generation":1` is this producer's session. Each transaction in it
carries the next `sequence` number. A second helper publishes one knob
definition per transaction, in the namespace before the colon:

```sh
sequence=0
publish() {
  sequence=$((sequence + 1))
  api transactions "\"generation\":1,\"sequence\":$sequence,\"namespace\":\"${1%%:*}\",\"operations\":[{\"key\":\"$1\",\"value\":$2}]"
}
```

<!-- e2e:begin
stdout:
run: test "$sequence" = 0 && type publish >/dev/null
e2e:end -->

---

## Starting the Agent

```sh
cat > managed.json <<EOF
{
  "cluster": "$CLUSTER",
  "namespaces": ["search", "checkout", "payments"],
  "token": "$READER_TOKEN",
  "ca": "certs/ca.pem"
}
EOF
chmod 600 managed.json
detent-agent --managed managed.json --generation-dir agent-state --runtime-dir run \
  --initialize-managed --daemonize
export DETENT_GENERATION_DIR="$PWD/agent-state"
```

<!-- e2e:begin
rewrite: "ca": "certs/ca.pem" => "ca": "certs/ca.pem", "port": 8317
run: detent-agent --status --generation-dir agent-state --runtime-dir run | grep -q '^running'
e2e:end -->

The agent connects to `localhost:8317` over TLS, checks the certificate against
`certs/ca.pem`, and publishes immutable generations in `agent-state`.
`--initialize-managed` creates that store on the first start; later starts
leave it out. `detent get` reads the newest generation from
`DETENT_GENERATION_DIR` and never opens `managed.json`.

---

## Reading

Publish an integer knob and read it:

```sh
publish search:max_results '{"default":25}'
sleep 1
detent get search:max_results
# 25
```

<!-- e2e:begin
stdout-matches: "status":"applied","revision":1,"namespace_revision":1,"generation":1,"sequence":1\}$
stdout-matches: ^25$
e2e:end -->

Each transaction replies with its outcome and the authority's new revision:

```text
{"authority":{...},"status":"applied","revision":1,"namespace_revision":1,"generation":1,"sequence":1}
```

Now change the value without restarting anything:

```sh
publish search:max_results '{"default":100}'
sleep 1
detent get search:max_results
# 100
```

<!-- e2e:begin
stdout-matches: "status":"applied","revision":2,"namespace_revision":2,"generation":1,"sequence":2\}$
stdout-matches: ^100$
e2e:end -->

`sleep 1` gives the agent time to deliver the update. Your applications see it
the same way: the next read after the update lands returns the new value, with
no restart and no redeploy.

---

The next pages walk through each idea in turn, in the same shell and directory:

1. [Basic Concepts](/Detent/basics/): knobs, snapshots, versions and fallbacks.
2. [Settings and Flags](/Detent/settings-and-flags/): numeric settings and on/off switches.
3. [Gradual Rollouts](/Detent/rollouts/): percentage ramps with stable buckets.
4. [Group Overrides](/Detent/group-overrides/): forcing or ramping specific groups.
5. [Next Steps](/Detent/next/): stopping the daemons, and where to go from here.
