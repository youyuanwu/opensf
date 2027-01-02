# Replacing OpenSF crypto and certificate handling with SSC modules

**Status: Linux SHA-256 and HMAC-SHA512 use SSC.** The [root build](../../CMakeLists.txt)
adds the pinned [SSC submodule](../../third_party/ssc) on both platforms.
[LinuxCryptUtil](../../src/prod/src/Common/CryptoUtility.Linux.cpp) imports
`ssc.crypto` for `ComputeHash` and `ComputeHmac` using SSC's platform default.
The [OpenSsl tests](../../opensf/tests/common/OpenSsl.Test.cpp) check both
against known answers. The [certificate policy module](../../opensf/modules/common/certificates.cppm)
supports read-only discovery, in-memory selection and explicit identity
loading on Windows and Linux.
Linux compatibility tests compare these reads with legacy Common. The
[credential module](../../opensf/modules/transport/credentials.cppm) prepares
and rotates native bindings. [TLS sessions](../../opensf/modules/transport/tls.cppm)
exchange records in memory on both platforms. [Certificate admission](#fabric-thumbprint-admission)
supports explicit leaf thumbprints. Linux [TCP loopback](#live-integration-checks)
now exercises SSC and legacy endpoints. Existing callers still use legacy TLS
unless they explicitly opt in.

## Decision: separate certificate policy, credentials, TLS and sockets

Build transport credentials as an independent C++23 module backed by SSC,
not as another layer inside [SecurityCredentials](../../src/prod/src/Transport/SecurityCredentials.cpp).
**Many connections can share a credential generation. Each connection owns
one TLS session.** Neither needs to own a socket. Keep the shared Asio
[TCP connection](../../src/prod/src/Transport/TcpConnection.cpp), including
DNS, I/O, queues and framing. Replace the TLS implementation behind the
existing Fabric negotiation protocol, not the socket layer.

```text
Transport connection (target integration)
    |-- opensf.transport.authorization        Fabric certificate callback
    |-- opensf.transport.tls                  one session per connection
    |       |-- opensf.transport.credentials  retained generation per role
    |       |       |-- opensf.common.certificates --> ssc.x509
    |       |       `-- ssc.tls + native binding
    |       `-- SSC verification context + native TLS record operations
    `-- existing Asio TCP                     socket lifetime and I/O
```

| Owner | Responsibility |
| --- | --- |
| SSC | Parse certificates, access stores and keys, prepare native bindings, evaluate chains and report peer-validation evidence. Keep general-purpose provider capabilities here. |
| `opensf.common.certificates` | Resolve Fabric store and file conventions, match selectors, order public results and load identities separately from discovery. No TLS roles or credential fallback. |
| `opensf.transport.credentials` | Acquire usable identities per role, apply Fabric primary/secondary policy, publish immutable generations and report refresh results. No connections, timers or socket handles. |
| `opensf.transport.tls` | Drive one handshake and record stream, apply the connection's certificate decision and return evidence. No store scans, socket calls or role assignment. |
| `opensf.transport.authorization` | Evaluate admission and admin certificate rules against SSC evidence. No socket access, claims or role assignment. |
| Existing Transport | Own connections, byte queues, scheduling, health reports, Fabric framing, claims and role authorization. |
| Legacy compatibility code | Translate existing Fabric settings, errors and ownership conventions at the boundary. The new modules must not depend on legacy Common or Transport. |

For example, a caller that already has a certificate reads `not_after()`
directly from SSC. A caller that needs the first certificate matching a
Fabric store and selector asks the policy module. A listener needs a
**usable server credential**, not simply the first public match. Do not
recreate the `CryptoUtility` overloads or expose native handles to callers.

### Public C++ contract

- Import `std` and `ssc.x509`. Accept an explicit `ssc::provider_context`
  and typed inputs such as the store location, configured directory and
  selector. Use SSC's default context at the Transport boundary (OpenSSL on
  Linux, CNG for native Windows identities) and its default overloads for
  standalone operations. Never retry a failed operation with another provider.
- Use SSC values directly, including `ssc::x509::certificate`,
  `ssc::x509::certificate_collection` and `ssc::crypto::private_key`.
  Keep selection results owned, not views into a temporary store snapshot.
  Expose neither `X509*` nor Windows SDK handles.
- Use `std::expected` for fallible operations. Preserve `ssc::result<T>`
  where SSC errors suffice; distinguish Fabric policy errors from provider
  failures when both are possible. An empty successful search is not an
  unreadable store. Translate to `Common::ErrorCode` only at legacy entry
  points, including `CertificateNotFound` for a lookup with no matches.
- Keep legacy Common headers, `SecurityConfig` singletons, tracing and
  platform SDK headers out of the module interface. Callers report the
  operation, error category, source and native code without logging secrets.
  Do not expose SSC types through public Fabric headers, COM or the wire.

See SSC's [OpenSF compatibility notes](../../third_party/ssc/docs/design/opensf.md)
and [API parity table](../../third_party/ssc/docs/design/api-parity.md) before
replacing a provider operation.

### Search errors follow .NET by filter

Use [.NET 11 collection search](https://github.com/dotnet/runtime/blob/v11.0.1/src/libraries/System.Security.Cryptography/src/System/Security/Cryptography/X509Certificates/ManagedCertificateFinder.cs#L336)
as the reference for error handling, not for changing which names match.
The module uses [SSC's search results](../../third_party/ssc/docs/design/stores.md#search-is-not-selection)
directly, without a second best-effort search or a blanket catch-and-skip
loop. The existing Fabric entry points remain unchanged until migrated.

| Lookup | Expected outcome |
| --- | --- |
| Exact common name | A candidate whose subject cannot be decoded is a non-match. Continue to later candidates. Do not adopt .NET's substring matching or allow an empty selector. |
| Thumbprint | After Fabric text normalization, malformed hex is an error. Well-formed bytes or hex of the wrong digest length match nothing. Never accept a prefix or infer the algorithm from the length. |
| DNS SAN | Match a literal DNS entry, not a wildcard or CN fallback. A missing extension is a non-match; a malformed one fails the search. This is an SSC-specific filter, not .NET's subject-name search. |
| Other errors | Propagate invalid selectors, provider errors, limits and store failures. Do not return partial results or translate them to `CertificateNotFound`. |

This distinction applies only to discovery. It must not change certificate
validation, trust or peer authorization. Test the malformed-subject case
with a later valid match, and a malformed SAN with an earlier valid match.

## Build and module dependencies

[opensf/CMakeLists.txt](../../opensf/CMakeLists.txt) registers the module.
The [shared test list](../../opensf/tests/CMakeLists.txt) registers its test
before the Windows early return. Keep implementation units with the module's own target,
not in `objects_Common`. The module must build without linking Common,
Transport or the Fabric SDK. It is distinct from
[opensf.win32.certificates](../../opensf/modules/win32/certificates.cppm),
which describes SDK records and constants.

The [shared discovery code](../../opensf/common/CertificateDiscovery.cpp)
handles explicit files, store-name comparisons and filesystem errors.
As in [opensf.os](../../opensf/os/CMakeLists.txt), CMake selects one backend.
The [Windows backend](../../opensf/common/windows/CertificateDiscovery.cpp)
uses SSC stores. The [POSIX backend](../../opensf/common/posix/CertificateDiscovery.cpp)
privately imports `opensf.os.file` for bounded reads on Linux.

Link policy consumers to `opensf::common_certificates_module`. For direct
provider operations, import only the SSC component needed by that caller:

| Import | CMake dependency | OpenSF use |
| --- | --- | --- |
| `ssc.core` | `ssc::core_modules` | Random bytes, secure buffers and error information |
| `ssc.crypto` | `ssc::crypto_modules` | Provider selection, hashes, HMAC and key operations |
| `ssc.x509` | `ssc::x509_modules` | Certificates, keys, stores, searches and chain evidence |
| `ssc.cms` | `ssc::cms_modules` | Compatible encrypted and signed messages |
| `ssc.tls` | `ssc::tls_modules` | Credential snapshots, selection and validation policy inputs |
| `ssc.tls.openssl` / `ssc.tls.schannel` | `ssc::tls_openssl_modules` / `ssc::tls_schannel_modules` | Private to the platform implementations of credentials and TLS |

Before adding SSC, the root build enables `SSC_ENABLE_TLS_OPENSSL` on Linux
or `SSC_ENABLE_TLS_SCHANNEL` on Windows. Neither changes the live TCP path.
`SSC_BUILD_TESTS` is independent of OpenSF's `BUILD_TESTING`.

Link `opensf::transport_credentials_module` and import
`opensf.transport.credentials`. Session consumers link
`opensf::transport_tls_module` and import `opensf.transport.tls`.
For Fabric admission, link `opensf::transport_authorization_module` and
import `opensf.transport.authorization` independently of the session.
[CMake](../../opensf/CMakeLists.txt) selects the native adapter for the
[internal binding module](../../opensf/modules/transport/binding.cppm) and a
private `:records` partition for [OpenSSL](../../opensf/transport/posix/Records.cppm)
or [Schannel](../../opensf/transport/windows/Records.cppm). Neither the
[credential](../../opensf/transport/Credentials.cpp) nor the
[session](../../opensf/transport/Tls.cpp) API exposes `SSL_CTX` or SSPI handles.

In the [Common build](../../src/prod/src/Common/lib/CMakeLists.txt),
the object target compiles the importer, but the static library is assembled
from `$<TARGET_OBJECTS:...>`. Give the former the module dependency and the
latter the implementation dependency for the final link:

```cmake
target_link_libraries(objects_Common PRIVATE ssc::crypto_modules)
target_link_libraries(${lib_Common} PRIVATE ssc::crypto)
```

Use the same toolchain, C++ runtime and `wchar_t` width as the caller.
Do not reuse standalone SSC module binaries. Follow the same object/library
split in [Transport](../../src/prod/src/Transport/lib/CMakeLists.txt).

## Read-only discovery

`discover_store(provider, name, options)` and `discover_path(provider, path)`
return `ssc::result<ssc::x509::certificate_collection>`. Each call reads a
fresh snapshot. Pass that collection to the in-memory selector. No source
is created, no private key is acquired and no trust settings are changed.

| Source | Windows (CNG) | Linux (OpenSSL) |
| --- | --- | --- |
| Named store | `My`, `Root` and `CA` open existing SSC system stores read-only. `store_options::location` selects `local_machine` (default) or `current_user`. | `My` requires `local_machine` and an explicit `store_options::x509_folder` from the caller. Other store names are unsupported. |
| Explicit file | One PEM or DER certificate via SSC, regardless of suffix. | Same. |
| Explicit directory | [SSC directory rules](../../third_party/ssc/docs/design/stores.md#directory-stores): direct children only, all certificates in a PEM bundle, duplicate DER removed. | The same recursive scan as `My`, with the default `.crt` and `.pem` suffixes. |

Named store names are ASCII case-insensitive; the empty name means `My`.
Pass paths to `discover_path`, not as store names. On Linux the `My` scan
reads files with `store_options::certificate_extension` (default `.crt`)
first, then `.pem`, in lexical path order within each group. It does not
descend through directory symlinks. Use directories and file links controlled
by trusted writers. Each candidate contributes one DER certificate or the
first PEM certificate, preserving duplicate entries across files. File
contents are read into a bounded secure buffer; trailing chain and key blocks
are not imported. Linux directory results loaded from memory do not retain
`source_path()`. Do not use them to infer a key location.

**Discovery is strict.** A missing store, permission failure, exceeded limit
or malformed candidate fails the snapshot, even after valid matches. An
empty readable directory succeeds with an empty collection. This differs
from the legacy Linux loader, which can silently skip a bad neighbor. It
does not change the per-filter handling of already loaded certificates.

## In-memory selection

```cpp
import std;
import ssc.x509;
import opensf.common.certificates;

namespace certs = opensf::common::certificates;

// provider and snapshot belong to the same backend.
auto matches = certs::find_all(provider, snapshot, ssc::x509::by_common_name{"node.example.test"});
auto first = certs::find_first(provider, snapshot, ssc::x509::by_dns_san{"api.example.test"});
```

`find_all` returns `ssc::result<ssc::x509::certificate_collection>`.
Matches are ordered by descending expiration, then descending input index,
as in [Common's reverse multimap traversal](../../src/prod/src/Common/CryptoUtility.cpp).
This retains duplicates and ties. `find_first` returns an owned optional
certificate in an SSC result. No match produces an empty collection or
`std::nullopt`, not an error. Neither operation modifies the input, filters
expired certificates, acquires keys, installs certificates or evaluates trust.

Use `ssc::x509::by_subject` for the exact encoded distinguished name,
`ssc::x509::by_fingerprint` for an explicit SHA-2 digest, or
`certs::by_legacy_sha1_thumbprint` for hex with optional whitespace between
octets. Keep the Fabric `?true` chain-verification setting outside the selector.

The [portable suite](../../opensf/tests/common/Certificates.Test.cpp) creates
disposable PEM and DER fixtures in memory and isolated temporary directories.
Run it with `linux-dev` (OpenSSL)
or substitute `windows-ktl` (CNG):

```sh
cmake --preset linux-dev
cmake --build --preset linux-dev --target OpenSF.Certificates.Test
ctest --preset linux-dev -R '^OpenSF\.Certificates\.Test$'
```

## Linux compatibility checks

The [compatibility cases](../../opensf/tests/common/Certificates.Compatibility.Linux.Test.cpp)
run in `Common.Test`, not the portable suite. They pass the same isolated
PEM files to [CryptoUtility](../../src/prod/src/Common/CryptoUtility.cpp)
and SSC-backed discovery. They compare single and multiple results for
subject, CN, DNS SAN and thumbprint queries, including a nested bundle and
an expired renewal. Compare DER and SHA-1 bytes exactly. For UTC expiration,
allow for the legacy reader adding a whole-second OpenSSL interval to a
separately sampled clock.

Both paths accept compact thumbprints and hex octets separated by spaces.
The new selector also accepts partial spacing between octets, whereas the
[legacy parser](../../src/prod/src/Common/Thumbprint.cpp) treats each
space-delimited token as a single byte. A successful lookup with no matches
gives an empty collection rather than Fabric's `CertificateNotFound`. A
malformed neighbor fails discovery rather than silently dropping that file.

Run the cases by their exact names from the Common test directory:

```sh
cmake --build --preset linux-dev --target Common.Test
cd out/build/linux-dev/src/prod/src/Common/test
../../../../../test/Common.Test CertificateCompatibility/SelectorsAndRenewals
../../../../../test/Common.Test CertificateCompatibility/NoMatchAndMalformedNeighbor
```

## Transport implementation plan

Each phase has a testable outcome. Phase 8 is the first to change which
implementation serves live traffic. Do not rewrite metadata extraction inside the old
`AcquireSsl` path, or route the migration through FileStoreService accounts.

| Phase | Deliverable | Required evidence |
| --- | --- | --- |
| 1. Discovery and selection (implemented) | Public store snapshots and ordered matches. | Portable tests on both platforms and the Linux comparisons above. |
| 2. Identity loading (implemented) | Resolve a selected public certificate to a key-bearing SSC identity without changing discovery. | Correct key succeeds; missing, inaccessible, mismatched or replaced material fails. No implicit persistence, key export or trust changes. |
| 3. Credentials (implemented) | Prepare role-specific bindings and select primary and secondary credentials. | Test both roles, validity boundaries, equal expiries, unusable renewals and fallback with a fixed clock. No socket required. |
| 4. Rotation and health (implemented) | Publish replacements for new connections; return status and diagnostics to the caller. | Test unchanged, replaced, failed, expired and withdrawn generations while an earlier generation remains in use. |
| 5. TLS sessions (implemented) | Exchange handshake and record bytes entirely in memory. | Test server authentication and mutual TLS, rejected peers, fragmented input, pending output, application data and clean shutdown on both backends. |
| 6. Certificate admission (initial subset implemented) | Apply Fabric thumbprints, paired name/issuer rules and Linux implicit peer trust in the SSC callback. | Reject wrong pins, mismatched name/issuer pairs, missing certificates, incomplete checks and disallowed chain failures. Preserve observed errors for accepted peers. |
| 7. Transport adapter (implemented on Linux) | `SecurityContextSsc` bridges Fabric negotiation bodies, complete frames and receive queues to the serialized SSC session. | Preserve legacy TCP and lease framing, ownership, byte counts and final-token ordering. Stress short writes, backpressure and cancellation before broader activation. |
| 8. Gated activation (Linux opt-in implemented) | Mutual X.509 with certificate client roles and frame encryption in TCP and native TCP service communication. Reuse Transport's existing refresh and health scheduling. | [Live checks](#live-integration-checks) cover all four TCP pairings, user/admin roles, certificate renewal across connections and a service request/reply. |
| 9. Coverage and retirement | Extend policy coverage and remove only migrated SSL paths. | Compare names paired with issuers, implicit peers, revocation, admin checks, claims and renewal. Prove upgrade and rollback compatibility. Windows Negotiate is out of scope. |

### Identity loading

`find_identity_candidates(provider, filter, options)` takes a fresh, strict
`My` snapshot and returns an owned vector of `identity_candidate` values
in `find_all` order. Each holds the selected `leaf` and, for Linux, its
absolute `certificate_path`. No key is opened during selection. An empty
vector means no match. Load each candidate separately so a failed renewal
does not hide another usable identity.

`load_identity(provider, candidate[, key_path])` returns an owned
`ssc::x509::certificate` or an SSC error. It does not establish trust,
check expiration, prepare TLS bindings or modify stores.

- **Linux:** the scan pairs leaves with paths by input index, even for
  identical DER. By default SSC reads one certificate and one unencrypted
  key from a combined PEM. For separate PEM files, pass the key path
  explicitly. SSC checks the key against the reloaded leaf; a different
  leaf with a valid key still fails the selected DER check (`invalid_state`).
  Missing and inaccessible files report `store_not_found` and `access_denied`;
  a different key of the same type reports `key_mismatch`. Extra certificates
  in the PEM are not supported by this loader.
- **No implicit sidecars:** legacy [ReadPrivateKey](../../src/prod/src/Common/CryptoUtility.Linux.cpp)
  computes a same-stem path but retries the certificate path, then tries a
  thumbprint-named key. The new loader does not probe either convention or
  search a profile directory. Pass a known `.prv` path explicitly.
- **Windows:** SSC checks private-key acquisition on the selected certificate
  and returns the original store association, not a copy rebuilt from DER.
  File paths are unsupported. A usable signing key does not prove Schannel
  eligibility: the binding still needs a supported named KSP key and any
  required intermediates on the offline Windows path. Never persist ephemeral
  keys or install issuers implicitly. Legacy CSP keys remain unsupported.

The [Linux tests](../../opensf/tests/common/Certificates.Linux.Test.cpp) use
disposable PEM files. The [Windows tests](../../opensf/tests/common/Certificates.Windows.Test.cpp)
use an isolated SSC memory store; they do not test Schannel preparation.

### Credential acquisition and publication

`acquire(provider, settings, usage, at)` prepares **one role** at a fixed
UTC second. Each source is a `store_query` (selector and optional explicit
key path) against the configured `My` store, or an already selected SSC
collection. Additional certificates supply issuer candidates, not peer trust.
The result contains `usable` credentials and `errors`, both indexed by
primary or secondary source and the original position within its ordered
matches or supplied collection. An empty `usable` list cannot start TLS.

Out-of-window leaves are skipped before key access. A failed key load or
native acquisition remains a candidate error; discovery or selection
failure fails the call. Each usable entry retains the identity, its expiry
and legacy SHA-1 identifier, and an opaque shared binding that owns the
prepared chain. No handshake state is shared.

Within each source SSC sorts equal expiries by ascending SHA-256, not the
reverse input order of public discovery. Legacy `SecurityCredentialsLess`
compares expiration only. When merging, primary precedes secondary on ties,
including duplicate certificates. Fallback is per role: success for a
client does not satisfy a server request.

The [credential suite](../../opensf/tests/common/Credentials.Test.cpp) runs
without a listener. [Linux](../../opensf/tests/common/Credentials.Linux.Test.cpp)
also exercises actual store queries. [Windows](../../opensf/tests/common/Credentials.Windows.Test.cpp)
rejects ephemeral keys by default. Run `OpenSF.Credentials.Test.exe --windows-keys`
explicitly to exercise successful Schannel acquisition: it creates a disposable
CurrentUser KSP key, deletes it and checks removal without installing a certificate.

### Rotation and health

Construct `rotation(provider, required_roles::both)` for a transport that
needs client and server identities, or request just `client` or `server`.
The optional clock returns UTC seconds and must support concurrent reads.
The rotation starts empty. It owns no watcher, timer or worker thread.

- `refresh(config)` reads each needed source once for the requested roles.
  Keep a usable primary unless `use_secondary_if_newer` requests a merge.
  Otherwise try the secondary only for roles lacking a usable primary.
  SSC's [selector](../../third_party/ssc/include/ssc/tls.hpp) prepares the
  full ordered sets, unlike its [first-usable provider](../../third_party/ssc/docs/design/tls.md#explicit-refresh).
  Refreshes and withdrawals are serialized. Store reads, key loading and
  native preparation do not hold the reader lock.
- Recheck validity after preparation. A scan error or missing required role
  fails the refresh and preserves the entire previous generation. If no
  candidate succeeded, return the first candidate error or `store_errc::not_found`
  for no eligible matches. Empty input is not withdrawal.
- **Every successful refresh publishes fresh bindings** for all required
  roles together. `refresh_result::active` captures that immutable generation,
  including indexed candidate errors. `identities_changed` compares ordered
  leaf DER for both roles, including duplicates. It is true on first publication.
  It does not compare source paths, named key containers, issuers or system
  trust. Those can change without changing the leaves, so a false flag is
  not permission to keep using old bindings for new connections.
- Call `current(role)` for each new handshake, not a cached refresh result.
  It returns a shared reference to the preferred credential that retains
  its whole generation through native teardown. It rejects absent, withdrawn
  and out-of-window credentials (`NotBefore <= now < NotAfter`).
  `withdraw()` clears both roles without deleting keys, revoking existing
  connections or preventing a later successful refresh.
- `health(role, safety_margin)` reports the preferred thumbprint, expiry
  and `healthy`, `expiring`, `expired` or `not_yet_valid` status. The warning
  includes the exact margin boundary. No active role returns `not_found`.
  Report refresh errors separately: a previous credential may still be healthy.

The existing [certificate monitor](../../src/prod/src/Transport/TcpDatagramTransport.cpp)
schedules refresh and [TransportSecurity](../../src/prod/src/Transport/TransportSecurity.cpp)
applies health-report intervals. Compare partial-role fallback and equal-expiry
ordering with [legacy acquisition](../../src/prod/src/Transport/SecurityCredentials.cpp)
before enabling a configuration. Refresh issuer restrictions separately;
a configured rule with no matching issuers must not become unrestricted.

### TLS session and socket boundary

Call `session::create(rotation, options)` once per connection. Pass SSC
client options with a target host, or server options indicating whether to
request a client certificate. Both endpoints require a local credential;
one-way authentication does not select anonymous client credentials.
The move-only session takes `current(role)`, creates its own
[SSC verification context](../../third_party/ssc/docs/design/native-interop.md)
and retains that generation until after context teardown. Serialize calls
on each session. The client starts with a pending handshake token.

For policy that depends on the local identity, use
`session::create(rotation, role, make_options)`. The factory receives the
certificate from the same retained credential used by the native binding.
It must return options for that role. Never look up a second credential
inside the callback: rotation can publish a new generation at any time.

1. Drain `pending_output()` before supplying more bytes. Keep the borrowed
   view only until the next mutation. After a partial write, acknowledge
   exactly the written prefix with `consume_output(count)`. Drain the final
   handshake or shutdown token even when `status()` is `open` or `closed`.
2. `receive(encrypted)` buffers fragments of one TLS record (five-byte
   header and at most 18,432 payload bytes). Advance only by `consumed`;
   retry any following records. Empty `plaintext` can mean a partial record,
   handshake progress or a TLS 1.3 ticket. Until output drains, both
   `receive` and `send` report zero consumption. Otherwise a handshaking
   session with no output needs more input.
3. Only `open` permits `send(plaintext)`. Advance by the returned byte
   count, at most 16 KiB, and drain the encrypted record. Opening requires
   **both** native handshake success and an accepted SSC decision. `peer()`
   retains the certificate, chain, stage outcomes, observed errors and all
   matched target indices, including exceptions accepted by a callback.
   Negotiation or record failure is terminal. A rejected peer can still
   have validation evidence; do not deliver data or retry the session.
4. After draining application output, `shutdown()` initiates `close_notify`.
   Keep receiving while `closing`. Receiving the peer alert closes the
   session and queues a reply if needed. A bare socket EOF is not a TLS
   close notification.

The [in-memory tests](../../opensf/tests/common/Tls.Test.cpp) run in
`OpenSF.Credentials.Test` (use `--windows-keys` on Windows). They exercise
distinct client and server leaves, one-way and mutual authentication,
fragmentation, coalesced records, withdrawal during a connection, rejected
names, callback evidence, damaged records and clean shutdown.

### Fabric thumbprint admission

The [authorization module](../../opensf/modules/transport/authorization.cppm)
returns an owned SSC `remote_certificate_validation_callback` from
`pin_thumbprints(pins)`. Supply a nonempty list of exact 20-byte legacy
SHA-1 leaf identifiers, each with its own `require_chain` flag. Conflicting
rules for one leaf and malformed pins are configuration errors. A provider
error propagates; a policy denial returns `false`.

This is **thumbprint-only** authentication. In the Linux
[legacy verifier](../../src/prod/src/Common/CryptoUtility.Linux.cpp) a
thumbprint match precedes name matching. The pin identifies the peer, not
the TCP hostname. SSC still checks the target and records any mismatch.
Do not use this callback when hostname matching is also required.

- Translate [Fabric thumbprint metadata](../../src/prod/src/Common/Thumbprint.cpp)
  explicitly: `?true` requires a trusted path; an unsuffixed pin does not.
  The typed API defaults to requiring trust. Even a trusted path must match a pin.
- With `require_chain = false`, the only supported path exception is
  `untrusted_root` alone, as for a pinned self-signed loopback leaf.
  Unlike legacy Linux, partial chains and CRL-offline exceptions are not
  supported. Never drop a configured check when selecting a backend.
- Require a presented certificate, the matching path leaf and successful
  purpose validation. Reject incomplete validation, failed requested
  revocation checks and any other chain error. The callback decides admission
  without changing SSC's chain trust, errors or matched target indices.

### Fabric name and issuer admission

Use `certificate_policy::create(pins, names)` for `RemoteX509Names`.
Each `name_rule` pairs a literal name with zero or more SHA-1 issuer
thumbprints. A leaf pin is an **alternative**, not an additional restriction:
a matching leaf uses its own chain requirement. Otherwise a name always
requires a trusted, clean path. An empty issuer list permits any trusted
issuer for that name. Compare a configured issuer against the immediate
issuer in SSC's verified path. Unlike the legacy Linux peer-bundle lookup,
a one-element path has no distinct issuer: its leaf cannot satisfy an
issuer pin. A pin on another name cannot satisfy this rule either.

- **Outbound:** `client_options(host)` keeps the socket target for SNI.
  SSC checks configured DNS names as additional targets. Only their indices
  count for name admission, not index zero. Check all matches, not just the
  first. Keep the returned target list and callback together.
- **Inbound:** `server_options()` requires a client certificate. As in
  [legacy Linux](../../src/prod/src/Common/CryptoUtility.Linux.cpp), a
  client-auth EKU without server-auth selects exact, case-insensitive
  matching of the first subject CN. Dual-purpose and absent EKUs use
  hostname matching, including DNS SAN precedence over CN. The SSC purpose
  check still applies in both directions.
- The initial subset accepts printable ASCII literals without surrounding
  spaces or `*`. Only DNS-style labels (letters, digits and internal hyphens)
  with a nonnumeric final label not starting with `0x` are used as hostnames.
  Other literals such as `Fabric Client` are CN-only. This does not enable
  IP SAN rules or directly supplied legacy issuer public keys.

### Linux issuer-store refresh

`RemoteCertIssuers` restricts **all** configured remote names to a shared
set of issuer keys. Use absolute directory paths and a literal issuer
common name, or an empty selector for all certificates in that directory.
Full X.500 selectors, named stores and configurations mixing issuer stores
with per-name issuer thumbprints are unsupported. Explicit remote leaf pins
remain an independent admission path.

The [SSC provider](../../src/prod/src/Transport/SecurityContextSsc.cpp) reads
each directory once per scan using strict `LocalMachine` discovery, applies
the configured CN filters and unions SHA-256 fingerprints of the selected
certificates' SubjectPublicKeyInfo. It does not rely on the legacy key
cache populated by `SecuritySettings::FromConfiguration`. Unlike legacy
Linux key-bit comparisons, SPKI includes the algorithm and parameters.
These keys restrict the immediate issuer in an already trusted path. They
do not add roots or supply missing intermediates. Reissuing an issuer
certificate with the same SPKI preserves its match.

- Initial scan errors fail setup. Later read, decode or key extraction
  failures are logged and retain the complete previous restriction.
- A successful scan with **no matching keys** publishes an empty restriction:
  no name can pass. It is not equivalent to having no issuer-store policy.
- The existing TCP certificate monitor refreshes issuer keys separately
  from local credentials, without calling legacy `SetSecurity`. Each new
  context captures one immutable policy; no callback reads a store. Existing
  connections are not revoked. `SscIssuerScanCount()` counts completed
  periodic scans, including failed attempts, not just changes.

### Linux implicit peer trust

`SecuritySettings::EnablePeerToPeerMode()` enables the peer-mode protocol
and permits an empty explicit allowlist. The [Linux SSC adapter](../../src/prod/src/Transport/SecurityContextSsc.cpp)
checks `Security/ImplicitPeerTrustEnabled` at certificate validation time.
If enabled, a matching key is an **alternative** to explicit leaf pins and
name rules, evaluated first as in [legacy Linux](../../src/prod/src/Transport/SecurityContextSsl.cpp).
When disabled or when keys differ, only the explicit rules can admit the
peer. Without peer mode, a matching key grants nothing.

Compare the remote leaf with the credential selected for the session's
role, never all installed credentials or an inactive secondary. The
[authorization module](../../opensf/modules/transport/authorization.cppm)
uses SSC's `encoded_key_value()` to compare nonempty `subjectPublicKey`
BIT STRING payloads without decoding certificates again in Transport.
Unlike issuer-store SPKI pins, this excludes the algorithm and parameters. A certificate
renewal reusing the key can match despite a different leaf thumbprint.
The peer still needs a matching path leaf, valid purpose, completed checks
and either a clean trusted path or isolated `untrusted_root`. The broader
legacy partial-chain exceptions are not supported. Peer mode does not
enable claims or admin-role policy.

### Linux certificate client roles

Call the X.509 overload of `SecuritySettings::EnableAdminRole` before
`SetSscSecurity`. [SecuritySettings](../../src/prod/src/ServiceModel/transport/SecuritySettings.cpp)
adds the admin pins and names to the remote allowlist but retains the
separate admin rules. An empty admin list enables roles without granting
any client admin access. Peer mode cannot be combined with client roles:
Fabric peers receive `RoleMask::All` by default.

1. SSC must first accept the client under the ordinary admission policy.
   A failed handshake never reaches role assignment or message dispatch.
2. For an inbound connection, [Transport](../../src/prod/src/Transport/SecurityContextSsc.cpp)
   evaluates the admin rules against that same leaf, path and validation
   evidence, without building another chain. Admin pins use their own
   `?true` flags. Admin names require trust and their own matching issuer.
   Issuer-store refresh publishes both policies together for new connections.
3. A match promotes the default `User` to `Admin`; a non-match leaves
   `User` in place. Evaluation errors fail authorization. The existing
   connection acknowledgement and `Message::IsInRole` carry the decision.
   A role header cannot promote a user. This does not implement resource
   ACL checks, claims or a new wire protocol.

### Linux FabricClient

Opt in **per native client** by passing `true` as the final argument of
the address-vector [factory](../../src/prod/src/client/ClientFactory.cpp)
overload. Configure the client identity and gateway allowlist through
`IClientSettings` before starting any operation:

```cpp
Common::ErrorCode OpenSscClient(
    std::vector<std::wstring> addresses,
    Transport::SecuritySettings security,
    Api::IClientFactoryPtr & result)
{
    Api::IClientFactoryPtr factory;
    auto error = Client::ClientFactory::CreateClientFactory(std::move(addresses), factory, true);
    if (!error.IsSuccess()) return error;
    Api::IClientSettingsPtr settings;
    error = factory->CreateSettingsClient(settings);
    if (!error.IsSuccess()) return error;
    error = settings->SetSecurity(std::move(security));
    if (!error.IsSuccess()) return error;
    result = std::move(factory);
    return Common::ErrorCodeValue::Success;
}
```

The [TCP client](../../src/prod/src/client/ClientServerTransport/ClientServerTcpTransport.cpp)
requires a successful SSC configuration before opening. Otherwise it fails
with `InvalidCredentials` before sending a gateway ping. Omitting the flag
keeps the legacy default for the native address-vector overload.

For address-based COM clients, `FabricCreateClient`, `FabricCreateClient2`
and `FabricCreateClient3` read `OPENSF_FABRIC_CLIENT_USE_SSC_TLS` on **each
creation**. `true` or `1` selects SSC; unset, `false` or `0` selects legacy
TLS. Boolean words are case-insensitive. Other values fail creation with
`InvalidConfiguration`. Changes do not affect existing clients, including
when they receive new credentials. Explicit native factory choices, local
factories, pass-through and borrowed transports are unaffected.

Set `IFabricClientSettings::SetSecurityCredentials` before the first
operation. The [sfctl example](README.md#onebox-with-an-ssc-gateway) sets
the variable for a single invocation and supplies X.509 credentials via
this interface. The environment variable never contains key material.

The [connection manager](../../src/prod/src/client/ClientConnectionManager.cpp)
retains its existing retry, ping and security update logic. A rejected
gateway certificate reports `ServerAuthenticationFailed` rather than a
retryable socket failure. Correcting the policy through `SetSecurity`
clears the cached failure and restarts connection establishment. Later
updates keep the selected backend. An unsuccessful update leaves the
previous configuration in place; a successful one uses the usual session
refresh delay before established connections switch credentials.

The [gateway suite](../../opensf/tests/gateway/FabricGateway.Test.cpp)
checks an incorrect server pin, recovery on the same client, a successful
`NameExists` reply and a user denied `CreateName`. After a credential
change, the admin request reaches the test Naming IPC handler, which
returns `NameAlreadyExists`. A separate legacy client connects in the same
process. Both SSC endpoints report accepted handshakes.

### Linux FabricGateway

The native TCP-only [gateway](../../src/prod/src/FabricGateway/FabricGateway.cpp)
reads `FabricGateway/UseSscTls` once at open. Omit it or set it to `false`
to keep the legacy backend. `true` selects SSC **only** for the external
client listener, not Naming IPC, cluster traffic or
[outbound Fabric clients](#linux-fabricclient).
Use the existing X.509 settings, for example:

```ini
[FabricGateway]
UseSscTls = true
[FabricNode]
ServerAuthX509StoreName = /path/to/gateway-identities
ServerAuthX509FindType = FindByThumbprint
ServerAuthX509FindValue = <gateway-thumbprint>
[Security]
ServerAuthCredentialType = X509
ClientRoleEnabled = true
ClientCertThumbprints = <user-thumbprint>
AdminClientCertThumbprints = <admin-thumbprint>
```

Replace the placeholders with SHA-1 identifiers. The gateway store must
contain a usable combined PEM identity. Configure clients to authenticate
the gateway separately. The [live TCP restrictions](#live-integration-checks)
apply; unsupported settings fail rather than selecting another backend.
Restart the gateway to change the backend. The [proxy](../../src/prod/src/Naming/EntreeServiceProxy.cpp)
uses the same backend for dynamic security updates as for initial setup.

The [gateway test](../../opensf/tests/gateway/FabricGateway.Test.cpp)
connects a legacy TLS client to a real in-process gateway. `NameExists`
reaches a test Naming IPC handler while `CreateName` is denied for a user.
After promoting the certificate through a configuration update, a fresh
connection forwards `CreateName`. The handler returns `ServiceTooBusy`
to prove dispatch without changing any names. Both listener generations
must record an accepted SSC handshake.

The [single-node onebox test](README.md#onebox-with-an-ssc-gateway)
goes beyond the IPC fixture: it uses a real FabricHost, Fabric process and
Naming store, verifies user and admin operations with per-client SSC TLS,
then checks that the name survives a host restart. Cluster-internal
transport security is unchanged.

### Linux Federation

To select SSC for the [SiteNode](../../src/prod/src/Federation/SiteNode.cpp)
TCP channel on a node already configured for cluster X.509, set:

```ini
[Federation]
UseSscTls = true
```

The setting is read at open, independently of `FabricGateway/UseSscTls`.
Missing or `false` keeps the existing backend. Invalid or encrypted values
fail setup. Enabling SSC requires [supported mutual TLS settings](#live-integration-checks)
including `EncryptAndSign`, a cluster thumbprint locator and zero
`Federation/X509CertChainFlags`. It does not enable X.509 on an unsecured
node. Lease receives the same cluster settings but selects its own backend.
The switch does not select SSC for replication or other cluster endpoints.

Security updates retain the channel's backend and [peer mode](#linux-implicit-peer-trust).
Restart the node to change backends. Provision both remote pins during
rollover: existing sessions keep their credentials, and only the initiating
side schedules peer session expiration. The [two-node loopback test](../../opensf/tests/federation/FederationLoopback.Test.cpp)
checks SSC handshakes on both sides of a real join, rejects an unsecured
update, rotates the joining peer's identity and waits for a fresh handshake
before routing requests, broadcasts and multicasts.

### Linux Lease

Select SSC for the Linux user-mode Lease driver independently of Federation:

```ini
[Lease]
UseSscTls = true
```

Use the same cluster X.509 configuration as [Federation](#linux-federation).
The setting is read when registering a listener, not on each renewal or
credential update. Missing or `false` preserves legacy behavior. SSC requires
peer mode and mutual TLS. An existing listener cannot be reused with a
different backend or an incompatible SSC policy. Security updates apply
only to the agent hosting the specified application and retain that
listener's backend. Restart the node to switch backends.

Lease sends raw TLS records during negotiation, without Fabric negotiation
frames or authorization acknowledgments. The SSC receiver takes one bounded
record at a time until negotiation completes, leaving any coalesced Lease
data for decryption. TCP and Lease share the control-record queue, including
`close_notify`. Application data keeps the existing Lease header and body.

The [loopback suite](../../opensf/tests/transport/TcpLoopback.Test.cpp)
exchanges multi-record Lease messages across all four legacy/SSC pairings
and checks wrong-pin rejection before dispatch. The [driver test](../../opensf/tests/lease/LeaseWire.Linux.Test.cpp)
blocks renewals and waits for the subject's expiration callback. The
two-node Federation test verifies accepted handshakes on the actual Lease
transports, failed and successful credential updates, and advancing
subject and monitor deadlines after rotation.

The [three-node onebox](README.md#three-node-onebox-with-ssc-federation-and-lease)
sets both switches with distinct node identities. It verifies Naming
failover, writes with one node unavailable, rejoin and restart persistence
using public client operations. The loopback tests check backend activation
directly; the onebox test does not infer it from log messages.

### Existing Transport adapter

On Linux, [TCP](../../src/prod/src/Transport/TcpSendBuffer.cpp) assembles
the frame header, Fabric headers and body. [Lease](../../src/prod/src/Transport/LTSendBuffer.cpp)
assembles its own header and body only. Both call
[`SecurityContext::EncryptFrame`](../../src/prod/src/Transport/SecurityContext.h)
once per protected frame. Success requires nonempty, owned ciphertext for
the complete frame, even across multiple TLS records. Only then does the
sender replace the plaintext byte count and queue the encrypted buffer.
The [legacy OpenSSL context](../../src/prod/src/Transport/SecurityContextSsl.cpp)
remains the default for both TCP and encrypted Lease traffic.
Windows continues to use the existing message encoders.

Preserve the [receive queue](../../src/prod/src/Transport/TcpReceiveBuffer.cpp)
and Fabric negotiation messages: these are not raw TLS sockets. Inspect the
outer `ClientAuthHeader` before choosing inbound policy. Enqueue the final
handshake token before enabling encryption. Certificate admission alone does
not authorize dispatch, grant roles or satisfy claims.

The [frame adapter](../../opensf/transport/FrameAdapter.cpp) owns a fresh
`tls::session` per connection. Its mutex serializes Asio's independent read
and write paths. All results own their bytes; `peer()` returns a snapshot.
The SSC admission callback runs during negotiation and must not reenter the
adapter or Transport. Schedule sends and dispatch messages **after** the
adapter call returns.

1. Call `negotiate({})` for the initial client token. Pass incoming Fabric
   negotiation bodies to `negotiate(token)`. It accepts fragments and
   coalesced handshake records. Queue each nonempty result as a Fabric
   negotiation body, including a final token returned with `complete = true`.
   Extra bytes after handshake completion inside that body are an error.
2. `encrypt_frame` accepts a complete nonempty serialized frame and returns
   its ordered ciphertext across as many TLS records as necessary. A failed
   operation never publishes a partial frame.
3. Feed raw encrypted input to `decrypt` after negotiation. Advance by
   `consumed`, append `plaintext` to the framing queue, and retain any suffix.
   An incomplete record or TLS 1.3 ticket need not produce plaintext.
4. On `control_pending`, schedule `take_control()` under the same send-queue
   ordering as `encrypt_frame` and `shutdown`, then resume unconsumed input.
   A concurrent send may already have prepended the control bytes, in which
   case `take_control()` returns empty. Send control output as raw TLS, never
   as another Fabric message. Drain the reply even when `closed` is true.
   Transport still handles partial socket writes, timeouts and close.

The [Linux context](../../src/prod/src/Transport/SecurityContextSsc.cpp) uses
the original TCP host or IP as the SSC target, not a Windows SPN. It wraps
handshake output in Fabric negotiation messages and leaves header checks,
authorization acknowledgements and dispatch ordering to Transport. It takes
the expiry from the exact generation retained by the session. The send pump
queues control records separately from Fabric frames and drains `close_notify`
before a local graceful socket half-close. Aborts do not wait for TLS shutdown.
The [adapter tests](../../opensf/tests/common/Tls.Test.cpp) also cover concurrent
reads and writes, damaged ciphertext and simultaneous shutdown handling.

### Live integration checks

On native Linux call `TcpDatagramTransport::SetSscSecurity(settings)` instead
of `SetSecurity(settings)` before starting the listener or client. Check the
returned error before starting. This is an endpoint-level opt-in, not a global
switch or a new wire provider. There is no retry on the legacy backend.

- Use `X509`, `EncryptAndSign`, the standard TCP buffer factory (or
  [Lease framing](#linux-lease) in peer mode), a primary
  `LocalMachine` thumbprint locator and a remote leaf pin,
  [name rule](#fabric-name-and-issuer-admission) or explicit
  [peer mode](#linux-implicit-peer-trust).
  Empty store name or `My` selects `X509Folder`; a directory path selects
  that store directly. Supply combined PEM identities. A listener needs
  usable client and server credentials; a client-only endpoint needs just
  the client role.
- An optional second local thumbprint supplies a fallback per role. With
  `Security/UseSecondaryIfNewer` enabled, a later expiry wins even while
  the primary remains usable. Health reporting uses the earlier expiry of
  the selected client and server identities. Local rollover never changes
  the remote pin policy: provision both pins on peers during overlap.
- [Certificate client roles](#linux-certificate-client-roles) are optional.
  Nonzero chain flags, direct issuer public keys, self-generated
  credentials, claims and Windows admin identities are outside
  this subset. Unsupported settings fail rather than silently relaxing policy.
- The [TCP loopback suite](../../opensf/tests/transport/TcpLoopback.Test.cpp)
  uses distinct disposable identities and a multi-record request/reply. It
  checks each endpoint's accepted SSC handshake count for legacy/legacy,
  SSC/legacy, legacy/SSC and SSC/SSC. It checks denial before dispatch on
  wrong client and server pins and on an untrusted `?true` pin. It compares
  legacy and SSC client CN versus DNS SAN selection and mismatched issuer
  pairs with a process-local trust bundle. Peer tests compare same-key
  renewal with legacy TLS and check a rotated key, an inactive matching
  secondary, dynamic disablement and explicit pin admission. A failed
  store rescan leaves the previously published generation usable. Renewal
  tests trigger the monitor's refresh operation after primary removal or
  introduction of a newer secondary. The original client keeps exchanging
  messages without another handshake, and a new client accepts only the
  replacement leaf. The [issuer-store test](../../opensf/tests/transport/TcpLoopback.Test.cpp)
  waits for real monitor scans, retains policy on malformed input, denies
  fresh connections when the same key is present only under an unrelated CN,
  and accepts a matching renewal without interrupting an established session.

```sh
cmake --build --preset linux-dev --target OpenSF.TcpLoopback.Test
ctest --preset linux-dev -R '^OpenSF\.TcpLoopback\.Test$' --output-on-failure
```

For native TCP service communication, pass `useSscTls = true` as the final
[transport settings](../../src/prod/src/Communication/TcpServiceCommunication/ServiceCommunicationTransportSettings.h)
constructor argument on each participating client or listener. The default
and both public API conversions retain legacy behavior. The listener factory
will not reuse a shared port across different backends, different SSC peer
modes, different admin sets or different `?true` requirements on the same
admission or admin pin.

The Linux [secured TCP service cases](../../src/prod/src/Communication/TcpServiceCommunication/tcpserviceommunication.test.cpp)
open a loopback listener and client, use a temporary certificate by leaf
pin or trusted name, exchange
a request and reply, check each endpoint's SSC handshake count and close the
listener. The default
[onebox](../../opensf/onebox/onebox.py) uses a local `file:` image store and
does not activate FileStoreService certificate accounts.

```sh
cmake --build --preset linux-dev --target TcpServiceCommunication.Test
cd out/build/linux-dev/src/prod/src/Communication/TcpServiceCommunication/test
../../../../../../test/TcpServiceCommunication.Test TcpServiceCommunicationTestsSuite/TransportSecuredSettingsTest
../../../../../../test/TcpServiceCommunication.Test TcpServiceCommunicationTestsSuite/SscTransportSecuredSettingsTest
../../../../../../test/TcpServiceCommunication.Test TcpServiceCommunicationTestsSuite/SscNamedPeerSettingsTest
```

Keep configurations that cannot be represented on the legacy path. Never
retry rejected authentication on another backend. Use an X.509-enabled
[FabricGateway](../../src/prod/src/FabricGateway/FabricGateway.cpp) as the
next service-level check; its default configuration does not exercise TLS.

## Compatibility requirements beyond the first listener

| Area | Keep in OpenSF | Required comparison before switching |
| --- | --- | --- |
| Discovery and selection | [Linux file handling](../../src/prod/src/Common/CryptoUtility.Linux.cpp), `My`/`X509Folder`, Windows store scope, Fabric find values and fallback | Nested directories, first PEM certificate per file, malformed neighbors, CN/SAN and thumbprint matching, descending expiration, equal expiries and single-result ordering. SSC's directory store is nonrecursive and reads bundles. |
| Keys and stores | File permissions, key paths, installation, removal and rollback | Combined PEM, same-stem and thumbprint-named sidecars, missing or mismatched keys, empty-password PFX, non-exportable NCrypt keys and legacy CSP identities. Loading must not imply persistence. Test writes in separate disposable stores. |
| Hashes and signatures | [AccountHelper](../../src/prod/src/Common/AccountHelper.cpp) account naming, input encoding and password derivation | Compare exact bytes with fixed test inputs. `SignMessage` feeds a complete PKCS#7 message into account derivation; a raw signature or a different signed-message profile is not equivalent. |
| Stored secrets | [FabricCommon](../../src/prod/src/retail/native/FabricCommon/FabricCommon.cpp), [Hosting](../../src/prod/src/Hosting2/ComConfigPackage.cpp) and [Central Secret Service](../../src/prod/src/Management/CentralSecretService/Crypto.cpp) entry points | Exercise old and new readers against both writers, including non-ASCII text, embedded nulls, UTF-16 bytes, Base64 and algorithm identifiers. Verify mixed-version upgrade and rollback before enabling writes. |
| TLS | Fabric settings, peer admission, roles and connection lifecycle | Compare acquired identities, peer decisions, roles, renewal and reconnects. Passing a chain check or completing a handshake is not Fabric authorization. |

**Stored data blocks a direct CMS swap.** SSC rejects the legacy RSA
PKCS#1 v1.5 key transport, and the old Linux `PKCS7_decrypt` path cannot
be assumed to read SSC's OAEP envelopes. Keep legacy reads and writes until
all required readers support the new format. Route by an explicit supported
format, not by retrying a failed decrypt. Plan migration of retained values
and backups separately; rolling back a binary cannot undo a new ciphertext
format. See [SSC's interoperability findings](../../third_party/ssc/docs/design/opensf.md#encrypted-and-signed-data).

### Peer policy

- **Validate, then authorize.** SSC validates first; an optional per-connection
  callback decides certificate admission, not roles. Preserve chain trust,
  stage results, errors, certificate absence and every matched target index.
  Pair each name with its own issuer rule. Keep claims, admin lists and
  role assignment in Transport. Never treat an incomplete required check as
  success.
- **Do not silently change policy.** [Implicit peer trust](../../src/prod/src/Common/X509PubKey.cpp)
  compares the peer key with the first local credential. Linux compares key
  bits; Windows also compares algorithm and parameters. An SPKI digest is
  not equivalent. Leave unproven exceptions, online revocation, offline-error
  caching and required session resumption on the existing implementation.
  Decide support before negotiation, never as fallback after rejection.

## Verification and retirement

Extend [Common's crypto tests](../../src/prod/src/Common/CryptoUtility.Test.cpp)
and [secure transport cases](../../src/prod/src/Transport/SecureTransport.Test.cpp)
with isolated fixtures. Include negative cases for a wrong issuer paired
with a valid name, revocation, missing client identity, expired credentials,
failed refresh and incorrect admin admission. Do not modify system trust.

```sh
cmake --preset linux-dev
cmake --build --preset linux-dev --target OpenSF.OpenSsl.Test Common.Test Transport.Test
ctest --preset linux-dev -R '^(OpenSF\.OpenSsl|Common|Transport)\.Test$'
```

Run the [Windows KTL preset](README.md#ktl-library-targets) for embedded
build coverage and the [standalone SSC suites](../../third_party/ssc/docs/design/cmake.md)
for provider coverage. Neither proves Windows Fabric behavior. Record any
untested platform or manual cases before switching a caller.

Keep each switch independently reversible until its compatibility tests
pass. Retire [LinuxCryptUtil](../../src/prod/src/Common/CryptoUtility.Linux.cpp)
operation by operation. Keep [CryptoUtility](../../src/prod/src/Common/CryptoUtility.cpp)
only as a temporary bridge for unmigrated callers. Remove a helper once its
last caller and any persisted-format obligation are gone. Replacing direct
OpenSSL calls does not remove Linux's system OpenSSL dependency.
