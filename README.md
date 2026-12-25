# Service Fabric

Service Fabric is a distributed systems platform for packaging, deploying, and managing stateless and stateful distributed applications and containers at large scale. Service Fabric runs on Windows and Linux, on any cloud, any datacenter, across geographic regions, or on your laptop.Service Fabric represents the next-generation platform for building and managing these enterprise-class, tier-1, cloud-scale applications running in containers.

## Architecture and Subsystem Explorer
[Learn about Service Fabric's Core Subsystems](docs/architecture/README.md), mapped to this repo's folder structure.

## Service Fabric release schedule 
Here is the upcoming release schedule for Service Fabric runtime versions that we will be supporting starting with version 8.0.

| Version 	| Release date 	   |
|---------	|----------------- |
| 8.0     	| 2021 Mar     	   |
| 8.1     	| 2021 Jul     	   |
| 8.2     	| 2021 Oct     	   |
| 9.0     	| 2022 Apr         |
| 9.1     	| 2022 Oct     	   |
| 10.0     	| 2023 Apr     	   |
| 10.1      | 2023 Nov         |

Please note that these dates are advanced estimates and might be subject to change or minor adjustments closer to each release.

We will be publishing upcoming features and roadmap items on [Azure Updates for Service Fabric](https://azure.microsoft.com/en-us/updates/?product=service-fabric).

## Repo status
We are in the process to move our development to GitHub. Until then, the Service Fabric team will continue regular feature development internally. We'll be providing frequent updates here and on our [team blog](https://blogs.msdn.microsoft.com/azureservicefabric/) as we make progress.  

### Quick look at our current status
 - [x] Service Fabric build tools for Linux
 - [x] Basic tests for Linux builds available
 - [x] Container image with build tools available to run builds


## Providing feedback and filing issues
We have multiple repositories (in addition to this one) that constitute the Service Fabric product. For more information on how to provide feedback and file issues across the different components (and associated repositories), please see [Contributing.md](CONTRIBUTING.md).


## Native Linux build

The root project builds `ktlcore`, `ktlfull`, `Pal`, `Serialization`, `Common`,
`ServiceModel`, `Transport`, `ClientServerTransport`, `Client`, `Lease`,
`LeaseAgent`, `Federation`, `Failover`, `LoadBalancing`, `Replication`, `Store`,
`Query`, `ManagementRepairManager`, `ApiDefinitions`, `ApiWrappers`,
`SystemServices`, `ManagementCommon`, `ImageModel`, `ImageStore`,
`FileStoreService`, `Communication`, `EntreeService`, `StoreService`,
`NetworkInventoryManager`, KTL Logger, `LogicalLog`, `TransactionalReplicator`,
`TStore` and native tests with CMake 3.24 or newer, Clang, libc++ and C++20
coroutines. It does not require Docker, the managed build, or the legacy
Service Fabric binary packages. The full Service Fabric runtime is not yet built.

On Ubuntu 26.04 x86-64, install the build prerequisites and run from the repository root:

```sh
sudo apt install build-essential pkg-config cmake ninja-build clang libc++-dev libc++abi-dev \
    liblttng-ust-dev uuid-dev libssl-dev zlib1g-dev libminizip-dev libssh2-1-dev libxml2-dev \
    libboost-dev perl
cmake --preset linux-release
cmake --build --preset linux-release
ctest --preset linux-release
```

For day-to-day development, `linux-dev` uses CMake's `Debug` configuration
and enables SF's `DBG` code paths. It disables optimization and emits file
and line information for backtraces (`-O0 -gline-tables-only`) instead of
full debug symbols. It uses two build jobs and a
separate `out/build/linux-dev/` directory, so the first build recompiles the
selected targets without replacing the optimized build.

```sh
cmake --preset linux-dev
cmake --build --preset linux-dev --target KNodeTableUserTests.exe
ctest --preset linux-dev -R '^KNodeTable$'
```

Omit `--target` and `-R` to build and test everything. Use `linux-release`
to check for optimization-sensitive regressions.

Both presets use system libraries and need no network access after
package installation. If you configured with the previous vcpkg default,
run `cmake --fresh --preset linux-release` once to clear the old toolchain.

To use vcpkg for UUID instead of `uuid-dev`, install `git curl zip unzip tar`
and use `linux-release-vcpkg` in all three commands. This separate preset
initializes the pinned `third_party/vcpkg` submodule if missing, bootstraps
vcpkg, and installs [vcpkg.json](vcpkg.json). All presets use system OpenSSL,
zlib, minizip, libssh2, libxml2 and LTTng.

The release preset uses two build jobs and writes the static libraries to
`out/build/linux-release/lib/`. Use `cmake --build --preset linux-release --target ktlcore`
to build only the core library. The native tests compile the original Linux
Common, ServiceModel, Transport, Lease, Federation, Client, ImageModel,
ImageStore, Naming, FM, RA, LoadBalancing and Replication test source lists. Each
Boost.Test executable reads its own `.exe.cfg` file next to the binary instead
of loading cluster configuration. `ServiceModel.Test` reads XML and JSON
fixtures staged in its CTest working directory. `Lease.Test` uses localhost
ports 20018 and 20019 and takes about 65 seconds per address family because
it waits for lease renewals and duration changes.

CTest runs the local functional cases by default. Allow several minutes for
the queue, timeout and lease tests. Common and Transport use separate test
certificate directories under their CTest working directories. The following
cases are built but excluded from the default run:

- Common: Bique and LRU benchmarks, timer scale tests and the two certificate
  installation tests that write to the user's CoreFX store.
- Transport: dual and wildcard/hostname listeners, TCP drain and connection
  throttle stress tests. The original manual cross-platform and CA-signed
  certificate suites remain disabled by Boost.Test.
- ImageStore: `TestParallelUploads` and `TestParallelUploadsAndDownloads`
  create and copy multi-gigabyte files. The parallel archive download test
  runs by default.

To run an opt-in case, invoke its executable with `--run_test` from the
corresponding working directory, for example:

```sh
(cd out/build/linux-release/src/prod/src/Common/test &&
    ../../../../../test/Common.Test --run_test=TimerTests/ScaleTest)
```

KTL coverage remains selective.

### Client and image storage

`Client.Test` checks COM lifetime, settings updates and file-backed upload and
delete. `ImageModel.Test` checks deployment and package paths. `ImageStore.Test`
uses local directories and staged manifests to exercise copying, caching,
archive downloads and `.sfpkg` creation and expansion. These tests do not
require a cluster or an Azure account.

```sh
cmake --build --preset linux-release --target Client.Test ImageModel.Test ImageStore.Test
ctest --preset linux-release -R '^(Client|ImageModel|ImageStore)\.Test$'
```

### Naming

`Naming.Test` exercises the client, gateway proxy and naming service over
loopback, using the original test router, store and failover manager. It covers
partition resolution, caching, property requests, service groups and
notifications. Allow about five minutes. CTest serializes this suite with
other tests using the SF test port range.

```sh
cmake --build --preset linux-release --target Communication Naming.Test
ctest --preset linux-release -R '^Naming\.Test$'
```

The test gateway manager does not launch a node, the HTTP gateway or the
Hosting subsystem. Building `Communication` and the Naming archives does
not yet provide a standalone FabricNode.

### Reliability

`Failover` combines the original Linux Failover Manager (FM), Reconfiguration
Agent (RA), shared failover and subsystem sources. The build also produces
`FailoverFM`, `FailoverCommon`, `LoadBalancingCommon`, `ResourceMonitorConfig`,
`Store.RepairPolicy`, `FabricUUID` and `InternalFabricUUID`. No new external
packages are needed.

`LoadBalancing.Test` runs the original Linux placement and balancing tests in
their default configuration using the shared Boost.Test host. `FM.Test` covers
configuration, throttling, rebuild, state transitions and service and failover
unit caches. `RA.Test` exercises reconfiguration, replica lifecycle, queries,
upgrades and in-memory storage with the original scenario harness. The
Windows-only ESENT store fixtures are not registered on Linux.
`Replication.Test` runs all 204 registered Linux cases, covering role changes,
operation queues, copy, replica management, COM settings, health reports and
TCP messaging on loopback. Allow about three minutes, including a 90-second
unreachable-replica test. Legacy `Store` tests and distributed failover on
running nodes are not yet included.

```sh
cmake --build --preset linux-release --target Failover FM.Test RA.Test LoadBalancing.Test Replication.Test
ctest --preset linux-release -R '^(FM|RA|LoadBalancing|Replication)\.Test$'
```

### Transactional storage

The native build includes `KtlLoggerUser`, both Linux logger shims,
`KtlLoggerNode`, `LogicalLog`, `LogRecordLib`, `LoggingReplicator`,
`statemanager`, `TransactionalReplicator` and `TStore`. The in-process logger
uses KTL's user-space I/O path when `/dev/sfkxm` is absent. Run the tests as a
regular user on a filesystem that supports direct I/O and sparse files (tested
on ext4). The tests use their own CTest working directories under the build tree.

```sh
cmake --build --preset linux-release --target KNodeTableUserTests.exe txnreplicator.test tstore.test
ctest --preset linux-release -R '^(KNodeTable|txnreplicator\.test|tstore\.test)$'
```

`KNodeTable` checks the tree used to track outstanding log writes.
`txnreplicator.test` runs the original Linux transactional replicator unit
suite, including a committed state-provider checkpoint reopened twice.
`tstore.test` runs selected checkpoint, metadata, recovery and backup/restore
suites. These use real checkpoint files and a mock replicator for store-level
transactions. They do not test power loss or distributed failover.

### Transport and Federation

`Transport.Test` covers message serialization, IPC, TCP, TLS and encrypted
lease traffic. Its loopback check sends a serialized ServiceModel application
identifier to an ephemeral port on `127.0.0.1` and verifies the reply's
payload and request ID. To run the Transport suite alone:

```sh
cmake --build --preset linux-release --target Transport.Test
ctest --preset linux-release -R '^Transport\.Test$'
```

`Federation.Test` covers node IDs, routing, configuration and the single-node
lifecycle with the dummy lease driver. `FederationLoopback.Test` uses the Linux
user-space lease layer: two nodes join a ring on `127.0.0.1`, check both lease
expiration times, exchange a routed request and reply, and close. No kernel
driver or deployed cluster is needed. These tests, Transport and Replication use the SF test port range
(22000-22999 by default); set `WinFabTestPorts=23000,23999` to change it.

```sh
cmake --build --preset linux-release --target Federation.Test FederationLoopback.Test
ctest --preset linux-release -R '^Federation'
```

The native build uses 16-bit `wchar_t` (`-fshort-wchar`) for SF's UTF-16
layout. `SfWideString` provides local `std::wstring` instantiations from the
installed libc++ headers. This does not make system wide streams or other
32-bit `wchar_t` APIs compatible. Convert at those boundaries instead.

## Legacy full build requirements
The requirements below are based off running clean builds using ninja, with the command

```sh
runbuild.sh –c –n
```

The builds were run on [Azure Linux VMs](https://docs.microsoft.com/en-us/azure/virtual-machines/linux/sizes-general) with added disk capacity. If you want to to build on an Azure machine you need to add approximately 70GB for the source+build outputs. 

These times should be taken as estimates of how long a build will take.

|Machine SKU|Cores|Memory|Build Time|
|-----------|-----|-----------|----------|
|Standard_D8s_v3|8|32GB|~4 hours|
|Standard_D16s_v3|16|64GB|~2 hours|
|Standard_D32s_v3|32|128GB|~1 hour|

On a smaller VM (Standard_D4s_V3 / 4 cores / 16GB) the build may fail. You may be able to build on a machine with less RAM if you limit the parallelism using the `-j` switch.

The build also requires approximately 70GB of disk space.

## Setting up for build
### Get a Linux machine
This is the Linux version of Service Fabric. You need a Linux machine to build this project.  If you already have a Linux machine, great! You can get started below.  If not, you can get a [Linux machine on Azure](https://azuremarketplace.microsoft.com/en-us/marketplace/apps/Canonical.UbuntuServer?tab=Overview).

### Installing docker
Our build environment depends on Docker. In order to get started you will need to [install docker](https://docs.docker.com/engine/installation/).  

There are many ways to install docker. Here is how to install on Ubuntu:

```sh
curl -fsSL https://download.docker.com/linux/ubuntu/gpg | sudo apt-key add -
sudo add-apt-repository "deb [arch=amd64] https://download.docker.com/linux/ubuntu $(lsb_release -cs) stable"
sudo apt-get update
sudo apt-get install -y docker-ce
```

## Optional: Enable executing docker without sudo
By default docker requires root privelages to run. In order to run docker as a regular user (i.e, not root), you need to add the user to the `docker` user group:

```sh
sudo usermod -aG docker ${USER}
su - ${USER}
```

You do not need to do this, but note that if you skip this step, you must run all docker commands with sudo.

## Build Service Fabric
To start the build inside of a docker container you can clone the repository and run this command from the root directory:

```sh

./runbuild.sh
```

This will do a full build of the project with the output being placed into the `out` directory.  For more options see `runbuild.sh -h`.

Additionally in order to build and create the installer packages you can pass in the `-createinstaller` option to the script:

```sh
./runbuild.sh -createinstaller
```

#### Optional: Build the container locally
If you would prefer to build the container locally, you can run the following script:

```sh
sudo ./tools/builddocker.sh
```

Currently, the build container is based off a base image that includes a few Service Fabric dependencies that have either not yet been open sourced, or must be included due to technical constraints (for example, some .NET files currently only build on Windows, but are required for a Linux build).

This will pull all of the required packages, add Service Fabric internal dependencies, and apply patches.

#### Troubleshooting: Internet connectivity when installing local docker containers behind a firewall
A common issue with building a docker container behind a firewall is when the firewall blocks the default DNS used by docker.  This will manifest as packages failing to download during the `docker build` step (such as in the `builddocker.sh` script above).  

To fix this, you need to tell Docker to use an alternative DNS server.  As a root user, create or edit the Docker daemon's config file at `/etc/docker/daemon.json` so that it has an entry that looks like this:

```json
{ 
    "dns": ["<my DNS server IP here>", "<my DNS secondary server IP here>"] 
}
```

Take note to replace the above command with your actual local DNS server, and restart docker:

```sh
service docker restart
```
## Testing a local cluster  
For more details please refer to [Testing using ClusterDeployer](docs/cluster_deployer_test.md).

## Running a local cluster  
For more details please refer [Deploying local cluster from build](docs/install_packages_and_deploy_cluster.md)

## Documentation 
Service Fabric conceptual and reference documentation is available at [docs.microsoft.com/azure/service-fabric](https://docs.microsoft.com/azure/service-fabric/). Documentation is also open to your contribution on GitHub at [github.com/Microsoft/azure-docs](https://github.com/Microsoft/azure-docs).
## Samples 
For Service Fabric sample code, check out the [Azure Code Sample gallery](https://azure.microsoft.com/resources/samples/?service=service-fabric) or go straight to [Azure-Samples on GitHub](https://github.com/Azure-Samples?q=service-fabric).
## Channel 9: Inside Azure Service Fabric  
<a href="https://www.youtube.com/playlist?list=PLlrxD0HtieHh73JryJJ-GWcUtrqpcg2Pb&disable_polymer=true"><strong>Take a virtual tour with us</strong></a> and meet some of the folks who design and implement service fabric. This Channel 9 YouTube playlist will continue to grow over time with content describing the inner workings of Service Fabric. We have covered most of the [subsystems](docs/architecture/README.md) already.  
## License 
All Service Fabric open source projects are licensed under the [MIT License](LICENSE).
## Code of Conduct 
All Service Fabric open source projects adopt the [Microsoft Open Source Code of Conduct](https://opensource.microsoft.com/codeofconduct/). For more information see the [Code of Conduct FAQ](https://opensource.microsoft.com/codeofconduct/faq/) or contact [opencode@microsoft.com](mailto:opencode@microsoft.com) with any additional questions or comments.
