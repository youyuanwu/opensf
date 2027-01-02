# Native Linux build

The root project builds `ktlcore`, `ktlfull`, `Serialization`, `Common`,
`ServiceModel`, `Transport`, `ClientServerTransport`, `Client`, `Lease`,
`LeaseAgent`, `Federation`, `Failover`, `LoadBalancing`, `Replication`, `Store`,
`Query`, `ManagementRepairManager`, `ResourceManager`, `CentralSecretService`,
`HealthManager`, `ClusterManager`, `DnsService`,
`ManagementSubsystem`, `ApiDefinitions`, `ApiWrappers`,
`SystemServices`, `ManagementCommon`, `ImageModel`, `ImageStore`,
`FileStoreService`, `Communication`, `TcpServiceCommunication`, `ServiceGroup`, `Testability`,
`EntreeService`, `StoreService`, TCP-only `FabricGateway`, `Hosting2`, `FabricNode`,
the `Fabric` executable, static `FabricCommonStatic` and `FabricRuntime`,
the [native shared libraries](#native-shared-libraries),
`NetworkInventoryManager`, KTL Logger, `LogicalLog`, `TransactionalReplicator`,
`TStore`, `ReliableConcurrentQueue`, `ReliableCollectionRuntimeImpl` and
native tests with CMake 4.5 or newer, Ninja 1.11 or newer, Clang with
matching `clang-scan-deps`, and libc++ with its C++23 module sources and
`libc++.modules.json` manifest.
The native build uses C++23 by default, including for code that still uses headers.
It does not require Docker, the managed build, or the legacy
Service Fabric binary packages. The full Service Fabric runtime is not yet built.
Filesystem-backed KTL I/O requires a Linux kernel and host policy that allow
`io_uring`. The native vcpkg manifest supplies liburing.
To build just KTL and the in-process logger, see [KTL library targets](#ktl-library-targets).

On Ubuntu 26.04 x86-64, put [CMake 4.5](https://cmake.org/download/) or newer
on `PATH` ahead of the distribution version. CI uses 4.5.2. Install the other
prerequisites and run from the repository root:

```sh
sudo apt install git curl zip unzip tar build-essential pkg-config ninja-build clang lld libc++-dev libc++abi-dev \
    liblttng-ust-dev libssl-dev zlib1g-dev libssh2-1-dev libxml2-dev \
    libcgroup-dev libicu-dev perl
cmake --preset linux-dev
cmake --build --preset linux-dev
ctest --preset linux-dev --parallel
```

When upgrading an existing build from CMake 4.2, run
`cmake --fresh --preset linux-dev` once (or use `linux-release` for that
build tree). CMake detects standard library modules during compiler setup.

For day-to-day development, `linux-dev` uses CMake's `Debug` configuration
and enables SF's `DBG` code paths. It disables optimization and emits file
and line information for backtraces (`-O0 -gline-tables-only`) instead of
full debug symbols. It uses a separate `out/build/linux-dev/` directory,
so the first build recompiles the
selected targets without replacing the optimized build. For a quick check
instead of the full build and test run:

```sh
cmake --preset linux-dev
cmake --build --preset linux-dev --target KNodeTableUserTests.exe
ctest --preset linux-dev -R '^KNodeTable$'
```

Use `linux-release` in place of `linux-dev` to check for optimization-sensitive
regressions.

## Build parallelism

Ninja chooses how many build jobs to run, and LLVM LLD chooses its own
thread count. On machines with limited memory, cap concurrent build jobs
with the standard CMake option:

```sh
cmake --build --preset linux-dev -j2
```

With CTest older than 3.29, specify a number after `--parallel` or omit
the option to run serially.

For optional local compiler caching, install `sccache` and configure with
`cmake --preset linux-dev -DOPENSF_USE_SCCACHE=ON`. This sets the C and C++
compiler launchers without changing the linker. Use `sccache --show-stats`
to inspect cache hits. Set `-DOPENSF_USE_SCCACHE=OFF` to disable it.

## C++23 standard library and Common modules

Place OpenSF module interfaces under [opensf/modules](../../opensf/modules).
Drop the `opensf.` prefix, replace each remaining dot with `/`, and append
`.cppm`. For example, `opensf.hosting.ipc` maps to `hosting/ipc.cppm` and
`opensf.imagemodel` maps to `imagemodel.cppm`. Keep implementation units
with their component sources and register interfaces in the owning target's
`CXX_MODULES` file set.

The native build compiles libc++'s `std` interface,
[opensf.common.error](../../opensf/modules/common/error.cppm),
[opensf.common.formatting](../../opensf/modules/common/formatting.cppm),
[opensf.common.strings](../../opensf/modules/common/strings.cppm),
[opensf.common.tracing](../../opensf/modules/common/tracing.cppm),
[opensf.common.xml](../../opensf/modules/common/xml.cppm),
[opensf.common.serialization](../../opensf/modules/common/serialization.cppm) and
[opensf.common.json](../../opensf/modules/common/json.cppm) once per build
tree with the same two-byte `wchar_t` ABI as the consumers.
CMake 4.5 supplies `import std` to targets with `CXX_SCAN_FOR_MODULES ON`
using LLVM's `lib/libc++.modules.json`. Enable scanning on the target, not
just an individual source, when importing `std`. OpenSF's own modules use
`CXX_MODULES` file sets.
For a nonstandard LLVM layout, pass
`-DCMAKE_CXX_STDLIB_MODULES_JSON=/path/to/libc++.modules.json` on fresh configuration.

Use `std::make_unique` for ordinary ownership. Where a reader must preserve
the old `new T` default-initialization semantics, use
`std::make_unique_for_overwrite<T>()` rather than value-initializing `T`.
Use `std::byte` for native binary buffers, including `Common::ByteBuffer`,
and `std::as_bytes` or `std::as_writable_bytes` for views of existing storage.
Keep `BYTE` and `::byte` at COM boundaries. Preserve the exact types required
by external APIs, and use `std::uint8_t` for numeric fields such as wire tags.
Serialize byte vectors as SF `UChar` arrays, not as sequences of enums.
The byte readers borrow their input: use `std::span<std::byte const>` for
contiguous bytes and `BiqueRangeReadStream::range` (a `std::ranges::subrange`)
for fragmented buffers. Keep the backing storage alive through the last read.

Use [Common's numeric parsers](../../src/prod/src/Common/Parse.cpp) for SF
configuration values. They use locale-independent `std::from_chars` for both
narrow and wide inputs. The entire field must be a finite number, allowing
surrounding ASCII spaces and a leading `+`. Integer base detection accepts
`0x` or `0X`; a leading zero alone does not select octal. Specify timeouts
in seconds (`1.5`, not `1.5s`).
`StringUtility::TryFromWString` selects the integer parser by destination
signedness and checks the range before narrowing. `VariableArgument` formats
native integer types numerically even when `long` or `long long` differs
from the fixed-width aliases. Plain `char` and `wchar_t` remain characters.

Keep `Config`, `ComponentConfig`, `ConfigStore`, the entry templates and
their file monitoring code free of SDK headers on Linux. `FileChangeMonitor2`
monitors modifications by default; pass `true` for delete and move notifications
as well. `ComProxyConfigStore.cpp` owns default COM
store creation, and `FabricVersionInstance.cpp` owns its `Config::TryParse`
specialization. `X509StoreLocation` imports the public Fabric enum without
`wincrypt.h`. Its native system store flags differ from the public enum;
use `FromPublic` and `ToPublic` for conversion.

`SecurityConfig` uses native X.509 identities. Keep certificate-store
lookup in `SecurityConfig.Certificates.cpp` and use `CertificateTypes.h`
for borrowed certificate pointers. On Linux these point to OpenSSL `X509`
objects, not Windows certificate contexts. Use `Common/X509Default.h` for
store defaults without importing the certificate utilities. On Linux,
`CryptoUtility.Linux.h` declares the OpenSSL helpers independently of
`CryptoUtility.h`. Include both only when using both interfaces. Import
`opensf.win32.certificates` for SDK certificate records, OIDs and flags.
`X509FindType` also has distinct
native and public values. The [thumbprint blob](../../opensf/include/opensf/crypto_blob.h)
borrows its bytes from the owning `Thumbprint`; copies and moves must
rebind the pointer to the destination's storage.

Use `Common::ThreadRandom` for non-security-sensitive selection, shuffling
and retry jitter. Its standard engine is local to each thread. Keep
`Common::Random` when a seed must replay the same sequence, as in placement.
Neither generator is for secrets.

Use `std::chrono::steady_clock` for elapsed time and wait deadlines.
`DateTime::Now()` converts `system_clock` to SF's 100 ns ticks since 1601.
Use `DateTime::FromUnixTime` for seconds plus nanoseconds and
`TryGetCalendarTime` for UTC or local calendar fields. `opensf.os.system`
uses `std::chrono` for UTC, including dates before 1970, and the native
time zone conversion for local time. Only SDK and file
adapters should include `Common/DateTimeInterop.h` for `FILETIME`,
`LARGE_INTEGER` and `SYSTEMTIME`. Convert SDK node IDs at the ServiceModel
boundary using `ServiceModel/NodeIdInterop.h`.
Lease code also compares raw timestamps, so Linux `Stopwatch::GetTimestamp()`
keeps `CLOCK_MONOTONIC_RAW` nanoseconds. `opensf::os::timestamp_to_ticks`
converts these to 100 ns ticks using integer division without a wall-clock
offset. Windows scales the performance counter and applies the offset for
absolute timestamps only. Do not mix these timestamps with `steady_clock` values.

The formatting module exposes the existing Common writers, formatting
options, argument conversions, `formatString` and `wformatString`. It includes
their headers in the global module fragment so importers and header-based
callers use the same types and symbols. The standard, error, formatting, strings, XML
and tracing interfaces use eager template parsing. CMake propagates target
compile options to the modules a target consumes. To share one compiled
interface across targets, [ImportStd.cmake](../../opensf/cmake/ImportStd.cmake)
applies legacy delayed parsing per source. Set `OPENSF_EAGER_TEMPLATES ON`
for a native target or directory subtree, or use the source `COMPILE_OPTIONS` property
for individual exceptions. When mixing KTL imports with libc++ headers,
prefer eager parsing. Consumers that still require delayed parsing (notably
TStore) must include their standard headers before importing KTL. Likewise,
include `Common/ThreadRandom.h` before module imports that expose libc++ RNG types.
Targets providing module interfaces
bypass the compiler launcher so Clang always
produces the compiled module interface (`.pcm`) alongside each object.

When migrating a writer, include its own header and any other direct
dependencies first. Replace direct STL and formatting includes as needed:

```cpp
import std;
import opensf.common.formatting;
```

Use `import opensf.common.strings;` for `Common::StringUtility` without
parsing its headers. For example, [TraceKeywords.cpp](../../src/prod/src/Common/TraceKeywords.cpp)
only needs strings and `std`, while [TimeSpan.cpp](../../src/prod/src/Common/TimeSpan.cpp)
also imports formatting. Keep `Common/StringUtility.h` for its parsing macros.
The header does not provide COM or SAL declarations. Its wide comparisons
use the existing short-wchar `_wcsicmp` implementation via `StringUtility.cpp`.
`StringUtility::ToWString` needs the implicit argument conversions from the
formatting module or `Common/VariableArgument.h`. Likewise, include
`Common/Throw.h` for the error macros and import formatting or include
`Common/FormatHandler.h` when using the formatted (`*_FMT`) versions.

Use `import opensf.common.error;` for `Common::ErrorCode`,
`Common::SfStatus`, `Common::SfResult`, `Common::FirstErrorTracker`,
`Common::ParameterValidator` and
`Common::ErrorCodeValue` enumerators such as
`ErrorCodeValue::Timeout`. This exposes the original declarations without
bringing SDK headers or Windows macros into the implementation. For public
SDK errors, `import opensf.fabrictypes;` and qualify enumerators such as
`FABRIC_ERROR_CODE::FABRIC_E_TIMEOUT`. Use `ErrorCode::ToHResult()` for
public results: internal error values can map to a different public code.

Use `Common::SfStatus` for NT/KTL `NTSTATUS` values and `Common::SfResult`
for COM `HRESULT` values in native implementations. Use
`Transport::SecurityStatus` from [SecurityStatus.h](../../src/prod/src/Transport/SecurityStatus.h)
for `SECURITY_STATUS` in negotiation and message protection. An informational
result such as `SEC_I_CONTINUE_NEEDED` does not mean negotiation is complete.
These are aliases, not distinct C++ types: assigning one to another does
not convert the error encoding. Keep SDK names in the SDK declarations.
Use `SecurityProvider::GetSspiProviderName` for package names rather than
including the Windows SSPI header.

Use `message.GetStatusError()` (or `reply->GetStatusError()`) to propagate
transport failures. It checks header faults before body faults and returns a
`Common::ErrorCode`. Only code adapting KTL or a raw NT status should include
`Common/NtStatusInterop.h`. Use `ToErrorCode`, `FromErrorCode` and `Matches`
there instead of interpreting NT severity or facility bits in callers.

The native error headers import the SDK directly, without including Windows
headers. `Common::HResultValues` retains the platform's HRESULT constants
for error-code declarations. In mixed sources include any required SDK or COM
headers **before** `Common/ErrorCode.h` or `Common/ErrorCodeValue.h`, including
when they arrive through `Common/AsyncOperation.h`. Otherwise Clang can parse
libc++ and SDK definitions a second time after the import. Prefer importing
`opensf.common.error` after the includes when no header needs the declarations.

Use `import opensf.common.tracing;` for `Trace`, the text writers,
`TraceProvider`, `TraceEvent` and `TraceEventContext`. It re-exports formatting.
Headers that only derive from `TextTraceComponent` can include
[TextTraceComponent.h](../../src/prod/src/Common/TextTraceComponent.h)
without the writer definitions. Import tracing in the implementation that
calls `WriteInfo` or the other writers. Inline calls in shared headers still
require `Common/TextTraceWriter.h`. Include
[TracePointer.h](../../src/prod/src/Common/TracePointer.h) for `TextTraceThis`,
`TextTracePtr` and the structured pointer macros.

For structured enums and flags, keep `Common/EnumTrace.h` in the declaring header.
In the implementation include `Common/EnumTraceMacros.h` and import `std`
and `opensf.common.tracing` instead of including the full event writer. This
also supplies `BEGIN_ENUM_TO_TEXT` and `BEGIN_FLAGS_TO_TEXT` for explicit
labels and flag combinations. See [ActivityType.cpp](../../src/prod/src/Common/ActivityType.cpp)
and [RepairTaskFlags.cpp](../../src/prod/src/ServiceModel/management/RepairManager/RepairTaskFlags.cpp).
Header-based consumers still get these macros from `Common/TraceEventWriter.h`.

`Common/ComponentImports.h` imports `opensf.common.components` and includes
`ConfigEntryMacros.h`, `StateMachineMacros.h` and `SerializableMacros.h` for
the macros that generate local members. Use `Common/ComBaseImports.h` for
COM interface lists and `Common/TraceEventMacros.h` for structured events.
`check_modules.py` rejects the corresponding five Common declaration headers
in component importers. Including an import header never switches the contents
of another header.

Use `import opensf.common.serialization;` for `Common::FabricSerializer`.
Include `Common/SizeEstimationMacros.h` for `INITIALIZE_SIZE_ESTIMATION`.
`FabricSerializer::EstimateSize` takes `IFabricSerializable` and counts stream
buffers in `FabricSerializer.cpp`. It does not require a template instantiation
per record. Keep the serializer and `Common/Serialization.h` byte streams
independent of Windows and RPC headers.

Value headers that define `FABRIC_FIELDS_*` include
[`Common/FabricSerialization.h`](../../src/prod/src/Common/FabricSerialization.h).
It always imports the module and supplies the field macros. This includes
`Uri`, the Fabric version types and version ranges. There is no per-source
serialization switch. On a target that still uses delayed template parsing,
use `opensf_eager_sources(../MyValue.cpp)` for native template consumers.

[`Common/FabricSerializer.h`](../../src/prod/src/Common/FabricSerializer.h)
provides the byte-buffer API and size estimation macros without KTL headers.
For `KBuffer`, owned streams and scatter/gather buffers, include
[`Common/KtlFabricSerializer.h`](../../src/prod/src/Common/KtlFabricSerializer.h)
and use `Common::KtlFabricSerializer`. It imports `opensf.ktl.buffers` and
exposes the original overloads without
wrapping the buffers or changing their ownership. Keep `FabricSerializerImpl.h`
and `FabricSerializationHelper.h` private to the provider, implementation
and raw-header reference tests.

Use `std::size_t` for local buffer offsets and check totals before narrowing
to the stream's 32-bit byte count. `GetAllBuffers` reports an undersized
descriptor array with the informational `K_STATUS_BUFFER_TOO_SMALL`. Check
it before `ktl::status::succeeded` and retain the resized array through the copy.

`Serialization::Status` aliases `ktl::StatusCode` to match the virtual stream
methods. On Windows, `Common::SfStatus` is a different 32-bit type (`long`).
The module keeps the exact KTL scalar types in `Serialization` without exporting global `NTSTATUS`,
`ULONG`, or other platform names. `FabricSerializationStatus` uses the original NT severity
check and KTL scope-end value so an absent trailing field keeps its default.
`check_modules.py` verifies the field header's module dependency, rejects
raw implementation headers outside that boundary and keeps direct importers
and Common value types free of KTL headers.

The provider does not depend on KTL's legacy network serializer. It exports `ArrayPair` for
`DEFINE_USER_MAP_UTILITY` without instantiating each key/value combination.
`OpenSF.SerializationFields.Test` compares the bytes from header-based and
module-based records, including maps and records with missing trailing fields.

Use `Common::Int32Scalar` when a serializer accepts both fixed-width 32-bit
integers and SDK `LONG` or `ULONG`. Choose the stream field by signedness,
not by OS. On Windows, read into the stream's exact integer type and copy
to the SDK field only after checking for errors and end of scope.

For new aggregate models, link `opensf::json_module` and import
[opensf.json](../../opensf/modules/json.cppm). Glaze uses the public field
names as JSON keys. Define reflected types at namespace scope with external
linkage (not in an anonymous namespace) for Clang 21.

```cpp
import std;
import opensf.json;

struct Endpoint
{
    std::wstring Name;
    std::uint16_t Port;
};

auto bytes = opensf::json::write(Endpoint{L"web", 8080});
auto endpoint = opensf::json::read<Endpoint>(R"({"Name":"web","Port":8080})");
```

Documents are UTF-8. The module converts `std::wstring` values and map keys
to and from UTF-16, including surrogate pairs. Both functions return
`std::expected` with `opensf::json::error` on failure (`ec` and byte count
`count`). Reading accepts one complete document, rejects unknown keys and
leaves missing fields at their initialized values. See
[OpenSF.Json.Test](../../opensf/tests/common/Json.Test.cpp).

For migrated SF objects, `opensf::json::write_legacy_utf16` escapes slashes
and supplementary characters for older readers. `read_legacy_object<T>`
reads the first object from a byte span or UTF-16 string, skips unknown and
null fields, and accepts numbers for wide strings as the old reader did.
Use owning fields in `T` because UTF-16 input is transcoded. Query and FM
exchange `NamesArgument` this way. Hosting reads its optional process debug
file directly from bytes and replaces `ExePath` and `Arguments` only on
success. Use `read` and `write` for new formats.

For reflected SF transport payloads, `read_wire<T>` keeps the legacy
string and null conversions but requires exactly one complete document.
Hosting reads Docker image tags directly as `std::vector<NodeAvailableImage>`.
The container API response uses `json_key` to map `ContentType` and
`ContentEncoding` to the hyphenated HTTP keys. Its output borrows the
strings and omits the content headers when there is no body. See the
[container API cases](../../opensf/tests/hosting/ContainerApi.Test.cpp).

For container options, `read_legacy_string_map<"Config">` accepts both
`{"Config":{"key":"value"}}` and `{"Config":[{"Key":"key","Value":"value"}]}`.
Both forms keep the first value for a repeated key. The client uses
`write_legacy_string_map<"ContainerInfoArgMap">` to emit the object form.
The [container map tests](../../opensf/tests/hosting/ContainerMaps.Test.cpp)
also check the log driver's independent single-map binary representation.

The image builder takes `ContainerGroupConfig` as UTF-8 JSON. Creation
and upgrade populate the same aggregate from management settings, including
the `ReplicaRestartWaitDurationSeconds` and `QuorumLossWaitDurationSeconds`
keys expected by the managed image builder.

For SF wire contracts, `import opensf.common.json;` and use
`opensf::serialize_json(model, output, flags)` or
`opensf::deserialize_json(model, input, flags)`. Both return `Common::ErrorCode`
and accept UTF-16 strings or UTF-8 `Common::ByteBufferUPtr` buffers. They use
Glaze through `opensf.json`, not a separate COM parser. The reader requires
one complete document and rejects trailing non-whitespace. Docker's event
stream uses `opensf::deserialize_json_stream` to read consecutive objects.

[opensf.common.json](../../opensf/modules/common/json.cppm) re-exports two
modules so existing SF callers can keep their imports:

- [opensf.common.json.wire](../../opensf/modules/common/json/wire.cppm) provides
  the SF member adapters, enum conversions and serializer flags. For fixed
  schemas that do not need the virtual interface, import it alongside
  `opensf.json` and use `opensf::json::read_wire` and `opensf::json::write_wire`.
  See the [wire-only test](../../opensf/tests/common/JsonWire.Test.cpp).
- [opensf.common.json.legacy](../../opensf/modules/common/json/legacy.cppm)
  provides `Common::IFabricJsonSerializable`, `Common::JsonFields`, runtime
  `Kind` activation and the consecutive-object reader. It uses the same
  wire codecs and Glaze parser. See the
  [legacy-only test](../../opensf/tests/common/JsonLegacy.Test.cpp).

Native JSON contract inventory:

| Area | Glaze binding |
| --- | --- |
| Process debug settings, query names, endpoints, NAT, image builder, container maps, container responses, image tags, health masks and statistics | Reflected aggregates and the compatibility helpers above |
| Application, service, replica, load, node, deployment and network queries, provisioning, package transfers, repairs, upgrades, gateway payloads, fault analysis, Chaos, secrets, resource claims, ModelV2, naming properties and pages, service endpoints, network policies, health policies, filters, events and results | Direct Glaze bindings listed below |
| Runtime selection of replica and replicator statuses, naming operations and values, scaling policies, safety checks, health evaluations, Chaos events and volume providers | `Common::JsonFields` activates the concrete payload by `Kind` and reuses its Glaze metadata |
| Hosting overlay definitions, containers, routes and routing updates | Direct bindings with plugin-specific names and numeric sequence numbers |
| Legacy models outside the Linux native build and interop test fixtures | Compatibility field binding with SF names, maps and serializer flags |

The SF entry points above also accept models with `static constexpr bool
json_reflected = true` for aggregates, or a `static constexpr auto json_fields`
tuple of alternating wire names and member pointers for non-aggregates.
Use these for fixed schemas. Glaze reads and writes the members directly;
the per-write context carries the caller's date and enum flags through nested
objects without changing the format of other requests.

- Queries: `ApplicationTypeQueryContinuationToken`, `InternalDeletedApplicationsQueryObject`,
  `PackageSharingPolicyQueryObject`, `PackageSharingPolicyList` and `ContainerInfoData`.
  The package-sharing reader also accepts quoted numeric scopes. `QUERY_JSON_LIST`
  binds `ContinuationToken` before `Items` for each generated page.
- Applications and services: `ApplicationQueryResult`, `ApplicationTypeQueryResult`,
  `DeployedApplicationQueryResult`, `ServiceQueryResult`, `ServiceReplicaQueryResult`
  and the two name queries bind their original members. REST wrappers use
  `std::tuple_cat` to put `Id` before or after the base fields as required.
  `ServiceKind` controls which stateful or stateless fields are written.
- Service types and groups: `ServiceTypeDescription` derives the output-only
  `Kind` from `IsStateful`. The service type and group queries bind their
  extensions, placement policies, correlations, members and metrics directly.
  The ServiceModel and Reliability load metrics write both `PrimaryDefaultLoad`
  and `DefaultLoad`. [Their shared input view](../../src/prod/src/ServiceModel/ServiceLoadMetricJson.h)
  applies a non-null `DefaultLoad` last regardless of JSON key order.
  Group member metrics use only `PrimaryDefaultLoad` and `SecondaryDefaultLoad`.
- Service templates and group members: initialization data stays a numeric
  byte array. Readers accept quoted numbers, check the signed 32-bit range,
  truncate and keep the low byte. `PartitionDescription` writes numeric counts;
  `ServicePartitionDescription` retains manifest strings. Both select names or
  bounds according to the partition scheme.
- Service requests: `PartitionedServiceDescWrapper` and `ServiceGroupDescriptionAdaptor`
  keep `Flags` numeric and write failover durations in seconds only for
  persisted stateful services with the corresponding flags set.
  `Naming::ServiceUpdateDescription` uses millisecond strings or ISO durations
  with `DateTimeInIsoFormat`. `TargetReplicaSetSize` takes precedence over
  `InstanceCount`. `ServiceScalingPolicyDescription` binds the two optional
  pointers directly. Concrete scaling triggers and mechanisms share their
  respective `Kind` fields. `NamedRepartitionDescription` accepts `"Named"`
  but always writes the numeric `Kind` value `3`.
- Service resolution: `ResolvedServicePartitionWrapper` binds its partition
  and `ServiceEndpointInformationWrapper` entries. `Version` remains an escaped
  JSON string containing `ResolvedServicePartitionMetadata`, with quoted
  64-bit versions and a nested `Reliability::GenerationNumber`.
- Naming: `NameDescription`, `EnumerateSubNamesResult` and `PagedSubNameInfoList`
  preserve the distinction between a bare result and a page. `PropertyDescription`,
  `PropertyInfo`, `PagedPropertyInfoList` and both name-property metadata types
  keep the property name separate from the metadata. `PropertyInfo` omits
  unrequested values but retains requested empty binary values.
- Property batches: `PropertyBatchDescription` keeps operation order and uses
  `Kind` to activate operations and their typed values. Concrete operations
  and all five value types share their bindings with the virtual reader. `PropertyBatchInfo`
  writes an object keyed by operation index on success, or `ErrorMessage` and
  `OperationIndex` on failure. See the [naming cases](../../opensf/tests/serialization/NamingJson.Test.cpp).
- Partitions: `ServicePartitionQueryResult`, `ServicePartitionInformation` and
  `Reliability::Epoch` keep range keys and epoch versions as decimal strings.
  `SetRenameAsPrimaryEpoch` selects `PrimaryEpoch` instead of
  `CurrentConfigurationEpoch` for both reading and writing.
- Deployed replicas: `DeployedServiceReplicaQueryResult`,
  `DeployedServiceReplicaDetailQueryResult` and `ReconfigurationInformation`
  retain the stateful and stateless response shapes. The `ReplicatorStatus`
  and `ReplicaStatus` pointers still use `Kind` activation. Primary and
  secondary replicator results bind their queues and timestamps directly.
  `KeyValueStoreQueryResult` emits copy progress only when a key filter is
  present, even if that filter is empty. Reading a replacement pointer leaves
  other owners of the old object unchanged. See the
  [polymorphic cases](../../opensf/tests/serialization/PolymorphicJson.Test.cpp).
- Provisioning: `ProvisionApplicationTypeDescription` and
  `UnprovisionApplicationTypeDescription` share their bindings with the HTTP
  message interface. The image-store and external-store descriptions retain
  `Kind` activation. `InternalProvisionedApplicationTypeQueryResult` and the
  provisioned Fabric version items retain their package and version keys.
- Application deployment: `ApplicationDescriptionWrapper` and
  `ApplicationUpdateDescriptionWrapper` bind the capacity and per-metric
  limits directly. `ParameterList` accepts an object or `Key`/`Value` array;
  the update flags remain binary-only. `DeployServicePackageToNodeMessage`
  accepts named sharing scopes and converts them to numeric query scopes.
- Package transfers: image-store copy and list requests, file and folder
  listings, paged results and upload sessions preserve quoted 64-bit sizes,
  version numbers and chunk positions. See the
  [deployment cases](../../opensf/tests/serialization/DeploymentJson.Test.cpp).
- Repair: `RepairTask`, history, node targets and impacts, and the approve,
  cancel, delete and health-policy requests retain numeric flags, quoted
  versions and optional health-check booleans. `ClusterRepairScopeIdentifier`
  binds `Kind` directly; scope, target and impact pointers still activate
  by `Kind`. See the
  [repair cases](../../opensf/tests/serialization/RepairJson.Test.cpp).
- Gateway requests: Compose create and upgrade accept both `Registry*` and
  deprecated `Repository*` names. The latter override only supplied fields,
  independent of key order. Application, node and cluster controls, error
  responses, secret resources and preview volumes bind their existing wire
  names. Container calls emit `Content-Type` only with a nonempty body.
- Fault analysis: test commands, partition and node results and the four
  gateway progress responses retain signed error codes, optional results and
  quoted node instance IDs. See the
  [gateway cases](../../opensf/tests/serialization/GatewayJson.Test.cpp).
- Chaos: parameters, schedules, jobs, event filters, reports and pages bind
  directly. `Context.Map` writes an object, while `ChaosParametersDictionary`
  writes `Key`/`Value` entries. Event history still selects the concrete event
  by `Kind`. `QueryPagingDescription` keeps `MaxResults` quoted. See the
  [Chaos cases](../../opensf/tests/serialization/ChaosJson.Test.cpp).
- Resources: secret references omit empty `Version` fields and secret records
  omit empty `Value` fields. Resource claims keep `ResourceName` before
  `ResourceType`, and metadata writes `Key`/`Value` entries. Volume requests,
  query results and container references retain the lowercase `kind` selector
  and distinct scoped and standalone disk provider enums. See the
  [resource cases](../../opensf/tests/serialization/ResourceJson.Test.cpp).
- ModelV2: gateway, network, application and container descriptions and query
  results share inherited fields. Empty route lists are omitted, but network
  `endpointRefs` remains an array. Autoscaling triggers use `Kind`; metrics and
  mechanisms use `kind`. The Azure diagnostics subtype preserves the five
  fields emitted by both the base and derived records. See the
  [ModelV2 cases](../../opensf/tests/serialization/ModelV2Json.Test.cpp).
- Upgrades: application and fabric descriptions and updates emit rolling policy
  fields only for `Rolling`. `RollingUpgradeMonitoringPolicy` honors enum and
  duration flags. `RollingUpgradeUpdateDescription` uses pointer presence to
  distinguish omitted settings from explicit `false` or zero. Its mode and
  failure action stay numeric even with `EnumInStringFormat`.
- Progress: application and fabric gateway responses share `UpgradeDomainStatus`.
  `ComposeDeploymentUpgradeProgress` binds the failure domain through the
  upgrade context, separately from the current domain. Domain and node progress
  bind directly; each pending safety check still uses `Kind` activation.
  The [upgrade cases](../../opensf/tests/serialization/UpgradeJson.Test.cpp)
  also cover the orchestration request, state and gateway progress response.
- Load: application, cluster and node load results and metrics, partition and
  replica load results, `LoadMetricReport` and `UnplacedReplicaInformationQueryResult`.
  Capacities and replica IDs use decimal strings. Node IDs retain their
  `{"Id":"..."}` envelope, and `DateTimeInIsoFormat` switches tick strings to ISO dates.
- Nodes: `NodeQueryResult` keeps its unsigned 64-bit `InstanceId` as a
  decimal string and omits the binary-only ports. `NodeDeactivationTaskId`,
  `NodeDeactivationTask` and `NodeDeactivationQueryResult` honor
  `EnumInStringFormat` inside the node. Only `PendingSafetyChecks` needs
  dynamic `Kind` activation.
- Deployment: `DeployedServiceManifestQueryResult`, `DeployedServiceTypeQueryResult`
  and `DeployedCodePackageQueryResult` use the ServiceModel enum mappings.
  `ComposeDeploymentStatusQueryResult` and `SingleInstanceDeploymentQueryResult`
  validate `NamingUri` values and omit empty status details.
  `CodePackageEntryPoint` and `CodePackageEntryPointStatistics` retain the
  historical JSON mapping of `LastActivationTime` to the exit timestamp and
  `LastExitTime` to the activation timestamp. The binary fields are not swapped.
- Network: `NetworkDescription`, `DeleteNetworkDescription`, `NetworkInformation`,
  `DeployedNetworkCodePackageQueryResult`, `DeployedNetworkQueryResult` and
  `NetworkApplicationQueryResult` use PascalCase keys. `ApplicationNetworkQueryResult`
  and `NetworkNodeQueryResult` use `networkName` and `nodeName` respectively.
- Metadata: `ClaimsRetrievalMetadata` writes `metadata` as an object, while
  `TokenValidationServiceMetadata` writes `Metadata` as a string. Repository
  credentials keep `Type` capitalized and omit an empty `email`. `FailoverUnitId`
  retains the `Id` GUID envelope. See the
  [request cases](../../opensf/tests/serialization/ServiceRequestJson.Test.cpp).
- Endpoints: FabricTypeHost, Reliable Collection Service, DNS,
  `ExtractedEndpointList` and `ServiceEndpointsList` share
  [ServiceEndpoints](../../src/prod/src/ServiceModel/ServiceEndpoints.h).
  Writers emit an `Endpoints` object. Readers also accept `Key`/`Value` arrays.
- Network policies: `ContainerNetworkPolicyEndpointBindingDescription`,
  `ContainerNetworkPolicyDescription` and `NetworkPoliciesDescription` retain
  their XML and binary contracts. See the
  [wire-format cases](../../opensf/tests/serialization/ReflectedJson.Test.cpp).
- Hosting overlay: a container uses `IPAddress`, a route uses `IPV4Address`,
  and the infrastructure address is `InfraIPAddress` on definitions and
  updates but `NodeIpAddress` on individual routes. `SequenceNumber` is an
  unquoted signed 64-bit integer. See the
  [overlay cases](../../opensf/tests/hosting/OverlayNetworkJson.Test.cpp).
- Health: the seven `*HealthStateFilter` types, `HealthStateFilterList`,
  `ClusterHealthChunkQueryDescription`, `ServiceTypeHealthPolicy`,
  `ApplicationHealthPolicy`, `ApplicationHealthPolicyMap`, `ClusterHealthPolicy`,
  `ClusterHealthPolicies` and `ClusterUpgradeHealthPolicy` use the same field
  metadata standalone and inside dynamic requests.
- Health results: `HealthInformation` and `HealthEvent` share report fields,
  including `TimeToLiveInMilliSeconds` and the quoted sequence number. The
  eight entity results, seven aggregate states and optional `HealthStatistics`
  use fixed bindings. `ReplicaHealth` writes `ReplicaId` or `InstanceId` by
  service kind; `ReplicaAggregatedHealthState` always writes `ReplicaId`.
- Health evaluations: `HealthEvaluation` selects the concrete payload by
  `Kind`. All 21 concrete evaluations share the `Kind`, `Description` and
  `AggregatedHealthState` prefix. Each places `UnhealthyEvaluations` in its
  original position. See the
  [evaluation cases](../../opensf/tests/serialization/HealthEvaluationJson.Test.cpp).
- Health chunks: `ClusterHealthChunk` binds the node and application trees,
  including both service partitions and deployed service packages. Each list
  preserves the server's `TotalCount` independently of the returned `Items`.
  See the [health adapter cases](../../opensf/tests/serialization/HealthAdapters.Test.cpp).

Use `Common::JsonWireMember<&Model::member>{}` instead of a bare member
pointer for quoted signed or unsigned 64-bit integers, GUIDs, node IDs, URIs,
checked numbers, dates, durations, SDK or ServiceModel enums and maps. Policy and parameter
maps accept objects or `Key`/`Value` arrays, keep the first duplicate and emit arrays.
`Common::JsonSimpleMapMember<&Model::member, predicate>{}` accepts both input
forms but writes an object when the predicate holds.
`Common::JsonConditionalMember<&Model::member, predicate>{}` evaluates the
predicate on the model only when writing, including inside a `JsonFields` list.
Vectors of models with `json_fields` bind directly even when the vector is
conditional, so nested fields honor the same serializer flags as the parent.
Input may supply the member before its discriminator. An optional third argument
selects an API-specific key on both paths, as in the partition epoch binding.
`Common::JsonOutputMember<getter>{}` computes a value for output and ignores
that key on input. When two keys target the same 32-bit integer or signed 64-bit ID, return
`Common::JsonAliasInput<Model, &Model::member, "PreferredKey">` from `json_input()`
to apply the preferred non-null value last, independent of input order.
`Common::JsonNumberMember<&Model::member>{}` writes an unquoted number for
64-bit integers or enums while accepting named enum values on input.
`Common::JsonFlagsMember<&Model::member>{}` keeps a bitmask numeric even with
`EnumInStringFormat`. A model that must also implement the virtual HTTP
interface can call `fields.Reflect(*this, json_fields)` in `JsonProperties`
instead of repeating its wire names.
`ClusterHealthPolicy::json_skip` suppresses
the application-type map on output when `EnableApplicationTypeHealthEvaluation`
is off, without restricting input.

For a model that needs runtime field names or polymorphism, import
`opensf.common.json` before its definition. Include `Common/Serializable.h`
only if the model also needs its enum helpers or activation macros.
Implement `void JsonProperties(Common::JsonFields & fields) override` on
`Common::IFabricJsonSerializable`. Call `__super::JsonProperties(fields)`
where inherited properties belong in the output. `fields.Field(name, member,
include)` uses the optional condition only for writing. Missing and null
properties leave existing values unchanged. `fields.Enum` honors
`EnumInStringFormat`; `fields.SimpleMap` writes an object instead of an array
of `Key`/`Value` pairs. Bytes and 32-bit integers are numbers. The default
64-bit representation is a decimal string; `fields.Number` opts into a number.
`FABRIC_FIELDS_*` remains independent of JSON. See the
[endpoint round trip](../../opensf/tests/serialization/ModelV2RoundTrip.cpp)
and [health adapters](../../opensf/tests/serialization/HealthAdapters.Test.cpp).
`check_modules.py` keeps `JsonFields.h` private to the legacy module and
`JsonWire.h` and `EnumJsonSerializer.h` private to the wire module. It rejects
KTL and COM implementation headers in all three modules and prevents the
wire module from depending on the legacy module or the re-exporting facade.

Import [opensf.common.com](../../opensf/modules/common/com.cppm) for the native
`Common::ComPointer`, `ComUnknownBase`, `ComUtility`, `make_com`, async bases,
`ComCompletedAsyncOperationContext` and string results. Link
`opensf::common_com_module`. The provider uses the
original declarations, including `IUnknown` from `Unknwn.h`, so ownership
and interface identity are shared with header-based callers. It exports the
`make_com` templates directly with C++ linkage so that replication operations
can grant them access to private constructors. This is distinct
from `opensf.com`, the standalone SDK smart-pointer API.

`opensf.common.com.config` exposes `ComConfigStore` and `ComProxyConfigStore`
separately so ordinary COM consumers do not import internal configuration
interfaces. Both Common and its tests build without SDK compatibility headers.

Use `Common/ComPointerFwd.h` for pointer aliases and reference parameters.
For interface lists, include `Common/ComBaseImports.h` instead of importing
the module directly. It adds the calling convention, interface macros and
typed HRESULT helpers. Import generated interfaces from the relevant IDL
module. `Common/ComImports.h` adds the broader component and runtime contracts
for Transport and Hosting. Do not mix these imports with the Common COM
implementation headers or SDK compatibility headers.

Qualify standard library names with `std::` in native code and tests. Do not
use `using namespace std;`, even inside a function. A narrow using declaration
such as `using std::swap;` is appropriate when relying on argument-dependent lookup.

Use `import std;` directly in implementations that use standard library names,
even if another import or header makes them visible. In a named module, put
it after the module declaration. Keep direct includes in shared headers and
the global module fragment. For instance, [FileState.h](../../src/prod/src/ServiceModel/management/FileStoreService/FileState.h)
uses `<iosfwd>` to declare a string return type, while
[FileState.cpp](../../src/prod/src/ServiceModel/management/FileStoreService/FileState.cpp)
imports `std` for the definition. Keep headers that supply macros such as
`<cerrno>` for `errno`.

Link the compiling target to `Common` and set `CXX_SCAN_FOR_MODULES ON`
on the target in its CMake directory. See
[ServiceModel](../../src/prod/src/ServiceModel/lib/CMakeLists.txt) and
[ClientServerTransportType.cpp](../../src/prod/src/ServiceModel/ClientServerTransportType.cpp).
CMake scans module interfaces automatically; other sources are not
scanned unless explicitly enabled. Imports do not supply preprocessor macros.
Keep the direct headers for macros and check for indirect formatting
includes that would defeat the parsing savings.

The formatting module also supplies `VariableArgument` for implicit conversions in
formatted assertions. Keep `Common/AssertWF.h` for the assertion macros;
see [AsyncOperationState.cpp](../../src/prod/src/Common/AsyncOperationState.cpp).

### Measuring a module migration

Build the target first so its module files and compiler response files are
current. Run the [timing tool](../../opensf/tools/compile_time.py) from the
repository root before and after a change:

```sh
cmake --preset linux-dev
cmake --build --preset linux-dev --target objects_Common
python3 opensf/tools/compile_time.py src/prod/src/Common/DateTime.cpp src/prod/src/Common/TimeSpan.cpp
```

The tool replays one compile database entry per `.cpp` into a temporary
directory, without replacing Ninja's objects. It reports the median of
three sequential runs (`--runs N`), including the Clang dependency scan for
module consumers. Compare the **total** column. This measures individual
warm compilations, not clean build time, linking or module generation.
Check `ninja -t deps` for indirect includes before converting more files:
sources that still parse most formatting dependencies may be slower.

### Enum diagnostics

For ordinary enums, implement the existing `WriteToTextWriter` hook with
`Common::WriteEnum(writer, value)` from `opensf.common.formatting`.
The module uses `magic_enum` to write the declared name or, if no name is
found, the decimal underlying value. For example, the DLL-host kind now
prints `Managed` instead of `ManagedAssembly`, and the upgrade phase prints
`Upgrading` instead of `InProgress`. These are diagnostic labels, not stable
serialization names. Keep manifest, public API and JSON conversions separate.
Keep explicit writers for flag combinations, special aliases and values
outside the default reflection range (-128 through 127).

## Reducing header dependencies

`linux-dev` exports `out/build/linux-dev/compile_commands.json`. All native
OpenSF targets build without precompiled headers (PCHs). Keep legacy
`add_precompiled_header` calls in the non-native branch only.
Include the matching header first, make it compile on its own, and
include the other headers the source uses directly. Do not include `stdafx.h`,
`Common/Common.h` or `Common/CommonCore.h` in these targets. The aggregates
remain available for legacy consumers in other components. The JSON integration
test uses focused query, health and placement declarations.

After the full `linux-dev` build, run `python3 opensf/tools/check_modules.py`
from the repository root. Native CI runs this [check](../../opensf/tools/check_modules.py)
before packaging tests. It rejects PCHs and the listed umbrella headers for
every native object, including unscanned sources and each compilation of
shared sources. No target registration is needed for these checks.
Only the corresponding SDK module provider may read each generated Fabric
IDL header directly. C IID definitions continue to build as C.
It rejects `using namespace std;` in native sources and their project headers,
and checks for a direct `import std;` when implementation or module code uses
`std::` names. For scanned objects it also compares Clang's import requirements with
CMake's module maps. Leave standalone registrations and other
header-only consumers unscanned when they do not import modules.

Native tests import `boost.ut` for registration and assertions. Import
`opensf.common.formatting` for SF formatting or `opensf.common.tracing`
for trace calls.
When a source is compiled by two targets, enable module scanning in both
CMake directories, as for [Expression.cpp](../../src/prod/src/Common/Expression.cpp).

The native `ServiceModel` library and `ServiceModel.Test` build without
PCHs. Module scanning is on for both targets, except for three resource and
registration sources in the library that need only headers.
`objects_servicemodel` has a zero PAL-header limit. Import the relevant
domain modules rather than including `ServiceModel.h` or the compatibility
SDK wrappers. Keep legacy SDK, COM and KTL declarations in the providers'
global module fragments. The parser, serializer, size estimator and
ModelV2 tests use focused model headers with Common imports.

[opensf.servicemodel.configstores](../../opensf/modules/servicemodel/configstores.cppm)
owns `PackageConfigStore` and `FileXmlSettingsStore`. Their `.cpp` files are
module implementation units, and FabricCommon imports the interface rather
than including the ServiceModel umbrella. The package reader also imports
the manifest module, which instantiates the weak-pointer assignment needed
by `make_shared` under Clang's delayed parsing. Move declarations this way
only when all callers can migrate together: module ownership changes C++
symbol names. Keep generated COM declarations and public C entry points
outside the named module.

The native ImageModel library and tests also build without PCHs.
[opensf.imagemodel](../../opensf/modules/imagemodel.cppm) exposes the layout
types shared with legacy header users and six COM factories. The concrete
COM classes live in the factory implementation units, not in the interface.
These units use `Common/ComBaseImports.h` and import `opensf.fabriccommon.internal`
for layout interfaces and IIDs. The layout module imports `opensf.win32.scalars`
for the factory signatures. The path builders do not import COM contracts.
The [file and folder naming rules](../../opensf/modules/imagemodel/names.cppm) and
[FabricCommon configuration loader](../../opensf/modules/fabriccommon/configloader.cppm)
are private modules of their respective targets. Both targets that compile
`CommonRuntime.cpp` (FabricCommonStatic and SfTestHost) scan it for imports.

Import [opensf.servicemodel.federation](../../opensf/modules/servicemodel/federation.cppm)
for `NodeIdGenerator` and its configuration from `opensf.servicemodel.configstores`.
This declaration-only interface uses eager
parsing and forward declares `NodeId` through the generator header; use
`ServiceModel/federation/NodeId.h` or a model import for the value type.
It does not include the Federation runtime.

[opensf.servicemodel.modelv2](../../opensf/modules/servicemodel/modelv2.cppm) compiles
the existing field declarations in its global module fragment. Import it
instead of including individual model headers that depend on the declaration
order in [ModelV2Types.h](../../src/prod/src/ServiceModel/modelV2/ModelV2Types.h).
The provider instantiates the duplicate checks' `unordered_set` operations
before Clang defers parsing their bodies in the importers.

The [Chaos](../../opensf/modules/servicemodel/chaos.cppm) and
[Naming](../../opensf/modules/servicemodel/naming.cppm) modules use the same pattern.
Their declarations are shared with header consumers through
[ChaosTypes.h](../../src/prod/src/ServiceModel/management/FaultAnalysisService/Chaos/ChaosTypes.h)
and [NamingTypes.h](../../src/prod/src/ServiceModel/naming/NamingTypes.h).
All production sources in these two ServiceModel directories skip the PCH.
Import `opensf.servicemodel.events` for structured
event writers, and include `Common/FormatHandler.h`
where delayed formatting templates require it, including in public string
parsing macros. `opensf.servicemodel.naming` also exposes `FabricSerializer`
for size estimation without importing a second copy of the KTL declarations.

For the other fault-analysis requests and results, import
[opensf.servicemodel.faultanalysis](../../opensf/modules/servicemodel/faultanalysis.cppm).
Fault Analysis and Chaos adapters import `opensf.fabrictypes` for public SDK
structures and enums, and use their ServiceModel modules for mode, progress
and status conversions. `EventContextMap.cpp` keeps `<map>` for Clang's
delayed template parsing.

The [resource monitor](../../opensf/modules/servicemodel/resourcemonitor.cppm) and
[hosting](../../opensf/modules/servicemodel/hosting.cppm) modules cover the ServiceModel
message types, not the hosting runtime. Their implementations also skip the
PCH. Keep `Common/EnumTraceMacros.h` for structured hosting events and
`<map>` in the two resource-report implementations that move maps; Clang
otherwise tries to parse delayed tree templates in the importer.
The legacy [ResourceMonitor public header](../../src/prod/src/ServiceModel/management/ResourceMonitor/public.h)
still supplies the aggregate headers to existing callers. The module uses
only [ResourceMonitorTypes.h](../../src/prod/src/ServiceModel/management/ResourceMonitor/ResourceMonitorTypes.h).

Use [opensf.servicemodel.health](../../opensf/modules/servicemodel/health.cppm) for health
reports, entity health, queries, statistics, filters, chunks and evaluations.
Health query, filter, aggregate, chunk and evaluation implementations import
`opensf.fabrictypes` for the public SDK structures and their `EX1` extensions,
and `opensf.common.error` for results. The health module exposes
`HMResource` and `PublicApiHelper` and instantiates the node chunk
list conversions so Clang parses the templates before other lists use them.
`ServiceModel::HealthStateFilterMask` and health counters use `std::uint32_t`.
Convert to SDK fields in the public API adapters. Use `opensf::invalid_replica_id`
for the SDK sentinel without including the generated header for its macro.
Health Manager's query arguments use `opensf.json`. `HealthEventsFilter`
and the seven `*HealthStatesFilter` types share `HealthStateFilterHelper`'s
numeric conversion. Statistics filters preserve explicit `false` and leave
missing or null fields unchanged. The singular `*HealthStateFilter` types
belong to nested chunk queries and bind their existing fields directly to Glaze.
The events module instantiates each health trace writer arity so importers
do not need `Common/TraceEventWriter.h` with Clang's delayed parsing.
The health module owns the filter-list JSON and duplicate-check container
instantiations used by `ClusterHealthChunkQueryDescription`. It also exposes
`opensf::auto_sequence_number` and `opensf::health_report_infinite_ttl`
from the SDK. Map `TimeSpan::MaxValue` to the infinite TTL before checking
that finite durations fit the unsigned 32-bit seconds field.
The aggregated state array serializers live in
[HealthStateTypes.h](../../src/prod/src/ServiceModel/HealthStateTypes.h)
so entity health and query wrappers share the same definitions. Keep derived evaluations
with their activator specializations in
[HealthEvaluationTypes.h](../../src/prod/src/ServiceModel/HealthEvaluationTypes.h).
Import [opensf.servicemodel.events](../../opensf/modules/servicemodel/events.cppm)
for `ServiceModelEventSource`, including in Naming. Where Clang sees the same `__declspec(property)`
in multiple module fragments, call its declared getter directly.

Use [opensf.servicemodel.manifest](../../opensf/modules/servicemodel/manifest.cppm) for
application and service manifests, packages, `RolloutVersion`, policies,
deployment descriptions, schema names, `Parser` and `Serializer`.
Use [Common/XmlFwd.h](../../src/prod/src/Common/XmlFwd.h) in headers that
only declare XML methods taking `XmlReaderUPtr` or `XmlWriterUPtr`. Import
`opensf.common.xml` for reader and writer operations and `XmlException`,
and `opensf.common.error` for the returned `ErrorCode`. Only
`opensf.common.xml.interfaces` includes `xmllite.h`. The implementations
use `Common/XmlImports.h` for the interface and COM method macros.
The XML module instantiates the shared attribute
templates before Clang's delayed parsing in consumers. Keep `Common/TextWriter.h` in
`ContainerNetworkPolicyDescription.cpp` and `NetworkPoliciesDescription.cpp`
for Clang's delayed writer templates. The legacy aggregate and
module share [ManifestTypes.h](../../src/prod/src/ServiceModel/ManifestTypes.h)
and [DeploymentTypes.h](../../src/prod/src/ServiceModel/DeploymentTypes.h).
Keep the direct entry-point header in `ExeEntryPointDescription.cpp`: its
working-folder helpers have internal linkage.
`ServicePackageDescription.cpp` uses [NetworkTypeNames.h](../../src/prod/src/ServiceModel/NetworkTypeNames.h)
for the network strings without the SDK conversion declarations.

The version implementations import
[opensf.servicemodel.upgrades](../../opensf/modules/servicemodel/upgrades.cppm)
for the existing rollout, application and service package version classes.
They do not need the serialization field macros.

[opensf.servicemodel.failover](../../opensf/modules/servicemodel/failover.cppm) covers
the failover models, including service descriptions, scaling policies, safety
checks and upgrade progress, not the Reliability runtime. It shares
[ServiceDescriptionTypes.h](../../src/prod/src/ServiceModel/reliability/failover/ServiceDescriptionTypes.h)
with Naming and the event interface. Export each enum's text writer and
SDK conversions alongside the enum so consumers can resolve them without
including the legacy enum header.

Use [opensf.servicemodel.query](../../opensf/modules/servicemodel/query.cppm) for query
arguments, paging, network queries, load metrics and replicator status.
[opensf.servicemodel.queryresults](../../opensf/modules/servicemodel/queryresults.cppm)
provides application, service, node and deployment results. The
[upgrades module](../../opensf/modules/servicemodel/upgrades.cppm) covers application
and fabric upgrades, provisioning and the ClusterManager message types.
`SingleInstanceApplicationUpgradeDescription.cpp` combines its imported
upgrade base and ModelV2 payload with a direct header for the derived type.

[opensf.servicemodel.storage](../../opensf/modules/servicemodel/storage.cppm) covers
ImageStore and FileStoreService models. For resource, secret, token and
orchestration messages use
[opensf.servicemodel.management](../../opensf/modules/servicemodel/management.cppm).
`Secret.cpp` clears its value with `opensf.os.system` and validates ASCII
names without a platform-specific regular expression.

Use [opensf.servicemodel.replication](../../opensf/modules/servicemodel/replication.cppm)
for the replication settings, configuration package interfaces and COM results.
[opensf.servicemodel.security](../../opensf/modules/servicemodel/security.cppm)
provides the ACL, security settings and credential types. The OS identity
backend owns Windows token membership checks.

The query factory imports its payload modules before expanding the wrapper
registrations. Clang can select delayed `unique_ptr` serialization and
ordered-map operations from any of the imported global fragments. Keep
the representative instantiations in the providers, not in `ListPager.cpp`
or `QueryResultHelpers.cpp`. The query
activation round trip runs in `OpenSF.ManagementSubsystem.Test`, which links
the RepairManager factory required by `QueryResultHelpers::CreateNew`.

The native `Transport` library, `SfTransportModules`, `Transport.Test` and
`OpenSF.TcpLoopback.Test` have zero PAL-header limits. Module scanning
includes the counter and configuration registrations. Use
`Common/ComponentImports.h` for Common declarations alone and
`Transport/ComponentImports.h` for the ServiceModel security contracts and
transport trace macros. For message bodies and headers, follow those imports
with `Transport/MessageDeclarations.h`. Callers without the component imports
use `Transport/MessageTypes.h`, which supplies the prerequisites for the same
declarations. The shared Common and ServiceModel security providers
still compile against platform headers. The module audit rejects reverse
includes of Transport headers in those two providers.
Keep the focused connection, buffer and
security declarations separate; packet framing does not require the socket
implementation or the full security context.

Linux `SecBuffer` and `SecBufferDesc` mirror SSPI's two 32-bit fields and
native pointer. Check the combined negotiation token length before merging
message fragments. Use OpenSSL's `size_t` BIO calls and check the pending
output length before narrowing it to the descriptor's 32-bit byte count.
For TLS records, pass the return value of `SSL_read_ex` to `SSL_get_error`,
not the byte count. A clean shutdown returns zero bytes; `SSL_ERROR_WANT_READ`
means the receiver needs more input.

Use [ClaimsHandlers.h](../../src/prod/src/Transport/ClaimsHandlers.h)
for the datagram claims callbacks. `IDatagramTransport` only needs forward
declarations of `TransportSecurity` and `SecuritySettings`. Include their
definitions where code constructs or accesses them, not in shared transport
bundles. `check_modules.py` checks the datagram interface, client transports,
replication demuxer and failover messages for these transitive dependencies.

For Transport's serialized action, actor, ID, IPC, request instance and
connection headers, import
[opensf.transport.headers](../../opensf/modules/transport/headers.cppm).
Use the matching enum header for its values and non-member text writer.
Use `std::uint32_t` for IPC process IDs and `std::int64_t` for request instances.
`Common::SfStatus` preserves stream status values. A negative status
fails a success check, but use `FabricSerializationStatus::IsError` where
the serializer distinguishes warnings from errors.
Use [opensf.transport.buffers](../../opensf/modules/transport/buffers.cppm)
for byte ranges, chunk iterators and streams. It parses the Common Bique
and byte serialization templates eagerly. The
[message interface](../../opensf/modules/transport/messages.cppm) exposes
`Message`, `MessageHeaders` and the header types used with them; import it
alone rather than also importing the buffer and header interfaces. Transport
interfaces and `opensf.servicemodel.security` parse templates eagerly, so
consumers can instantiate stream and message templates without KTL headers.
Use [opensf.transport.events](../../opensf/modules/transport/events.cppm)
for structured events. Keep explicit `extern`
on the definitions of namespace-scope `const` globals exposed through
module using-declarations so that header consumers can still link them.

[opensf.transport.endpoints](../../opensf/modules/transport/endpoints.cppm)
provides the endpoint, listener and TCP address helpers. The in-memory
transport and its address table belong to a
[private module](../../opensf/modules/transport/memory.cppm); only its factory
is exported. IPC and unreliable transport use
[module-owned event sources](../../opensf/modules/transport/internal/events.cppm).
Their constructors are defined in an implementation unit so the interface
can forward-declare `MessageId` and parse eagerly without KTL.

The native Linux build must not define `_WIN64`: it makes OpenSSL select
Windows headers and pulls Winsock into `Common/Types.h`. Use pointer width
for ABI decisions, not an OS macro. `Transport/OpenSsl.h` still hides the
define for the legacy PAL build. Transport uses `opensf.os.network` for
hostname resolution and local address discovery. Keep resolver errors
distinct from POSIX `errno`.

Native `TcpServiceCommunication`, `SfTcpProtocol` and
`TcpServiceCommunication.Test` have zero PAL-header limits.
[opensf.communication.tcp.protocol](../../opensf/modules/communication/tcp/protocol.cppm)
owns the TCP service communication constants and reply helper. The concrete
service location, client ID, error and async headers are private to
[ServiceCommunicationHelper.cpp](../../src/prod/src/Communication/TcpServiceCommunication/ServiceCommunicationHelper.cpp).
Use the `Protocol` operations for both shared streams and individual messages.
Keeping the field macros in the implementation unit avoids exposing delayed
KTL templates to clients and listeners. A missing client ID leaves the
caller's fallback unchanged, and a missing async flag means one-way delivery.

The [opensf.api.communication](../../opensf/modules/api/communication.cppm)
module owns the request, open and close contexts, six callback proxies and the
batch disposal operation. `SfApiModules` exposes the four factories to tests.
Use `Common/ComImports.h` for the adapters: it imports the generated interfaces
and IIDs from `opensf.fabricruntime.contracts` and the Common COM helpers.
Include `Transport/ComponentImports.h` first when using messages or transport
settings. Both API targets build without SDK compatibility headers.

The service communication loopback test queries the message sender and uses
it after releasing the client reference. `FragmentedHeaderAndSharedBodyLifetime` checks
that a split header is reassembled without copying the remaining body and
that disposal waits for the last shared transport message.

Use `ComFabricTransportMessage::Create` and
`ComFabricServiceCommunicationMessage::Create` to wrap native messages.
They validate sizes before constructing a COM object and return failures
as HRESULTs. Check each segment for scatter/gather output, but check the
combined byte count before copying into a single `FABRIC_MESSAGE_BUFFER`.

Native `LeaseAgent` uses direct Common and Transport dependencies instead
of a PCH. `LeaseAgent.h` imports [opensf.lease.types](../../opensf/modules/lease/types.cppm)
for the driver endpoint, lease durations and ABI types. The module
uses the same tagged declarations as the driver. The driver, its adapters
and tests import [opensf.lease.api](../../opensf/modules/lease/api.cppm)
for callbacks and entry points. Only this provider includes `leaselayerpublic.h`.
Keep Federation and management code on the types-only interface.
The private LeaseAgent [event module](../../opensf/modules/lease/events.cppm)
owns the TTL trace declaration; the implementation unit retains the
process-lifetime registration. Only `LeaseConfig.cpp` skips scanning.
CMake selects the Windows disk-probe heartbeat or the Linux in-process
driver, which does not use a disk probe. The Windows write callback retains
the probe file until `AsyncFile::EndWriteFile` completes.
The Linux `Lease` driver uses `LeaseTypes.h` for shared driver declarations
and `Transport/BufferTypes.h` only in its transport implementation. Its
public API reports Win32 error values in `errno`, not POSIX error numbers.
Capture failures immediately with `opensf::os::last_error()` in shared
code. Internal registration uses `ktl::status::succeeded` so pending counts
as success. A remote agent's `Common::ManualResetEvent` stays signaled after
its last reference is released. Cleanup either polls it or waits for it.

Lease durations are signed 32-bit milliseconds. `LeaseAgent::TryGetLeaseMilliseconds`
maps `TimeSpan::MaxValue` to the driver's infinite TTL and reports
`InvalidParameter` if finite milliseconds do not fit. Multiply by
`Common::TimeSpan::TicksPerMillisecond` to compute 100 ns ticks in 64 bits.
Widening after multiplication overflows for grants longer than 214,748 ms.
`LeaseAgent` reads expiration into the driver's native `LONG` and `LONGLONG`
outputs. It publishes the 32-bit TTL and 64-bit kernel time together only
on success. Use fixed-width types in the internal arbitration callbacks too.
Lease list counts and byte lengths stay unsigned 32-bit values on the wire.

Native `Federation`, `SfFederationRanges`, `Federation.Test` and
`FederationLoopback.Test` have zero PAL-header limits. Both test targets
scan `SiteNodeHelper.cpp`. Only `IMessageFilter.cpp` skips module scanning
in the library. `Federation/ComponentImports.h` supplies Transport and
the failover node types. `Federation/SiteNodeImports.h` adds `opensf.node.services`
for Lease, Store and health reporting. The node services provider itself uses
`Federation/SiteNodeTypes.h` to avoid a self-import. Both paths include
`Federation/SiteNodeDeclarations.h`. Parse the library and tests eagerly
so imported and textual Transport templates share one definition.
The private [Federation event module](../../opensf/modules/federation/events.cppm)
owns the site, arbitration, vote, broadcast and point-to-point trace sources.
Keep the constructors in the implementation unit so the interface can
forward-declare message, node and vote types and parse eagerly.

The private [receiver module](../../opensf/modules/federation/receivers.cppm)
returns existing one-way and request context pointers to the routing,
broadcast and multicast managers. Keep the concrete receivers in their
implementation units so the factory interface does not need the message
serialization headers.

[opensf.federation.ranges](../../opensf/modules/federation/ranges.cppm) owns
the table of outstanding broadcast ranges. Include `NodeIdRange.h` with
its `NodeId` prerequisite when using the table: the node and range wire
types remain shared with header-based callers. This is separate from
`opensf.servicemodel.federation`, which provides node ID generation.

Native process-only Hosting builds without including PAL headers. This
includes `Hosting2`, its module providers (`SfHostingGuest` and
`SfHostingNetwork` included), `Hosting2.Test` and `FabricHost`. The shared
`SfComponentModules` target compiles four interfaces without SDK compatibility
headers. It must not include Hosting2 headers:

- [Common components](../../opensf/modules/common/components.cppm) supplies
  configuration, async operations, process and account APIs, tracing,
  serialization and typed platform values.
- [Runtime contracts](../../opensf/modules/fabricruntime/contracts.cppm)
  exposes SDK interfaces and IIDs. Only COM implementations need
  `Common/ComImports.h` for the MIDL calling convention and interface lists.
- [Deployment](../../opensf/modules/servicemodel/deployment.cppm) supplies
  manifest, layout, query result and transport declarations.
- [Node services](../../opensf/modules/node/services.cppm) supplies Federation,
  reliability, management client and KTL log interfaces.

Include `Common/ComponentImports.h`, `Hosting2/DeploymentTypes.h` or
`Hosting2/NodeServiceTypes.h` before the local declarations that need them.
They import the upstream definitions and retain the textual macros that
generate local class members. For shared Hosting bundles, use `*Declarations.h`
after the imports or `*Types.h` for the same declarations with their textual
prerequisites. The shared interfaces and Hosting providers parse templates eagerly.

The private
[process module](../../opensf/modules/hosting/process.cppm) owns the Linux
startup worker, queue and fork/exec path. `StartProcess` waits for the
worker to consume the borrowed arguments; the exit callback remains
asynchronous. The module supplies the wait callback, SID-to-UID conversion
and Ctrl-C exit status. The Linux activator, startup worker, activation
context and console redirector use native process IDs and exit codes
without PAL headers. The private [configuration module](../../opensf/modules/hosting/config.cppm)
supplies the singleton declarations, hosted-service map and COM settings
result. Include `Common/ComponentConfigMacros.h` for singleton definitions.
Include `Common/Global.h` only when `opensf.common.components` does not already
supply `Global` and `make_global`.

The [IPC](../../opensf/modules/hosting/ipc.cppm),
[activation](../../opensf/modules/hosting/activation.cppm) and
[registration](../../opensf/modules/hosting/registration.cppm) interfaces
expose existing wire types to Hosting implementations without changing
their linkage. Import `opensf.common.error` in reply implementations instead
of including `Common/ErrorCode.h`. The activation managers still use the
same declarations through headers. The activation module provides the process,
container, endpoint and overlay-network messages, including the nested map
serializers. Keep `<map>` visible when moving `ContainerActivationArgs`
with delayed template parsing.
`ProcessActivationMessagesRoundTrip` checks the process ID, 64-bit timeout,
the legacy three-field activation reply (no application service ID), endpoint
and firewall policy ports, and the registration reply's lease handle,
directory map and shared-log settings.

The private [COM module](../../opensf/modules/hosting/com.cppm) supplies
the code-package host and service factory proxies and the node context
result. The result owns its native node context; a directory lookup returns
an independent COM string that can outlive the context. The host container,
runtime registration and package activators share `HostComAsyncOperationContext`.
It exposes `IUnknown`, `IFabricAsyncOperationContext` and the concrete
operation's class ID, which `End` uses to recover the operation.
`NonActivatedHostContextLookup` checks that a queried interface survives
release of the original pointer and returns the non-activated host error.

The private [package module](../../opensf/modules/hosting/packages.cppm)
returns the existing code, configuration and data package COM interfaces.
The provider keeps the concrete classes and COM interface lists private
and instantiates the three factories. The implementation units populate
each package's heap from imported manifest types. The native and COM
activation contexts import the package interfaces and use signed 64-bit
change handles. Keep the private change comparison and notification templates
in `CodePackageActivationContext.cpp`, where all three package specializations
are defined. `CodePackageChangeNotifications` swaps package manifests in a
private fixture copy to check removal and unregistration. The `Hosting2.Test`
sources use imports and direct prerequisites instead of runtime umbrellas.

The [guest service module](../../opensf/modules/hosting/guest.cppm) owns
completed COM operations, secondary package event naming and the two guest
service factories. It formats endpoint addresses using the endpoint module's
JSON wrapper. The factory classes remain private. `GuestServicesOutliveFactories`
checks that both services can close after the factories are released.
The guest host must outlive the services, which borrow it.
`GuestServiceTypeInfo` remains header-defined for package and proxy callers.

The private [activator module](../../opensf/modules/hosting/activators.cppm)
creates the in-process and single-package activators behind the existing
shared base pointer. The in-process path still calls the host manager;
the single-package path still sends IPC. `SinglePackageActivatorSelection`
checks the activator-host flag, reuse of the selected activator and
registration and removal of a 64-bit event handler through COM. Use
[Hosting.Protocol.h](../../src/prod/src/Hosting2/Hosting.Protocol.h) for
IPC action names without pulling in the protocol payload umbrella.

The private [host module](../../opensf/modules/hosting/hosts.cppm) supplies
the in-process, single-package, multi-package and non-activated hosts,
guest activation manager and runtime implementation. It exposes the
code-package and service-registration messages for both sides of the host
IPC boundary. Its importers do not need the KTL
and COM headers of `ApplicationHostTypes.h`. Both sides of host and runtime
registration use [HostRegistrationMessages.h](../../src/prod/src/Hosting2/HostRegistrationMessages.h).
The provider owns creation and deletion of per-host KTL systems. Shared
and global systems remain borrowed. The host stores the log manager
through its underlying `KSharedPtr` so only the node services interface needs
[LogManagerTypes.h](../../src/prod/src/data/logicallog/LogManagerTypes.h).
Include `ApplicationHostType.h` where traces format the host type so the
enum's `WriteToTextWriter` overload is visible. `CloseHostLeaseMonitor`
checks that closing a monitor overrides a cached future expiration for
both direct and IPC leases.
The registration module also supplies the host, runtime and factory tables.
The node services interface and the header-based registration callers use
[SharedLogSettingsTypes.h](../../src/prod/src/ktllogger/SharedLogSettingsTypes.h)
to keep the KTL log ID and fixed-width path serializers visible.

The [proxy module](../../opensf/modules/hosting/proxies.cppm) supplies the
activation table, host proxies and node-side host, runtime and service-type
state managers. It exposes registration requests and replies on the
node side. For non-activated hosts use `OpenProcessForWait` from the process
module with its wait-only default. The proxy's `OpenHostProcess` requests
limited query access; `ActivatorRequestor` requests full query access only
when it needs the client's account. Compile the private in-process and
multi-package proxy implementations eagerly for their allocation and
atomic operations. The single-package proxy stays header-defined because
the activation table needs its concrete type for resource reporting.
`HostingHealthManager` imports the health client and the message header
replacement used to forward application host reports to Health Manager.
The private [Hosting events module](../../opensf/modules/hosting/events.cppm)
owns the structured trace writers and the single `hostingTrace` registration.
The [implementation](../../src/prod/src/Hosting2/HostingTraces.cpp) imports
the activity and version types without KTL serialization headers.

The [address module](../../opensf/modules/hosting/addresses.cppm) owns the
IPv4, CIDR and MAC helpers used by the flat and overlay address pools.
The [NAT module](../../opensf/modules/hosting/nat.cppm) owns three nested
aggregates. Their `static constexpr bool json_omit_empty = true` tells
`opensf.json` to omit empty strings and containers but retain `CheckDuplicate`
even when false and `Ipam` even when empty. The private
[network module](../../opensf/modules/hosting/network.cppm) supplies the
flat IP XML reader, overlay JSON payloads and IPAM timer dependencies.
The reservation pools use native containers without XML or JSON headers.
The network inventory
agent uses the existing Federation and failover interfaces without their
component umbrellas.

The private [account module](../../opensf/modules/hosting/accounts.cppm)
owns local, managed service and token accounts. `SecurityUser` and
`ISecurityPrincipal` keep their shared identities so existing activation
managers can use the factory results and cross-cast local users. The module
also supplies the header-defined domain and built-in accounts and adapts
well-known SID creation. Use `Common/SecurityPrincipalHelper.h` for principal
operations. Common selects Linux or Windows implementations in CMake.
Managed service account setup remains Windows-only. The private
[principals module](../../opensf/modules/hosting/principals.cppm) supplies
the application and node principal managers. Application group names use
the unsigned 32-bit package counter from the activation request.
Linux SF account policy
lives in `Common/LinuxAccounts.cpp`, including `WF-Int-` shadow users for
group comments and the File Store primary-group rules. A group without its
shadow user returns `InvalidState`: reading a comment neither deletes the
group nor tells Hosting to create a duplicate. The Linux backend
passes arguments directly to the account tools and supplies `chpasswd`
input over stdin. The Hosting2 tests inject a command runner so they never
provision or delete system accounts.

The private [endpoint module](../../opensf/modules/hosting/endpoints.cppm)
provides endpoint reservations, service-package network assignments and port
ACL and certificate callbacks. Ports and reference counts use `unsigned int`; the
firewall port list uses signed `std::int32_t` to match the activation IPC
contract.

Keep `ServiceModel/ServiceModel.h` out of converted
files. Define trace field registration in the implementation so value
headers need only declare `TraceEvent` and `TraceEventContext`.
In native sources, shared headers and module interfaces, use
`import opensf.fabrictypes;` for the
[public SDK declarations](../../opensf/modules/fabrictypes.cppm) or
`import opensf.fabrictypes.internal;` for internal types.
The internal module re-exports the public types, so only one import is needed.
Keep `IUnknown` out of the type providers. In a source that also needs
`<Unknwn.h>` (including through `Common/ComPointer.h`), include it **before**
importing COM modules so Clang sees its UUID only once. Include the specific
headers for SAL, HRESULT values and calling-convention macros; imports do
not define macros.

### Fabric COM IDL modules

Import the SDK interface directly instead of creating a component module to
repeat its declarations. Runtime and Client both re-export FabricCommon and
the public SDK types:

```cpp
import opensf.fabricruntime;
import opensf.fabricclient;
```

Use these imports in native implementations and component module interfaces.
Place imports with the other module imports unless a local header needs
the declarations first. An internal module such as
`opensf.fabricruntime.internal` also re-exports its public counterpart.

Each MIDL header has a checked-in interface under `opensf/modules`.
`FabricRuntime.h` maps to [opensf.fabricruntime](../../opensf/modules/fabricruntime.cppm)
and `FabricRuntime_.h` to [opensf.fabricruntime.internal](../../opensf/modules/fabricruntime/internal.cppm).
Include platform headers and prerequisite wrappers in the global module
fragment, then `export import` each prerequisite and include the original
MIDL header inside `export extern "C++"`. The linkage block keeps forward
declarations and definitions attached to the global module, including
definitions inside MIDL's own `extern "C"` blocks. This exports the header's
declarations without copying them or maintaining a name list. The existing
C sources still define the IIDs.

`opensf_import_fabric_types` makes the public modules available to native
COM consumers. Link internal modules privately on the adapters that need
them (for example `opensf::fabricruntime_internal_module`); the SDK-free
and type-only target policies still exclude COM. Keep component modules for
wrapper classes, implementation helpers and narrow application interfaces.

MIDL headers use quoted sibling includes. Only the IDL providers have the
build tree's `opensf/sdk-imports` overlay on their include path.
`midl-FabricRuntime.h` links to the original, while `FabricRuntime.h`
imports its compiled module. When adding a provider, list its prerequisites
in [FabricIdl.cmake](../../opensf/cmake/FabricIdl.cmake) to match its
`export import` declarations. CMake does not parse the MIDL include graph.

`check_modules.py` rejects overlay dependencies outside the providers and
raw SDK include directories in compiler commands. Include non-MIDL status
codes as `"prebuilt/internal/SfStatus.h"`. Enable module scanning even for
sources that import only through a header.

For `ToPublicApi` adapters, include `Common/ScopedHeap.h` and import
`opensf.fabrictypes` for the SDK result structures. The heap header does
not supply Windows types, SAL annotations or formatting conversions. Keep
the heap alive while the caller reads its items, strings and arrays.
`AddItem<T>` returns a borrowed `T *` to aligned, zeroed storage for an SDK
structure. Pass `*item` to output references and `item` to pointer fields;
never delete it. `AddArray<T>` returns a zero-initialized, heap-backed
`std::span<T>`. Use `.data()` at the SDK boundary. An explicit zero-length
allocation has a non-null pointer;
use a default span when the API requires null for an empty list. `AddString`
copies the full UTF-16 string and terminator; only `AddString(s, true)`
returns null for an empty string.

Check one source without rebuilding the library. The `clang-tidy` step is
optional and uses Ubuntu's `clang-tidy-21` package:

```sh
cmake --preset linux-dev
build=out/build/linux-dev
obj=src/prod/src/Common/lib/CMakeFiles/objects_Common.dir/__/crc.cpp.o
cmake --build --preset linux-dev --target "$obj"
ninja -C "$build" -t deps "$obj"
clang-tidy-21 -p "$build" -checks='-*,misc-include-cleaner' \
    -warnings-as-errors=misc-include-cleaner src/prod/src/Common/crc.cpp
```

Check the dependency list for `cmake_pch`, `stdafx.h` and indirect umbrella
includes. To keep edits to a leaf header from rebuilding unrelated targets,
move its include out of `Common.h` and into its actual callers, as for
`Common/crc.h` and `Common/Math.h`. Rebuild the affected callers and tests.

Use `Common/EnvironmentMap.h` for the case-insensitive environment map
without pulling in the environment APIs and text tracing. `Common/Environment.h`
does not require SDK headers on Linux. Its unsuffixed variable lookup, update
and expansion methods forward to the existing `W` entry points. Read SF
environment blocks as NUL-separated UTF-16 strings, not with the host
library's `wcslen`. `FabricEnvironment.h`, `RegistryKey.h` and `TraceSession.h`
also work without SDK headers on Linux. For file-backed numeric settings,
convert SF strings to UTF-8 before calling the C library. `RegistryKey` reads
decimal values; `FabricEnvironment` detects the base from the prefix. Use
`Common/PlatformString.h` for `StringT`, `StringLiteralT` and `GlobalStringT`
without the rest of `Common/Utility.h`.

Use `Common/StringLiteral.h` for literal views and
`Common/StringCollection.h` for `StringCollection` and
`StringMap`. These remain available through
`Common/Types.h`, but including that header also pulls in the certificate
types and OpenSSL. Enum headers that only declare `WriteToTextWriter` can
forward-declare `Common::TextWriter`. Import `opensf.common.formatting`
in migrated implementations for `w << value`. Header-based implementations
need `Common/TextWriter.h` and `Common/VariableArgument.h`.

For `formatString` and `wformatString`, import `opensf.common.formatting` or
include `Common/FormatHandler.h` without the tracing providers. The helpers
accept variadic arguments, including more than 14 values. `TextWriter::Write`
packs only the supplied arguments into a stack array and formats the span
synchronously. Do not retain the span or the borrowed values. The packing
step does not allocate; output strings and UTF-16 conversion can still allocate.
Integer conversion uses `std::to_chars` with SF-specific padding, prefixes
and format syntax (for example `{0,08:x}`).

`TextWriter::WriteBuffer` borrows a `std::span<char const>` or
`std::span<wchar_t const>` for the duration of the write. Pass strings
directly, or use a subspan for a slice. A span over a literal includes
its terminator, so use `writer.WriteBuffer({"ok", 2})` to write just `ok`.
Embedded nulls are data. File writers write the underlying bytes, including
two bytes per UTF-16 code unit; the Linux console converts the bounded
UTF-16 range to UTF-8.

`Common/TryParse.h` declares the non-throwing
numeric parsers; `Common/Parse.h` also provides the throwing wrappers.
Use `Common/Global.h` for `Global<T>` and `make_global`, or just
`Common/GlobalFwd.h` for references and pointers to process-lifetime globals.
`Global.h` no longer includes the writer definitions. Import formatting or
include `Common/VariableArgument.h` where a global's value is formatted.
In headers, include `Common/Guid.h` and `Common/ErrorCode.h` directly for those values.
Their serialization methods live in `FabricSerializer.cpp` so using a GUID or
checking an error does not require the serialization framework.
`Common/SizeEstimatorHelper.h` forward-declares `Federation::NodeId` and
`Common::LargeInteger`. The two-word estimate and high-word-first
serialization for `LargeInteger` live in `Common/FabricSerializer.cpp`.

Include `Common/TimeSpan.h`, `Common/DateTime.h` or `Common/StopwatchTime.h`
directly for the corresponding time value. Their signed 64-bit tick encoding
is implemented in `FabricSerializer.cpp` so time arithmetic does not pull
in the serialization framework. `Common/RwLock.h` only forward-declares
`TimeSpan`; include its definition when passing a timeout.

Use `Common/TraceEventContext.h` to populate event descriptors,
`Common/TraceEventWriter.h` to declare structured events, and
`Common/TextTraceWriter.h` for text tracing. The descriptor header does not
need the provider, sinks or serializer. Linux packaging copies the checked-in
event manifests from [manifests/components](../../src/prod/manifests/components);
native tracing does not generate them.

### Migrating text traces

Existing `WriteInfo`, `WriteWarning`, `WriteError`, `WriteNoise` and dynamic
`WriteTrace` calls keep SF formatting. They and the global `TraceInfo`,
`TraceWarning`, `TraceError` and `TraceNoise` helpers accept variadic
arguments with or without a `std::wstring` trace ID. Use `.Fmt` or `.FmtWide`
on a writer for compile-time checked standard format strings. All paths check
the same sinks before rendering and use the existing SF text event.

```cpp
Trace.WriteInfo("Worker", "node={0,08:X}", node);
Trace.WriteInfo.Fmt("Worker", "node={:08X}", node);
Trace.WriteInfo.FmtWide("Worker", L"timeout={}", timeout);
Trace.WriteTrace.Fmt(level, "Worker", "node={} started", node);
Trace.WriteTrace.FmtWideWithId(level, "Worker", traceId, L"node={} failed: {}", node, error);
```

Pass `Common::Guid`, `Common::ErrorCode`, `Common::TimeSpan`, `Common::DateTime`,
`Common::StopwatchTime`, `Common::NamingUri` and `Federation::NodeId` directly.
Their standard formatters preserve SF text. For other types with `WriteTo`
or `WriteToTextWriter`, use `opensf::as_text(value)` to borrow the value for
the current call. These formatters also work with `std::format` outside
tracing: import `opensf.common.formatting` or include `Common/StdFormat.h`
alongside the type's own header. Passing `ErrorCode` to a trace writer
still marks it read even when tracing is disabled.

Use `.Fmt` for UTF-8 strings. It converts the completed message to SF UTF-16
before dispatch. Prefer `.FmtWide` for SF values and `std::wstring` arguments:
it formats directly in UTF-16, so adapted values never need to pass through
UTF-8. Pass wide strings directly on this path. Use `.FmtWideWithId` when
passing a trace ID so wide literals cannot be mistaken for format strings.
None of these methods changes sink encodings.

Plain wide fields such as `{}` and `{0}` stream SF text directly
into the format destination without an intermediate `std::wstring`. Explicit
string specifications such as `{:>12}` or `{:.4}` use a temporary string so
the standard formatter can measure and format the complete field. The final
message and the value's own `WriteTo` implementation can still allocate.

Keep runtime formats and SF-only specifiers on the legacy path. See the
[process-exit cache](../../src/prod/src/Common/ProcessWait.Linux.cpp) for
checked integer fields and direct `TimeSpan` and `StopwatchTime` formatting.

To compare disabled calls and formatting to UTF-16 without sink I/O, use
an optimized build. The numeric case measures ASCII widening. The `TimeSpan`
case compares formatting the same SF value via UTF-8 and directly in UTF-16.

```sh
cmake --preset linux-release
cmake --build --preset linux-release --target OpenSF.TextTraceWriter.Test
(cd out/build/linux-release/opensf/tests && ../../test/OpenSF.TextTraceWriter.Test --perf)
```

### Header diagnostics

Clang 21 can suggest private glibc headers instead of their public
interfaces. Keep the public includes. For those sources, add
the following argument to the `clang-tidy-21` command:

```sh
-config='{CheckOptions: {misc-include-cleaner.IgnoreHeaders: "bits/types/struct_timeval[.]h"}}'
```

## Continuous integration

The [Native CI workflow](../../.github/workflows/native.yml) runs on pull
requests, pushes to `main` and manual dispatch. The independent Windows job
uses Visual Studio 2026's `clang-cl` to build KTL, the in-process logger and shim,
Serialization and the portable OpenSF modules. It runs the
[KTL tests](#ktl-library-targets), `SerializationRoundTrip`, the shared and
Windows-specific OS tests, and the UTF-16, synchronization, networking and
certificate selection tests. `OpenSF.Net.Test` exercises the same `opensf.net.tcp`
backend as Transport, including socket handoff between Asio contexts, fragmented
writes, half-close and cancellation. The `windows-ktl` preset does not build SF
Transport or run `Transport.Test`.

The Linux job builds the full `linux-dev` preset once on Ubuntu 26.04 with
Clang 21, using Ninja and LLD defaults. It checks platform conditionals and
SDK layouts and names immediately after configuration, before compiling.
Module, PAL and KTL shim checks run after the build because they inspect
compiler outputs.
It uses [Mozilla's sccache action](https://github.com/mozilla-actions/sccache-action)
with the GitHub Actions cache for compiler outputs and reports cache statistics
at the end of the job. Only builds on `main` write compiler cache entries.
Pull requests and manual runs on other branches can reuse matching entries
from `main` but compile misses without saving them.

Both build jobs use [lukka/run-vcpkg](https://github.com/lukka/run-vcpkg)
to bootstrap the pinned `third_party/vcpkg` submodule. CMake installs each
preset's manifest and triplet. `actions/cache` saves and restores the binary
cache directory exported by `run-vcpkg` because vcpkg removed its `x-gha` provider.
The key combines the runner OS with a hash of the manifests, overlays, triplets
and vcpkg baseline. On a miss, GitHub Actions tries the latest cache for the
same OS, then repeats the lookup on `main`. vcpkg reuses only ABI-compatible packages.

Four independent runners download `native-linux-bundle` and each run every
fourth CTest registration, starting at indices 1 through 4. CTest retains
the original filters, timeouts and resource locks within each shard. Download
`native-linux-tests-<shard>` for JUnit results, `native-linux-diagnostics-<shard>`
for failure logs or `native-linux-build-diagnostics` for build failures.
The independent `onebox` job downloads the same `native-linux-bundle` and
runs the [onebox suites](#onebox-end-to-end-tests) in parallel
with the four CTest shards. The artifact preserves the workspace paths of
the Python tests, launcher, configuration template and native archive.
The archive includes the host, CLI, sample packages and runtime libraries.

To create `out/build/linux-dev/native-tests.tar.zst` and reproduce the first
shard locally after configuration:

```sh
cmake --build --preset linux-dev --target package-tests
ctest --test-dir out/build/linux-dev -I 1,,4 --parallel --output-on-failure --no-tests=error
```

The archive preserves executable permissions and includes CTest metadata,
test programs, helpers, fixtures and their non-system shared libraries. Restore
it into an empty directory at the **same absolute build path** on another
Ubuntu 26.04 runner. CTest commands and some cluster helper paths are absolute.
Install the runtime packages listed in the workflow and set `LD_LIBRARY_PATH`
to the restored `lib` directory. No checkout or compiler is needed there.
When adding fixtures, use `configure_sf_test_file` to include only declared
inputs, not logs or node data left by earlier runs.

## Test layout

OpenSF unit and integration tests and the inherited native suites use
[bext-ut](https://github.com/boost-ext/ut). The native build does not need
system Boost headers or libraries. Use `import boost.ut;` after any headers.
Tests that use `std::` names must also `import std;` directly, even though
`boost.ut` re-exports it. Register standalone SDK tests in `common/Name.Test.cpp` with
`add_opensf_test(Name timeout_seconds dependencies...)` in
[opensf/tests/CMakeLists.txt](../../opensf/tests/CMakeLists.txt). Register shared
tests such as [OpenSF.Certificates.Test](../../opensf/tests/common/Certificates.Test.cpp)
before the Windows return and Linux-only tests after it. The test
targets share one compilation of `boost.ut` without linking Common itself.
Linux uses the package's `boost/ut.cppm`. The [Windows interface](../../opensf/tests/common/Ut.Windows.cppm)
also includes the CRT argument declarations that the MSVC `std` module does
not export.

[OpenSF.Com.Test](../../opensf/tests/common/Com.Test.cpp),
[OpenSF.AsyncCom.Test](../../opensf/tests/common/AsyncCom.Test.cpp),
[OpenSF.AsyncContext.Test](../../opensf/tests/common/AsyncContext.Test.cpp),
[OpenSF.FabricClient.Test](../../opensf/tests/common/FabricClient.Test.cpp),
[OpenSF.Runtime.Test](../../opensf/tests/common/Runtime.Test.cpp) and
[OpenSF.Net.Test](../../opensf/tests/common/Net.Test.cpp)
do not use the SF test host or require a running cluster under CTest.

For tests that need the native SF test host, use
`add_sf_test(Name source.cpp CONFIG path/to/fixture.exe.cfg)`.
Register cases in `boost::ut::suite` with names like `"Suite/Case"_test`.
Construct a new fixture inside each case, not during registration.
`LOAD_CONFIG` initializes SF configuration before the tests run;
`LOAD_TRACING` also loads trace settings. Use `CUSTOM_MAIN` for executables
with their own `main()`. The KTL suites use their own [runner](../../opensf/tests/ktl/KtlTestMain.cpp)
to initialize KTL before running the selected cases and shut it down afterward.
The traced runner and `KText` import the test-only
[opensf.ktl.test_support](../../opensf/tests/ktl/TestSupport.cppm) module
from `KmUnitUser` for file tracing and command-line parsing. The inherited
suites use KTL modules and standard types, not the console harness headers.
`KStringView` instantiates its shared cases for `char` and `wchar_t` in one
translation unit.
Use `ctest --preset linux-dev -N` to list the test names.

[Common's atomic shims](../../src/prod/src/Common/Atomics.h)
use `std::atomic` internally. Use `Common::atomic_long::value_type` for a
compare-exchange expected value. It is `std::int32_t`, which has the same
width as `LONG` but is a distinct type on Windows. The shims'
`+=` and `-=` return the value **before** the operation.
The process exit guard uses `std::atomic_flag`.

Common's [lock guards](../../src/prod/src/Common/RwLock.h) use
`std::shared_lock` for reads and `std::lock_guard` for writes. Both go
through `RwLock` so debug ownership checks and lock tracing still run.
For condition waits, construct `AcquireMutexLock guard(mutex)` and pass
that same `std::unique_lock` to `condition.Sleep(guard, timeout)`. The
wait returns with the mutex held; recheck the predicate in a loop.
`TimeSpan::MaxValue` means an indefinite wait.

Resource registrations that need only `IDS_*` constants should include
`inc/resourceids.h`, not the `LoadStringResource` declaration in
`resources/Resources.h`.
Common's COM, intrusive and Bique buffer reference counts use `std::atomic`.
The queue keeps its last Bique reference when recycling a buffer. Common's
intrusive lists use caller-owned hooks. Popping a buffer clears its backward
link but preserves forward traversal for outstanding `BiqueRange` readers.
Moving the chain into a range detaches both ends from the list sentinel.
Common threadpool callbacks count active work with a scope guard so an exception
also releases the count.

Performance counters use `std::atomic_ref` over signed 64-bit storage. Use
`Value` or the counter methods for concurrent access, not `RawValue`.
Linux counters are in-process only. Windows registers the same storage
with perflib. Preserve the numeric counter and instance type codes shared
with managed initializers, including the `QueueLengthObjectTime` alias.
Keep SDK declarations in the managed `PerformanceCounterApi` adapter, not
the native provider or counter definitions.

For a lazy SF singleton that must remain alive through process shutdown, use
`static auto instance = Common::make_global<T>(args...);` inside the getter.
Return `*instance` for a reference or `instance.get()` for a borrowed pointer.
The [Global wrapper](../../src/prod/src/Common/Global.h) never deletes its
pointee. KTL and the shared timer service use function-local
static pointers for the same lifetime without depending on Common headers.
Use ordinary objects or smart pointers when destruction is required.
Resettable configuration and resource singletons use `std::call_once` for initialization.
Rebuild consumers together after changing these internal class layouts.

`OpenSF.Synchronization.Test` checks Common atomics, including compare-exchange
and pointer arithmetic, without the SDK or SF test host. The separate
[OpenSF.Win32Abi.Test](../../opensf/tests/common/Win32Abi.Test.cpp) target
checks Common and Transport types against the SDK scalars at compile time.

```sh
cmake --build --preset linux-dev --target OpenSF.Synchronization.Test OpenSF.Win32Abi.Test
ctest --preset linux-dev -R '^OpenSF\.Synchronization\.Test$'
```

`OpenSF.CommonPrimitives.Test` exercises the Common lock, reference-counting
and threadpool implementations.

## Portable OS operations

Link `opensf::os_module` and `import opensf.os;` or import just the needed
[interface](../../opensf/modules/os). The module has no dependency on SF
Common, KTL or PAL. Its public types come from C++23; convert between UTF-8
and SF's UTF-16 strings at the Common boundary.

| Module | Operations |
| --- | --- |
| `opensf.os.system` | Hostname (Asio), canonical hostname, executable and module paths (whereami), physical memory and page size in bytes, uptime, processor count, thread affinity and secure buffer erasure |
| `opensf.os.environment` | Read, set, unset, expand and snapshot the process environment; PATH list separator |
| `opensf.os.error` | Read and write SF last-error values and capture C runtime errors |
| `opensf.os.file` | Move-only files, byte-span transfers, positional reads and writes, direct and write-through I/O, metadata, sharing, locks, durable flushes, temporary files, copying and atomic path operations |
| `opensf.os.async_file` | Native Asio positional scatter/gather transfers and asynchronous flushes on Linux and Windows |
| `opensf.os.block_file` | Preallocation without changing EOF, sparse growth, hole punching and batched extent queries on Linux and Windows. Other backends return `std::errc::operation_not_supported` |
| `opensf.os.identity` | Effective user's name and home directory, group members, user memberships and user comments |
| `opensf.os.network` | TCP hostname resolution, canonical hostname, local IPv4/IPv6 addresses, IPv4 adapter prefixes, DNS servers and Windows per-adapter gateways |
| `opensf.os.ipc_event` | Cross-process event signaling and cancellable Asio waits on Linux and Windows |
| `opensf.os.ipc_socket` | Linux abstract Unix sequenced-packet sockets, cancellable Asio accept, connect, send and receive, and descriptor passing |
| `opensf.os.socket` | Move-only TCP/UDP sockets, family probes, bind and listen, local addresses, buffer sizes, TCP options, nonblocking mode, shutdown and close |
| `opensf.os.descriptor_loop` | Linux one-shot descriptor readiness, worker scheduling and shutdown |
| `opensf.os.process` | Native process and thread IDs, synchronous `run_process`, `run_command` and `capture_process` (reproc++) |
| `opensf.os.child_process` | Native process handles, asynchronous launch and termination on Linux and Windows |
| `opensf.os.process_metrics` | Process memory usage, peaks and thread count on Linux and Windows |
| `opensf.os.process_wait` | Linux child-exit notifications, nonblocking child reaping and cancellable pidfd observation |
| `opensf.os.diagnostics` | Stack capture, frame names and file access diagnostics (filesystem identity, groups and available ACLs on Linux) |

Use `std::filesystem` for ordinary path operations. Use `opensf::os::file`
when an operation needs an open file, sharing protection or durability:

```cpp
import std;
import opensf.os.file;

std::expected<void, std::error_code> save(
    std::filesystem::path const & path, std::span<std::byte const> bytes)
{
    namespace os = opensf::os;
    auto file = os::file::open(path, {os::file_access::read_write,
        os::file_creation::create_always, os::file_lock::exclusive});
    if (!file) { return std::unexpected(file.error()); }
    if (auto written = file->write_all(bytes); !written) { return written; }
    if (auto flushed = file->flush(); !flushed) { return flushed; }
    return file->close();
}
```

The [module interface](../../opensf/modules/os/file.cppm) exports only
standard C++ types and OpenSF declarations. The implementation uses the
header-only LLFIO target privately so standalone and SF builds each compile
it with their own `wchar_t` ABI. LLFIO transfers use explicit offsets;
`file` maintains the sequential position and synchronizes it with the
kernel when a native handle is shared. `borrow` never closes the supplied
handle; `adopt` takes ownership. Acquire locks before truncation.
`rename_no_replace` and `exchange_paths` require atomic native operations,
not a check followed by a rename or a link/unlink fallback. Windows returns
`operation_not_supported` for exchange.

`Common/StackTrace.h` needs only `<string>` on Linux. It keeps `CONTEXT`
opaque for compatibility. Capture frames through `opensf.os.diagnostics`
and resolve them in `StackTrace.Linux.cpp`, not in callers.

After a failed SF file or Lease call, use `opensf::os::last_error()` for
the 32-bit value or `last_error_code()` for a `std::error_code` in SF's
`windows_error` category. `windows_error_code(value)` wraps a saved value.
`native_error_code(value)` tags an OS number as generic errno on POSIX or
`windows_error` on Windows without changing the number. The async file
service uses it for Asio's separate `asio.system` category.
Capture the error before logging or cleanup. `set_last_error(value)` writes
the same thread-local slot: `SetLastError` on Windows, `errno` on POSIX.
For a failed C runtime call use `errno_code()` instead: it captures `errno`
in `std::generic_category()` without translating it. Use the return value
directly for APIs such as `pthread_sigmask` that return their error number.
`errno_is(std::errc::interrupted)` checks a retry after `fork` without
accessing an error category. Use an `opensf::os::errno_guard` on entry to
a POSIX signal handler to restore the interrupted thread's `errno` on exit.
Common header callers use `THROW_LAST_ERROR` or `THROW_WINDOWS_ERROR` from
`Common/Throw.h`; their implementation imports the module in `Throw.cpp`.

Use `opensf::os::secure_erase(std::as_writable_bytes(std::span(value)))` to
wipe a mutable string's contents, including embedded nulls, before releasing
its storage. Unlike an ordinary fill, the wipe cannot be optimized away.

`opensf::os::getenv` distinguishes an empty value from a missing variable.
`setenv` stores an empty string; use `unsetenv` to remove a variable. Common
keeps its historical empty-means-delete behavior.

`group_members`, `user_groups` and `user_comment` are read-only and take
exact UTF-8 names. A missing account returns `std::errc::no_such_file_or_directory`;
an empty group or comment is a successful result. On POSIX, `user_groups`
includes the primary group, while `group_members` lists only explicit members.
Common's `SecurityPrincipalHelper` retains SF's Linux 32-byte name limit and
legacy error mapping. Provisioning and shadow-user metadata for Linux group
comments are not part of `opensf.os`.

`run_process` takes an argument vector starting with the executable, an
optional environment map (empty by default, not inherited), an optional
working directory and optional stdin data. It inherits standard streams
unless given nonempty input, which replaces stdin with a pipe followed by
EOF. Input is limited to `max_process_input` (4096 bytes) because reproc
writes it before launching the child. The call waits for the child. A
nonzero exit status is a result, not a launch error. Do not register this
child with `ProcessWait`. Asynchronous SF activation and Hosting's privileged
user and cgroup setup keep their own process lifecycle.

For synchronous helper programs, `run_command` and `capture_process` take
an argument vector, inherit the environment and provide no stdin. They
do not invoke a shell. `run_command` inherits stdout and stderr unless
given `command_output::discard`. `capture_process` drains both streams
separately into `out` and `err`, including on nonzero exit. Both default
to a 30-second deadline. On timeout the direct child is stopped and the
call returns `std::errc::timed_out`; descendants are not managed.

These helpers return normalized exit codes, not raw `waitpid` statuses.
On POSIX, signal termination is reported as `128 + signal`. The legacy
Linux `ProcessUtility::GetStatusOutput` still accepts shell syntax via
`/bin/sh -c` but now returns this normalized status. Use direct arguments
for new callers.

For asynchronous launches, `opensf.os.child_process` provides `open_process`,
`create_process` and `terminate_process`. `create_process` accepts a native
command line, working directory and NUL-separated environment block. Windows
passes the UTF-16 buffers and creation flags to `CreateProcessW` and returns
owning process and thread handles. Linux parses the UTF-8 command line without
a shell and returns a PID-backed process handle and an empty thread handle.
Closing a handle neither terminates the child nor collects its exit status.

On Linux, the lower-level `spawn_process` launches
`argv[0]` without a shell or PATH lookup.
It returns a PID and leaves reaping to the caller. The environment is an
ordered list of `NAME=value` strings; an empty list means no inherited
environment. `terminate_process` sends `SIGKILL` to a positive PID without
waiting.

On Linux, `Common::ProcessWait` shares one `opensf.os.process_wait` Asio
service. `SIGCHLD` notifications can coalesce, so Common checks each
registered child with `try_reap` and caches its raw `waitpid` status for
duplicate or late waiters. It never waits for an arbitrary child. A
handle-based wait for a non-child observes a pidfd without reaping the
process; the callback receives `UINT32_MAX` because no exit status is
available. Canceling a wait does not terminate the observed process.

`Common::ProcessInfo` uses `opensf.os.process_metrics` to sample the current
process. Call `process_metrics_reader::open()` before sampling. All memory
counters are in bytes. `data_size()` returns the native Transport throttle
counter without collecting peaks or thread counts:

- Linux keeps `/proc/self/statm` open with close-on-exec and reads the data
  and stack size. Full snapshots also read `/proc/self/status` for peak
  virtual size, peak RSS and live thread count.
- Windows uses `GetProcessMemoryInfo` for commit charge (`PagefileUsage`).
  A full process snapshot reports virtual size and working set, their
  respective peaks, commit charge and live thread count. Reserving address
  space alone does not count as committed memory.

`Transport::Throttle` passes its previous sample to `ProcessInfo::RefreshDataSize`.
If the Windows counter query fails, the throttle retains that sample, even
if a diagnostic snapshot has since updated `ProcessInfo`. Linux read errors
remain fatal.

`async_file_service::open` opens an existing file with Asio's
`random_access_file`. Linux uses io_uring and Windows uses overlapped
I/O with IOCP. `bind(file const&)` leaves the caller's file open and binds
the same file without looking up its path. Linux duplicates the descriptor
and rejects raw block devices. Windows uses `ReOpenFile` for a separate
overlapped handle, preserving access, direct I/O and write-through flags.
The original file's sharing mode must permit reopening.
`adopt` takes ownership of an existing handle on success;
on Windows it must be an overlapped handle not yet associated with a
completion port. Native setup failures propagate to the caller. A dedicated
Asio pool runs blocking `file::flush` calls without holding the file's
submission lock, so even same-file transfers can still make progress.

`async_read_at` and `async_write_at` copy the span descriptors, not the data.
Writes accept both mutable and const byte spans, so a read buffer list can
be submitted unchanged for writing. Lists of one or two descriptors fit
inside the operation; longer lists use separate storage. Each operation
retains its file. Keep the payload alive until the callback
receives the error code and byte count. A short read at EOF is successful.
When a read stops partway through a buffer, the service checks the open file's
size before resubmitting. This avoids an unaligned direct-I/O retry at EOF
without truncating reads that still have data available. Cancellation
via `std::stop_token` is checked before each transfer, not during a system
call; a canceled operation may have transferred data. Operations are
independent: submit `async_flush` after the writes it must cover complete.
Callbacks run on service threads and must not throw. Release the files
before destroying the service outside its threads. Shutdown drains both
pools, including transfers started by a flush callback.

`opensf::os::ipc_event::create` returns a caller-owned handle. Linux peers
share an `eventfd` by passing its descriptor; Windows peers can open the
same named auto-reset event. Multiple signals before a wait coalesce into
one wakeup. Use `signal` to wake a waiter and `close` to release the handle.
`ipc_event::service::async_wait` duplicates the handle before returning.
Setup failures return an error without a callback. An accepted wait completes
once on the service thread; requesting stop cancels only that wait. Callbacks
must not throw or block. Destroy the service outside its thread to cancel
and drain outstanding waits.

`Common::AsyncWaitHandle` shares one process-lifetime Asio event service.
On Linux each handle arms at most one wait. The eventfd is only a wakeup:
synchronous and asynchronous waiters share the `WaitHandle` signaled flag.
On Windows each operation registers separately against the current native
handle, including named events. This keeps a delayed signal from releasing
a waiter registered after reset. Manual reset releases all eligible waiters;
auto reset releases one. Cancellation and timeout stop the corresponding
native wait, or the shared Linux wait when its last waiter leaves.
Asynchronous completions run on the Common thread pool, not the Asio worker.

`ipc_socket::service` uses nonblocking `SOCK_SEQPACKET` sockets and Asio
readiness waits. The abstract address includes the entire zero-padded
`sockaddr_un`, with the native 64-bit identifier after the leading zero.
One operation transfers one packet. Sending `SCM_RIGHTS` without a
payload reports zero bytes on success. For peers that attach a
payload, receive reports the byte count capped at the descriptor buffer
size, discards the payload and returns only descriptors in the buffer. Keep the
buffer and outgoing descriptors alive until completion. The receiver owns
the new close-on-exec descriptors; the backend closes them if the packet
does not match the requested count. Cancel an operation via its stop token,
not by closing the original socket. Destroy the service outside its worker.

### Selecting and testing platform backends

Use the standard library first. If an operation needs native APIs, expose
the operation in an `opensf.os` interface and select its implementation in
[CMake](../../opensf/os/CMakeLists.txt). Keep OS types out of the interfaces.
`opensf/os/posix` and `opensf/os/windows` implement the same contracts.
Common's `ProcessUtility.cpp` adapts SF handles, errors and environment blocks
to the selected backend. Keep Windows-only operations such as jobs and
security in `ProcessUtility.Windows.cpp`. The native SF graph itself still
targets Linux.

Keep shared SF behavior in `File.test.cpp`, `Directory.test.cpp` and
`Path.Test.cpp` without platform conditionals. Linux-specific SF checks
such as the directory creation mask belong in `Directory.Linux.Test.cpp`.
The shared `OpenSF.Os.Test`, `OpenSF.Os.AsyncFile.Test`, `OpenSF.Os.IpcEvent.Test`
and `OpenSF.Os.BlockFile.Test`
exercise the OS contracts. Run the block-file tests on a filesystem that supports
sparse files and allocation queries, not tmpfs. CMake adds
`OpenSF.Os.Linux.Test` for descriptor flags, permissions, direct I/O and
access diagnostics, or `OpenSF.Os.Windows.Test` for extended paths, native
handle duplication, sharing and volume flushing.

After configuring `linux-dev`, build the same OS tests without the SF headers,
platform definitions, short `wchar_t` or PAL runtime:

```sh
cmake -S opensf/os -B out/build/os-dev -G Ninja -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_PREFIX_PATH="$PWD/out/build/linux-dev/vcpkg_installed/x64-linux-opensf"
cmake --build out/build/os-dev
ctest --test-dir out/build/os-dev --output-on-failure
```

For a standalone toolchain provide CMake 4.5 or newer, C++23 `import std`, Asio,
LLFIO, reproc++, whereami, liburing on Linux and (for tests) bext-ut. The standalone project does not
need stdexec or the Linux SF dependencies.

### Tracking platform checks

Run `python3 opensf/tools/check_platform.py` after configuring `linux-dev`.
It counts OS conditionals per distinct project source in `compile_commands.json`,
including tests and module interfaces, but not headers or inactive sources.
Only the explicit `opensf/os/posix` and `opensf/os/windows` backends are exempt.
CI rejects an increase in any file, including the first check in a new file.
After migrating a branch, compare `--snapshot` with
[platform_checks.txt](../../opensf/tools/platform_checks.txt) and lower only
the affected counts. This guard is separate from the PAL symbol audit.

After a full build, `check_modules.py` also checks portable KTL, the in-process
logger, worker pool and timer service against their actual Ninja header
dependencies. Keep OS conditionals and direct Unix includes such as
`<unistd.h>`, `<pthread.h>` and `<sys/...>` out of these sources and project
headers. Use `opensf.os` or select a backend in CMake. System headers pulled
in by the standard library are not checked.

### Native SDK and PAL header boundary

The original SF PAL source tree has been removed. After a full build,
`python3 opensf/tools/check_modules.py` checks the compiler
commands and Ninja dependencies of every native object, including module
providers and tests. There are no per-target allowances. The diagnostic
`--snapshot-pal-headers` output should be empty.

The native build gives the Linux [SDK include directory](../../opensf/compat/sdk)
only to ABI module providers and generated C interface IDs. No native `.cpp`
file needs this directory. Use `opensf_module` for ordinary interfaces and
`opensf_sdk_module` only for providers that need the private SDK include path.
`check_modules.py` rejects unused SDK include paths and checks direct and
transitive headers for every compilation of each source.

Run `python3 opensf/tools/check_sdk.py` after configuring `linux-dev`. The
[SDK audit](../../opensf/tools/check_sdk.py) preprocesses the providers and
IID definitions using their actual compiler flags. It also compiles the
[SDK layout checks](../../opensf/tests/common/FabricAbi.c) against the generated
Fabric types for x64 Linux (LP64) and Windows (LLP64), comparing sizes,
alignments and field offsets of named `FABRIC_` records. These checks use
Clang's freestanding C headers and do not require a Windows SDK or run
Windows code. The audit checks macro expansions and conditional tests in
temporary header copies, including empty SAL macros.
For top-level types, functions and variables it looks for another occurrence
of the name in a preprocessed translation unit. This is a cleanup signal,
not an ABI check: keep record fields, enum values and COM method order intact
even when individual members have no callers. The compatibility headers are
private to this build, not a standalone Windows SDK.

[FabricAbi.h](../../opensf/compat/sdk/FabricAbi.h) defines SDK
types. Use fixed-width integers for 64-bit IDs and sequence numbers, and
`intptr_t` or `uintptr_t` for pointer-sized values. Native `long` is only
32 bits on Windows x64. `GUID`, `IID` and `CLSID` are aliases for the native
[GUID record](../../opensf/include/opensf/guid.h). These headers do not
provide an OS runtime. `Unknwn.h` gets the COM method macros and `REFIID`
from [ComMethods.h](../../opensf/compat/sdk/ComMethods.h) without `windows.h`.
`check_modules.py` rejects `windows.h` outside RPC consumers, the public
Lease API module and the Win32 record provider. Import
`opensf.win32.scalars` for ABI aliases and `opensf.win32.errors` for typed
error codes. `opensf::win32::FromWin32` and `FromNt` preserve the SDK's
HRESULT encodings. Use `Common::NtStatusInterop`
for KTL status conversions.

Import Win32 constants directly from `opensf.win32.errors`, `.records`,
`.security` or `.certificates` rather than copying them into `opensf::abi`.
Similar names do not imply the same encoding: `opensf::abi::Pending` is
`STATUS_PENDING`, while `opensf::win32::Pending` is `E_PENDING`.
Use `opensf::win32::InvalidHandleValue` for the handle sentinel and
`opensf::win32::InvalidHandle` for the error code.

Header-based adapters use `Common/ComContracts.h` for async callbacks,
contexts and string results. Module consumers that need the internal
string-map or last-error interfaces import `opensf.fabriccommon.internal`
directly.

Keep `windows.h` independent of file and process records. `Common/Path.h`,
`Common/Directory.h` and `Common/File.h` work without SDK headers in the
native build. Both the unsuffixed and `W`-suffixed directory and temporary
path calls use the existing Unicode entry points.

Keep [File.h](../../src/prod/src/Common/File.h) and
[File.cpp](../../src/prod/src/Common/File.cpp) platform independent.
Common translates SF options, paths and error codes and uses `std::filesystem`
for traversal. The [OS file module](../../opensf/modules/os/file.cppm) owns
native operations. It preserves write-only access and 0644 creation before
umask on Linux and the requested sharing mask on Windows. The Windows
installer calls `opensf::os::flush_volume` to flush a drive after extraction.

[FileAdapters.h](../../src/prod/src/Common/FileAdapters.h) declares the
helpers `Common::File`, `Common::Directory` and `Common::Path` share to
convert UTF-16 paths and error codes, read metadata and apply SF rename
rules. `PathFromUtf16` converts text without changing path components.
`NativePath` uses the default `opensf::os::native_path` behavior: accept both
separators and apply Windows extended path prefixes for filesystem access.
Pass `opensf::os::path_format::native` for native input instead. This preserves
literal backslashes on POSIX and translates the NT `\??\` prefix to `\\?\`
on Windows.
Linux remote copies use `ScpFileTransfer::Copy`
separately from local `File::Copy`.

`Common::File::open(path, options)` returns a move-only file in
`Common::Result<File>`. Pass a native `std::filesystem::path`
or an SF UTF-16 string. Use `read` and `write` with byte spans when the caller
needs a partial count, and `read_exact` or `write_all` when the entire buffer
must transfer. A successful zero-byte read on a nonempty span means EOF;
`read_exact` reports premature EOF as an error. `read_file`, `write_file`
and `read_text` handle whole files. `read_text` accepts a byte limit checked
before allocation. Use `flush()` explicitly for durable writes and `close()`
when close errors matter; otherwise destruction closes the file.

`Common::Result<T>` is `std::expected<T, Common::ErrorCode>`, available
from [Result.h](../../src/prod/src/Common/Result.h) or `opensf.common.error`.
`Common::File` translates `std::error_code` from `opensf::os` at the API
boundary. Use `if (!result) { return result.error(); }` to propagate a
failure, or `result.error_or(ErrorCodeValue::Success)` when only the status
matters. `File::require` throws `std::system_error` for legacy callers.
`GetHandle()` returns a borrowed
`std::intptr_t` token; convert it to the OS type only at a native call.
Constructing a `File` from it borrows rather than adopts it.
`FabricFileOpen` and `FabricFileOpenEx` return a caller-owned duplicate
(close-on-exec on Linux). XML streams own a `File` and translate counts,
seek offsets and errors at the COM boundary.

`FileReaderLock`, `FileWriterLock` and `ExclusiveFile` share the
[file lock implementation](../../src/prod/src/Common/FileLock.cpp).
`opensf::os::file::open` applies the requested shared or exclusive lock
before returning the handle. A zero timeout makes one attempt. `ExclusiveFile`
locks the supplied file directly, without creating a writer marker.

Reader and writer locks coordinate through a separate file so the protected
object can be replaced. Windows uses `.ReaderLock` and `.WriterLock` beside
the object for compatibility with managed ImageStore. POSIX keeps `.RWLock`
files under `<ObjectFolder>/file.lock` so waiters never lock different inodes
after an unlink. Writers remove their `.WriteInProgress` (Windows: `.WriterLock`)
marker before releasing the lock. If a writer exits without doing so, readers
return `CorruptedImageStoreObjectFound` until a writer completes recovery.

Common passes UTF-16 code units to `std::filesystem` via `std::u16string`,
not Linux wide-character APIs. `File::Search`
and `Directory::FindWithFileProperties` return `Common::FileProperties`
with a UTF-16 name, attributes, a 64-bit size and SF timestamps. Linux
reports inode status-change time in `creationTime` for compatibility.
`File::Search` snapshots matching entries and follows links for target
attributes; `Directory::FindWithFileProperties` skips links during traversal.
Only symlinks carry `ReparsePoint`. Keep handle-based queries on the open descriptor:
the pathname may have been replaced since the file was opened.

`Path::GetFullPath` normalizes `.` and `..` lexically, without resolving
symlinks or requiring the target to exist. Keep SF drive and `//server`
prefixes outside the native path parser. Use `Path::Combine` for SF strings:
it appends a rooted second argument instead of replacing the first. SF also
recognizes backslashes and colons when extracting filenames on Linux.

Use `Directory::try_exists` when a failed lookup must be distinguished
from a non-directory, and `Directory::Exists` for a simple Boolean check.
`Directory::last_write_time`, `Path::qualify` and `Path::temp_path` also
return `Common::Result<T>`. The temporary path includes a trailing separator;
on POSIX, `TMPDIR` need not exist yet.

`Directory::CreateArchive` and `Directory::ExtractArchive` use libzip for
ZIP and `.sfpkg` files. Creation walks the supplied root without changing
the process working directory. Entries use UTF-8 names relative to that
root, including empty directories. Extraction accepts both path separators,
rejects rooted paths and parent traversal, and replaces files only after
reading each entry successfully. ZIP timestamps have two-second resolution.

Directory copies skip SF lock files. File copies lock the destination before
truncating it and apply permissions before `IN_CLOSE_WRITE`, which
`std::filesystem::copy_file` cannot guarantee. `opensf::os::rename_no_replace`
performs an atomic no-overwrite move. To replace a nonempty directory,
`opensf::os::replace_directory` uses atomic exchange on Linux. Windows
stages the old directory beside the destination and attempts to restore it
if publication fails; this is not an atomic exchange.
Directory deletion honors `recursive` and does not follow symlinks.
File deletion uses `opensf::os::unlink_file` so it cannot remove
an empty directory.

Use `Common::FileMode`,
`FileAccess`, `FileShare`, `FileAttributes`, `MoveFileMode` and `SeekOrigin`
for file operations. File access, sharing and attribute flags use the
`FABRIC_FILE_*` encodings rather than WinBase macros. Use `KIoBufferElement::PageAccess`
for buffer protection instead of global flag macros.
The [logger](../../src/prod/src/ktllogger/sys/ktlshim/KtlLogMarshal.h) and
[test driver](../../src/prod/ktl/src/tools/inc/KmUnitDefs.h) define their
fixed 32-bit IOCTL values in the interfaces shared with their callers.
Keep driver definitions out of `ktl.h`, along with the DDK AVL wrapper and
Winsock implementation.

Linux console colors retain the original foreground and background bit
positions in `Common/RealConsole.Linux.h`. Keep SCM, console control and
Winsock startup declarations in Windows branches. The Linux XML reader
creates its libxml memory stream through `XmlLiteWriterOutputStream`, not
through a shell API.

Use `Common/SecurityFwd.h` for shared token and SID pointers. Include
`Common/AccessToken.h` where token operations are called and `Common/Sid.h`
where the SID records are needed. `opensf.win32.security` supplies SID
records and `ACCESS_MASK` flags so bitwise operations stay unsigned and
32-bit on LP64 and LLP64. Use `std::uint32_t` for internal access masks
and token flags, and `SecurityUtility::PrincipalPermissions` for SID/mask
pairs. Keep SDK types on native callbacks and OS-owned output parameters.
For example, Transport uses `std::uint32_t` for access checks and certificate
chain flags, but SSPI writes its context attributes through an `ULONG*`.
Copy certificate policy errors by value rather than casting a `DWORD&`
to `std::uint32_t&`.
Only the security provider and the lease driver use `winnt.h`.
`Common/ThreadpoolWork.h` declares
the opaque work handles used by the Linux callback adapter. For bitwise
operations on flags, declare `DECLARE_ENUM_FLAGS(Enum)` in the enum's
namespace with `Common/EnumFlags.h`, as in the repair task types.

Use `import opensf.asio;` for application sockets and endpoints. The native
build forbids `winsock2.h`. Keep `ktl.h` out of Common's endpoint, prefix,
IP utility and socket implementations. `Common::Endpoint` uses the same
Asio parser and formatter on both platforms but retains `sockaddr_storage`
for SF's native APIs. `TryParse` accepts only bare IPv4 or IPv6 literals.
Pass ports separately or use `TcpTransportUtility::TryParseEndpointString`
for `IPv4:port` or `[IPv6]:port`. Set IPv6 scope IDs through `ScopeId` or a
native socket address, not a `%zone` suffix. `Common::Socket` uses
`opensf::os::socket_handle` for ownership. Linux creates descriptors with
`SOCK_CLOEXEC` and Windows opens overlapped Winsock sockets. A failed open
leaves the previous socket intact. `Native()` borrows the typed owner for
socket options and local-address queries. `TakeHandle()` moves the owner
into Asio and leaves the adapter closed. Legacy callers can still borrow
or detach the raw handle with `GetHandle()` or `DetachHandle()`.
Transport hands the bound
listener to an Asio TCP acceptor. Each `SubmitAccept` accepts one peer and
transfers its nonblocking socket back to `Common::Socket`. Transport controls
when to accept again for throttling and retries. Closing the listener cancels
the pending accept without scheduling a retry.

`opensf.os.network` uses Asio's `tcp::resolver` for TCP lookups. Listener
startup uses synchronous resolution. Outbound hostname connections use
`tcp_resolver::async_resolve` with a per-connection stop token, without
blocking Common thread-pool or TCP I/O workers. Closing or timing out a
connection requests cancellation and discards late results. A native lookup
already in progress may still run to completion without retaining the connection.
Numeric endpoints bypass the resolver.

An empty host means this machine, not Asio's default loopback address.
Windows uses `GetAddrInfoW` for empty and non-ASCII names, on the resolver
service pool for asynchronous requests. Canonical-name
queries use the native resolver because Transport needs to detect a missing
canonical name rather than fall back to the input. Native interface enumeration
is separate from DNS. Both APIs return network-order bytes and IPv6 scope IDs.
Transport keeps the first matching endpoint in resolver order for connection
fallback, but orders local interfaces by visibility, with loopback last.

`opensf.os.socket` distinguishes ordinary `bind` from `bind_listener`.
Listener binds enable `SO_REUSEADDR` on POSIX, but not on Windows where it
would allow port sharing. A conflict returns `std::errc::address_in_use`
on either platform. Transport chooses whether to enable `TCP_NODELAY` and
keepalive, and only grows send and receive buffers below its configured
minimum. The OS backend applies keepalive idle time in whole seconds on Linux
and milliseconds on Windows, with a one-second retry interval on both.

Outbound connections use `async_connect` on the same Asio context as
the listeners. Each attempt owns its bound socket until it succeeds, fails,
or is canceled by close or the connection open timer. Transport retains its
address fallback order.

After socket setup, Transport uses `opensf.net.tcp` for `async_read_some` and
`async_write` on a separate data I/O service. Lease traffic uses its own
service. Reads and writes can overlap, but each direction has only one transfer
in flight. The buffer sequences reference the receive queue and prepared send
frames without copying payloads. Asio advances the views after partial writes
and reports success only when the entire batch has been sent.
An orderly EOF drains the connection; abort cancels the socket and defers
buffer cleanup until the outstanding callbacks finish. `WSABUF` is Windows-only.

`Common.EventLoopConcurrency` still configures the default TCP data service
with a minimum of two workers. The standalone Linux `opensf.os.descriptor_loop`
API is independent of TCP. It borrows descriptors, arms one notification per
`arm` call and requires a fresh nonzero token for each registration because a
batch already returned by the kernel can outlive `remove`.

The Linux endpoint, socket, IP prefix, IP utility and test port headers
do not require SDK headers. `Common::IpUtility` uses `opensf.os.network`
to retain every IPv4 address on an adapter in enumeration order. Addresses
are in network byte order; adapter names are UTF-8. On Linux DNS servers
are process-wide, so per-adapter DNS returns an empty map and gateway
discovery returns `NotImplemented`.

`Endpoint.h` forward-declares `SOCKET_ADDRESS`;
`Endpoint.cpp` and its test import the complete
[SDK record](../../opensf/compat/sdk/SocketRecords.h) through `opensf.win32.records`. The constructor
copies the address from the borrowed pointer. Lease declares its own ABI
records using `FabricAbi.h` and encodes its UTF-16 endpoint address followed
by a 16-bit resolve type and a 16-bit port, independent of the socket library.

Preserve parameter directions in native declarations and definitions as
IDL-style comments: `/* [in] */`, `/* [out] */` or `/* [in][out] */`.
Use `[optional]` for an optional argument and `[nullable_result]` for a
result that may be null. Distinguish element counts (`[size_is(count)]`)
from byte counts (`[byte_count(size)]`). Do not import `<sal.h>` or define
replacement macros to document these contracts.
The Linux `<sal.h>` only describes source annotations. `check_modules.py`
rejects SAL dependencies outside SDK ABI consumers. Keep SDK, COM and
Windows contracts intact, including buffer lengths and lock ownership annotations.
Use `import std;` in implementations and direct prerequisites in shared headers.

Use standard fixed-width types in native C++: `std::uint32_t` for IPC process
IDs, message indexes and rollout counters, and `std::int64_t` for LSNs.
Include `<cstdint>` in headers or use `import std;` in implementations.
Use `std::uintptr_t` for pointer-sized integers. `check_modules.py` rejects
the retired `Common/IntegerTypes.h` header and checks native C++ sources
and their Ninja header dependencies for `uint`, `int16` through `int64`
and their unsigned counterparts. Use `unsigned int` for the former `uint`.

Keep transport retry counts signed (`std::int32_t`) and frame sizes,
replication segment sizes, backup indexes and health counters unsigned
(`std::uint32_t`). Use `std::size_t` for offsets into local buffers.
Keep internal counts, flags and filters in fixed-width types even when the
public API takes a Win32 scalar by value. Use the exact SDK type at pointer
and reference boundaries, for example `Common::Win32ULong` for the count
passed to `IFabricOperation::GetData`. When adapting an internal output,
copy it to the SDK field only on success, as in
`ComResolvedServicePartitionResult::CompareVersion`. Do not cast between
`LONG*` and `std::int32_t*`: their pointee types differ on Windows.

Check ServiceModel list sizes before allocating SDK arrays. For `void`
exporters, use [PublicApiList.h](../../src/prod/src/ServiceModel/PublicApiList.h):
`ToPublicApiArray` uses one checked count for allocation, iteration and
publication. `ToPublicApiListWithNullableItems` preserves a null `Items`
pointer for empty lists. Exporters returning `ErrorCode` should return
arithmetic overflow instead of throwing or truncating the list.
Use [ToPublicApplicationParameters](../../src/prod/src/ServiceModel/PublicApplicationParameters.h)
for application, default and upgrade parameter maps. Query results include
an empty list; upgrade requests omit the list when there are no parameters.

The Linux XML memory writer stores UTF-8 in libxml, but its `IStream`
reports and seeks in **UTF-16 bytes**. Use the decoded byte length for
`Stat` and `Read`, and check the full `cbSize.QuadPart` before converting
to a single COM read count.
In contrast, `IXmlReader::ReadValueChunk` takes and returns counts of
UTF-16 **code units**. Its cursor belongs to the current node and resets
on a read or a successful move to another attribute or element.

For implementations matching SDK declarations, use `Common::Win32Long`
for `LONG` and `Common::Win32ULong` for `DWORD` or `ULONG` from
[Win32Types.h](../../src/prod/src/Common/Win32Types.h). These aliases preserve
the exact C++ types on LP64 and Windows, not just the 32-bit width. For
`UINT`, use `unsigned int`. Use `UINT32_MAX` and
`INT32_MAX` for SDK field limits: the standard `ULONG_MAX` and `LONG_MAX`
describe 64-bit native `long` on Linux.

Use `bool` for native flags and convert `BOOLEAN` at COM entry points.
Keep existing byte fields in serialized records and structured trace schemas:
SF encodes `bool` and `unsigned char` differently. For example, `ListRequest`
exposes Boolean accessors but preserves the byte tags for its detail and
recursion flags.

Use [ByteBufferTypes.h](../../src/prod/src/Common/ByteBufferTypes.h) for
`Common::ByteBuffer` and its pointer aliases. Include `Common/ByteBuffer.h`
for `ByteBuffer2` and OpenSSL BIO conversions. Neither needs Windows headers.
`TryReadBioMem` and `TryWriteBioMem` transfer an entire byte span, advancing
after short transfers. They return false on failure or no progress; a prefix
may already have been transferred.

`Common/Guid.h`, `Common/VariableArgument.h` and `Common/DateTimeInterop.h`
use [opensf.win32types](../../opensf/modules/win32types.cppm)
for the original GUID, network ID, XML node and time types. Keep its global
module fragment limited to declarations: importing runtime helpers here
can cause redefinitions when mixed consumers later include platform headers.
`ServiceModel/NodeIdInterop.h` and formatting import `opensf.fabrictypes` directly.
These headers do not supply Windows macros, SAL or XML reader/writer interfaces.
In mixed consumers, include required platform headers before SDK imports.

The native value implementations and `NativeValues.Test.cpp` must not include
PAL or SDK headers or import `opensf.win32types` or either SDK module. `check_modules.py`
checks both compiler dependencies and direct imports. `FabricSerializationHelper`
owns the NT status returns for primitive fields; use its `Write` and `Read`
overloads instead of adding serialization methods to native values.

## Keeping the SF PAL runtime out of the build

After a full `linux-dev` build, run `python3 opensf/tools/check_pal.py`.
CI rejects direct PAL references in static archives under `lib/` and in
objects linked directly into executables, tests and shared libraries.
The check compares undefined references with the [strong symbol names](../../opensf/tools/pal_symbols.txt)
from the last Linux `libPal.a` before removal (`c492d3ac`, `nm -gP --defined-only`,
types `TDBRSC`). It counts references even when another archive member provides
a weak fallback. The module check above tracks header usage separately.

Archives listed in `REQUIRED_ARCHIVES` in [check_pal.py](../../opensf/tools/check_pal.py)
must also be present. Common uses the generated `FabricUUID` and
`InternalFabricUUID` archives for SF interface IDs and `__uuidof` for XmlLite.
Weak ID definitions are not covered by the strong-symbol check, so CI also
checks the actual Ninja link inputs. No configuration may build or link
`libPal.a`, including builds with testing enabled.

For a focused check of the runtime and service-host boundaries:

```sh
cmake --build --preset linux-dev --target FabricCommon FabricRuntimeShared OpenSF.ServiceHost.Test OpenSF.StructuredTrace.Test
ctest --preset linux-dev -R '^OpenSF\.(ServiceHost|StructuredTrace)\.Test$'
```

`check_pal.py --snapshot` prints unexpected direct references and should be empty.
Replace PAL calls at their use sites. Do not move Windows API
wrappers into another library. KTL is user-mode only. The build still defines `KTL_USER_MODE=1`
for SF consumers outside KTL, including Common and serialization.
Keep the 16-bit `WCHAR`
wire format and the SDK's COM types and calling conventions intact.

### KTL Windows API cleanup

**Complete for native Linux.** KTL no longer emulates the Windows API at
runtime or includes SDK headers. Native types and status conversions
preserve SF contracts.

After the full native build, run `python3 opensf/tools/check_ktl_shims.py`.
This separate check rejects the retired `ktlpal.cpp` and `KtlEnvironment.cpp`
backends and checks native objects (including tests) for both references to
and definitions of [retired symbols](../../opensf/tools/ktl_shims.txt).
`--snapshot` should be empty. `check_modules.py` also rejects dependencies
on the retired headers, including `ktlpal.h`, `KInterlocked.h` and `KtlRecords.h`.
For status codes and fundamental types, link `KtlFoundation` and import
[opensf.ktl.status](../../opensf/modules/ktl/status.cppm) and
[opensf.ktl.types](../../opensf/modules/ktl/types.cppm) as needed. Neither
the KTL include path nor runtime initialization is required. The
[standalone test](../../opensf/tests/common/KtlFoundation.Test.cpp) uses
only imports. `ktlcore` links `KtlFoundation` publicly. `ktl_headers`
exposes the module interfaces and include paths for consumers still using
`ktl.h`; link `ktlfull` for the Full runtime implementations.

For the complete base runtime API, link `ktlfull` and `import opensf.ktl;`.
The [aggregate](../../opensf/modules/ktl.cppm) re-exports the runtime,
tasks, tracing, instrumentation and file APIs without compatibility macros.
Import `std` separately. Prefer narrower imports for Foundation and Core
consumers such as Serialization; they do not need Full or its trace provider.
The [runtime tests](../../opensf/tests/ktl/KRuntimeModule.Test.cpp) use
only the aggregate, `std` and the test framework.

For scope cleanup, link `KtlFoundation` and `import opensf.ktl.scope_exit;`.
Use a named [guard](../../opensf/modules/ktl/scope_exit.cppm), for example
`ktl::ScopeExit close([&] { file->Close(); });`. It owns the callable,
cannot be copied or moved, and runs on normal return or exception unwinding.
`ktl.h` retains the `KFinally(...)` spelling for legacy callers.

For runtime type checks, `import opensf.ktl.rtti;` from `KtlFoundation`.
The [RTTI interface](../../opensf/modules/ktl/rtti.cppm) provides `KRTT`
and `is_type<T>` for raw and shared pointers. Mutable objects use the
legacy virtual `IsType` contract when the requested type declares its own
`_TypeInquiry_` (including `K_RUNTIME_TYPED` classes). Const objects and
types without their own inquiry use C++ RTTI. Null pointers never match.

For allocator and ownership code, `import opensf.ktl.memory;` from
`KtlFoundation`. The [memory interface](../../opensf/modules/ktl/memory.cppm)
re-exports the status and type modules. It provides `KAllocator`, tagged
allocation, `KObject`, `KSharedPtr`, `KUniquePtr` and weak references.
The concrete system allocators remain in `ktlcore`. With an existing
`KAllocator& allocator`, use `new(tag, allocator) T(...)` for KTL-managed
objects. Pair it with the matching KTL owner, not ordinary `delete`.
Tagged scalar and array allocation is nonthrowing: allocation failure
returns null without running a constructor. If construction throws, the
matching placement delete releases the tagged storage.
The [ownership test](../../opensf/tests/ktl/KMemory.Test.cpp) exercises
these APIs with no headers. `kpointer.h` retains the `_new` and shared
interface macros for callers still using `ktl.h`; imports do not export macros.

For events, memory channels and concrete allocators, link `ktlcore` and
`import opensf.ktl.core;`. The [Core interface](../../opensf/modules/ktl/core.cppm)
re-exports collections and the [channel partition](../../opensf/modules/ktl/core/channel.cppm).
`KtlSystemCoreImp::TryGetDefaultKtlSystemCore()` provides the standalone
allocator system without `KtlSystem::Initialize()`; check for null before use.
The [Core test](../../opensf/tests/common/KtlCore.Test.cpp) uses no KTL
headers or Full runtime.

For the Full runtime, link `ktlfull` and import
[opensf.ktl.system](../../opensf/modules/ktl/system.cppm) for `KtlSystem` or
[opensf.ktl.buffers](../../opensf/modules/ktl/buffers.cppm) for `KBuffer`,
`KIoBuffer`, `KIoBufferStream`, `KIoBufferView` and `KChecksum`. Buffers
re-export the system interface, which re-exports Core. Allocate I/O elements
through a Full system allocator: they use its page allocator, not the standalone
Core singleton. The `KBuffer` and `KChecksum` test cases use only imports;
the shared test runner supplies runtime startup and shutdown.

To construct a separate KTL system, `import opensf.ktl.runtime;`. The
[runtime module](../../opensf/modules/ktl/runtime.cppm) provides `KtlSystemBase`,
its allocators, `KtlSystemChild` and `KtlSystemChildCleanup`. It keeps the
global C++ identity of `KtlSystemBase` used by Core and Common. Allocate a
child and its cleanup work item from the parent heap. `Shutdown()` queues
cleanup on the parent system pool; the parent must outlive that work.
The [runtime tests](../../opensf/tests/ktl/KRuntimeModule.Test.cpp) exercise
the system registry, named objects, child teardown and operation reports.

`opensf.ktl.types` exports `KGuid` and `KStrongType` and re-exports
`opensf.guid`. Inherit the value constructor with `using KStrongType::KStrongType;`
in strong ID types. `KGuid` retains C++ language linkage so Common can
forward-declare it without importing KTL. The native GUID
retains the `_GUID` tag, 16-byte layout and comparison overloads, so
`KGuid` and SDK callers share the same base record without conversion.
Use C++ references and pointers with IDL-style comments instead of SAL
macros. Document non-obvious buffer sizes in bytes or elements. Use `bool` for native predicates,
flags and completion outputs. `WaitForCompletion` sets its optional `bool*`
to true when the operation completes, even if the operation itself returns
`STATUS_IO_TIMEOUT`. Keep `std::uint8_t` for bytes, packed fields and
byte-based callback or wire contracts. [IUnknown.Linux.cpp](../../src/prod/ktl/src/src/IUnknown.Linux.cpp)
provides the weak `IID_IUnknown` symbol on Linux.
`KVolumeNamespace::CreateDirectory` forwards to the original `CreateDirectoryW`
symbol without relying on the SDK's Unicode macro.
Use standard fixed-width limits instead of adding Windows limit macros.
Use `void*` for opaque context pointers, typed pointers for buffers and
`std::uintptr_t` for pointer-sized completion keys.

Use `import opensf.ktl.status;` for KTL
completion results. `ktl::StatusCode` is a signed 32-bit value with the
same ABI as `Common::SfStatus`. `ktl::status::succeeded` includes pending
and informational results. `ktl::status::is_error` checks the two severity
bits: a warning such as `ktl::status::buffer_overflow` satisfies neither
predicate. Do not substitute a Boolean `std::error_code` check for either.

The [status table](../../src/prod/ktl/src/inc/KtlStatus.def) supplies
native names in the module and unqualified `STATUS_*` aliases for existing
SF callers through [kstatus.h](../../src/prod/ktl/src/inc/kstatus.h).
The [interop test](../../opensf/tests/ktl/KStatusInterop.cpp)
checks the original SF encodings, severity classifications and counted-string
layout independently. Neither production nor test code needs an OpenSF
`ntstatus.h` or `ntdef.h` shim.

The `ktl_headers` target exports the shared `inc` directory. The old
`palerr.h` converters and experimental coroutine shim live under `legacy`
and are not on the native include path. File status conversion imports
[Windows error numbers](../../opensf/modules/ktl/win_error.cppm) privately,
without requiring the SDK or exposing those constants through the aggregate.

The native build rejects `winsock2.h`, `strsafe.h` and `intsafe.h`. Check
arithmetic at the destination width and use `std::in_range` before narrowing
SDK lengths. For fixed UTF-16 fields, `Common::CopyToFixedBuffer`
deduces the array capacity, keeps a terminated prefix on truncation and
returns `false`. Map failures to the caller's error domain at the boundary.

Retired KTL sources, headers and dedicated tests live under
[KTL legacy](../../src/prod/ktl/src/legacy/). These include KXM, KAWIpc,
`kserial`, `KResourceLock`, `KDomPipe`, the task manager, networking and HTTP
stack, block cache, read-ahead, bitmaps and `KTextFile`. The old logger
drivers, marshalling code, destager and Linux log validator live under
[logger legacy](../../src/prod/src/ktllogger/sys/legacy/). Keep both trees
out of native targets and include paths. `check_ktl_shims.py` checks compiled
sources and `check_modules.py` checks compiler commands and Ninja dependencies.

Link `ktlfull` and `import opensf.ktl.dom;` for `KDom`, its node interfaces,
`KDomPath`, `KIOutputStream` and `KVariant`. The [DOM module](../../opensf/modules/ktl/dom.cppm)
keeps [nodes and variants](../../opensf/modules/ktl/dom) in the same module:
node values are variants, and a variant can own a mutable node. The DOM owns
its UTF-16 byte-order marker: XML streams include it, while `KDom::ToString`
omits it. The [import-only tests](../../opensf/tests/ktl/KDomModule.Test.cpp)
cover this distinction, typed path lookup and independent cloned graphs.

For parser hooks without the DOM, `import opensf.ktl.xml;` directly.
The [parser](../../opensf/modules/ktl/xml.cppm) needs only the memory module
and a caller-supplied allocator. The retired async DOM pipe is not part of
either interface.

The native libraries also omit `KDeferredCall`, `KCoQuotaGate`, `KSharedAsyncLock`,
`KAsyncContextInterceptor`, `KSPtrBroker` and `KAdaptiveTimerRoot`. `KDeferredJump`,
`KQuotaGate`, `KAsyncLock`, `KTimer`, the XML parser and coroutine support remain
in `ktlfull`.
Keep the legacy transport and message port interfaces out of `ktl.h`.
Socket consumers include their platform headers directly.
KTL and the logger parse templates eagerly. Their coroutine promises use
the standard `unhandled_exception()` hook without a Clang version macro.
`KMemChannel` remains in
`ktlcore` for direct buffer operations. Neither it nor the SF serializer
depends on the legacy network serializer.

Link `KtlFoundation` and `import opensf.ktl.diagnostics;` for
[invariant reporting](../../opensf/modules/ktl/diagnostics.cppm). The memory
module re-exports it. `ktl::Invariant(condition, "description")` captures
the caller's file and line. `SetKInvariantCallout` exchanges the process-wide
hook and returns the previous one. Return zero from the hook to continue
without breaking; do not invoke another invariant from the hook.
Use `ktl::DebugAssert([&] { return condition; });` for Debug-only checks.
The predicate is never invoked in Release. Keep work required in all builds,
such as measuring an incoming string or completing an operation, outside
Debug assertions. `ktl.h` retains the legacy call-site macros.
`KMemCpySafe` is a memory module function; it checks capacity and overlap
in Debug and evaluates each argument once.

Use Clang's `__builtin_return_address(0)` directly where the caller is
recorded, not in an out-of-line helper. This preserves allocation, reference
and queue diagnostics even in unoptimized builds. Checksum prefetch hints
stay local to the checksum implementation.

Link `ktlfull` and `import opensf.ktl.async;` for callback-based operations.
The [async module](../../opensf/modules/ktl/async.cppm) provides `KActivityId`,
`KAsyncGlobalContext`, `KAsyncContextBase`, `KAsyncLock` and `KSynchronizer`.
It re-exports the system and [thread pool](../../opensf/modules/ktl/threadpool.cppm)
interfaces. The [import-only test](../../opensf/tests/ktl/KAsyncModule.Test.cpp)
checks lock handoff and context reuse.

When a timed `WaitForCompletion` returns `io_timeout`, check `IsCompleted`
to distinguish a wait timeout from an operation that completed with that
status. Keep the synchronizer alive until the callback has run.

For coroutine operations, `import std;` and `import opensf.ktl.coroutines;`.
The [coroutine module](../../opensf/modules/ktl/coroutines.cppm) re-exports
the async interface and provides `ktl::Task`, `ktl::Awaitable<T>`,
`ktl::SyncAwait`, `ktl::EitherReady`, `ktl::KCoLock`, `ktl::CorHelper` and
the `ktl::kasync` start awaiters. The legacy entry macros remain in `ktl.h`.
With `BUILD_TESTING=ON`, the module also provides `ktl::coroutine_test`
frame and race counters, `EitherReady` controls and thread-local allocation
failure flags. The [import-only test](../../opensf/tests/ktl/KCoroutineModule.Test.cpp)
checks that allocation failures affect both importer and runtime coroutines
on the requesting thread, but not a worker. Importer macros cannot configure
an already compiled promise type.

For task completion, cancellation and exceptions, link `ktlfull` and
`import opensf.ktl.tasks;`. The [task interface](../../opensf/modules/ktl/tasks.cppm)
re-exports events, text and RTTI. A `ktl::AwaitableCompletionSource<T>`
publishes one result to all waiters, including those arriving after completion.
Use `TrySetResult` (`TrySet` for `void`), `TrySetException` or `TrySetCanceled`
when multiple writers may compete. The first call to
`ktl::CancellationTokenSource::Cancel` sets the reason observed by all copies
of the token. `ThrowIfCancellationRequested()` throws a `ktl::Exception`
carrying that status.

Use [opensf.ktl.events](../../opensf/modules/ktl/events.cppm) for `KAsyncEvent`
and its reusable callback and coroutine wait contexts. The event must outlive
all pending waits. [opensf.ktl.service](../../opensf/modules/ktl/service.cppm)
re-exports events and provides `KAsyncServiceBase`, `KServiceSynchronizer`
and the `ktl::kservice` open and close awaiters. The
[import-only cases](../../opensf/tests/ktl/KServiceModule.Test.cpp) check
event reset and cancellation, synchronous close rejection and close requests
queued during a successful or failed open.

For `KAsyncQueue<T, N>` and `KAsyncOrderedGate<T, Key>`, link `ktlfull`
and `import opensf.ktl.queues;`. Pass the offset of the item's intrusive
`KListEntry` to `Create`, using `ktl::LinkOffset(&item, &T::link)` on a
live item. Keep each item alive until it is dequeued, cancelled or dropped.
Priority zero is highest; items at the same priority are FIFO. Resuming an
ordered gate waits for the next key, even if later keys are already queued.

[opensf.ktl.quota](../../opensf/modules/ktl/quota.cppm) provides `KQuotaGate`.
Cancelling the first request lets the next one use any available quota.
Queue and quota contexts belong to one activation: after shutdown and reuse,
create new contexts rather than reusing the old ones. Both modules re-export
coroutine support. [opensf.ktl.deferred](../../opensf/modules/ktl/deferred.cppm)
needs only the system interface. `KDeferredJump` copies its arguments for
dispatch; callers still own the target object and any pointees.
The [import-only tests](../../opensf/tests/ktl/KQueueModule.Test.cpp)
exercise these contracts.

Use `import opensf.ktl.threadpool;` for pool and work-item contracts alone.
`KThreadPool` retains the legacy callback signature with an opaque
`ktl::IoRequest*`, but registration returns `STATUS_NOT_SUPPORTED` and
unregistration is a no-op. `KBlockFile` packets contain neither driver
requests nor KTL work items.

Use `std::atomic` for owned counters and `std::atomic_ref` for existing
shared-memory slots. Keep KTL's sequentially consistent ordering unless a
weaker ordering has been justified for the whole protocol. Log ASNs and LSNs
remain trivially copyable, aligned 64-bit scalars in records. Use `Get()` to
snapshot a live cursor instead of copying it while another thread updates it.
`SetIfLarger` uses `std::atomic_ref` and advances only for a strictly larger
value.

For operation sampling, `import opensf.ktl.instrumentation;` and link
`ktlfull`. [KInstrumentedComponent](../../opensf/modules/ktl/instrumentation.cppm)
collects sizes and elapsed milliseconds. Its owner is responsible for
synchronizing updates and resets. `Report()` emits an informational trace.

`import opensf.ktl.trace;` for the [trace functions](../../opensf/modules/ktl/trace.cppm)
and callback registration. Checkpoints and errors capture the caller's
function, line and file through default arguments. The separate `ktltrace`
library owns [event descriptors](../../opensf/modules/ktl/trace/events.cppm)
and the selected provider without depending on the Full runtime. Check
`event.enabled()` before evaluating arguments to `KTraceWrite`. The native
loggers use the trace module. Legacy callers that need the lazy event or
debug entry/exit macros must include `ktrace.h` explicitly.

KTL selects its event provider at build time. Linux defaults to LTTng with
the original event groups and UTF-16 payloads. Configure with
`-DOPENSF_KTL_LTTNG=OFF` to build KTL without LTTng. Disabled event macros
skip argument evaluation; registered trace callbacks and console mirroring
still work. This option does not disable FabricCommon's own LTTng probes or
remove the dependency from a full SF build. Truncated
printf traces deliver the terminated prefix and return the original
insufficient-buffer HRESULT (`0x8007007a`), not a KTL buffer status. Console
mirroring requires both `DEBUGOUT_TO_CONSOLE` when compiling the trace
implementation and `KDbgMirrorToDebugger` at runtime.

`check_modules.py` rejects dependencies on the KTL public include directory
in Foundation, Core, Full and the trace provider. The only exception is
`KtlStatus.def` in the status module. It also checks that private
file, error and number modules do not enter consumer module maps.
It rejects SDK include paths, headers and module mappings
in `ktlcore`, `ktlfull`, `KtlLoggerUser`, `KtlLoggerShimUnify` and its test,
`opensf_utf16`, `SfWideString` and the selected KTL trace provider. It also
guards the standalone UTF-16, timer awaitable, threading, volume namespace,
block file and log path tests, both KTL runners and all inherited KTL suites.
Only the `KCore` and `KText` SDK comparisons need `opensf.win32.scalars` and
`opensf.win32.errors`, respectively. The KTL trace helper uses
`opensf.os.process` for trace IDs and `opensf.os.system` for local timestamps.
Suites sharing `ktl.trace` use the `ktl_trace` CTest resource lock.
`KText` checks a private trace file.
`KCoreTest` checks GUID compatibility before poisoning SDK integer and pointer
aliases, so the native KTL headers must compile without those names.

The [serializer](../../src/prod/shared/serialization/inc/Serialization.h)
and [round-trip test](../../opensf/tests/serialization/SerializationRoundTrip.cpp)
use `import opensf.ktl.core;` without KTL or SDK include paths.
`Serialization` links `ktlcore`, not `ktlfull`. The `KWString` overloads in
`KSerializationHelper` need the Full definition only when instantiated.
`check_modules.py` rejects textual KTL dependencies in the serializer,
round-trip test and Common serialization module.
The Core page allocator uses `opensf::os_system_module`,
which provides `opensf.os.system` and `opensf.os.error` without building
file I/O, process or IPC backends. `check_pal.py` checks the round-trip
and standalone Core executables' link inputs for full runtime dependencies.

Keep serialization interfaces in terms of `ktl::StatusCode`, fixed-width integers,
`opensf::guid` and `opensf::utf16::code_unit`. The stream writes the
object representation of GUIDs and UTF-16 arrays directly. The Windows and
Linux `Serialization/WireFormat` case compares the encoded bytes against
the same fixture before reading them back. It covers a compressed negative
integer, empty and nonempty GUIDs, and UTF-16 with an embedded null and a
surrogate pair.

Use `std::chrono::steady_clock` for elapsed time and deadlines. All allocator
drains during shutdown share a single deadline. `import opensf.ktl.text;`
provides `KDateTime` and `KDuration`. `KDateTime::Now()` uses
`system_clock` and converts to [100 ns ticks](../../opensf/modules/ktl/text/datetime.cppm)
from 1601 UTC for SF timestamps and transaction IDs. Do not compare these
with monotonic values. Use `std::this_thread::yield()` for contention and
`sleep_for` for delays. Use `std::mutex` with a scoped lock for exclusion
and `std::binary_semaphore` for single-permit handoffs.

Paged and nonpaged allocators share the same C++ implementation but track
their allocations separately. Each KTL system owns its bootstrap allocator;
`KAllocatorSupport` retains the tag, size and owning allocator for `_new`.
Raw I/O allocations use `opensf.os.system` for zero-filled, page-aligned
storage and page protection. The POSIX allocator reserves the entire last
page so `mprotect` cannot affect another allocation. Windows uses
`VirtualAlloc` and `VirtualProtect`. Only owning `KIoBufferElement` instances
can change access, and they restore write access before releasing the pages.

Use standard containers directly for new code. For the KTL contracts,
link `KtlFoundation` and `import opensf.ktl.collections;`. The
[primary interface](../../opensf/modules/ktl/collections.cppm) re-exports
the memory and raw link modules plus [interface partitions](../../opensf/modules/ktl/collections)
for arrays, queues, delegates, lists, node tables and hash tables. Import
the primary module, not individual partitions. The node table implementation
is part of `KtlFoundation`, so it needs neither `ktlfull` nor runtime startup.
The default hashes for `KMemRef` and UTF-16 strings come from
`opensf.ktl.buffers` and `opensf.ktl.text` respectively. Import
[opensf.ktl.uri](../../opensf/modules/ktl/uri.cppm) for `KUriView`, `KDynUri`
and `KUri`. It re-exports text and supplies the hash overloads for URI views
and shared pointers. These hash the complete raw URI, not a normalized path.

`KArray` remains for fixed
capacities, status returns and existing interface contracts. It uses ordinary
`std::vector` storage and default-constructed elements; legacy constructor
arguments no longer select an allocator. Its vector holds `Max()` live
slots: serialization writes into `Data()` before
committing `Count()` with `SetCount()`. A reserved but unresized vector is not
a writable replacement. Boolean arrays use `bool[]` because the wire codec
requires a `bool*`, not `std::vector<bool>` proxies. TStore merge enumerators
own their `std::priority_queue`-backed heaps by value; the earliest key and
then the newest version must come first. Consolidation processes adjacent
versions from oldest to newest. The merge coroutine owns the selected file
IDs and moves them into the result, even when no replacement file is
written. Keep a deletion record if an older file is outside the merge.

TStore write sets use the supplied hash and key comparer, not the address
of a shared key. Sorted enumeration owns a snapshot of the selected keys.
Recovery keeps a bounded number of stable load slots and drains every
started read before releasing its metadata. StateManager builds provider
snapshots in local vectors of strong metadata references and publishes them
only on success. Active and transient snapshots filter on `TransientCreate`,
not `TransientDelete`. Dispatchers borrow spans until the operation completes.
Both components verify that every referenced path was found before deleting
unreferenced files or directories.

StateManager tracks children in insertion order per parent. Initialization
passes `IStateProvider2::Initialize` a shared array of immediate children
or `nullptr` for a leaf. Once the root is initialized, traversal takes each
child vector out of the map before visiting descendants in parent-first order.

StateManager recovery fills a caller-owned optional vector. A missing file
creates the initial checkpoint and leaves the optional disengaged. An
existing empty checkpoint returns an engaged, empty vector so recovery still
runs directory cleanup. Checkpoint writers borrow metadata spans through
the final await. Each reader retains the immutable block table independently
of the file object. Its disk layout is a signed 32-bit count followed by
unsigned 32-bit block sizes.

`KMemChannel` owns growable blocks with `std::unique_ptr<unsigned char[]>`.
`CaptureBorrowed` appends a filled span without copying. Its owner must keep
the bytes alive through the last read, including after `TakeBlocks` moves
the segments to another channel. `GetBlock` reports capacity in `_Size` and
valid bytes in `_Param`. The channel's allocator is for decoding KTL objects,
not for block storage. Fabric streams keep extension buffers separate from
the ordinary blocks and invoke completion callbacks in registration order.

DOM names are interned per graph. Dictionary keys are views of the immutable
strings owned by the dictionary values, never views of parser input.
The transaction version manager keeps one ordered entry per visibility
sequence number. Duplicate readers share a completion source; the last
unregister signals it after releasing the version lock.

`KHashTable` uses `std::unordered_map`. Data-layer maps and sets use
standard containers directly. Enumeration order is unspecified. Use the
caller's hash and equality functions together, especially for shared URI keys.
`KNodeHashTable` still links caller-owned nodes without allocating on insert.
Its bucket array, like the concurrent table's buckets and locks, has a
single owner. `KUniquePtr` is a `std::unique_ptr` alias with a KTL deleter
for `_new` allocations. Use ordinary standard owners for new allocations.

`KVariant` stores typed alternatives, including reference-counted pointers.
Native `bool` values and legacy `BOOLEAN` bytes select `Type_BOOLEAN`;
integer literals `0` and `1` still select `Type_LONG`. Use `IsValid()` for
status and `static_cast<bool>` to extract a Boolean value. `ToBOOLEAN`
accepts `0`, `1`, `true` and `false` (ASCII case-insensitive).
Copies share pointees; `CloneTo` makes a deep copy. The network serializer
writes the explicit `KVariantType` tag, not the `std::variant` index.
Callbacks bind typed member functions without casting their representation.
Deferred jumps own their queued arguments, not the callback target.

`Common::Guid::NewGuid` and `KGuid::CreateNew` both call `opensf::new_guid()`
from [opensf.guid](../../opensf/modules/guid.cppm). Import the module and link
`opensf::guid_module` to use `opensf::guid` without Common, KTL or SDK headers.
The module keeps `stduuid` private and copies the 16 UUID bytes without swapping
fields, matching the former `uuid_generate` layout. It also exports the
[allocation-free GUID codec](../../opensf/include/opensf/detail/guid_text.h).
It converts numeric fields with `std::from_chars` and `std::to_chars`, not
the raw byte order of a UUID. Common parses dashed GUIDs and also emits
compact text. KTL requires braces, writes lowercase UTF-16 and accepts
either case. Logger diagnostics retain uppercase ASCII.

Use `std::wstring_view` for UTF-16 inputs, `std::wstring` for ownership and
`std::span` for bounded writes. URI parsing stores segment and query views
into one owned string; DOM paths use `std::views::split` and own the names
needed by null-terminated QName APIs. Do not retain views across mutation
or destruction of their owner. The private [integer conversion module](../../opensf/modules/ktl/numbers.cppm)
shares `charconv` parsing between strings, URI ports and DOM indices.
Dates and durations use `std::format_to` on bounded ASCII storage.

Link `ktlfull` and `import opensf.ktl.text;` for KTL strings. The
[text module](../../opensf/modules/ktl/text.cppm) re-exports buffers and UTF
conversion. Its [string templates](../../opensf/modules/ktl/text/strings.cppm)
provide the original narrow (`A`) and UTF-16 names for borrowed views,
fixed and growable storage, shared strings and buffer-backed strings.
Only the UTF-16 specializations accept counted descriptors.

`KString` and `KStringA` retain shared KTL lifetimes but use `std::basic_string`
for writable storage. The writable extent can be larger than the logical
text; borrow the latter with `AsView()`. `KWString` remains for code that
adopts KTL buffers or exposes mutable, byte-counted
[`opensf::utf16::counted_string`](../../opensf/include/opensf/utf16_types.h)
descriptors. Both length and capacity must fit in 16-bit **byte** counts:
at most 32,767 UTF-16 units, including any space reserved for a terminator.
Use `opensf::utf16::as_view` to borrow the logical text, not the capacity.
`KWString` owns ordinary buffers with `delete[]`; `Acquire` takes
ownership of a KTL array and retains its `_deleteArray` deleter across moves.
Its `AsView()` also counts characters, including embedded nulls.

Link `opensf::utf16` and include [opensf/utf16.h](../../opensf/include/opensf/utf16.h)
for SDK-free SF text. `opensf::utf16::code_unit`, `string` and `view` retain
the 16-bit `wchar_t` ABI. `from_utf8` and `to_utf8` preserve embedded nulls
and return `std::expected` with `std::errc::illegal_byte_sequence` for
malformed input. Bounded `decode` reports `std::errc::no_buffer_space`
without writing half a surrogate pair. For the [KTL adapters](../../src/prod/ktl/src/src/KtlUtf.cpp),
link `ktlcore` and `import opensf.ktl.utf;`. `Utf8To16` and `Utf16To8`
retain their throwing string conversions without requiring Full.

[Native file operations](../../src/prod/ktl/src/src/KtlNativeFile.cpp) use
`std::error_code` for filesystem failures and `std::expected` for fallible
values. At the KTL boundary, pass the entire error code to
[`ktl::file::to_status`](../../src/prod/ktl/src/src/KtlFileStatus.cpp).
Generic errors use `std::errc`; the old `palerr.cpp` converters are not built.
The category distinguishes Windows errors from errno values with the same
number. Preserve the original errno for quota errors; `normalize_system_error`
folds `EDQUOT` into `ENOSPC` for callers that want disk-full semantics.
Nonzero KTL statuses such as `ktl::status::pending` are not necessarily
failures.

For KTL file I/O, link `ktlfull` and import the interfaces you need:

* [opensf.ktl.volume](../../opensf/modules/ktl/volume.cppm) provides `KVolumeNamespace`.
* [opensf.ktl.blockfile](../../opensf/modules/ktl/blockfile.cppm) provides
  `KBlockFile` and its reusable operation contexts. The
  [block device](../../opensf/modules/ktl/blockdevice.cppm) re-exports it
  through `opensf.ktl.blockdevice`.
* [opensf.ktl.stream](../../opensf/modules/ktl/stream.cppm) provides
  `ktl::io::KStream` without file or service dependencies.
  [opensf.ktl.filestream](../../opensf/modules/ktl/filestream.cppm) adds
  `ktl::io::KFileStream`. Serialize operations on a given stream and await
  `CloseAsync()` to flush buffered writes and record the logical EOF.
* [opensf.ktl.file_status](../../opensf/modules/ktl/file_status.cppm) maps
  native file errors and transfer results to KTL status codes.

The [stream test](../../opensf/tests/ktl/KFileStreamModule.Test.cpp) uses
only imports. It retains a stream through its shared interface, writes across
a block boundary, closes, reopens and reads through the unaligned EOF.

`KVolumeNamespace` accepts UTF-16 views and copies each path into an owned
`std::filesystem::path` before queuing work. KTL passes UTF-8 on POSIX and
UTF-16 on Windows to `opensf::os::native_path` with `path_format::native`.
The [OS path rules](../../opensf/os/Path.h) recognize drive and UNC volumes
and both Windows separators without rewriting the caller's log path.
Callback and coroutine entry points share the same implementation.
Directory enumeration returns
`std::vector<std::wstring>` names of regular files or directories, without
following symlinks. `QueryFullFileAttributes` and its coroutine counterpart
follow symlinks using `opensf::os::storage_info` and leave the result unchanged on failure.
`KVolumeNamespace::FileMetadata` reports logical and allocated bytes, a
directory flag, and Unix access, write and status-change times. The change
time is not a creation time. Removal is nonrecursive.
`opensf::os::create_directory` applies mode 0775 before umask on Linux.
Renames use `opensf::os::rename_replace` or `opensf::os::rename_no_replace`
so the no-overwrite decision remains atomic.

`KBlockFile` and the physical logger copy path views before queuing work.
The logger keeps the existing UTF-16 master-block fields, including the
15-character log type plus terminator. Allocation ranges and stream metadata
use vectors; direct I/O still needs page-aligned `KIoBuffer` storage.

`KBlockDevice` passes transfers directly to `KBlockFile`. `Read` returns a
single buffer element; recovery uses `ReadNonContiguous` to split a large
request into smaller transfers and combine the results in offset order.
OpenSF does not build `KCachedBlockFile`, `KReadCache` or `KRangeLock`.
The block-device API no longer takes cache or read-ahead options. The physical
logger retains its existing `RvdLog` interface: `QueryCacheSize` reports zero
and `SetCacheSize` has no effect.

`KBlockFile` owns a [platform-neutral block-file backend](../../src/prod/ktl/src/src/BlockFileBackend.cpp).
The [backend module](../../opensf/modules/ktl/file_backend.cppm) is private
to the runtime; public KTL consumers do not import the OS file services.
`opensf::os::file` opens the file with direct I/O, optional write-through
and mode `0700` before umask. The backend passes the open file to
`async_file_service::bind` without opening a KXM device or token.
Accepted operations retain this binding even if the original file closes.
The [block-file module](../../opensf/modules/os/block_file.cppm)
uses `fallocate` and FIEMAP on Linux. Windows uses `FileAllocationInfo`,
`FSCTL_SET_SPARSE`, `FSCTL_SET_ZERO_DATA` and `FSCTL_QUERY_ALLOCATED_RANGES`.
Windows reports logical ranges only, with `mapped` false. KTL disables
LLFIO's automatic sparse creation and explicitly enables sparse storage on
writable sparse files before growth. Allocation queries combine adjacent
logical ranges. Non-sparse growth reserves
space, writes zeroes from the previous rounded block-file size, flushes,
then sets EOF. Explicit writes also initialize extents for older direct-device
readers. Sparse growth only sets EOF.

All block transfers use filesystem offsets, even when `/dev/sfkxm`
is present. `O_DIRECT` bypasses the page cache, not the filesystem.
Sparse creation and `eAlwaysUseFileSystem` take precedence over
`eAvoidUseFileSystem`. A raw-device-only request returns `STATUS_NOT_SUPPORTED`
before opening the file.

`KBlockFile` submits byte spans and flushes directly to `async_file` without
registering a KXM completion callback. Each priority queue tracks the next
unread span of a contiguous buffer or `KIoBuffer`. Adjacent requests of the
same type share a packet of up to 1 MiB; copies also require contiguous
destinations. `NoScatterGather` limits each packet to one span. Empty
transfers complete with `STATUS_INVALID_PARAMETER` before queueing.
Callback and coroutine operations bind reusable contexts to the file at
submission, not at allocation. Read-only files reject writes, copies,
flushes and metadata changes. The contiguous `TransferAsync` write overload
retains its historical `STATUS_INVALID_HANDLE` result; the other write
overloads return `STATUS_ACCESS_DENIED`. Coroutines
keep the KTL start awaiter in their frame. Creation, resize, EOF, trim and
allocation queries run on KTL's system pool because these calls can block.
Regular and sparse creation validate queue depth and initialize Asio before
creating a path. Truncation is deferred until the descriptor has been bound
successfully. KTL still schedules foreground and
background requests separately. OS priority hints are unsupported:
`SetSystemIoPriorityHint` completes asynchronously with `STATUS_NOT_SUPPORTED`
and `GetSystemIoPriorityHint` returns `eNotDefined`.

The process-lifetime `async_file_service`
uses a separate Asio file object per transfer so same-direction requests
can overlap on io_uring. It retries interruptions and advances partial
transfers by bytes. The backend maps errors to `ktl::StatusCode` and treats
EOF before any data as `STATUS_INTERNAL_ERROR`. Asio callbacks submit the
write half of a copy and recycle packets directly. Once all packets for a
transfer finish, its KTL async context dispatches the caller's callback
on the configured KTL pool. Block files and block devices do not expose
native handles or KXM tokens.
Use a filesystem supporting direct I/O, sparse files
and FIEMAP for the block-file tests.

Fixed KTL trace messages use `std::format_to_n`; callers passing a `va_list`
keep printf syntax through `std::vsnprintf`. KTL's environment and executable
path adapters delegate to `opensf.os.environment` and `opensf.os.system`.
Run `KText` for conversion, file error mapping, trace, argument and buffer-size regressions.

KTL lists do not depend on SDK list records or `IntrusiveLinks.h`. Use
`KListEntry` for embedded links; both pointers must be null on destruction.
`KNodeList` borrows its nodes and `KNodeListShared` holds one reference per
node until removal or reset. Appending another list transfers all its links
without allocating or changing reference counts.
For non-standard-layout nodes, default-construct `KNodeList` and pass the
link member to `AppendTail(node, &Node::link)`. The list learns the offset
from the first node; use the same member for every node in that list.
For a `KNodeListShared` or `KNodeTable` that needs the offset at construction,
use `ktl::LinkOffset(node, &Node::link)` with a live node.

Run `KCore` with both `linux-dev` and `linux-release` to cover the tracked
allocation list and the release counters, respectively:

```sh
cmake --build --preset linux-dev --target KCoreTest KMemChannelUserTests.exe KTextTest KStringViewUserTests.exe KUriUserTests.exe \
    KVolumeNamespaceTest KVolumeNamespaceLinuxTest KVolumeNamespaceUserTests.exe KBlockFileTest KBlockFileLinuxTest KLogPathTest
ctest --preset linux-dev -R '^K(Core|MemChannel|Text|StringView|Uri|VolumeNamespace(Integration|Linux)?|BlockFile(Linux)?|LogPath)$'
```

The FabricCommon and FabricRuntime loader callbacks are Windows-only. Native
and managed structured traces use the same `Common::WriteStructuredTrace`
backend. On Linux, [TraceDescriptors.h](../../src/prod/src/Common/TraceDescriptors.h)
defines the two 16-byte records shared with managed `GenericEventDescriptor`
and `EventDataDescriptor`. Keep the field offsets and 64-bit keyword and
pointer slots intact. Only Windows uses `evntprov.h` and ETW session handles.
Linux packs fields once for LTTng, including when a native event
targets two sessions. Payloads up to and including 64 KiB are supported;
larger events are dropped. Windows passes the descriptors directly to ETW.

KTL coroutine frames use nonthrowing C++ allocation so allocation failure
still produces an unstarted `Task` or an unbound `Awaitable`. Only
[`KTpl.cpp`](../../src/prod/ktl/src/src/KTpl.cpp) imports
`opensf.os.diagnostics` for KTL exception capture and formatting. Without a
custom provider, `Exception::ToString` uses `opensf::os::stack_symbols` to
resolve each saved stack with one `backtrace_symbols` call on Linux or
format frame addresses on Windows without initializing DbgHelp.
Custom `ExceptionDebugInfoProvider` implementations receive the numeric
process ID once on first use and return a symbol, optional file and line
from `Resolve`. A null symbol skips the frame. The strings must remain
valid until the next lookup. KTL serializes callbacks; clear the provider
before destroying or replacing it.
The [import-only timer and task suite](../../opensf/tests/ktl/KTimerAwaitableTest.cpp)
checks shared completion, cancellation reasons, preservation of nested exception
stacks across copies and moves, reset and cancellation races, and independent
timer expiration while another hook is blocked.

`Common::NativeHandle` is an opaque pointer on Linux and `HANDLE` on
Windows. `Handle`, `ProcessHandle`, `JobHandle`, `TokenHandle`, `ProcessWait`
and `ProcessUtility` can be included without `windows.h` on Linux. The
unsuffixed `CreateProcess` and `GetCommandLine` methods forward to the
existing `W` entry points.

Process access masks, OS error codes and exit codes use `std::uint32_t`
in Common and its callers. The Windows adapter passes a `DWORD` to
`GetExitCodeProcess` and copies it out only on success.

On Linux, Common process handles carry positive PIDs, not file descriptors.
`ProcessUtility::CreateProcess` converts the SF command line and environment
block for `opensf::os::create_process`. `ProcessWait` handles child exits. Use
`ProcessTerminationService::ExitWithCode` for a requested process exit so
concurrent callers do not run exit handlers twice. For identity alone, use
`ProcessInfo::CurrentProcessId()` and `ProcessInfo::CurrentThreadId()` from
[ProcessInfo.h](../../src/prod/src/Common/ProcessInfo.h). They return SF's
32-bit IDs without including process launch or wait declarations.
FabricGateway follows the node's `ShutdownSignal` pattern: signal handlers
only post a semaphore and the main thread closes the gateway. FabricCSS,
FabricRM and FileStoreService share a platform-selected `SfServiceHost`
adapter. On Linux, SIGINT and SIGTERM request a clean exit (0); a service
factory signaling its failure event wakes the same wait and returns 2.
File APIs still store translated SF error numbers in
`errno`; do not translate those a second time.

## KTL library targets

On Windows, use an x64 Native Tools prompt for Visual Studio 2026 with the
C++ Clang tools, Windows 11 SDK, Ninja and CMake 4.5 or newer. The preset uses
`clang-cl` and `clang-scan-deps` with the MSVC standard library. If the build
directory previously used `cl.exe`, add `--fresh` to the first configure command.
For a standalone CMake installation in its default location, run:

```bat
"%ProgramFiles%\CMake\bin\cmake.exe" --preset windows-ktl
"%ProgramFiles%\CMake\bin\cmake.exe" --build --preset windows-ktl
"%ProgramFiles%\CMake\bin\ctest.exe" --preset windows-ktl
```

This builds `KtlFoundation.lib`, `ktlcore.lib`, `ktlfull.lib`, `KtlLoggerUser.lib`,
`KtlLoggerShimUnify.lib` and `Serialization.lib` in `out\build\windows-ktl\lib`.
CTest runs 18 portable KTL suites, `KtlLoggerShimUnify`, `KtlLoggerInit`, four shared
`opensf.os` suites, `OpenSF.Os.Windows.Test`, `OpenSF.Utf16.Test`, `OpenSF.Json.Test`,
`OpenSF.Guid.Test`, `OpenSF.KtlFoundation.Test`, `OpenSF.KtlCore.Test`,
`OpenSF.Certificates.Test`, `OpenSF.Synchronization.Test`, `OpenSF.Net.Test`
and `SerializationRoundTrip`. Run the serializer alone with
`ctest --preset windows-ktl -R "^SerializationRoundTrip$"`, the OpenSF suites
with `ctest --preset windows-ktl -R "^OpenSF\."` or just the OS suites with
`ctest --preset windows-ktl -R "^OpenSF\.Os\."`. The `KBlockFileLinux` and
`KVolumeNamespaceLinux` suites require Linux. To build the libraries without tests,
configure with `-DBUILD_TESTING=OFF` and skip CTest. This omits `bext-ut`.

CTest selects whole executables. Run an executable directly to list or
filter its `Suite/Case` names, for example:

```bat
out\build\windows-ktl\test\KCoreTest.exe --list-tests
out\build\windows-ktl\test\KCoreTest.exe KCore/Queues
out\build\windows-ktl\test\KStringViewUserTests.exe KStringView/Conversions
out\build\windows-ktl\test\KtlLoggerShimUnifyTest.exe KtlLoggerShimUnify/ContainerLifecycle
out\build\windows-ktl\test\KtlLoggerInitTest.exe KtlLoggerInit/ConfigurationErrors
out\build\windows-ktl\test\SerializationRoundTrip.exe Serialization/WireFormat
```

Use `expect` on the test thread. Return results from asynchronous operations
to that thread rather than throwing a fatal assertion from a worker callback.
`KUriUserTests.exe` still accepts a positional URI for inspection; use a
`KUri/` case name or wildcard for filtering.

The [Windows manifest](../../opensf/vcpkg/windows-ktl/vcpkg.json) uses the
pinned vcpkg submodule and only the [stdexec overlay](../../opensf/vcpkg/ports/stdexec)
for standalone Asio. UTF conversion uses macros
from the Windows SDK's `<icu.h>` without linking `icu.lib`. Use Ninja rather
than the Visual Studio generator for `import std`.

On Linux, use the normal OpenSF configuration and select the libraries by target name.
This configures the full dependency graph but only builds the requested
libraries and their dependencies.

```sh
cmake --preset linux-dev
cmake --build --preset linux-dev --target ktlcore ktlfull KtlLoggerUser KtlLoggerShimUnify
```

Linux CI builds these targets first. A subsequent `cmake --build --preset linux-dev`
reuses their objects without reconfiguring or switching trace providers.

For the serializer alone, build `Serialization` or run its round-trip test:

```sh
cmake --build --preset linux-dev --target SerializationRoundTrip
ctest --preset linux-dev -R '^SerializationRoundTrip$'
```

For the physical logger, link `KtlLoggerUser` and
`import opensf.ktl.physical_log;`. The [public module](../../opensf/modules/ktl/physical_log.cppm)
exports log IDs, record metadata, `RvdLogManager`, `RvdLog`, `RvdLogStream`
and path helpers. It is separate from the `opensf.ktl` aggregate so base
runtime consumers do not depend on logging. `KtlPhysicalLogModules` is a
separate archive so consumers of `KtlLoggerModules` link the physical module
initializer without linking the concrete logger implementation.

The [disk format](../../opensf/modules/ktl/physical_log/format.cppm) belongs
to `KtlPhysicalLogFormat`, linked privately by the logger and `KLogPathTest`.
The [indexes and snapshots](../../opensf/modules/ktl/physical_log/indexes.cppm)
build on that format. Both [recovery](../../opensf/modules/ktl/physical_log/recovery.cppm)
and the [concrete logger](../../opensf/modules/ktl/physical_log/internal.cppm)
use those indexes; recovery does not depend on the concrete manager or streams.
These three modules are private to `objects_KtlLoggerUser`. Only the mount
and stream-open implementations need to import recovery.

The physical and overlay classes specialize the same stream, container and
manager contracts with different bases. Their async contexts are distinct;
their record metadata and read types are shared. The
[public API test](../../opensf/tests/ktl/KPhysicalLogModule.Test.cpp) writes a
record, reopens the log, rejects the reserved checkpoint stream, retries a
failed stream open and reads through a second handle. It also checks recovery
with a damaged trailing master block. Keep on-disk layout checks in
[KLogPathTest.cpp](../../opensf/tests/ktl/KLogPathTest.cpp), not in public
consumers or the shim.

For the in-process shim, link `KtlLoggerShimUnify` and
`import opensf.ktl.logger;` for the manager, container and stream APIs.
The [shim contracts](../../opensf/modules/ktl/logger.cppm) always include
both callback and coroutine methods. They use physical log IDs, ASNs and
query result types without per-consumer preprocessor switches.
`import opensf.ktl.logical_log;` also exposes the
[logical record helpers](../../opensf/modules/ktl/logical_log.cppm) for
metadata, segmented data and record verification. SF object targets that
only need module visibility use `KtlLoggerModules`. Neither the runtime
nor the physical logger depends on these shim modules. The
[import-only test](../../opensf/tests/ktl/KLoggerModule.Test.cpp) checks
record queries after reopen and verification across multiple I/O elements.

`KtlLoggerShimInternals` supplies the [service queue](../../opensf/modules/ktl/logger/service.cppm)
and [metadata storage](../../opensf/modules/ktl/logger/metadata.cppm) only to
the shim and its internal tests. Deactivation retires the previous queue
waiter before invoking the callback, which can activate a new queue generation.
Metadata blocks have two copies; opening selects the newest valid generation.
The [internal tests](../../opensf/tests/ktl/KLoggerInternals.Test.cpp) check
callback reactivation, fallback after one damaged copy and rejection of two
damaged copies.

The [in-process shim](../../opensf/modules/ktl/logger/shim.cppm) shares one
module with the [overlay](../../opensf/modules/ktl/logger/shim/overlay.cppm)
and [tables](../../opensf/modules/ktl/logger/shim/tables.cppm) partitions.
This lets the overlay hold stream registrations while the concrete stream
and container classes refer back to the overlay. `KtlLoggerShimInternals`
owns those interfaces too. Keep them out of public consumers: link
`KtlLoggerShimUnify`, not the private provider. The native shim and its
tests use no textual KTL headers or driver-selection macros.

The `ktlcore`, `ktlfull` and `KtlLoggerUser` targets build without Common
or the SF logger shims. `ktlfull` links `ktlcore` rather than archiving
the same objects twice. `KtlLoggerUser` links `ktlfull`, which uses
`OpenSFWorkerPool`, `OpenSFTimerService` and the OS modules. Link these
targets to get their module interfaces rather than copying include paths.
`KtlLoggerShimUnify` links `KtlLoggerUser` and builds without SF platform
defines on both Windows and Linux. Use a Windows volume with sparse file and
alternate data stream support (tested on NTFS). The full Service Fabric build
still requires Linux and Clang.

`KVolumeNamespace` and `KBlockFile` run without Linux syscall wrappers.
Their [shared fixture](../../opensf/tests/ktl/KtlTestDirectory.h) converts
native paths to UTF-16 and keeps files in the test working directory.
`KVolumeNamespaceLinux` checks `stat` timestamps, symlinks and invalid UTF-8
filenames. `KBlockFileLinux` injects `io_uring`, binding and flush failures
and checks for blocking writes. Run both Linux suites alongside the portable
tests when changing the file backend.

## Native worker pools

`Common::Threadpool` and KTL system work use separate process-lifetime
[stdexec worker pools](../../opensf/threadpool/WorkerPool.cpp). `Post` and
default-constructed pools share the [Common scheduler](../../opensf/threadpool/CommonPool.cpp).
`CreateCustomPool(min, max)` selects a dedicated scheduler for both immediate
and delayed `Submit` calls. Keep the portable interface free of SDK types;
Windows wait and I/O registrations use the
[Windows callback adapter](../../src/prod/src/Common/ThreadpoolCallbacks.Windows.h).
The [work adapter](../../opensf/threadpool/Work.cpp) supports Common callers
that need reusable work handles. KTL posts directly to its own pool without
Win32 work handles. Its system and dedicated workers use `thread_local`
state for nested work. Detaching a system worker requeues pending local work
before the caller can block.

Keep `JobQueue`, `BatchJobQueue` and `AsyncWorkJobQueue` independent of
`Environment.h` and `ProcessUtility.h`. The compiled
[queue thread helpers](../../src/prod/src/Common/JobQueueThreads.h) use
`opensf.os.system` for the processor count when the configured thread limit
is zero and `opensf.os.process` for the thread ID in queue traces. The
processor count is not the worker pool size.

Each dedicated KTL pool uses an intrusive FIFO protected by a mutex and a
counting semaphore. Workers drain nested work before taking the next global
item. `KBlockFileTest` checks packet reuse and completion dispatch on the
KTL system pool.

The dedicated KTL pool uses `opensf.os.system` to enumerate the creating
thread's `allowed_processors` and `pin_current_thread` on each worker.
The limit of 32 or a lower caller-supplied value counts workers, not CPU IDs.
Linux reads the full affinity mask even for sparse CPU sets. Windows uses
the calling thread's primary processor group and preserves the group when
pinning. Other backends report `std::errc::operation_not_supported`.
Pool creation fails if the mask cannot be read or a worker cannot be pinned.

The dedicated pool owns `std::jthread` workers. `Wait()` releases one extra
permit per started worker so each exits on an empty queue, including after
partial startup. `std::call_once` makes concurrent callers wait for the same shutdown.
DNS joins its event loop before
releasing its descriptors.
Block-file creation already runs on the blocking system pool and needs no
extra thread. Dispatch ownership uses `std::thread::id`, not a numeric OS ID.

Use `std::mutex` or `std::shared_mutex` with scoped guards. Only code that
asserts ownership needs `ktl::TrackedMutex` from
[opensf.ktl.core](../../opensf/modules/ktl/core.cppm).
The runtime uses scoped `std::lock_guard` or `std::unique_lock` objects.
Legacy `K_LOCK_BLOCK` scopes in `ktl.h` retain their single-iteration
semantics for `break` and `continue`, covered by `KCore/LegacyLockBlock`. `KThreadingTest`
exercises ownership, queue draining and coroutine handoff.

```sh
cmake --build --preset linux-dev --target KThreadPoolTest KThreadingTest KBlockFileTest
ctest --preset linux-dev -R '^(KThreadPool|KThreading|KBlockFile)$'
```

Delayed posts use a one-shot SF timer. Only nonpositive delays can run inline
with `allowSyncCall`. Linux TCP cleanup and monitoring timers use the shared
pool; Windows keeps separate cleanup and monitoring capacity.
Lease maintenance runs on a dedicated `std::jthread` with an interruptible wait.

Each pool starts with 4 to 16 workers based on hardware concurrency, subject
to its limit. If queued work makes no progress for 100 ms, the pool adds
another group of workers to unblock callbacks waiting on queued completions.
Extra groups retire after 30 seconds idle. Common follows the dynamic
`Transport.ThreadThrottle` setting (zero disables the cap); KTL retains its
400-worker ceiling. Lowering the limit does not interrupt running callbacks.
Scoped pools drain accepted work before joining their workers.

## Timer service

`Common::Timer`, `Common::TimerQueue` and `KTimer` share the
[Asio timer service](../../opensf/threadpool/TimerService.cpp). One process-lifetime
`io_context` thread manages monotonic deadlines and dispatches work. Recurring
timers advance from the previous deadline, not the time a worker starts the
callback. With concurrency disabled, ticks that overlap a running callback
are skipped, not replayed when it finishes.
Lease callbacks run serially on a dedicated worker. `TimerQueue::Dequeue`
returns true only if it claimed the pending expiration; Lease uses this result
to decide who releases a reference.

`[Common] TimerQueueDispatchTimeThreshold` logs slow serialized callbacks
at info level (default 100 ms). It measures execution on the worker, excluding
queue time. The Linux settings `PosixTimerLimit`, `PosixTimerLimit_Fabric`,
`TimerDisposeDelay`, and `TimerFinalizerQueueCapacityBitCount` remain accepted
for compatibility but no longer affect scheduling or cleanup.

Each deadline has one outstanding Asio operation and reuses its handler
storage across resets. A reset can supersede a wait even after Asio has
queued its completion. Common also checks the generation on the worker,
before entering user code. `Cancel()` releases the callback and prevents
future changes. `SetCancelWait()` additionally waits for an active
nonconcurrent callback unless that callback is cancelling itself.
Link `ktlfull` and `import opensf.ktl.timer;` for [KTimer](../../opensf/modules/ktl/timer.cppm).
It re-exports coroutine and callback support without importing services.
`KTimer` retains its asynchronous context until completion. Nonzero expirations
queue an embedded work item on the KTL system pool so a blocking expiry hook
cannot stall the deadline thread. A zero delay still fires inline in `OnStart()`.

The native `KTimer` test runs the [basic timer cases](../../src/prod/ktl/src/tools/tests/kasyncqueue/KTimerTests.cpp),
including elapsed-time bounds, repeated resets, cancellation and derived
callbacks. Run both KTL timer suites with:

```sh
cmake --build --preset linux-dev --target KTimerTest KTimerAwaitableTest
ctest --preset linux-dev -R '^(KTimer|KTimerAwaitable)$'
```

For stress testing, use `ctest --preset linux-dev -R '^KTimer$' --repeat until-fail:20`.

## Native shared libraries

Build just the six native API libraries and their dependencies:

```sh
cmake --build --preset linux-dev --target FabricCommon FabricRuntimeShared \
    FabricClient FabricImageStore FabricTransport FabricServiceCommunication
```

The outputs are in `out/build/linux-dev/lib/`. `FabricRuntimeShared` produces
`libFabricRuntime.so`; the existing `FabricRuntime` target still produces
`libFabricRuntime.a`. The other shared targets produce `lib<target>.so`.
All five consumers link against `libFabricCommon.so`. These targets do not
require `BUILD_TESTING`. All native executables and shared libraries use LLD.

The linker checks the `V1.0` exports against the Linux `.def` lists and
rejects unresolved references. The native build keeps the 16-bit wide CRT
functions private to avoid overriding system functions. The Windows-only
`FabricFileGetVersionInfo` is not exported on Linux. These are build-tree
libraries, not an installed SDK.

The native system service agents also build as shared libraries:

```sh
cmake --build --preset linux-dev --target FabricFaultAnalysisService \
    FabricUpgradeOrchestrationService FabricInfrastructureService FabricTokenValidationService
```

Each `libFabric*Service.so` exports its agent factory and links the shared
runtime. These are the C++ interfaces to the services, not the managed
service implementations. Building the agents does not enable managed
deployment or upgrades.

## Native service executables

```sh
cmake --build --preset linux-dev --target FabricHost FabricGatewayExe FabricTypeHost \
    FileStoreServiceExe FabricRM FabricCSS FabricDnsService
```

The executables are in `out/build/linux-dev/bin/`. The `Exe` suffix on
two targets distinguishes them from existing static library targets.

| CMake target | Executable | Purpose |
| --- | --- | --- |
| `FabricHost` | `FabricHost` | Process-only activation daemon for hosted services and application hosts |
| `FabricGatewayExe` | `FabricGateway` | TCP gateway for a node's Naming IPC endpoint |
| `FabricTypeHost` | `FabricTypeHost` | Stateless service type host |
| `FileStoreServiceExe` | `FileStoreService` | File store service |
| `FabricRM` | `FabricRM` | Repair Manager |
| `FabricCSS` | `FabricCSS` | Central Secret Service |
| `FabricDnsService` | `FabricDnsService` | DNS service using system ICU for internationalized domain names |

These are build targets, not a deployment. The service processes need
runtime IPC and the appropriate activation context. The build does not
stage system application packages or start a daemon.

## Use the OpenSF SDK as C++23 modules

The OpenSF SDK requires C++23 modules. Its implementation headers are not
a separate header-only API.
Enable scanning on the consuming target and link only the layers it uses:

```cmake
add_executable(my_service main.cpp)
set_property(TARGET my_service PROPERTY CXX_SCAN_FOR_MODULES ON)
target_link_libraries(my_service PRIVATE opensf::runtime_module opensf::net_module)
```

```cpp
import std;
import opensf.runtime;
import opensf.net;
```

| CMake target | Import | API |
| --- | --- | --- |
| `opensf::com_module` | `opensf.com` | COM ownership, implementation and HRESULT helpers |
| `opensf::fabrictypes_module` | `opensf.fabrictypes` | Public `FabricTypes.h` types, enumerators and constants |
| `opensf::fabrictypes_internal_module` | `opensf.fabrictypes.internal` | `FabricTypes_.h` declarations and the public SDK module |
| `opensf::stdexec_module` | `opensf.stdexec` | Sender concepts, algorithms, cancellation, `exec::task` and schedulers |
| `opensf::asio_module` | `opensf.asio` | IPv4 parsing and formatting, TCP and UDP sockets and endpoints, buffers, async reads and writes, timers and experimental channels |
| `opensf::cli11_module` | `opensf.cli11` | CLI11 command-line parsing for Linux tools and tests |
| `opensf::async_module` | `opensf.async` | COM Begin/End adapters, re-exporting COM and stdexec |
| `opensf::client_module` | `opensf.client` | Fabric client and node lists, re-exporting async |
| `opensf::runtime_module` | `opensf.runtime` | Runtime, service adapters and key-value store, re-exporting async |
| `opensf::net_tcp_module` | `opensf.net.tcp` | TCP listener and socket ownership, asynchronous accept, connect, scatter/gather I/O and half-close |
| `opensf::net_module` | `opensf.net` | Asio thread pool and `use_sender`, re-exporting the TCP backend, Asio and stdexec |

[`opensf.asio`](../../opensf/modules/asio.cppm) and
[`opensf.stdexec`](../../opensf/modules/stdexec.cppm) expose the parts of
standalone Asio and NVIDIA stdexec used by OpenSF, not the full libraries.
Use these imports **instead of** including the corresponding OpenSF, Asio,
`stdexec/` or `exec/` headers in the same translation unit.

For Linux command-line tools, link `opensf::cli11_module` and use
`import opensf.cli11;` instead of including `CLI/CLI.hpp`. The
[module](../../opensf/modules/cli11.cppm) exposes the CLI11 names used by
[sfctl](../../opensf/cli/main.cpp) and the [FabricClient tests](../../opensf/tests/common/FabricClient.Test.cpp).
Use `app.parse` and catch `CLI::ParseError` directly; macros are not exported.

[`opensf.fabrictypes`](../../opensf/modules/fabrictypes.cppm) re-exports the
generated SDK declarations directly. Named modules do not export macros,
so [FabricTypes.cmake](../../opensf/cmake/FabricTypes.cmake) converts the
object-like `FABRIC_` macros to `constexpr` values. This preserves the
types used by header-based callers without importing PAL macros. Use
`opensf.fabrictypes.internal` only for code that needs the internal SDK.
See [EchoService](../../opensf/samples/EchoService/main.cpp) for a complete example.

## Author COM objects with C++23 modules

The [OpenSF COM helpers](../../opensf/modules/com.cppm)
use SF's `IUnknown` ABI and Clang's `__uuidof` support. Link
`opensf::com_module` and, for this example, `opensf::fabriccommon_module`.
The helpers themselves do not require
linking SF Common, Boost, WIL or WinRT. Link the relevant Fabric library when
calling its APIs.

```cpp
#include <Unknwn.h>

import opensf.com;
import opensf.fabriccommon;

struct Greeting final : opensf::implements<IFabricStringResult>
{
    LPCWSTR STDMETHODCALLTYPE get_String() override { return L"Hello"; }
};

auto greeting = opensf::make<Greeting>();  // com_ptr<IFabricStringResult>
auto identity = greeting.as<IUnknown>();
```

- `implements<I, J, ...>` supplies `QueryInterface`, `AddRef` and `Release`.
  List the interfaces, not the implementation class. `IUnknown` is implicit
  and has the same identity through every interface. List older versions
  explicitly to make their IIDs queryable, e.g.
  `implements<IFabricStoreEventHandler2, IFabricStoreEventHandler>`.
- `make<T>(args...)` returns the first interface. `make_self<T>(args...)`
  returns a `com_ptr<T>` for access to implementation-specific members.
- `com_ptr<T>` copies retain a reference and moves transfer it. `get()` borrows;
  `copy_from()` and `copy_to()` retain; `attach()` and `detach()` transfer
  ownership. `put()` and `put_void()` release the previous reference before
  returning an out parameter. Do not use them for in/out parameters.
- `as<I>()` and `check_hresult(hr)` throw `opensf::hresult_error` on failure;
  `code()` returns the original HRESULT. `try_as<I>()` returns an empty pointer
  on failure. For nonthrowing code, `ptr.query_to(result)` returns the HRESULT
  and clears `result` on failure. Do not let exceptions escape COM methods.

For service implementations without manual COM interfaces, see
[Author services with coroutines](#author-services-with-coroutines).
Run the focused tests with:

```sh
cmake --build --preset linux-dev --target OpenSF.Com.Test OpenSF.AsyncCom.Test OpenSF.AsyncContext.Test
ctest --preset linux-dev -R '^OpenSF\.(AsyncCom|AsyncContext|Com)\.Test$' --output-on-failure
```

## Adapt COM Begin/End operations to senders

Link `opensf::async_module` for [async_com](../../opensf/include/opensf/async_com.h)
and [NVIDIA stdexec](https://github.com/NVIDIA/stdexec). Link
`opensf::fabricclient_module` for the query interfaces. The COM helpers
alone do not depend on stdexec. For example, given a connected query client:

```cpp
import opensf.async;
import opensf.fabricclient;

auto get_nodes(opensf::com_ptr<IFabricQueryClient> client)
{
    using Nodes = opensf::com_ptr<IFabricGetNodeListResult>;
    return opensf::async_com<Nodes>(
        [client](auto callback, auto context)
        {
            FABRIC_NODE_QUERY_DESCRIPTION query{};
            return client->BeginGetNodeList(&query, 10000, callback, context);
        },
        [client](auto context, Nodes & nodes)
        {
            return client->EndGetNodeList(context, nodes.put());
        });
}
```

Use `auto nodes = co_await get_nodes(client);` inside an `exec::task`,
or `auto [nodes] = stdexec::sync_wait(get_nodes(client)).value();`
at a synchronous boundary. `sync_wait` returns an empty optional on stop.
The sender does not select a scheduler: continuations can run on an SF
worker, so avoid blocking them and transfer work explicitly when needed.

- `async_com<T...>(begin, end)` is lazy. Capture the client and any required
  input storage by value. End receives the completed context and a reference
  to each default-constructed output. Omit the type arguments for no outputs.
- Both callables return `HRESULT`. A failed Begin skips End. On completion
  the adapter calls End once, including for inline callbacks. Failures reach
  the receiver as `opensf::hresult_error`; exceptions from the callables
  propagate via `std::exception_ptr`.
- A stop before start skips Begin. An in-flight stop requests `Cancel` and
  still waits for completion. An accepted cancellation followed by `E_ABORT`
  signals stopped; other failures and successful results are preserved.
  Some operations, including transaction commit, ignore cancellation.
  Do not assume a cancelled or timed-out write can safely be retried.

## Author services with coroutines

Link `opensf::runtime_module` and implement an ordinary C++ class. The SDK supplies
the SF factory, service COM interfaces and Begin/End methods. For example:

```cpp
import std;
import opensf.runtime;

struct Worker
{
    exec::task<std::string> open(opensf::stateless_partition)
    {
        co_return "";  // A background worker has no published endpoint.
    }

    exec::task<void> close() { co_return; }
    void abort() noexcept {}
};

exec::task<opensf::runtime> start()
{
    auto runtime = co_await opensf::runtime::create();
    co_await runtime.register_stateless_service<Worker>(L"WorkerType");
    co_return runtime;
}
```

Keep the runtime alive for the lifetime of the host. The [Echo service](../../opensf/samples/EchoService/main.cpp)
uses `sync_wait` at the process startup boundary, not in SF Begin/End calls.
The [stateless contract](../../opensf/include/opensf/stateless_service.h)
returns a UTF-8 address from `open`. For a [stateful service](../../opensf/include/opensf/stateful_service.h),
use `register_stateful_service<T>` and the same `close` and `abort` methods,
but provide these two methods instead of stateless `open`:

```cpp
exec::task<opensf::replicator> open(opensf::open_mode, opensf::stateful_partition);
exec::task<std::string> change_role(opensf::replica_role);
```

The factory passes an owning `opensf::service_context` to the constructor
when supported, otherwise it default-constructs the service. The context
contains `partition_id`, instance or replica `id`, UTF-8 `service_name` and
`initialization_data`. To inject dependencies, pass a callable returning the
service by value as the second registration argument. The [Counter replica](../../opensf/samples/CounterService/main.cpp)
uses this to create a [key-value store](../../opensf/include/opensf/key_value_store.h)
and awaits the store's open, role change and close operations.

Lifecycle coroutines run on a shared two-thread application pool by default.
A third registration argument can supply a different stdexec scheduler;
its execution resource must outlive the services and pending operations.
`abort()` is synchronous and may race a suspended coroutine. Protect shared
state and check for shutdown before publishing a new listener.

For lower-level COM implementations, [begin_async and end_async](../../opensf/include/opensf/async_context.h)
adapt a callable returning a sender or `exec::task` to an SF async context.
`begin_async<T, Tag>(scheduler, start, callback, out, owner)` retains the
owner and callback and starts the operation without waiting. The matching
`end_async<T, Tag>(context, result, owner)` consumes the result once. A
callback may run inline and call End reentrantly. Cancel requests cooperative
stop; it does not discard work that ignores cancellation. Stopped maps to
`E_ABORT`, `hresult_error` preserves the HRESULT, allocation failure maps to
`E_OUTOFMEMORY` and other exceptions map to `E_FAIL`.

## Consume FabricRuntime operations

Link `opensf::runtime_module` for the [runtime senders](../../opensf/include/opensf/fabric_runtime.h)
and the native `FabricRuntime` shared library. For example, a service host can
create the runtime and register a factory in one coroutine:

```cpp
import std;
import opensf.fabricruntime;
import opensf.runtime;

exec::task<opensf::runtime> start(opensf::com_ptr<IFabricStatelessServiceFactory> factory)
{
    auto runtime = co_await opensf::runtime::create();
    co_await runtime.register_stateless_service_factory(L"EchoServiceType", std::move(factory));
    co_return runtime;
}
```

Keep the returned runtime alive until host shutdown. Registration senders copy the UTF-16 service
type name and retain the factory and runtime until completion. Stateful and
service group factories use `register_stateful_service_factory` and
`register_service_group_factory` respectively.

`opensf::runtime::get_activation_context()`, `get_node_context()` and
`get_code_package_activator()` return senders for the corresponding COM
interfaces. Availability depends on the SF host. Creation, registration and
context lookup use SF's configured timeouts by default (zero milliseconds).
Explicit durations must be nonnegative and less than `INFINITE`.

### Key-value store transactions

Import `opensf.runtime` for [store operations](../../opensf/include/opensf/key_value_store.h)
and `opensf::transaction`. The [Counter host](../../opensf/samples/CounterService/main.cpp)
creates a transaction per request. For example, to write a nonempty
`std::span<std::byte const>` named `bytes`:

```cpp
auto tx = store.create_transaction();
auto item = tx.try_get(L"Count");
if (item) { tx.update(L"Count", bytes, item->sequence_number()); }
else { tx.add(L"Count", bytes); }
auto sequence = co_await std::move(tx).commit();
```

`try_get` returns `std::nullopt` only for a missing key. Other failures throw
`opensf::hresult_error`. Each item owns the underlying result; keep it alive
while reading the zero-copy byte span from `item->value()`. Both `update`
and `remove` take the expected sequence number. `tx.get()` borrows the native
transaction for interoperability.

Moving the transaction into `commit()` creates a single-use sender that
returns the committed sequence number. The default commit
timeout is five seconds. An uncommitted transaction rolls back on destruction,
including when a commit sender is discarded before start. Once `BeginCommit`
succeeds, the wrapper waits for `EndCommit` and never attempts rollback or retry.

```sh
cmake --build --preset linux-dev --target OpenSF.Runtime.Test
ctest --preset linux-dev -R '^OpenSF\.Runtime\.Test$'
```

## Use standalone Asio with stdexec

Link `opensf::net_module` for standalone Asio and `STDEXEC::asioexec`. Use
`exec::asio::use_sender` as the completion token to await network I/O and
OpenSF COM senders in the same `exec::task`:

```cpp
import std;
import opensf.net;

exec::task<void> reply(asio::ip::tcp::socket socket, std::string message)
{
    co_await asio::async_write(socket, asio::buffer(message), exec::asio::use_sender);
}
```

Keep the buffer alive until the operation completes.

`opensf.net` re-exports `opensf.net.tcp`, `opensf.asio`, `opensf.stdexec` and
[the Asio adapters](../../opensf/modules/net/adapters.cppm). Keep the adapter
headers in their own module: Clang 22 on Windows can crash while writing the
module if it both includes those headers and imports the same stdexec templates.

For callback-based TCP without stdexec, link `opensf::net_tcp_module` and
`import opensf.net.tcp;`. `opensf::net::tcp_listener` and `tcp_socket` take
ownership of a move-only `opensf::os::socket_handle` on `assign`, even on
failure. Release a connected socket only after connect completes and before
starting data I/O. Keep the Asio context, buffer descriptors and payloads alive
through completion. A successful zero-byte read with nonempty buffers means
orderly EOF. Closing cancels pending transfers with `std::errc::operation_canceled`.

EchoService, CounterService
and the network test link `OpenSFTcpServer` and `import opensf.samples.tcpserver;`.
The [module interface](../../opensf/modules/samples/tcpserver.cppm) exposes
`OpenSF::TcpServer`. Its [implementation](../../opensf/samples/TcpServer.cpp)
starts tasks on a single Asio worker per listener. The server requests stop on that worker and
drains the accept loop and all sessions before destroying the scheduler.
Run the cancellation and shutdown tests without a cluster:

```sh
cmake --build --preset linux-dev --target OpenSF.Net.Test
ctest --preset linux-dev -R '^OpenSF\.Net\.Test$'
```

## Query nodes with the C++23 client

Link `opensf::client_module` for [fabric_client](../../opensf/include/opensf/fabric_client.h),
the async helpers and the native `FabricClient` shared library. The wrapper
provides the node query above as a lazy sender:

```cpp
import std;
import opensf.client;

exec::task<std::size_t> count_nodes(opensf::fabric_client client)
{
    auto nodes = co_await client.get_nodes();
    co_return nodes.size();
}

// At a synchronous boundary:
opensf::fabric_client client(L"127.0.0.1:19000");
auto [nodes] = stdexec::sync_wait(client.get_nodes(std::chrono::seconds(10))).value();
```

The sender retains the client even if the wrapper goes out of scope before
start. `get_nodes()` makes one request with a default timeout of 15 seconds.
Negative durations and values at or above SF's `INFINITE` sentinel fail
with `E_INVALIDARG` at start. The returned `opensf::node_list` is an owning,
read-only range of `FABRIC_NODE_QUERY_RESULT_ITEM`. Keep a copy of the list
alive while using item references or strings such as `node.NodeName`.

```sh
cmake --build --preset linux-dev --target OpenSF.FabricClient.Test
ctest --preset linux-dev -R '^OpenSF\.FabricClient\.Test$'

# Optional: also query a running local onebox using a sender and a coroutine.
out/build/linux-dev/test/OpenSF.FabricClient.Test --onebox
```

## Onebox end-to-end tests

Run the [three-node samples](../../opensf/tests/onebox/test_onebox.py),
[single-node SSC gateway](../../opensf/tests/onebox/test_onebox_ssc.py) and
[three-node SSC cluster](../../opensf/tests/onebox/test_onebox_ssc_cluster.py) suites
as a non-root user on Linux with Python 3.9+ and a configured `linux-dev`
build. All use the standard library's `unittest`. Run them sequentially:
they share `out/onebox` and loopback ports. None runs `FabricNode.Test`.

```sh
cmake --build --preset linux-dev --target FabricHost Fabric sfctl EchoService CounterService OpenSF.FabricClient.Test OpenSF.OneboxCertificates
python3 -m unittest discover -v -s opensf/tests/onebox -p 'test_onebox*.py'
```

The [shared fixture](../../opensf/tests/onebox/onebox_fixture.py) refuses
to reuse or clean an existing onebox, even a stopped one. The sample suite
needs loopback ports 19000-19008 free. It starts three nodes, uploads, provisions and creates both sample
applications, then checks:

- Live FabricClient node queries and TCP Echo replies, including binary data
  and a client half-close.
- A single counter increment and eight concurrent increments on a primary
  with two ready secondaries on distinct nodes.
- Persistence of a committed increment across a full onebox restart.

Each suite stops and cleans its cluster on completion or test failure.
Use `python3 opensf/tests/onebox/test_onebox.py -v -k counter_survives_restart`
to select the counter restart case. Set `OPENSF_BUILD_DIR` to use another build tree from
this checkout. The launcher and the individual live checks below honor
the same setting. Use those individual checks for an existing deployment.

## Run a local onebox

From the repository root, as a **non-root** user on a trusted Linux development
machine (Python 3.9+, Linux 5.3+ with pidfds and `/proc`):

```sh
cmake --build --preset linux-dev --target FabricHost Fabric
python3 opensf/onebox/onebox.py setup --nodes 3
python3 opensf/onebox/onebox.py start
python3 opensf/onebox/onebox.py status
python3 opensf/onebox/onebox.py restart
python3 opensf/onebox/onebox.py stop
```

Use `setup` without `--nodes` for a single node. The [launcher](../../opensf/onebox/onebox.py)
generates configuration in `out/onebox/`. It runs `FabricHost` in console mode
with `--skipfabricsetup`; the host supervises one or three `Fabric` processes
and handles activator IPC. No system install, managed deployer or Docker is
required. By default the cluster uses unauthenticated loopback TCP. Node 0 listens on
`127.0.0.1:19000`, with Federation and Lease on the next two ports. Each
additional node advances all three ports by three (gateways 19003 and 19006).

`start` waits up to 90 seconds for a new Failover Manager ready message and
all configured gateways. `status` checks processes and TCP connectivity, not
cluster health; it exits nonzero if a node is unavailable. Naming and management
may still be recovering. Check `console.log`, `FabricHost.trace` and each
`Node*/Fabric.trace` under `out/onebox/` if startup fails.

The nodes use separate data directories, sparse shared logs and one file-backed
`ImageStore/`. `stop` preserves these and the seed tickets. Use `start` again
to reuse them. To change the node count, stop the cluster and run
`python3 opensf/onebox/onebox.py clean` **only if you want to delete all onebox data**,
including the image store, then run `setup` again. This does not touch the
standalone node directories below.

**Only deploy trusted packages.** The launcher enables this Linux development
setting in both `FabricHost.cfg` and each `Node*/Fabric.cfg`:

```ini
[Hosting]
RunApplicationsAsCurrentUser = true
```

Application folder ACLs and process activation use the same non-root account
as the node and FabricHost. Packages have access to that user's files and
privileges; there is no user isolation. The setting defaults to `false` and
does not apply to root or when `RunAsPolicyEnabled` is enabled. Without it,
normal Linux hosting requires an application group or `sfuser` and the default
`sfappsuser` account. No accounts are created by the launcher. For an existing
onebox, stop it, add the setting to the existing `[Hosting]` sections in the
host and all node configurations, and start it again.

### Onebox with an SSC gateway

For a disposable end-to-end check, run these commands as a non-root user
with `out/onebox` absent and ports 19000-19002 free. KTL requires a Linux
runtime that permits `io_uring_setup`.

```sh
cmake --build --preset linux-dev --target FabricHost Fabric sfctl OpenSF.OneboxCertificates
python3 opensf/tests/onebox/test_onebox_ssc.py -v
```

The [certificate generator](../../opensf/tests/onebox/Certificates.cpp) only
generates disposable gateway, client and node identities. The [Python test](../../opensf/tests/onebox/test_onebox_ssc.py)
starts FabricHost and one Fabric process. It invokes `sfctl` once per
operation. A wrong gateway pin returns `ServerAuthenticationFailed`. An
unlisted client cannot read: the gateway closes TLS before sending a
Fabric authorization reply, so the client reports `GatewayNotReachable`.
Allowed reads bracket this failure. The user gets `E_ACCESSDENIED` on
create and the admin creates the name. After a full host restart the user
reads the persisted name but cannot delete it. The admin deletes it and
the user verifies its absence. No log parsing is needed.

To configure an existing set of development identities instead, use:

```sh
python3 opensf/onebox/onebox.py setup --ssc-gateway \
  "$GATEWAY_STORE" "$GATEWAY_PIN" "$USER_PIN" "$ADMIN_PIN"
python3 opensf/onebox/onebox.py start
```

Supply a private directory containing the gateway's combined unencrypted
PEM certificate and key, followed by three distinct 40-hex-digit SHA-1
thumbprints. Keep the client keys separate. The launcher stores only the
gateway directory path and pins in the node configuration, so keep the
directory available across restarts. To use `sfctl`, provide the client
identity directory, its thumbprint and the allowed gateway thumbprint together:

```sh
cli=out/build/linux-dev/bin/sfctl
OPENSF_FABRIC_CLIENT_USE_SSC_TLS=true "$cli" name exists fabric:/Example \
  --identity "$USER_STORE" --client-thumbprint "$USER_PIN" --gateway-thumbprint "$GATEWAY_PIN"
```

The [FabricClient factory](ssc.md#linux-fabricclient) reads the environment
variable at client creation. It selects the backend, not the role. The
gateway assigns the role from the authenticated certificate. Keep private
keys in the identity directory, not in arguments or environment variables.

This option is for a single node on a trusted development machine. It
secures only the client-facing gateway, not Federation, Lease, internal
IPC, the file image store or application endpoints. It does not install
certificates or change system trust. `clean` does not remove an external
credential directory.

### Three-node onebox with SSC Federation and Lease

Run the [cluster failover test](../../opensf/tests/onebox/test_onebox_ssc_cluster.py)
as a non-root user with `out/onebox` absent and ports 19000-19008 free:

```sh
cmake --build --preset linux-dev --target FabricHost Fabric sfctl OpenSF.OneboxCertificates
python3 opensf/tests/onebox/test_onebox_ssc_cluster.py -v
```

The test uses `sfctl` to find the Naming primary and two ready secondaries.
After the seed voters have lease and arbitration history, it pauses the
primary's Fabric process and waits for the surviving nodes to elect a new
primary. It reads a committed name and creates another before letting
FabricHost replace the failed process. It verifies both names through the
rejoined node's gateway and again after a full host restart.

To use your own development identities, pass one combined PEM directory
and SHA-1 thumbprint per node, in node order:

```sh
python3 opensf/onebox/onebox.py setup --nodes 3 --ssc-cluster \
  "$STORE0" "$PIN0" "$STORE1" "$PIN1" "$STORE2" "$PIN2"
python3 opensf/onebox/onebox.py start
```

Use three distinct 40-hex-digit pins and keep the identity directories
outside `out/onebox` and available across restarts. Each node selects its
own identity and admits the three explicit pins, with implicit peer trust
disabled. This sets cluster X.509 with `EncryptAndSign` and selects SSC for
[Federation](ssc.md#linux-federation) and [Lease](ssc.md#linux-lease).
Other cluster transports retain their existing backends. **The loopback
client gateways remain unauthenticated** in this mode. The single-node
`--ssc-gateway` test covers gateway authentication and roles separately.

### Query the onebox and upload a package

The [native OpenSF CLI](../../opensf/cli/) uses `libFabricClient.so`, not
the HTTP-based Microsoft `sfctl`. Run the build-tree binary explicitly:

```sh
cmake --build --preset linux-dev --target sfctl
cli=out/build/linux-dev/bin/sfctl
"$cli" node list
"$cli" cluster health
"$cli" app list
"$cli" app upload ./MyApp MyApp-v1
"$cli" app provision MyApp-v1
"$cli" app types
```

Use `sfctl --help` or `sfctl app create --help` for CLI11-generated usage.
The gateway defaults to `127.0.0.1:19000`; override it with `--gateway host:port`.
The X.509 options above apply to all client connections. Read-only queries allow
up to 15 seconds for service primaries to recover. `app list` reports
application instances, not uploaded packages or process readiness.

`name exists`, `name create` and `name delete` each take one Fabric URI.
They print JSON with an unsigned 32-bit `hresult` and, for successful
`exists`, a boolean `exists`. A missing name is a successful read:
`{"hresult":0,"exists":false}`. Exit status is 0 for success, 1 for
operation failure and 2 for CLI syntax errors. Diagnostics go to stderr.
Writes are not retried.

After onebox `setup`, `app upload` uses `CopyApplicationPackage` to copy
a directory containing `ApplicationManifest.xml` into the shared local
`out/onebox/ImageStore/` under a new, single-component name. The onebox
can be stopped. Symlinks and overwrites are rejected. Uploading does not
validate manifests, provision a type or start any services.

### Deploy and call the native TCP Echo sample

The [EchoService sample](../../opensf/samples/EchoService/) registers a
stateless factory with `libFabricRuntime.so`. Each instance listens on an
ephemeral loopback port using standalone Asio and publishes `127.0.0.1:port` to SF.
It echoes raw bytes, with no framing or HTTP. The package uses the build-tree
shared libraries and does not require `BUILD_TESTING`.

On a running onebox with a fresh store name:

```sh
cmake --build --preset linux-dev --target EchoService sfctl
cli=out/build/linux-dev/bin/sfctl
"$cli" app upload out/build/linux-dev/samples/EchoPackage TcpEcho-v1
"$cli" app provision TcpEcho-v1
"$cli" app create fabric:/Echo EchoApp 1.0
"$cli" service list fabric:/Echo
"$cli" service resolve fabric:/Echo/EchoService
partition=$("$cli" partition list fabric:/Echo/EchoService | awk 'NR == 2 {print $1}')
node=$("$cli" replica list "$partition" | awk 'NR == 2 {print $2}')
"$cli" code-package list "$node" fabric:/Echo
```

The sample has one partition and one instance. The code package query needs
the node name from `replica list` (for example `nodeid:2`). `service resolve`
uses the singleton partition key and prints one address without a header.
Activation is asynchronous. During replacement, the package may be active
while the partition is still `NotReady` and resolution returns the old
address. Wait for a `Ready` replica and resolve again, rather than retrying
application creation.

The [smoke test](../../opensf/tests/onebox/check_echo.py) queries this
deployment, matches its replica address and package PID to the local process,
and checks multiple TCP replies including a 128 KiB binary payload:

```sh
python3 opensf/tests/onebox/check_echo.py
"$cli" app delete fabric:/Echo
```

Deletion leaves the type and uploaded package available for reuse. The
`samples/EchoPackage` directory is distinct from the `test/EchoPackage`
fixture below, which uses a generic host rather than a TCP server.

### Deploy a persisted counter on three nodes

The [CounterService sample](../../opensf/samples/CounterService/) registers a
native stateful replica factory. It uses `libFabricRuntime.so`'s internal
`FabricCreateKeyValueStoreReplica_V2` entry point for the TStore-backed key-value
store and transactional replicator. It needs the build-tree runtime, not just
the public SDK headers. Each node keeps a sparse KTL log in the application's
work directory. The manifest requests one persisted singleton partition with
three replicas and a minimum of two.

Start a **three-node** onebox (use `setup --nodes 3` for a new one), then run:

```sh
cmake --build --preset linux-dev --target CounterService sfctl
cli=out/build/linux-dev/bin/sfctl
"$cli" app upload out/build/linux-dev/samples/CounterPackage Counter-v1
"$cli" app provision Counter-v1
"$cli" app create fabric:/Counter CounterApp 1.0
python3 opensf/tests/onebox/check_counter.py --expect 0 --increment
python3 opensf/onebox/onebox.py restart
python3 opensf/tests/onebox/check_counter.py --expect 1
```

The [live check](../../opensf/tests/onebox/check_counter.py) waits for one
ready primary and two ready active secondaries on distinct nodes. It checks
the resolved address against the primary and prints the partition, node and
code package PID. Only the primary listens. To check failover on a disposable
onebox, terminate just that sample process, then repeat the read-only check.
Confirm the primary moved to a former secondary and the value is unchanged.

Each TCP connection accepts one ASCII line, `GET\n` or `INCR\n`, and returns
the decimal value followed by a newline or an `ERROR` line. A new counter
reads as zero. A capacity-one Asio channel serializes transactions while
the TCP worker remains available for other I/O. Each increment awaits the
COM commit sender before replying. Commit ignores cancellation, so shutdown
waits for `EndCommit` rather than rolling back an already-started commit.

The live check is read-only by default. `--increment` commits once and checks
the result on a separate connection. Alternatively, `--concurrent-increments`
issues eight writes and verifies consecutive replies and the final value.
Neither mode retries writes. If an increment times out or the
connection drops, read again **without** `--increment` to check the outcome.
Do not blindly retry the write.

To delete the sample and its state:

```sh
"$cli" app delete fabric:/Counter
"$cli" app unprovision CounterApp 1.0
"$cli" app remove-upload Counter-v1
```

### Application parameters and package cleanup

`app create` accepts optional `Name=Value` arguments after the version.
The native builder supports whole-value parameter references such as
`InstanceCount="[EchoInstanceCount]"` on stateless singleton default services
and service templates. Declare each parameter with a `DefaultValue` in the
application manifest. Counts must be positive integers or `-1` (one instance
per eligible node). Names are case-sensitive. Duplicate CLI arguments, unknown
names and invalid counts are rejected. The builder substitutes values in the
generated instance only, not in the registered manifest.

For example, after deleting the sample instance above, reuse its type on a
three-node onebox and override the default count of one:

```sh
"$cli" app remove-upload TcpEcho-v1
"$cli" app create fabric:/Echo EchoApp 1.0 EchoInstanceCount=2
partition=$("$cli" partition list fabric:/Echo/EchoService | awk 'NR == 2 {print $1}')
"$cli" replica list "$partition"  # wait for two Ready instances
python3 opensf/tests/onebox/check_echo.py
"$cli" app delete fabric:/Echo
"$cli" app unprovision EchoApp 1.0
"$cli" app types
```

- `app remove-upload` removes only the original uploaded directory. Wait for
  provisioning to succeed first. It also works with the onebox stopped.
- `app delete` removes an application instance, not the type or upload.
- `app unprovision` unregisters one version through Cluster Manager. It refuses
  versions still in use, retains artifacts shared with other registered versions,
  and removes the type directory after the last version. It does not remove
  uploads. Check `app types` before retrying a timed-out request.

### Provision a local application type

With the onebox running, `app provision` submits a synchronous request to
Cluster Manager. The [native ImageBuilder](../../opensf/imagebuilder/) uses
the SF manifest parsers and layout specifications. It checks the application
and service manifests, type references, package directories and packaged
`ExeHost` programs. It publishes versioned files under
`out/onebox/ImageStore/Store/<type>/` and Cluster Manager persists the type
and manifests in its replicated store. `Store` is reserved. New type versions
can reuse unchanged packages; changed content requires a new package version.
The original upload is retained.

For a runnable provisioning example, build the test fixture and use a fresh
onebox:

```sh
cmake --build --preset linux-dev --target EchoPackage Fabric FabricHost sfctl
python3 opensf/onebox/onebox.py setup
python3 opensf/onebox/onebox.py start
cli=out/build/linux-dev/bin/sfctl
"$cli" app upload out/build/linux-dev/test/EchoPackage Echo-v1
"$cli" app provision Echo-v1
python3 opensf/onebox/onebox.py restart
"$cli" app types   # OpenSfEchoApp  1.0
python3 opensf/onebox/onebox.py stop
```

If provisioning times out, check `app types` before resubmitting. The CLI
retries readiness reads, not the write. This is a subset of the managed
ImageBuilder: only unpacked local `file:` packages are supported, without
download, automatic package cleanup, containers, HTTP endpoints or DLL hosts.
Registration does not generate application instances, start services or
enable upgrades.

### Create a local application

With the onebox running and the fixture provisioned:

```sh
python3 opensf/onebox/onebox.py start
cli=out/build/linux-dev/bin/sfctl
"$cli" app create fabric:/Example OpenSfEchoApp 1.0
"$cli" app list
"$cli" service list fabric:/Example
"$cli" app delete fabric:/Example
```

The [OpenSF instance writer](../../opensf/imagebuilder/InstanceWriter.cpp)
generates the application instance, application package and service package
XML from the provisioned manifests. SF reads these files before publication
under `Store/<type>/apps/<id>/`. Deletion removes the instance, not its
provisioned type. Creation supports singleton default services and templates
with shared process activation. Stateless services support [instance count
parameters](#application-parameters-and-package-cleanup). Stateful services
use fixed positive replica counts (minimum no greater than target) and default
recovery timeouts. RunAs policies, certificates and upgrades are unsupported.
The fixture uses `FabricTypeHost`
to register the service type, not the standalone TCP echo test server.

**Creation is not a readiness check.** Cluster Manager can list the application
and its default service before Hosting starts a process. Before deleting the
example, use `ps -C FabricHost,Fabric,FabricTypeHost -o pid,ppid,euid,args`
to check that `FabricTypeHost` runs from the node's `Data/Applications/`
directory under the same UID. Look for `Hosting.ServiceTypeRegistered` and
`FM.BuildReplicaSuccess` for the example in `Node*/Fabric.trace`. Deletion
can leave the process running during the service package deactivation grace
period (60 seconds by default). If a write times out, check the application
and service lists before issuing another request.

## Run a single node

The [sample configuration](SingleNode.cfg) runs a development node on
loopback without FabricHost. From the repository root:

```sh
cmake --build --preset linux-dev --target Fabric
(
    set -e
    repo=$PWD
    work=$(mktemp -d "$repo/out/build/linux-dev/node.XXXXXXXX")
    echo "Node data and trace: $work"
    cd "$work"
    mkdir -p ImageStore
    unset FabricActivatorAddress
    export FabricDataRoot="$work" FabricLogRoot="$work"
    export FabricConfigFileName="$repo/docs/opensf/SingleNode.cfg"
    exec "$repo/out/build/linux-dev/bin/Fabric"
)
```

Wait for `Failover Manager is ready.` The in-process TCP gateway listens on
`127.0.0.1:19000`; Federation and Lease use ports 19001 and 19002. Naming,
Cluster Manager and Health Manager can take a few more seconds to recover.
The sample uses `nodeid:0` so health reports resolve to the same node ID
as the seed vote. Press Ctrl+C or send SIGTERM to close the node.

The working directory retains the data and `Fabric.trace`. To restart,
repeat the commands with `work` set to the printed directory instead of
creating a new one. Federation waits for the
previous seed ticket to expire (up to 30 seconds in this sample). Keep the
ticket and data files together. Allow at least 4 GiB of free disk space per
node; avoid a memory-backed `/tmp`. The sample has no authentication and is
for local development only.

The executable uses the production config loader and does not require
`BUILD_TESTING`. The sample uses one replica each for Failover Manager,
Naming and Cluster Manager. Health Manager opens with the Cluster Manager
primary. The native Cluster Manager supports queries, upgrade status and
local application-type provisioning without the managed ImageBuilder.
It rejects unsupported rollout requests before persisting them.
The single-node sample has no redundancy. Containers and HTTP endpoints
are not supported.
Explicit node versions still require a matching `ClusterVersion` file
beside the executable.

```sh
cmake --build --preset linux-dev --target FabricNode.Test
ctest --preset linux-dev -R '^FabricNode\.Test$'
```

`FabricNode.Test` uses a TCP client to query membership, application types
and node health, reject missing code, provision a type, read back its
application and service manifests, and create, look up and
delete a name. The restart case launches `Fabric` twice with the same
isolated data and ports and verifies the name written by the first process
from a new client after restart. Allow several minutes. This exercises clean
shutdown, not crash recovery. The invalid-log-size case intentionally logs
`STATUS_INVALID_PARAMETER` during KTL initialization. If linking the node and
its test host together exceeds available memory, [limit build parallelism](#build-parallelism).

## Three-node Naming failover

```sh
cmake --build --preset linux-dev --target FabricNode.Test
ctest --preset linux-dev -R '^FabricNode\.Failover\.Test$' -V
```

This suite starts three `Fabric` processes on loopback with separate data
directories, three seed votes and a two-of-three write quorum. It queries
the Naming partition to find the primary. One case stops that process with
SIGTERM; the other waits for lease arbitration history and then kills it
with SIGKILL. A client connected to a surviving node checks the original
name and writes a second name while the old primary is down.

After the old primary rejoins with its original data, the test checks both
names through its gateway. It also compares the primary's committed log
sequence number with the applied sequence numbers reported for each active
secondary before failover, with two nodes, and after recovery. `NodeDown`
events are expected. The test uses sparse KTL logs and removes its data
directories on completion. It does not simulate a machine power loss or a
network partition.

## Naming quorum loss and cold recovery

```sh
cmake --build --preset linux-dev --target FabricNode.Test
ctest --preset linux-dev -R '^FabricNode\.Quorum\.Test$' -V
```

After both secondaries catch up, each case kills them and submits one
create request through the primary's gateway while its lease is still
valid. The client must not receive success. Both cases check that the
primary's replication queue advances but its committed sequence number
does not. A timeout alone would not establish the outcome of a write.

Both cases then kill the primary and recover from the original data and
vote tickets without resending the timed-out request:

- `NamingQuorumLoss` restarts all three nodes. The isolated write can
  still commit after quorum returns, so two clients check the outcome.
- `NamingQuorumLossWithoutPrimary` restarts only the former secondaries.
  They must recover the previously committed name and replicate a new
  write before the old primary rejoins. Neither could have received the
  isolated write, so it must remain absent even after the old primary
  catches up.

During recovery, Failover Manager can learn of a secondary restart before
the old primary's `NodeDown` notification arrives. If that primary instance
is missing from the local Federation neighborhood, FM defers removing the
secondary instead of shrinking the replica set around a stale primary.
Federation still determines node failure, and quorum requirements do not
change.

## Header dependencies

Native libraries, service hosts, DLL entry points and tests build without
precompiled headers or `stdafx.h`. The Communication public headers
compile independently without loading tracing or configuration. The
management implementation includes the prerequisite health policy and
replication headers before the legacy `ManagementConfig.h` instead of loading
all of ServiceModel. Include the matching header first
in each implementation file. Headers should compile on their own; forward
declare types used only by pointer or reference, and keep implementation
dependencies in the source files that need them.

Use [AsyncOperationFwd.h](../../src/prod/src/Common/AsyncOperationFwd.h)
for async declarations and [FabricSerialization.h](../../src/prod/src/Common/FabricSerialization.h)
for `FABRIC_FIELDS_*` wire types. Keep formatting implementations in `.cpp`
files so data-only headers do not pull in tracing and configuration.
`Common/CommonCore.h` is also a legacy umbrella, not a substitute for
`Common/Common.h`. Keep focused dependencies in the component that uses them.

## Presets and test configuration

The Windows and Linux presets initialize the pinned [SSC submodule](../../third_party/ssc)
if missing and build it with OpenSF. SSC uses Windows CNG or system OpenSSL 3
on Linux. Link `ssc::x509` for headers or `ssc::x509_modules` for module imports.
OpenSF enables the matching native TLS binding for
[credential acquisition](ssc.md#credential-acquisition-and-publication).
SSC's own tests remain opt-in. See the
[SSC guide](ssc.md) for read-only discovery, selection and
[explicit identity loading](ssc.md#identity-loading).
The [transport implementation plan](ssc.md#transport-implementation-plan)
keeps Asio TCP and Fabric framing. Reusable credentials, per-connection TLS
and [Fabric thumbprint admission](ssc.md#fabric-thumbprint-admission) are
independent modules. Linux TCP supports [explicit SSC opt-in](ssc.md#live-integration-checks)
for mutual authentication by leaf pin, [trusted name and issuer](ssc.md#fabric-name-and-issuer-admission)
or [implicit peer trust](ssc.md#linux-implicit-peer-trust). Non-peer listeners
can enforce [certificate client roles](ssc.md#linux-certificate-client-roles).
The default backend is unchanged.

With `BUILD_TESTING`, Windows and Linux tests import
[`opensf.tests.certificates`](../../opensf/modules/tests/certificates.cppm)
for SDK-free temporary stores, certificate issuance and key files. The Linux
TCP and gateway suites import
[`opensf.tests.transport.certificates`](../../opensf/modules/tests/transport/certificates.cppm)
instead. It re-exports the portable fixtures and builds `SecuritySettings`
using `opensf.servicemodel.security`, without importing Common components
into header-based callers.

`linux-dev` and `linux-release` use the pinned `third_party/vcpkg` submodule
by default. CMake initializes it if missing, bootstraps vcpkg and installs
[vcpkg.json](../../vcpkg.json) into the build directory. The first configure
requires network access unless the submodule, tools and packages are cached.
The [OpenSF triplet](../../opensf/vcpkg/triplets/x64-linux-opensf.cmake)
builds target packages with Clang, libc++ and two-byte `wchar_t`.
On both platforms the [stdexec overlay](../../opensf/vcpkg/ports/stdexec) adds `standalone-asio`
instead of the registry port's Boost.Asio feature. It uses vcpkg's `asio`
package and backports the [standalone error-code fix](https://github.com/NVIDIA/stdexec/commit/1805010cc075c8ac360e0c19b8d00709e0e8dea6).
It also applies stdexec's [Clang pack-indexing workaround](https://github.com/llvm/llvm-project/issues/214780)
to headers included by OpenSF modules, not just stdexec's own module.
Linux builds use vcpkg's CLI11 for `sfctl` even with `BUILD_TESTING=OFF`.
The `tests` feature adds `bext-ut` for test executables.

`opensf.guid` uses the header-only `stduuid` port.
OpenSSL, zlib, libssh2, libxml2, ICU and LTTng come from the
system packages listed above. The manifest builds libzip without its optional
compression and encryption backends. Empty overlays for
[OpenSSL](../../opensf/vcpkg/ports/openssl) and [zlib](../../opensf/vcpkg/linux-ports/zlib)
prevent transitive vcpkg dependencies from building another copy. The native
CMake build selects the zlib overlay only for `x64-linux-opensf`. CMake checks
that the resolved OpenSSL headers and libraries come from the system include
and library directories under `/usr`.

When upgrading an existing build directory, run `cmake --fresh --preset linux-dev`
once (or substitute your preset) to refresh the cached toolchain and triplet.
This keeps the Ninja object files. `linux-release-vcpkg` remains a compatibility
alias with its own build directory.

The release preset writes the static libraries to
`out/build/linux-release/lib/`. Use `cmake --build --preset linux-release --target ktlcore`
to build only the core library. The native tests compile the original Linux
Common, ServiceModel, Transport, Lease, Federation, Client, ImageModel,
ImageStore, Naming, FM, RA, LoadBalancing, Replication, ServiceGroup and TcpServiceCommunication
test source lists. Each executable using the SF test host reads its own
`.exe.cfg` file next to the binary instead
of loading cluster configuration. `ServiceModel.Test` reads XML and JSON
fixtures staged in its CTest working directory. `Lease.Test` uses localhost
ports 20018 and 20019 and takes about 65 seconds per address family because
it waits for lease renewals and duration changes. Its `LeaseWire` cases
also check unaligned endpoint and identifier records and truncated lists.
The [SSC Lease](ssc.md#linux-lease) case uses two additional SF test ports
to check listener reuse and expiration when renewals stop.

CTest runs the local functional cases by default. Allow several minutes for
the queue, timeout and lease tests. Common, Transport and TcpServiceCommunication use separate test
certificate directories under their CTest working directories. The following
cases are built but excluded from the default run:

- Common: Bique and LRU benchmarks, timer scale tests and the two certificate
  installation tests that write to the user's CoreFX store.
- Transport: dual and wildcard/hostname listeners, TCP drain and connection
  throttle stress tests. The original manual cross-platform and CA-signed
  certificate suites are also opt-in.
- ImageStore: `TestParallelUploads` and `TestParallelUploadsAndDownloads`
  create and copy multi-gigabyte files. The parallel archive download test
  runs by default.

The `manual` tag excludes these cases from default runs. Use
`--list-test-names-only` to list a suite's cases. To run one, pass its
full name from the corresponding working directory, for example:

```sh
(cd out/build/linux-release/src/prod/src/Common/test &&
    ../../../../../test/Common.Test TimerTests/ScaleTest)
```

KTL coverage remains selective. `Common.Test` runs `KtlProxyTestSuite` to
check callback completion and allocation alignment. The allocator header
in [AllocableObject.h](../../src/prod/src/Common/AllocableObject.h) must
preserve the alignment of the following object: optimized node startup
uses aligned stores when constructing the KTL logger's async operation.

## Client and image storage

The native address-vector client factory supports [per-client SSC TLS](ssc.md#linux-fabricclient)
on Linux. Set X.509 credentials before the first request. The default
factory behavior is unchanged when `OPENSF_FABRIC_CLIENT_USE_SSC_TLS` is unset.
The COM interfaces are unchanged.

Native `ClientServerTransport` (41 sources), `Client` (63 sources) and
`Client.Test` build without PCHs. The transport owns
[`opensf.client.protocol`](../../opensf/modules/client/protocol.cppm) for
client version and file-upload headers. Its `*MessageDeclarations.h` headers group
the concrete payloads needed by each family of inline message factories.
`objects_ClientServerTransport`, including its protocol module, has a
zero PAL-header limit. Include `Transport/ComponentImports.h` and import the
ServiceModel modules needed by the message family before its declarations.
`NamingTcpMessageImports.h` groups the naming imports. Callers without those
imports use `*MessageTypes.h` instead. The providers use
[explicit serialization prerequisites](../../opensf/modules/servicemodel/Serialization.h)
and eager parsing so clients can instantiate the message templates without
KTL headers. Keep file listing flags byte-sized and the file transfer
sentinel at `UINT32_MAX` even though sequence numbers are 64-bit.

The client owns [`opensf.client.config`](../../opensf/modules/client/config.cppm)
for client settings and constants. `FabricClientInternalSettings::GetSettings`
returns a snapshot without an error channel. It truncates fractional seconds
and clamps the result to `0` through `UINT32_MAX` without changing the live
timeouts. The auth-token buffer size stays `std::uint32_t` throughout.
Fault, chaos and orchestration results
import their ServiceModel modules directly.

Use `client/ConnectionTypes.h` for connection settings and transport types,
`client/CacheTypes.h` for cache entries, and `client/FabricClientTypes.h`
for the concrete client. Keep `client/client.h`, `client/Client.Internal.h`
and `ClientServerTransport.external.h` out of migrated sources.
`SfApiModules` provides `opensf.api.proxies`, `opensf.api.transactions`
and `opensf.api.communication` to the API wrappers and their tests.

The FabricClient DLL uses
[`opensf.fabricclient.callbacks`](../../opensf/modules/fabricclient/callbacks.cppm)
to instantiate `CreateRootedProxy` for optional notification and connection
handlers. [`opensf.fabricruntime.settings`](../../opensf/modules/fabricruntime/settings.cppm)
wraps ESE, key-value replica and shared-log settings results. These private
interfaces use eager template parsing without changing the KTL-dependent
entry points or exposing the legacy `WrapperFactory.h` dependency list.

Native `objects_ApiWrappers` scans for modules target-wide and has no PCH.
Only the `ComFabricClientFASResource.cpp` registration skips scanning.
The wrappers and `SfApiModules` parse templates eagerly, except for the two
`BatchJobQueue` consumers. `check_modules.py` rejects SDK compatibility
headers in both targets, including their module interfaces, and rejects
textual COM definitions in `opensf.common.com` importers.
The [client module](../../opensf/modules/api/client.cppm) isolates KTL-backed
repair and access-control declarations, notification filters and query map
transfer. This lets `ComFabricClient.cpp` use eager template parsing with
ServiceModel imports. Partition-resolution callback registration lives with
the [callback adapter](../../src/prod/src/api/wrappers/LocationChangeCallbackAdapter.cpp).

Clang can select the delayed `std::function` constructor from any imported
global fragment when compiling the client's completion lambdas. The affected
interfaces include [AsyncCallback.h](../../opensf/modules/common/AsyncCallback.h)
to parse that constructor in the provider. It is not a public callback API.

The [agent module](../../opensf/modules/api/agents.cppm) owns the shared
system-service proxy template, six concrete proxies and five agent wrappers.
Use `ComAgentTypes.h` for pointer declarations needed before the module
declaration. The module supplies the generated interfaces, IIDs and Common
COM helpers; keep the service SDK headers out of agents, proxies and factories.
The container activator agent
remains header-defined for its separate native entry point. `ApiWrappers.h`
preserves the previous `Common` namespace visibility for legacy PCH consumers
only; do not include it from migrated code.

Public client result wrappers use `ComClientResultTypes.h` to import the
generated interfaces and IIDs from `opensf.fabricclient`.
`ComInternalClientResultTypes.h` imports
[opensf.api.client](../../opensf/modules/api/client.cppm) for the client,
location callbacks and internal results. The provider shares the versioned
`ComFabricClient` declaration in `FabricClientDeclarations.h` with the DLL's
`FabricClientTypes.h` entry point and re-exports the public results. Both
paths retain the existing class IDs. The native image store client and progress
handler import `opensf.fabricimagestore.internal`.
The private
[conversion module](../../opensf/modules/api/conversion.cppm) owns the list
converter shared with the native image store client. Each result keeps its
public items and nested strings in its own scoped heap. Empty lists have
zero items and a null buffer.

The private [store module](../../opensf/modules/api/store.cppm) owns the
Store result wrappers, stateful and stateless service adapters, state
providers, data-loss handlers, copy,
item, metadata and notification enumerators, and backup and data-loss proxies.
Keep the versioned enumerator and replica IIDs private to its implementation
units. Only the existing COM interfaces cross the callback boundary.
The [proxy helpers](../../opensf/modules/api/proxies.cppm)
retain the COM reference and return a rooted native interface. Where a
native wrapper can round-trip, check its class ID before creating a proxy.

The [transaction module](../../opensf/modules/api/transactions.cppm) uses
only the public runtime header and keeps the concrete wrappers private.
`check_modules.py` rejects generated runtime, RPC, Windows and SAL headers
in consumers and implementation units of both modules. The replica and
[transaction regression](../../opensf/tests/common/ComTransaction.Test.cpp)
use the same factory and unwrapping operations. `Cancel` on a pending commit
does not cancel replication or roll back the transaction; callers must still
call `EndCommit`. The native module check rejects both API umbrellas in
migrated sources.

`Client.Test` checks COM lifetime, settings updates and file-backed upload and
delete. It also checks paged list ownership, progress callbacks after release
of the original handler, and secondary enumerators retained past the callback.
`ImageModel.Test` checks deployment and package paths. `ImageStore.Test`
uses local directories and staged manifests to exercise copying, caching,
archive downloads and `.sfpkg` creation and expansion. These tests do not
require a cluster or an Azure account.

```sh
cmake --build --preset linux-release --target Client.Test OpenSF.ComTransaction.Test ImageModel.Test ImageStore.Test
ctest --preset linux-release -R '^(Client|OpenSF\.ComTransaction|ImageModel|ImageStore)\.Test$'
```

## Naming

Native `StoreService` and `EntreeService` build all 46 and 84 production
sources, respectively, without a PCH.
`objects_NamingCommon` compiles the eight sources shared with `EntreeService`
once and supplies the same objects to both archives. It owns
`opensf.naming.config` for naming constants and replication settings.
`objects_StoreService` owns the other 38 sources and `opensf.naming.hierarchy`
for name records, pending parents and property keys.

`objects_EntreeService` owns the other 76 gateway sources and
`opensf.naming.broadcast` for broadcast request entries and vectors.
`GatewayTypes.h` and the gateway request handlers do not need `FabricClient.h`.
`NamingPointers.h` forward-declares the resolution change handler. Keep the
generated client definitions in adapters that use the COM interfaces.
For nested gateway handlers, import
[`opensf.naming.gateway`](../../opensf/modules/naming/gateway.cppm) before
including the individual operation header. It supplies the request bases,
message bodies and service admin client. Keep `Naming/GatewayRequestTypes.h`
for dispatch and handlers that need concrete resolver or routing templates.
Use `Naming/GatewayProxyTypes.h` for the client-facing proxy. For action comparisons
without the management request factories, use
`client/ClientServerTransport/GatewayActions.h`. Its references bind to the
existing transport action strings; add new bindings in `GatewayActions.inc`.

Use `Naming/NamingStoreTypes.h` for store transactions and write helpers,
`Naming/StoreRequestTypes.h` for nested request handlers, and
`Naming/MessageTypes.h` for the naming protocol. The inline TCP factories
need the concrete payloads in `client/ClientServerTransport/NamingTcpMessageTypes.h`.
Keep `Naming/naming.h`, `Naming/namingmessages.h` and
`ClientServerTransport.external.h` out of module consumers.

All 13 `Naming.Test` sources build without a PCH. `NamingTestTypes.h` shares
the client and gateway dependencies of the loopback fixtures. The suite
exercises the client, gateway proxy and naming service over
loopback, using the original test router, store and failover manager. It covers
partition resolution, caching, property requests, service groups and
notifications. Allow about five minutes. CTest serializes this suite with
other tests using the SF test port range.

```sh
cmake --build --preset linux-release --target Communication Naming.Test
ctest --preset linux-release -R '^Naming\.Test$'
```

`FabricGateway` is a static library. `FabricGateway.Test` uses Naming's
in-process gateway manager and a real loopback IPC channel. It checks the
TCP ping reply against the node instance, Unicode name and listener address,
then forwards a `NameExists` request to a test IPC handler and verifies the
error returned to the client. The [SSC gateway case](ssc.md#linux-fabricgateway)
uses an X.509 listener, exercises user and admin access over TCP and verifies
the backend after a live policy update. The native FabricClient case checks
gateway certificate rejection, recovery and client identity replacement
with SSC on both ends. These cases close the gateway and
IPC channel without starting FabricHost or a full FabricNode.

```sh
cmake --build --preset linux-dev --target FabricGateway.Test
ctest --preset linux-dev -R '^FabricGateway\.Test$'
```

The native gateway rejects `IsEnabled=true` in either `[HttpGateway]` or
`[ApplicationGateway/Http]` with `NotImplemented` before connecting to Naming.
No HTTP gateway or HTTP transport implementation is linked. For in-process
activation, Naming uses `ActivateGatewayInproc=true` in `[FabricGateway]`.
The separate `FabricGateway` executable expects the node's gateway IPC
address as its first argument. The single-node sample still uses the
in-process gateway.

## Cluster and health management

Native `SystemServices`, `FileStoreService`, `ImageStore`, `ImageStore.Test`,
`RepairManager`, `NetworkInventoryManager`, `ResourceManager`,
`CentralSecretService` and `DnsService` scan for modules target-wide.
Keep `windows.h` out of `SystemServices`. Only the routing agent and
resolver implementations need Federation's lease ABI headers. The direct
messaging client uses `SystemServiceResolver.h` without the federation
implementation. Keep `DirectMessagingFailureBody` and `ErrorCodeDetails`
in `ServiceDirectMessagingAgentMessage.cpp`, not in `ServiceMessageTypes.h`.

Use `Management/Common/ServiceReplicaTypes.h` for stateful replicas and
`ServiceFactoryTypes.h` for the COM runtime and local client factory.
Keep factory dependencies out of record and request headers.

[`opensf.filestore.metadata`](../../opensf/modules/filestore/metadata.cppm)
exports copy and staging metadata. `FileShareTypes.h` contains file access
and SMB dependencies shared by the client and replica. Use `FileRecordTypes.h`
for stored records, `NativeReplicaTypes.h` for request handling and
`FileReplicaTypes.h` only for the COM factory and service host. File clients
do not need the Store transaction templates. Use `std::uint64_t` for folder
file counts from the nonrecursive listing loop through `StoreFolderInfo`;
the public API returns the count as a decimal string.
[`opensf.repair.records`](../../opensf/modules/repair/records.cppm) exports
node impact, its text writer, and repair history with the task-state flag
operators. [`opensf.dns.wire`](../../opensf/modules/dns/wire.cppm) exposes
DNS header serialization through forward-declared readers and writers.
[`opensf.dns.text`](../../opensf/modules/dns/text.cppm) uses ICU to convert
explicit-length UTF-16 and UTF-8 strings without using the host `wchar_t`
ABI. DNS name and label limits count encoded bytes. Windows retains DNSAPI
name validation through a CMake-selected source.
`OpenSF.DnsWire.Test` checks network byte order, unaligned fields, buffer
boundaries, IDN and UTF-8 questions, diagnostics and TXT records without
opening a socket. Each TXT chunk carries at most 255 octets, excluding
its length byte. The reader and writer use `std::byteswap` on little-endian hosts.
Keep KTL template definitions in the sources that operate on the buffers.

Use `std::uint16_t` for DNS IDs, flags, wire counts and SRV ports, and
`std::uint32_t` for IPv4 addresses, TTLs and buffer byte counts. Reject
record counts above `UINT16_MAX` before writing the header. The OPT record
advertises at most `UINT16_MAX` bytes even when the backing buffer is larger.

The parser and UDP code use typed socket errors without importing COM.
Keep Winsock and COM output pointers in their SDK types. The DNS resolver,
health reporting and `FabricDnsService` host use
`DnsComImports.h` to import `opensf.fabricclient.internal` and
`opensf.fabricruntime`. Resolution
needs `IInternalFabricServiceManagementClient2`; the runtime API is public.
Keep `DnsServiceTypes.h` on forward declarations so the network operations
do not import the COM module. UDP reads use `KtlSystem::InfiniteTime` to
disable the timer.

DNS listeners own `asio::ip::udp::socket` instances and share their manager's
`io_context`. The existing epoll loop borrows descriptors for nonblocking
I/O; no second event loop is needed. `OpenSF.DnsUdp.Test` exercises UDP
loopback, address byte order, read timeout and rebinding after close.

Native `Query`, `HealthManager` and `ClusterManager` build without PCHs.
Query's 27 sources use [`opensf.query.address`](../../opensf/modules/query/address.cppm)
for address parsing and generation. Use `query/HandlerTypes.h` for message
dispatch. Import [`opensf.query.specifications`](../../opensf/modules/query/specifications.cppm)
before including an individual list specification. The interface shares
the aggregate-health merge templates and the result wrappers they need.
Use `query/ResourceSpecificationTypes.h` for resource queries and
`ServiceModel/QueryMetadataResultHelper.h` for the query gateway. Keep the
full `ServiceModel/QueryResponseTypes.h` catalog in the result factory and
other callers that need all registrations.

The 74 HealthManager sources use
[`opensf.healthmanager.ids`](../../opensf/modules/healthmanager/ids.cppm)
for entity identifiers. Import
[`opensf.healthmanager.entities`](../../opensf/modules/healthmanager/entities.cppm)
in record, job and cache implementations. Cache factories also include
`HealthEntityCacheMacros.h`; structured event calls need
`Common/TraceEventWriter.h` for the delayed writer templates. The module
uses the existing `HealthRecordTypes.h` through `HealthCacheTypes.h` layers.

ClusterManager's 116 sources include the two native image builder files.
[`opensf.clustermanager.names`](../../opensf/modules/clustermanager/names.cppm)
provides typed names and constants. Use
[`opensf.clustermanager.rollout`](../../opensf/modules/clustermanager/rollout.cppm)
for persisted records and contexts, and
[`opensf.clustermanager.operations`](../../opensf/modules/clustermanager/operations.cppm)
for the rollout and provisioning operation bases. For a client request,
include `ClientRequestMacros.h`, import `std` and
[`opensf.clustermanager.requests`](../../opensf/modules/clustermanager/requests.cppm),
then include only the handler's own header. `ClusterRequestTypes.h` lists
all handlers for dispatch in `ClusterManagerReplica.cpp`. Keep that list
out of the module so editing one handler header does not rebuild its peers.
The native image builder uses `ManifestTypes.h`.

`ManagementSubsystem` builds without a PCH and includes
the configuration and load metrics needed to describe system services.
These definitions do not start the corresponding service agents, managed
services or container backends.

```sh
cmake --build --preset linux-dev --target ClusterManager.SingleNode.Test OpenSF.ManagementSubsystem.Test
ctest --preset linux-dev -R '^(ClusterManager\.SingleNode|OpenSF\.ManagementSubsystem)\.Test$'
```

The inherited suite covers service-name serialization, package reference counting,
temporary directory cleanup, health policies and upgrade API conversions.
`OpenSF.ManagementSubsystem.Test` checks the configured Cluster Manager service description and the
node health threshold. Seven inherited cases that launch the external
managed ImageBuilder are excluded from CTest. The native proxy continues to
reject unsupported external operations. The Linux `ImageBuilderProcesses`
cases exercise the external launch, abort, disable and timeout paths with
local child processes instead. `ProcessUtility` owns platform-specific launch
and termination; `ProcessWait` reaps children even after a timeout.
Despite the suite name, these tests do not boot a FabricNode.

## Service groups

`ServiceGroup.Public.h` imports `opensf.fabricruntime.internal` directly
and uses `Common/ComBaseImports.h` for COM ownership and interface lists.
The runtime module needs neither FabricClient nor KTL.
`ServiceGroup.InternalPublic.h` provides the factory declaration and class IDs.

`ServiceGroup` uses `Common/TraceEventWriter.h` for the structured event
sources and direct counter headers for performance registrations.
Use `std::uint32_t` for internal load values and reject sums that exceed
`UINT32_MAX`. An outgoing operation needs one extra buffer for group
metadata, so check the count before adding that buffer.
`ServiceGroup.Test` runs both inherited suites: factory
registration, stateful and stateless member creation, and replicator settings.
The standalone test supplies a loopback node context to check the address
generated for an internal TCP endpoint. Production uses the real
`FabricGetNodeContext` entry point from `FabricRuntime`.

```sh
cmake --build --preset linux-dev --target ServiceGroup.Test
ctest --preset linux-dev -R '^ServiceGroup\.Test$'
```

## Testability

`Testability.Test` opens a loopback Federation node and submits asynchronous
queries to the real Testability subsystem. It checks failed startup without
the transport settings file, then creates the file as FabricNode normally
does and verifies add, list and remove operations in an isolated working
directory. It also checks that Linux lease behavior commands return
`NotImplemented` rather than reporting success without applying a rule.
The test does not start Hosting or restart deployed packages.

```sh
cmake --build --preset linux-dev --target Testability.Test
ctest --preset linux-dev -R '^Testability\.Test$'
```

## Process hosting

`Hosting2` builds the node-side hosting library, the Linux process activator
and the daemon-side activation managers used by `FabricHost`. It uses system
libcgroup for process resource governance. The native build excludes containers,
CRI, Docker and HTTP. It needs neither gRPC, protobuf nor cpprestsdk.
Shared manifest types and activator IPC messages are retained. Container
activation and HTTP(S) endpoint setup return `NotImplemented`.

`FabricHost` requires `[Hosting] DisableContainers=true` and
`LocalNatIpProviderEnabled=false` (the default). It includes hosted service
configuration updates, activator client registration and process lifecycle
requests over IPC. The [onebox](#run-a-local-onebox) uses the daemon to start
and stop nodes. The build does not provide `FabricSetup`, system application
packages or automatic application deployment. The standalone single-node
instructions run `Fabric` directly.

```sh
cmake --build --preset linux-dev --target Hosting2.Test
ctest --preset linux-dev -R '^Hosting2\.Test$'
```

`Hosting2.Test` launches a child process and checks graceful and forced
shutdown, exit callbacks and environment handling. A second monitor checks
that the requestor callback receives the child's PID, requestor name and
64-bit node instance ID without starting the activation daemon. Both
shutdown paths reset the hosted service's consecutive exit failures without
clearing its total failure count. The test also stages the original
code package fixtures to test activation errors, logical directories, package
lifetime after releasing the activation context, and X.509 settings via
`FabricLoadSecurityCredentials`. The network tests cover flat network XML,
address conversion, NAT JSON and reservation conflicts in memory, without
enabling container networking. `SecurityUserFactory` exercises both account
factory overloads without creating OS accounts. `EndpointReservationLifecycle`
checks port exhaustion, reuse and shared ACL ownership without binding sockets
or applying system ACLs. These tests need no root
privileges and do not configure cgroups. The inherited Hosting tests
requiring the FabricHost activation daemon are not enabled.

The static and shared runtime targets reuse the same entry points and link
the reliable collection API tables, including the concurrent queue factory.
The native `Hosting2` library and tests build without a PCH. Module scanning
is enabled target-wide. The module boundary
check covers these sources along with the DNS and ResourceMonitor
configuration targets. The activator client and process activation manager
share [process activation messages](../../src/prod/src/Hosting2/ProcessActivationMessages.h)
directly, with the serializers supplied by the shared interfaces.
Hosting queries and the ServiceModel query factory
use the same [result specializations](../../src/prod/src/ServiceModel/HostingQueryResultHelpers.h)
for deployed resources and cleanup requests.

The FabricHost activation, restart and trace session managers share
[`opensf.hosting.config`](../../opensf/modules/hosting/config.cppm) with
`ActivatorRequestor`, `ApplicationService` and the hosted service lifecycle.
The provider exposes the hosted service and restart IPC messages.
Process IDs and exit codes use `std::uint32_t` across activation callbacks, with
`pid_t` at the Linux wait boundary. The process module
keeps the Win32 and NT status values for Ctrl+C distinct.
`HostedServiceActivationManager` traces both as expected terminations,
but only zero and explicit
process deactivation count as successful exits in `HostedService::RunStats`.

[`opensf.hosting.subsystem`](../../opensf/modules/hosting/subsystem.cppm)
shares the application and service maps, settings helper, activator client
and package declarations across hosting managers. The application manager
and the application and service-package state machines import their upgrade
specifications and deployment query results from the same module. The
versioned application and service package also use it for Onebox account
selection, file access masks and well-known SID types. `ParseDebugEnvironment`
passes the manifest string's character buffer to the environment parser
with an extra null terminator for the final empty entry. Code packages
and their instances keep process exit codes and continuous failure counts
as `std::uint32_t` through the termination callbacks and health updates. The
activator uses the same width for retry limits, including the maximum
value used after upgrades. The deactivator's usage counts remain signed.

`OperationStatusMap` keeps its trace methods out of line so callers need
no trace descriptor headers. Its trace copies both unsigned 32-bit failure
counts into the formatted status string. Certificate and principal request implementations use
[`opensf.hosting.activation`](../../opensf/modules/hosting/activation.cppm)
without pulling in the subsystem.

### Run a native stateless service

```sh
cmake --build --preset linux-dev --target FabricNode.Test
ctest --preset linux-dev -R '^FabricNode\.Hosting\.Test$' -V
```

The test launches `Fabric` and a separate [C++ service host](../../opensf/tests/hosting/StatelessTestHost.cpp).
Both read the same loopback `RuntimeServiceAddress` from their respective
`[FabricNode]` settings. The host calls `FabricCreateRuntime` and
`RegisterStatelessServiceFactory` over runtime IPC. On Linux, monitoring
the other process requires `pidfd_open` (Linux 5.3 or newer). A process
descriptor reports exit but not a non-child's exit status; ordinary child
waits still use `waitpid`.

The client creates `fabric:/OpenSfEcho` without an application name, so
Naming handles it as an ad hoc service. Fabric places one instance, calls
the registered factory and publishes the instance's dynamic TCP endpoint.
The test resolves that endpoint, verifies a request/reply, deletes the
service and checks that the host exits after the close callback. The test
starts the host itself; this does not deploy packages or provide automatic
process activation through FabricHost.

## Reliability

`Failover` combines the original Linux Failover Manager (FM), Reconfiguration
Agent (RA), shared failover and subsystem sources. The build also produces
`FailoverFM`, `FailoverCommon`, `LoadBalancingCommon`, `ResourceMonitorConfig`,
`Store.RepairPolicy`, `FabricUUID` and `InternalFabricUUID`. No new external
packages are needed.

All native targets under `Reliability` build without a precompiled header.
Failover, FM, RA and Replication use `opensf.common.com` for native COM
ownership. Their production and test targets are checked for transitive
SDK compatibility headers by `check_modules.py`.
`objects_Failover` scans the 14 subsystem and resolver sources. Import
`opensf.failover.notifications` for cached and matched service table
entries. `ResolverTypes.h` provides the resolver and federation contracts;
`ResolverCacheTypes.h` adds the concrete lookup table and notification
index. Use `SubsystemTypes.h` for subsystem wiring rather than
`Failover.stdafx.h`, `Failover.Internal.h` or `Failover.h`.

Native `objects_FailoverCommon` scans all implementations for modules and
uses no PCH. [opensf.failover.requests](../../opensf/modules/failover/requests.cppm)
shares FM identity, node-up package selection and retry declarations with
RA tests. It forward declares serialized values. Include
[FailoverUnitIdTypes.h](../../src/prod/src/ServiceModel/reliability/failover/FailoverUnitIdTypes.h)
when a test needs the complete partition identifier.

The [failover modules](../../opensf/modules/failover) separate
replicas, reconfiguration bodies, node and upgrade messages, configuration,
transport messages, events and operations. Keep wire types in the global
module fragment while FM and RA still include their declarations. Only
`opensf.failover.operations` owns the concrete `NodeUpOperation`; callers
use `NodeUpOperationFactory`. Event registration lives in
`ReliabilityEventSource.cpp` so the events interface needs only forward
declarations for model types. Do not include `Common.Stdafx.h` or
`Common.Internal.h` in module consumers.

Native `objects_FailoverFM` scans all sources without a PCH. The private
[FM interfaces](../../opensf/modules/failover/fm) separate partition state,
replica processing, caches, upgrades and diagnostics from the live manager.
Use [`opensf.failover.fm.operations`](../../opensf/modules/failover/fm/operations.cppm)
for operations that need the manager, service cache and commit queues
together. Keep individual operation headers outside the module.
Keep the five event constructors in `fm/EventSource.cpp` so
`opensf.failover.fm.events` can declare writers without pulling in their
payload implementations. For delayed queue or store templates that need
concrete definitions, use `QueueTypes.h`, `StoreTypes.h` or
`ReplicatedStoreTypes.h`. Use `DecisionToken.h` for PLB movement decisions
and `FailoverQueryResultHelpers.h` for FM query result specializations.

`FM.Test` also builds without a PCH. Only the `TestConstants.cpp` string
definition skips scanning. `TestTypes.h` provides the test helper and
`TestStoreTypes.h` adds the store fixture dependencies. The two client
mocks are compiled by both `FM.Test` and `Client.Test`; keep scanning on
and PCH injection off for both compilations. Do not include `stdafx.h`,
`fm.public.h` or `FM.Internal.h` in module consumers.

Native `objects_FailoverRA` and `RA.Test` also build without PCHs. Both
scan target-wide. Do not include `Ra.Stdafx.h`, `stdafx.h`, `ra.public.h`,
`RA.Internal.h` or `RATestHeaders.h` in these targets.

The [RA interfaces](../../opensf/modules/failover/ra) share scheduling,
retry, lifecycle, diagnostics and storage contracts with the tests. The
agent and proxy implementations have separate private interfaces. The
proxy COM operations and action compatibility table are private to their
module fragments. Only [opensf.failover.ra.contracts](../../opensf/modules/failover/ra/contracts.cppm)
imports `opensf.fabricruntime.internal` in `objects_FailoverRA`.
It owns the COM proxy and partition declarations and parses templates eagerly.
Keep KTL-dependent replica data and the nested async operations in
`opensf.failover.ra.com`, which re-exports the contracts. `ProxyTypes.h`
imports the contracts through `ComProxyTypes.h` without the async operations.
Use `ComProxyAsyncOperation` from `opensf.common.com` rather than including
its implementation header in the proxy module.

Keep event registration in `Infrastructure.EventSource.cpp`
and `ProxyEventSource.cpp`, and preserve the explicit state labels, especially
`FailoverUnitType`, which is persisted in the local failover unit map.

For tests, import `opensf.failover.ra.testing` for assertions, clocks and
update fixtures, or `opensf.failover.ra.scenarios` for message-driven
scenarios. The scenarios module instantiates representative message,
verification and entity templates before import. For tests needing concrete types from delayed
templates, use the corresponding `Test.Utility.ContextTypes.h` (agent
stubs), `Test.Utility.ReaderTypes.h` (state parsing) or
`Test.Utility.ScenarioTypes.h` (both, plus the scenario driver).
`RA.Test` must remain SDK-header-free, including its storage fixtures.
Keep `ProcessRunner` with the Windows-only performance tests. Entity lock
diagnostics and the test state reader need only `Common::ProcessInfo`.

Native `objects_LoadBalancingCommon` scans all seven sources without a PCH.
Use `opensf.loadbalancing.config` for PLB settings and constants, and
`opensf.loadbalancing.loads` for replica descriptions, metrics and load
reports. Keep the existing serialization declarations in their headers;
do not include `common/Public.h` or `PlacementAndLoadBalancingPublic.h`
in module consumers.

Native `objects_LoadBalancing` scans all production sources without a PCH. Its
private `opensf.loadbalancing.counters` interface supplies accumulators,
time types and windowed counters. `opensf.loadbalancing.metrics` supplies
load entries, dynamic bit sets and service and balancing metrics. Import
`opensf.loadbalancing.descriptions` for `WritePLBDump` and upgrade-domain
formatting rather than including `PlacementAndLoadBalancing.h` just to
trace a description.

Placement maps import `opensf.loadbalancing.entries` for movements, entries
and load maps. `PlacementMapTypes.h` keeps the `LazyMap` template visible
at the point of use. The interface instantiates the tree and callback
operations needed by Clang's delayed template parsing. Use
`PlacementEntryTypes.h` for implementations that need the full entry
definitions.

`opensf.loadbalancing.constraints` exposes constraint and subspace classes
without the placement engine or its event source. `ConstraintTypes.h`
provides the concrete solution, node and violation types used by the
algorithms. The fault-domain and preferred-location algorithms also include
`FaultDomainConstraint.h` for the domain trees.

`opensf.loadbalancing.events` exposes the event writers without the placement
engine or concrete trace payloads. `PLBEventSource.cpp` registers all 141
events. Keep the task code, event IDs, levels, keywords and payload order
intact. `GetPLBTrace()` returns the existing process-wide PLB trace; use
the instance's trace for master and CRM-specific events. Only the health
reporting implementation needs `client/HealthReportingTypes.h`.

Native `LoadBalancing.Test` scans all 19 sources without a PCH. The load
balancing libraries, module providers and tests must remain SDK-header-free. Use
`TestUtility.h` for description builders and query helpers, `TestFM.h` for
the mock Failover Manager and `PLBConfigScope.h` for scoped PLB settings.
Import `opensf.failover.config` when a test adjusts failover settings.
The suite runs the original Linux placement and balancing tests in their
default configuration using the shared native test host. Allow about two
minutes for this suite in Debug; its CTest timeout is four minutes. `FM.Test` covers
configuration, throttling, rebuild, state transitions and service and failover
unit caches. `RA.Test` exercises reconfiguration, replica lifecycle, queries,
upgrades and in-memory storage with the original scenario harness. The
Windows-only ESENT store fixtures are not registered on Linux.
Both suites can start immediately on a fresh runner. RA retry intervals start
with the first actual attempt, and PLB node-change delays apply only after
a corresponding node event, not from the machine's boot time.
Native `objects_replication` scans all 74 sources without a PCH. Import
`opensf.replication.engine` for the replicator behind the asynchronous COM
operations, `opensf.replication.diagnostics` for state, replica information,
statistics and secondary trace records, and `opensf.replication.events` for
the queue and replicator event writers. `SenderTypes.h` imports the events
module before `ReliableOperationSender.h` so the sender's `Open` template
can resolve its trace calls in both the library and its tests.
Import `opensf.fabrictypes` for
`FABRIC_EPOCH`, replica roles and information, and sequence and instance IDs.
`opensf::invalid_sequence_number` is the SDK sentinel (`-1`), distinct from
Replication's `Constants::InvalidLSN` (`0`) and Failover's `Constants::UnknownLSN`
(`-2`). The two event source `.cpp` files
own their registrations. Keep `Common/RetailSerialization.h` in the
transport boundary for the existing epoch and operation metadata wire types.
Do not include `Replication.h`, `Replication.Public.h` or `stdafx.h` in
these consumers.

Use `Reliability/Replication/SettingsTypes.h` for native replicator
configuration and `HealthTypes.h` for monitoring. Neither needs the generated
runtime interfaces. `ReplicatorSettings.h` forward-declares the COM package
and result interfaces; keep their definitions at the COM boundary. The
settings, ACK sender, monitoring, counters, Store settings and related
health and trace tests are checked for transitive SDK headers and full COM
pointer definitions by `check_modules.py`.

`ReplicatorTypes.h` and `SenderTypes.h` import `opensf.replication.proxies`
for the state provider, partition and copy enumerator stored by value.
Keep `PrimaryTypes.h`, `SecondaryTypes.h`, `QueueTypes.h` and `TransportTypes.h`
independent of concrete COM operations. Import `opensf.replication.operations`
only in implementations that construct or access operations. Both modules
use `opensf.fabricruntime`, not `opensf.fabricruntime.internal`. The operations
module exposes `opensf::invalid_atomic_group_id` for operation metadata.

`RuntimeTypes.h` imports the public proxy interfaces and `OperationTypes.h`
adds the concrete operations. For the COM replicator, batch streams and async
contexts, `ComReplicatorTypes.h` adds
[opensf.replication.contracts](../../opensf/modules/replication/contracts.cppm).
Only this module in `SfReplicationModules` needs `opensf.fabricruntime.internal`.
The transactional replicator's COM adapters import the same IDL module
without depending on the replication engine's modules.
`check_modules.py` also checks `SfReplicationModules` for SDK compatibility
headers and limits internal contracts to the adapters and fixtures that
need them.
`NativeQueueTransport.Test.cpp` exercises queue reset, start-copy and ACK
messages without either runtime header or the operations module.

`CreateOperationData` accepts empty segments but rejects a combined size
above `UINT32_MAX` before allocation. Replication and Store check the buffer
count before returning it through the SDK's `ULONG*` in `GetData`.
Validate incoming replication operations and batches against the full
64-bit `MaxReplicationMessageSize`. Store's copy context and secondary pump
use `CollectOperationBuffers` to check that the total fits the serializer's
32-bit size before borrowing any buffers.

`Replication.Test` scans all 18 sources without a PCH. Use
`TestReplicatorTypes.h` for the COM factory and public API fixtures; the queue,
transport and replica tests use the corresponding production type headers.
The suite covers role changes,
operation queues, copy, replica management, COM settings, health reports and
TCP messaging on loopback. Allow about three minutes, including a 90-second
unreachable-replica test. Legacy `Store` tests are not yet included.

```sh
cmake --build --preset linux-release --target Failover FM.Test RA.Test LoadBalancing.Test Replication.Test
ctest --preset linux-release -R '^(FM|RA|LoadBalancing|Replication)\.Test$'
```

## Transactional storage

Native `Store.RepairPolicy` scans all three sources without a PCH. Use
`api/definitions/QueryClientTypes.h` for the query client declarations and
include only the result types the policy inspects.

Native `objects_store` scans all 77 sources without a PCH. Import
`opensf.store.config` for `StoreConfig` and store constants,
`opensf.store.diagnostics` for replica IDs and copy statistics, and
`opensf.store.records` for persisted store data, progress vectors, tombstones
and incremental backup metadata. The records interface includes
`Common/RetailSerialization.h` for the existing `FABRIC_EPOCH` wire format.
Use `Store/EnumerationTypes.h` for the key-value enumerator bases.

`opensf.store.lifecycle` supplies the replicated store's open, change-role,
data-loss and restore operations. Use `Store/ReplicatedStoreTypes.h` when
defining other nested operations, `Store/TransactionTypes.h` for transactions
and `Store/CopyTypes.h` for copy records. Import `opensf.store.events` for
the state machine and replication trace writers. `ReplicatedStoreEventSource.cpp`
owns all 31 registrations.

`Store/StoreInterfaceTypes.h` provides the local and replicated store contracts
without either concrete engine or the generated runtime headers. Use
`StoreDataTypes.h` for records and transactions. `KeyValueReplicaBaseTypes.h`
declares the settings used by reference or pointer; `KeyValueReplicaTypes.h`
also includes the concrete settings and imports `opensf.store.runtime` for
COM pointer members. Link `SfStoreRuntime` for these consumers. It exposes
only the four public runtime interfaces needed by these pointers.
For TStore adapters use `TSComponentTypes.h`
for KTL conversions, `TSSettingsTypes.h` for shared-log and replicator settings,
`TSStoreTypes.h` for enumeration and `TSTransactionTypes.h` for transactions.
These bundles work without SDK headers. `TSSettingsTypes.h` uses the
[shared-log configuration](../../src/prod/src/ServiceModel/data/txnreplicator/SharedLogConfigTypes.h)
without the KTL log container or the COM result wrapper. The wrapper belongs
in `opensf.servicemodel.replication`. `ClusterManager.SingleNode.Test` checks
the V2 settings round trip and rejects a missing shared log. Use `Common::SfStatus` for
NT status values, `Common::SfResult` for HRESULTs and `std::int64_t` for LSNs.
`TSReplicaTypes.h` adds the state provider and change handler interfaces;
`TSLocalStoreTypes.h` supplies the node logger and local store declarations.
Use `FabricAsyncContextBase.h` and `KUnknown.h` directly for the async
context interfaces. `KComAdapter.h` no longer pulls in `Common.h`, but
also declares the buffer and operation data adapters. Do not include
`data/tstore/stdafx.h` or `TransactionalReplicator.Public.h` in Store importers.

The native storage stack and its tests build without PCHs. The
[data modules](../../opensf/modules/data)
cover status conversion (`opensf.data.status`), logical log modes and flags
(`opensf.data.log`), epochs and backup versions (`opensf.data.versions`),
TStore indices and constants (`opensf.data.tstore`), and the Common
diagnostics, API monitoring and path operations used by storage.

`opensf_storage_objects` excludes SDK include directories and permits only
public SDK type modules. `opensf_storage_policy_objects` additionally permits
`opensf.fabrictypes.internal` for interfaces using `FABRIC_BACKUP_OPTION` and
`FABRIC_RESTORE_POLICY`. Neither permits COM modules or SDK headers.
`check_modules.py` checks compiler commands, module maps and Ninja dependencies
and lists the sources allowed in the SDK adapter targets. Keep new native
sources in a protected target rather than extending that list.

Use `data/utilities/BinaryTypes.h`, `CollectionTypes.h`, `FileTypes.h` or
`LockTypes.h` for the corresponding KTL utilities. Use `BinaryTypes.h` and
`OperationData.h` for native operation buffers. `OperationTypes.h` adds
collections, the native partition interface and `ComProxyOperationData`,
which copies public buffer records without calling COM. Use `ComOperationTypes.h`
only for the `IFabricOperationData` and `IFabricStatefulServicePartition` adapters.
For transactions, start
with `data/txnreplicator/common/TransactionCore.h`. `ProviderTypes.h` adds
state providers, streams and backup policies. `TransactionTypes.h` adds
native operation buffers and test hooks; `ReplicationTypes.h`
adds settings, monitoring and the logging interfaces. Keep allocation tags
local to their component: logical logging and the logging replicator use
different values for `LOGMANAGER_TAG`. Module imports do not provide macros.

`data.utilities` combines three object targets. `objects_data_utilities_native`
uses no SDK headers or modules. `objects_data_utilities_formatting` allows
public type modules for Common diagnostics but no SDK headers.
`objects_data_utilities` builds the COM operation buffers, partition adapter,
Common file adapter and HRESULT conversion implementation using modules.
`StorageFile::Delete` returns an error; `DeleteOrThrow` retains the throwing
behavior of `Common::File::Delete`. Keep the lock
exceptions `StatusConverter::ObjectClosed` and `StatusConverter::Timeout`
in the SF status domain; KTL timeout and closed statuses are not equivalent.
Use `opensf.data.paths` for storage path limits and file errors. Its private
`opensf.win32.records` and `opensf.win32.errors` dependencies appear in
consumer module maps, but storage core sources cannot import them directly.

`txnreplicator.common` builds completion tasks, lock and operation contexts,
recovery flags and state provider metadata without SDK headers or modules.
`objects_txnreplicator_common_transactions` uses only public SDK type modules
for transactions, atomic operations, state transitions and version records.
Use `StatusConverter` for SF transaction failures, not KTL equivalents.
`objects_txnreplicator_common` owns the COM callback bridge.
`objects_txnreplicator_settings` builds `SLInternalSettings` and
`TRInternalSettings` with the internal SDK type module and no SDK headers.
Keep generated runtime interfaces and COM wrappers out of
`data/txnreplicator/common/SettingsTypes.h`.
Monitoring and counter registration use public type modules;
`BackupInfo` uses the internal backup option. The settings getters read the
live configuration, while the conversion to configuration structs stays
in the settings implementation.

`data/txnreplicator/FactoryTypes.h` uses forward declarations for the factory
parameters. `ITransactionalReplicatorFactory.cpp` builds in the native core;
`ReplicatorTypes.h` and `Store/TSReplicaTypes.h` import
`opensf.fabricruntime.internal`
for the internal state provider, partition and replicator interfaces.
KComAdapter, the Store copy path and the secondary pump use only
`opensf.fabricruntime`. `KComAdapter.h` and `ComOperationTypes.h` select
the public module and `opensf.common.com` on native targets. Store, the
transactional replicator, KTL adapters and their tests are checked for
transitive SDK compatibility headers. Test fixtures that need
internal configuration interfaces import `opensf.fabricruntime.internal` separately.
Use `opensf::invalid_sequence_number` for the SDK sentinel, not the
replication engine's invalid LSN.
The factory's persisted-state parameter remains a byte to match the COM
override. Use `bool` for internal flags.

`BinaryReader` and `BinaryWriter` use `opensf.common.strings` for UTF-8
conversion. The length prefix counts bytes for UTF-8 and 16-bit code units
for UTF-16. Neither includes the terminator. `ReadByBytes` and `WriteInBytes`
encode the managed copy version and state-provider ID as little-endian
32-bit and 64-bit integers respectively. The `BufferOperations` cases in
`tstore.test` check the wire bytes, short reads, hash table reuse after a
clear and overlapping moves in aliased COM buffers.

The state manager builds `FactoryArguments` and `NamedOperationContext` in
`objects_statemanager_native` without SDK headers or modules. `MetadataTypes.h`
and `CheckpointTypes.h` use public type modules only. They cover metadata,
operation buffers, copy streams, checkpoint records and the async reader.
State provider IDs are signed 64-bit values. Native copy headers combine the
32-bit count and ID in one buffer; managed copy sends a 32-bit version and
the ID in separate buffers. `MetadataSnapshots` checks both formats.
`DispatchTypes.h` contains the state provider dispatcher, metadata manager
and lock contexts. Only manager implementations need `ManagerTypes.h` and
the replication interfaces. No state manager object includes SDK headers.

TStore collections, versioned items, checkpoints, copying and counter
registration build in `objects_TStoreCore` without SDK headers. The store
and queue providers instantiate the recovery templates separately.
`StoreTestTypes.h` adds mocks and native partition fixtures to `StoreTypes.h`
without SDK headers. Only COM tests need `ComTestPartitionTypes.h`.

Reliable Collections imports [opensf.data.runtime](../../opensf/modules/data/runtime.cppm)
through `RuntimeApiTypes.h`. Only the provider reads the original C API
headers, selecting the host GUID and UTF-16 types and preserving C linkage.
The API tables
need neither KTL nor COM. `RuntimeTypes.h` adds providers and callbacks;
`ComRuntimeTypes.h` adds the COM state provider factory, configuration
handler and replicator settings results. Only those adapters and replicator
creation import the generated runtime interfaces. The native providers and UTF-16
metadata codec do not include the C ABI. `ProviderMetadata` in `tstore.test`
checks compact metadata, managed type names and conversion to and from
the C ABI.

`OperationData` owns a vector of shared buffer references. Creating it from
a span or slice copies the references, not the payload. The replication
format still writes a 32-bit count (`MAXULONG` for null), followed by a
32-bit length per buffer. A zero-length segment has no payload buffer.

Lock compatibility and conversion are compile-time tables indexed by
granted mode first, requested mode second. Compatibility is directional:
an update can follow a shared grant, but not the reverse. Each hash entry
owns its granted and waiting vectors. Upgrades precede ordinary waiters,
with FIFO order in each group. TStore transactions track each prime lock
acquisition by value and drain repeated key locks by their grant count.

The two skip lists own fixed-height links and return search results by
value. Concurrent searches retain strong references to the nodes they
observe. Both lists use recursive node locks: an update predicate can read
the same node, and several levels can have the same predecessor. TStore
uses `std::atomic` for memory estimates. KTL no longer provides a Windows
registry wrapper or publishes Windows performance counters. The logger keeps
its own atomic byte totals for `QueryTelemetryStatistics` and tracks memory
limits and outstanding writes independently of any external provider.

The full Linux build includes `KtlLoggerUser`, `KtlLoggerShimUnify`,
`KtlLoggerNode`, `LogicalLog`, `LogRecordLib`, `LoggingReplicator`,
`statemanager`, `TransactionalReplicator` and `TStore`. The in-process logger
uses KTL's user-space I/O path regardless of `/dev/sfkxm`. Run the tests as a
regular user on a filesystem that supports direct I/O and sparse files (tested
on ext4). The tests use their own CTest working directories under the build tree.

The marshaled `KtlLoggerShimUDriver` and its test are retired; `CreateDriver`
remains a compatibility stub. Unify validates `ConfigureSharedLogContainerSettings`
for compatibility but does not store or apply driver-only overrides. It uses
the caller's path and container ID even for the default application shared
log. Path-based logs share one stream-open quota
gate without enumerating host volumes. Explicit disk IDs retain their own gates. Unify
tracks stream notifications directly without the driver or marshalling headers.
Threshold completion, cancellation and stream close compete to remove the
wait from the active list. Only the caller that removes it completes it.
On Windows, `:MBInfo` is a named stream that moves and disappears with its
container. On Linux it is a separate file that must be renamed before the
container is published and removed after the container is deleted.
`KtlLoggerShimUnify` tests notification reuse after cancellation, checks the
in-process manager query and payload layout, and verifies record data and
metadata after closing and reopening a sparse log. Use `bool` for internal
flags, but keep the build, flush-mode and memory-pressure flags in query
records as `std::uint8_t`. The logical log and the overlay share the
product build in `KLogicalLogInformation::CurrentBuildInformation`.
Concurrent opens share one overlay startup result. A failed registration
is removed before its waiters are notified, so a retry can start immediately.

`objects_KtlLoggerInit` provides `opensf.ktllogger.initialization` to the SF
node and `KtlLoggerInit` test on top of the public in-process logger API.
It runs without SDK dependencies, private shim imports or KTL headers.
The initializer checks for a terminator within 1,024 work-directory code
units before starting asynchronous work. The node translates directory
errors to HRESULTs for tracing. Once the manager opens, initialization
applies memory, accelerated flush and shared log settings in order and closes
the manager even on configuration failure. Invalid throttle settings are not
retried as older driver requests and do not change a shared allocator's limit.
If close cannot start, its error is returned. Once close starts, the
callback traces cleanup failures but preserves the configuration result.

`LogicalLog` builds without SDK headers. `objects_LogicalLogNative` contains
the file-backed log, stream and read helpers, fake handles and log enums.
It uses `OPENSF_SDK_FREE` and imports no SDK modules. The manager and
replica-tracing code in `objects_LogicalLog` uses `OPENSF_SDK_MODULES_ONLY`:
Common's error and GUID declarations need `opensf.fabrictypes` and
`opensf.win32types`, but not the internal SDK or COM. `check_modules.py`
checks the include paths, Ninja dependencies and module maps for both targets.

Use [SharedLogSettings.h](../../src/prod/src/ktllogger/SharedLogSettings.h)
for the serializable record. `SharedLogSettingsTypes.h` combines that record
with the Service Model configuration without generated runtime interfaces.
Conversion from Service Model and trace
formatting live in `KtlLoggerNode`, outside the native log interfaces.
`OpenSF.LogicalLog.Test` checks the full 512-unit UTF-16 path, GUIDs and
size fields, plus an append, flush and read through the file-backed log.

`LogRecordLib` also uses `OPENSF_SDK_MODULES_ONLY`. Include `RecordTypes.h`
for log records, `ReaderTypes.h` for physical readers or `CopyTypes.h` for
copy streams. Do not pull the replicator configuration or COM headers into
these entry points. `IOMonitor` checks the current slow I/O threshold.
Only the async adapters need the complete callback context in
[OperationDataStreamContext.h](../../src/prod/src/data/txnreplicator/common/OperationDataStreamContext.h).

In `loggingreplicator`, use `LogTypes.h` for record batches and transaction
maps, `MemoryLog.h` for the in-memory log and `VersionManager.h` for version
tracking. These build with public SDK type modules only. `LogObjectTrace.h`
keeps map lifetime events in the structured tracing adapter. Notification
keys, recovered checkpoint state and the file-log test wrapper build without
SDK headers or modules. `WriterTypes.h`, `DispatchTypes.h`, `RecoveryTypes.h`
and `BackupRecordTypes.h` use only public SDK type modules. `IBackupLog`
exposes the three backup-record operations needed during recovery without
the backup policy interface. `BackupTypes.h` and `ReplicatorCore.h` add
the internal policy types. Leave `LogManagerTypes.h`, `StateProviderContexts.h`
and `TransactionalReplicatorContexts.h` at the COM boundary.

```sh
cmake --build --preset linux-release --target KNodeTableUserTests.exe txnreplicator.test tstore.test
ctest --preset linux-release -R '^(KNodeTable|txnreplicator\.test|tstore\.test)$'
```

`KNodeTable` checks the tree used to track outstanding log writes.
`txnreplicator.test` runs the original Linux transactional replicator unit
suite, including a committed state-provider checkpoint reopened twice.
`tstore.test` exercises recursive skip-list updates and concurrent key-size
accounting alongside selected checkpoint, metadata, recovery and backup/restore
suites. These use real checkpoint files and a mock replicator for store-level
transactions. They do not test power loss or distributed failover.

## Transport, TCP service communication and Federation

`Transport.Test` covers message serialization, IPC, TCP, TLS and encrypted
lease traffic. `OpenSF.TcpLoopback.Test` sends a serialized ServiceModel application
identifier to an ephemeral port on `127.0.0.1` and verifies the reply's
payload and request ID. It checks plaintext and all four legacy/SSC TLS
pairings, user and admin certificate roles, client CN and DNS name/issuer admission, peer rejection,
[timer-driven issuer-store refresh](ssc.md#linux-issuer-store-refresh) and certificate renewal
with an established connection still active. To run both Transport suites:

```sh
cmake --build --preset linux-release --target Transport.Test OpenSF.TcpLoopback.Test
ctest --preset linux-release -R '^(Transport|OpenSF\.TcpLoopback)\.Test$'
```

`TcpServiceCommunication.Test` runs the native and COM listener/client suites
on loopback. These cover shared ports, service-path routing, request/reply,
notifications, disconnects and message headers larger than 64 KiB. The Linux
secure-transport cases use TLS with a temporary certificate in the
test working directory instead of Windows Negotiate credentials. They verify
the legacy default and [native SSC opt-in](ssc.md#live-integration-checks)
on both the client and listener.

```sh
cmake --build --preset linux-dev --target TcpServiceCommunication.Test
ctest --preset linux-dev -R '^TcpServiceCommunication\.Test$'
```

`Federation.Test` covers node IDs, routing, configuration and the single-node
lifecycle with the dummy lease driver. `FederationLoopback.Test` uses the Linux
user-space lease layer: two nodes join a ring on `127.0.0.1`, check both lease
expiration times, exchange a routed request and reply, verify one-way,
broadcast and multicast acknowledgments, and collect broadcast replies
from both nodes before closing. The suite repeats this with
[SSC Federation](ssc.md#linux-federation) and [SSC Lease](ssc.md#linux-lease),
rotating the joining node's certificate and verifying renewal before routing.
No kernel driver or deployed cluster is needed. These tests, Transport,
TcpServiceCommunication and Replication use the SF test port range
(22000-22999 by default); set `WinFabTestPorts=23000,23999` to change it.

```sh
cmake --build --preset linux-release --target Federation.Test FederationLoopback.Test
ctest --preset linux-release -R '^Federation'
```

The native build uses 16-bit `wchar_t` (`-fshort-wchar`) for SF's UTF-16
layout. `SfWideString` provides local `std::wstring` instantiations from the
installed libc++ headers. This does not make system wide streams or other
32-bit `wchar_t` APIs compatible. Convert at those boundaries instead.
Use `Common::StringUtility::ToWString` rather than libc++'s out-of-line
`std::to_wstring` for decimal UTF-16 values such as ImageStore file sizes.
