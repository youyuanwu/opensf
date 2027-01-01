# Replacing OpenSF crypto and certificate handling with SSC modules

**Status: Linux SHA-256 and HMAC-SHA512 use SSC.** The [root build](../../CMakeLists.txt)
adds the pinned [SSC submodule](../../third_party/ssc) on both platforms.
[LinuxCryptUtil](../../src/prod/src/Common/CryptoUtility.Linux.cpp) imports
`ssc.crypto` for `ComputeHash` and `ComputeHmac` with the OpenSSL provider.
The [OpenSsl tests](../../opensf/tests/common/OpenSsl.Test.cpp) check both
against known answers. The [certificate policy module](../../opensf/modules/common/certificates.cppm)
supports read-only discovery and in-memory selection on Windows and Linux.
Production certificate handling and TLS still use the legacy paths.

## Decision: build a Fabric certificate policy module

`opensf.common.certificates` is an independent C++23 module backed by
SSC. **Replace the legacy utilities, not the cryptography.** Do not port
`CryptoUtility` into SSC or recreate its overloads in a new namespace.
Migrate callers incrementally, starting with read-only certificate selection.

```text
Common / Transport / Hosting / Management
    |-- Fabric certificate rules --> opensf.common.certificates --> ssc.x509
    `-- Provider operations -------> ssc.crypto / ssc.x509 / ssc.cms / ssc.tls
```

| Owner | Responsibility |
| --- | --- |
| SSC | Parse and issue certificates, access stores and keys, perform cryptographic operations, build chains and report validation evidence. Add missing general-purpose provider capabilities here. |
| `opensf.common.certificates` | Resolve Fabric store names and file conventions, interpret selectors, order matches and apply primary/secondary policy to usable candidates. Accept configuration as values rather than reading global settings. |
| OpenSF callers | Supply settings and provider context. Own scheduling, health reporting, account derivation, persisted formats, peer admission and roles. Transport owns live TLS connections and native bindings. |
| Legacy compatibility code | Translate existing Fabric types, errors and ownership conventions while callers migrate. New code must not depend on this layer. |

For example, a caller that already has a certificate reads `not_after()`
directly from SSC. A caller that needs the first certificate matching a
Fabric store and selector asks the policy module. The module does not need
another expiration getter, certificate class or provider abstraction.

### Public C++ contract

- Import `std` and `ssc.x509`. Accept an explicit `ssc::provider_context`
  and typed inputs such as the store location, configured directory and
  selector. Use OpenSSL on Linux and CNG for native Windows identities.
  Never retry a failed operation with another provider.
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
| `ssc.tls.openssl` / `ssc.tls.schannel` | `ssc::tls_openssl_modules` / `ssc::tls_schannel_modules` | Native TLS handoff in Transport only |

The first five components build by default. Enable `SSC_ENABLE_TLS_OPENSSL`
or `SSC_ENABLE_TLS_SCHANNEL` only for the corresponding native integration.
`SSC_BUILD_TESTS` is independent of OpenSF's `BUILD_TESTING`.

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

## Next step

Migrate one caller that needs no native handle. Keep existing
`PCCertContext` consumers on their owning implementation until migrated.
Never cast a native handle to an SSC value or reconstruct a private-key
association from public DER.

## Replacement order and compatibility tests

| Area | Keep in OpenSF | Required comparison before switching |
| --- | --- | --- |
| Discovery and selection | [Linux file handling](../../src/prod/src/Common/CryptoUtility.Linux.cpp), `My`/`X509Folder`, Windows store scope, Fabric find values and fallback | Nested directories, first PEM certificate per file, malformed neighbors, CN/SAN and thumbprint matching, descending expiration, equal expiries and single-result ordering. SSC's directory store is nonrecursive and reads bundles. |
| Keys and stores | File permissions, key paths, installation, removal and rollback | Combined PEM, same-stem and thumbprint-named sidecars, missing or mismatched keys, empty-password PFX, non-exportable NCrypt keys and legacy CSP identities. Loading must not imply persistence. Test writes in separate disposable stores. |
| Hashes and signatures | [AccountHelper](../../src/prod/src/Common/AccountHelper.cpp) account naming, input encoding and password derivation | Compare exact bytes with fixed test inputs. `SignMessage` feeds a complete PKCS#7 message into account derivation; a raw signature or a different signed-message profile is not equivalent. |
| Stored secrets | [FabricCommon](../../src/prod/src/retail/native/FabricCommon/FabricCommon.cpp), [Hosting](../../src/prod/src/Hosting2/ComConfigPackage.cpp) and [Central Secret Service](../../src/prod/src/Management/CentralSecretService/Crypto.cpp) entry points | Exercise old and new readers against both writers, including non-ASCII text, embedded nulls, UTF-16 bytes, Base64 and algorithm identifiers. Verify mixed-version upgrade and rollback before enabling writes. |
| TLS | [SecurityCredentials](../../src/prod/src/Transport/SecurityCredentials.cpp), [TransportSecurity](../../src/prod/src/Transport/TransportSecurity.cpp) and [SecurityContextSsl](../../src/prod/src/Transport/SecurityContextSsl.cpp) orchestration | Compare acquired identities, peer decisions, roles, renewal and reconnects. Passing a chain check or completing a handshake is not Fabric authorization. |

**Stored data blocks a direct CMS swap.** SSC rejects the legacy RSA
PKCS#1 v1.5 key transport, and the old Linux `PKCS7_decrypt` path cannot
be assumed to read SSC's OAEP envelopes. Keep legacy reads and writes until
all required readers support the new format. Route by an explicit supported
format, not by retrying a failed decrypt. Plan migration of retained values
and backups separately; rolling back a binary cannot undo a new ciphertext
format. See [SSC's interoperability findings](../../third_party/ssc/docs/design/opensf.md#encrypted-and-signed-data).

## TLS is the last step

- **Acquire before ranking.** Evaluate primary credentials for each required
  role. A store hit is not a usable binding. Preserve secondary fallback and
  `UseSecondaryIfNewer`; do not combine both searches up front. Test the
  exclusive `NotAfter` boundary, equal-expiry tie-breaking and a newer
  certificate whose key cannot be acquired. Retain per-candidate errors.
- **Refresh without disrupting live connections.** Use the existing
  [certificate monitor](../../src/prod/src/Transport/TcpDatagramTransport.cpp)
  to drive refresh. Publish a complete usable binding atomically. Retain the
  previous generation on refresh failure, report health and check validity
  before new use. Live connections retain their own snapshot. Refresh issuer
  restrictions separately; a configured rule with no matching issuers must
  not become unrestricted.
- **Validate, then authorize.** Capture the settings and authentication mode
  before TLS negotiation. SSC validates first; an optional per-connection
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
