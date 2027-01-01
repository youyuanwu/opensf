# Replacing OpenSF crypto and certificate handling with SSC modules

**Status: Linux SHA-256 and HMAC-SHA512 use SSC.** The [root build](../../CMakeLists.txt)
adds the pinned [SSC submodule](../../third_party/ssc) on both platforms.
[LinuxCryptUtil](../../src/prod/src/Common/CryptoUtility.Linux.cpp) imports
`ssc.crypto` for `ComputeHash` and `ComputeHmac` with the OpenSSL provider.
The [OpenSsl tests](../../opensf/tests/common/OpenSsl.Test.cpp) check both
against known answers. The Windows preset builds SSC alongside KTL, not the
full OpenSF runtime. Certificate handling and TLS still use the legacy paths.

Next, compare **read-only certificate metadata in Common**. Move one operation
at a time behind the existing Fabric entry points. SSC should own provider
operations; OpenSF should own the meaning of its configuration, stored data
and authorization decisions. See SSC's [OpenSF compatibility notes](../../third_party/ssc/docs/design/opensf.md)
for the provider comparisons and [API parity table](../../third_party/ssc/docs/design/api-parity.md)
for unsupported cases.

## Module boundary

Import the narrowest SSC module in the translation unit that needs it.
Do not create a second copy of SSC's interfaces, re-export all of SSC from
Common, or expose SSC types through public Fabric headers, COM or the wire.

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

The existing `CryptoUtility.cpp` and `CryptoUtility.Linux.cpp` sources
already enable module scanning. For a new adapter target, enable
`CXX_SCAN_FOR_MODULES` on the target, use eager template parsing and build
its modules with the same toolchain, C++ runtime and `wchar_t` width as the
caller. Do not reuse standalone SSC module binaries. Follow the same
object/library split in [Transport](../../src/prod/src/Transport/lib/CMakeLists.txt).

Keep Fabric-specific conversions next to their callers initially. If several
callers need the same translation, put the shared contract in
`opensf.common.certificates` (`opensf/modules/common/certificates.cppm`)
and its implementation in Common. This proposed module is distinct from
[opensf.win32.certificates](../../opensf/modules/win32/certificates.cppm),
which describes SDK records and constants, not certificate policy.

## Next change: compare certificate reads

1. Add a case to `Common.Test` through [opensf/tests](../../opensf/tests/CMakeLists.txt).
   Use a disposable single-certificate PEM file and its DER bytes. Read the
   same certificate through [CryptoUtility](../../src/prod/src/Common/CryptoUtility.cpp)
   and `ssc::x509::certificate_loader::load` with an explicit
   `ssc::provider_context`. Use OpenSSL on Linux and CNG for native Windows
   identities. Never retry a failed operation with another provider.
2. Compare `raw_data()`, `not_after()` in UTC and `legacy_sha1_thumbprint()`
   against the legacy certificate, `GetCertificateExpiration` and
   [Thumbprint](../../src/prod/src/Common/Thumbprint.cpp). Preserve the
   configured chain-verification flag separately from the digest. SHA-1
   here identifies an existing certificate; it is not a new signature policy.
3. Cover malformed input, a missing file, an inaccessible source, an expired
   certificate and a valid certificate without a private key. Reading a
   public certificate must not acquire a key, install it or assert trust.
   Compare translated errors as well as successful values.
4. Switch only a metadata consumer that does not require a native handle.
   Keep existing `PCCertContext` callers on their owning implementation until
   migrated. A borrowed Linux `X509*` or Windows certificate context cannot
   be cast to an SSC certificate. Copy needed bytes before a borrowed view
   expires; never reconstruct a private-key association from public DER.

At the Common boundary, translate `ssc::result<T>` failures to the existing
`Common::ErrorCode` for that operation. Retain the operation, error category,
source and native code in diagnostics. A successful search with no matches
maps to `CertificateNotFound`; a failed store read is not an empty search.
Never log private material, passwords or decrypted values.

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
pass. Remove an old helper and its native dependencies only after its last
caller and any persisted-format obligation are gone. Replacing direct
OpenSSL calls does not remove Linux's system OpenSSL dependency.
