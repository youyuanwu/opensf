#include <CLI/CLI.hpp>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <iostream>
#include <map>
#include <string_view>
#include <sys/file.h>

#include "Common/ComBaseImports.h"
#include "Common/Guid.h"
#include "Common/StringUtility.h"
#include "Common/TimeoutHelper.h"
#include "ServiceModel/QueryResultTypes.h"
#include "ServiceModel/DeploymentStatus.h"

import std;
import opensf.fabricclient;
import opensf.common.tracing;

namespace fs = std::filesystem;
using Common::ComPointer;
using Common::StringUtility;

class Commands
{
    std::string gateway_ = "127.0.0.1:19000";
    std::string identity_;
    std::string clientPin_;
    std::string gatewayPin_;

    static bool Check(HRESULT hr, char const * operation)
    {
        if (SUCCEEDED(hr))
        {
            return true;
        }

        auto error = Common::ErrorCode::FromHResult(hr, true);
        std::cerr << operation << ": " << Common::formatString("{0}", error);
        if (!error.Message.empty())
        {
            std::cerr << ": " << StringUtility::Utf16ToUtf8(error.Message);
        }
        std::cerr << '\n';
        return false;
    }

    template<class Interface>
    HRESULT Open(ComPointer<Interface> & client, REFIID iid)
    {
        auto address = StringUtility::Utf8ToUtf16(gateway_);
        LPCWSTR addresses[] = {address.c_str()};
        auto hr = FabricCreateClient(1, addresses, iid, client.VoidInitializationAddress());
        if (FAILED(hr) || identity_.empty()) return hr;

        ComPointer<IFabricClientSettings> settings;
        hr = client->QueryInterface(IID_IFabricClientSettings, settings.VoidInitializationAddress());
        if (FAILED(hr)) return hr;

        auto store = StringUtility::Utf8ToUtf16(fs::absolute(identity_).string());
        auto local = StringUtility::Utf8ToUtf16(clientPin_);
        auto remote = StringUtility::Utf8ToUtf16(gatewayPin_);
        LPCWSTR pins[] = {remote.c_str()};
        FABRIC_X509_CREDENTIALS_EX2 ex2{};
        ex2.RemoteCertThumbprintCount = 1;
        ex2.RemoteCertThumbprints = pins;
        FABRIC_X509_CREDENTIALS_EX1 ex1{};
        ex1.Reserved = &ex2;
        FABRIC_X509_CREDENTIALS x509{};
        x509.FindType = FABRIC_X509_FIND_TYPE_FINDBYTHUMBPRINT;
        x509.FindValue = local.data();
        x509.StoreLocation = FABRIC_X509_STORE_LOCATION_LOCALMACHINE;
        x509.StoreName = store.c_str();
        x509.ProtectionLevel = FABRIC_PROTECTION_LEVEL_ENCRYPTANDSIGN;
        x509.Reserved = &ex1;
        FABRIC_SECURITY_CREDENTIALS credentials{FABRIC_SECURITY_CREDENTIAL_KIND_X509, &x509};
        return settings->SetSecurityCredentials(&credentials);
    }

    template<class Interface>
    bool Connect(ComPointer<Interface> & client, REFIID iid)
    {
        return Check(Open(client, iid), "FabricCreateClient");
    }

    template<class Client>
    HRESULT Invoke(ComPointer<Client> const & client, auto begin, auto end, auto description,
        DWORD timeoutMs, auto... outputs)
    {
        auto waiter = std::make_shared<Common::ComAsyncOperationWaiter>();
        auto callback = waiter->GetAsyncOperationCallback(
            [weak = std::weak_ptr(waiter)](IFabricAsyncOperationContext *)
            {
                if (auto active = weak.lock())
                {
                    active->Set();
                }
            });
        ComPointer<IFabricAsyncOperationContext> context;
        auto hr = std::invoke(begin, client.GetRawPointer(), description, timeoutMs, callback, context.InitializationAddress());
        if (FAILED(hr))
        {
            return hr;
        }
        if (!waiter->WaitOne(timeoutMs + 1000))
        {
            context->Cancel();
            return FABRIC_E_TIMEOUT;
        }
        return (client.GetRawPointer()->*end)(context.GetRawPointer(), outputs...);
    }

    HRESULT Read(auto read)
    {
        // During primary recovery the gateway maps NotPrimary to E_ABORT. Only retry reads.
        Common::TimeoutHelper deadline(Common::TimeSpan::FromSeconds(15));
        for (;;)
        {
            auto timeoutMs = static_cast<DWORD>(deadline.GetRemainingTime().TotalPositiveMilliseconds());
            if (timeoutMs == 0)
            {
                return FABRIC_E_TIMEOUT;
            }
            auto hr = read(timeoutMs);
            if (hr != E_ABORT && hr != FABRIC_E_NOT_PRIMARY && hr != FABRIC_E_SERVICE_OFFLINE &&
                hr != FABRIC_E_HEALTH_ENTITY_NOT_FOUND)
            {
                return hr;
            }
            if (deadline.GetRemainingTime().TotalMilliseconds() <= 250)
            {
                return hr;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
        }
    }

    template<class Client, class Result>
    bool Query(ComPointer<Client> const & client, auto begin, auto end, auto description,
        ComPointer<Result> & result)
    {
        return Check(Read([&](DWORD timeoutMs) {
            return Invoke(client, begin, end, description, timeoutMs, result.InitializationAddress());
        }), "Query");
    }

    enum class NameAction { Exists, Create, Delete };

    bool Name(NameAction action, std::wstring const & uri)
    {
        using Properties = IFabricPropertyManagementClient;
        ComPointer<Properties> client;
        auto hr = Open(client, IID_IFabricPropertyManagementClient);
        BOOLEAN exists = 0;
        if (SUCCEEDED(hr))
        {
            switch (action)
            {
            case NameAction::Exists:
                hr = Read([&](DWORD timeoutMs) {
                    return Invoke(client, &Properties::BeginNameExists, &Properties::EndNameExists,
                        uri.c_str(), timeoutMs, &exists);
                });
                break;
            case NameAction::Create:
                hr = Invoke(client, &Properties::BeginCreateName, &Properties::EndCreateName, uri.c_str(), 30000);
                break;
            case NameAction::Delete:
                hr = Invoke(client, &Properties::BeginDeleteName, &Properties::EndDeleteName, uri.c_str(), 30000);
                break;
            }
        }
        std::cout << "{\"hresult\":" << static_cast<std::uint32_t>(hr);
        if (SUCCEEDED(hr) && action == NameAction::Exists)
            std::cout << ",\"exists\":" << (exists ? "true" : "false");
        std::cout << "}\n";
        return Check(hr, "Naming");
    }

    bool ListNodes()
    {
        ComPointer<IFabricQueryClient> client;
        ComPointer<IFabricGetNodeListResult> result;
        FABRIC_NODE_QUERY_DESCRIPTION description = {};
        if (!Connect(client, IID_IFabricQueryClient) ||
            !Query(client, &IFabricQueryClient::BeginGetNodeList, &IFabricQueryClient::EndGetNodeList, &description, result))
        {
            return false;
        }

        auto nodes = result->get_NodeList();
        std::cout << "NAME\tADDRESS\tSTATUS\tHEALTH\n";
        for (ULONG i = 0; i < nodes->Count; ++i)
        {
            auto const & node = nodes->Items[i];
            std::cout << StringUtility::Utf16ToUtf8(node.NodeName) << '\t'
                      << StringUtility::Utf16ToUtf8(node.IpAddressOrFQDN) << '\t'
                      << Common::formatString("{0}\t{1}", node.NodeStatus, node.AggregatedHealthState) << '\n';
        }
        return true;
    }

    bool ClusterHealth()
    {
        ComPointer<IFabricHealthClient> client;
        ComPointer<IFabricClusterHealthResult> result;
        if (!Connect(client, IID_IFabricHealthClient) ||
            !Query(client, &IFabricHealthClient::BeginGetClusterHealth, &IFabricHealthClient::EndGetClusterHealth, nullptr, result))
        {
            return false;
        }
        std::cout << Common::formatString("{0}", result->get_ClusterHealth()->AggregatedHealthState) << '\n';
        return true;
    }

    bool ListApplications()
    {
        ComPointer<IFabricQueryClient> client;
        ComPointer<IFabricGetApplicationListResult> result;
        FABRIC_APPLICATION_QUERY_DESCRIPTION description = {};
        if (!Connect(client, IID_IFabricQueryClient) ||
            !Query(client, &IFabricQueryClient::BeginGetApplicationList, &IFabricQueryClient::EndGetApplicationList,
                &description, result))
        {
            return false;
        }

        auto apps = result->get_ApplicationList();
        std::cout << "NAME\tTYPE\tVERSION\tHEALTH\n";
        for (ULONG i = 0; i < apps->Count; ++i)
        {
            auto const & app = apps->Items[i];
            std::cout << StringUtility::Utf16ToUtf8(app.ApplicationName) << '\t'
                      << StringUtility::Utf16ToUtf8(app.ApplicationTypeName) << '\t'
                      << StringUtility::Utf16ToUtf8(app.ApplicationTypeVersion) << '\t'
                      << Common::formatString("{0}", app.HealthState) << '\n';
        }
        return true;
    }

    bool GetApplicationTypes(ComPointer<IFabricGetApplicationTypeListResult> & result)
    {
        ComPointer<IFabricQueryClient> client;
        FABRIC_APPLICATION_TYPE_QUERY_DESCRIPTION description = {};
        return Connect(client, IID_IFabricQueryClient) &&
            Query(client, &IFabricQueryClient::BeginGetApplicationTypeList, &IFabricQueryClient::EndGetApplicationTypeList,
                &description, result);
    }

    bool ListApplicationTypes()
    {
        ComPointer<IFabricGetApplicationTypeListResult> result;
        if (!GetApplicationTypes(result)) { return false; }
        auto types = result->get_ApplicationTypeList();
        std::cout << "TYPE\tVERSION\n";
        for (ULONG i = 0; i < types->Count; ++i)
        {
            auto const & type = types->Items[i];
            std::cout << StringUtility::Utf16ToUtf8(type.ApplicationTypeName) << '\t'
                      << StringUtility::Utf16ToUtf8(type.ApplicationTypeVersion) << '\n';
        }
        return true;
    }

    bool ValidStoreName(std::string const & name)
    {
        if (name.empty() || name == "." || name == ".." || name.find_first_of("/\\:|") != std::string::npos ||
            StringUtility::AreEqualCaseInsensitive(name, "Store"))
        {
            std::cerr << "Use a single directory name other than the reserved Store directory\n";
            return false;
        }
        return true;
    }

    bool ManagementClient(ComPointer<IFabricApplicationManagementClient> & client)
    {
        // Wait for CM recovery with a read, never by retrying a write.
        ComPointer<IFabricGetApplicationTypeListResult> types;
        return GetApplicationTypes(types) && Connect(client, IID_IFabricApplicationManagementClient);
    }

    bool Provision(std::string const & name)
    {
        ComPointer<IFabricApplicationManagementClient> client;
        if (!ManagementClient(client)) { return false; }

        auto path = StringUtility::Utf8ToUtf16(name);
        auto hr = Invoke(client, &IFabricApplicationManagementClient::BeginProvisionApplicationType,
            &IFabricApplicationManagementClient::EndProvisionApplicationType, path.c_str(), 60000);
        if (!Check(hr, "ProvisionApplicationType")) { return false; }
        std::cout << "Provisioned application type from " << name << '\n';
        return true;
    }

    bool Unprovision(std::wstring const & type, std::wstring const & version)
    {
        ComPointer<IFabricApplicationManagementClient> client;
        if (!ManagementClient(client)) { return false; }
        auto begin = [&](IFabricApplicationManagementClient * apps, LPCWSTR name, DWORD timeout,
            IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
        {
            return apps->BeginUnprovisionApplicationType(name, version.c_str(), timeout, callback, context);
        };
        auto hr = Invoke(client, begin, &IFabricApplicationManagementClient::EndUnprovisionApplicationType,
            type.c_str(), 60000);
        if (!Check(hr, "UnprovisionApplicationType")) { return false; }
        std::cout << "Unprovisioned " << StringUtility::Utf16ToUtf8(type) << ' '
                  << StringUtility::Utf16ToUtf8(version) << '\n';
        return true;
    }

    bool CreateApplication(std::wstring const & name, std::wstring const & type, std::wstring const & version,
        std::vector<std::string> const & arguments)
    {
        std::map<std::wstring, std::wstring> parameters;
        for (auto const & text : arguments)
        {
            auto argument = StringUtility::Utf8ToUtf16(text);
            auto equals = argument.find(L'=');
            if (equals == 0 || equals == std::wstring::npos ||
                !parameters.emplace(argument.substr(0, equals), argument.substr(equals + 1)).second)
            {
                std::cerr << "Expected unique application parameters in Name=Value form\n";
                return false;
            }
        }
        std::vector<FABRIC_APPLICATION_PARAMETER> items;
        for (auto const & [key, value] : parameters)
        {
            items.push_back({key.c_str(), value.c_str(), nullptr});
        }
        FABRIC_APPLICATION_PARAMETER_LIST list{static_cast<ULONG>(items.size()), items.data()};
        ComPointer<IFabricApplicationManagementClient> client;
        if (!ManagementClient(client)) { return false; }
        FABRIC_APPLICATION_DESCRIPTION description = {};
        description.ApplicationName = name.c_str();
        description.ApplicationTypeName = type.c_str();
        description.ApplicationTypeVersion = version.c_str();
        if (!items.empty()) { description.ApplicationParameters = &list; }
        auto hr = Invoke(client, &IFabricApplicationManagementClient::BeginCreateApplication,
            &IFabricApplicationManagementClient::EndCreateApplication, &description, 60000);
        if (!Check(hr, "CreateApplication")) { return false; }
        std::cout << "Created " << StringUtility::Utf16ToUtf8(name) << "; service activation is asynchronous\n";
        return true;
    }

    bool DeleteApplication(std::wstring const & name)
    {
        ComPointer<IFabricApplicationManagementClient> client;
        if (!ManagementClient(client)) { return false; }
        auto hr = Invoke(client, &IFabricApplicationManagementClient::BeginDeleteApplication,
            &IFabricApplicationManagementClient::EndDeleteApplication, name.c_str(), 60000);
        if (!Check(hr, "DeleteApplication")) { return false; }
        std::cout << "Deleted " << StringUtility::Utf16ToUtf8(name) << '\n';
        return true;
    }

    bool ListServices(std::wstring const & application)
    {
        ComPointer<IFabricQueryClient> client;
        ComPointer<IFabricGetServiceListResult> result;
        FABRIC_SERVICE_QUERY_DESCRIPTION description = {};
        description.ApplicationName = application.c_str();
        if (!Connect(client, IID_IFabricQueryClient) ||
            !Query(client, &IFabricQueryClient::BeginGetServiceList, &IFabricQueryClient::EndGetServiceList,
                &description, result))
        {
            return false;
        }
        auto services = result->get_ServiceList();
        std::cout << "NAME\tTYPE\tVERSION\tHEALTH\n";
        auto print = [](auto const & service)
        {
            std::cout << StringUtility::Utf16ToUtf8(service.ServiceName) << '\t'
                      << StringUtility::Utf16ToUtf8(service.ServiceTypeName) << '\t'
                      << StringUtility::Utf16ToUtf8(service.ServiceManifestVersion) << '\t'
                      << Common::formatString("{0}", service.HealthState) << '\n';
        };
        for (ULONG i = 0; i < services->Count; ++i)
        {
            auto const & item = services->Items[i];
            if (item.Kind == FABRIC_SERVICE_KIND_STATELESS)
            {
                print(*static_cast<FABRIC_STATELESS_SERVICE_QUERY_RESULT_ITEM const *>(item.Value));
            }
            else if (item.Kind == FABRIC_SERVICE_KIND_STATEFUL)
            {
                print(*static_cast<FABRIC_STATEFUL_SERVICE_QUERY_RESULT_ITEM const *>(item.Value));
            }
            else
            {
                std::cerr << "Unexpected service kind: " << item.Kind << '\n';
                return false;
            }
        }
        return true;
    }

    bool ResolveService(std::wstring const & service)
    {
        ComPointer<IFabricServiceManagementClient> client;
        ComPointer<IFabricResolvedServicePartitionResult> result;
        auto begin = [](IFabricServiceManagementClient * services, FABRIC_URI name, DWORD timeout,
            IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
        {
            return services->BeginResolveServicePartition(name, FABRIC_PARTITION_KEY_TYPE_NONE, nullptr,
                nullptr, timeout, callback, context);
        };
        if (!Connect(client, IID_IFabricServiceManagementClient) ||
            !Query(client, begin, &IFabricServiceManagementClient::EndResolveServicePartition, service.c_str(), result))
        {
            return false;
        }
        FABRIC_RESOLVED_SERVICE_ENDPOINT const * endpoint = nullptr;
        if (!Check(result->GetEndpoint(&endpoint), "GetEndpoint")) { return false; }
        if (!endpoint || !endpoint->Address || !*endpoint->Address)
        {
            std::cerr << "Service published no endpoint address\n";
            return false;
        }
        std::cout << StringUtility::Utf16ToUtf8(endpoint->Address) << '\n';
        return true;
    }

    bool ListPartitions(std::wstring const & service)
    {
        ComPointer<IFabricQueryClient> client;
        ComPointer<IFabricGetPartitionListResult> result;
        FABRIC_SERVICE_PARTITION_QUERY_DESCRIPTION description = {};
        description.ServiceName = service.c_str();
        if (!Connect(client, IID_IFabricQueryClient) ||
            !Query(client, &IFabricQueryClient::BeginGetPartitionList, &IFabricQueryClient::EndGetPartitionList,
                &description, result))
        {
            return false;
        }
        auto partitions = result->get_PartitionList();
        std::cout << "PARTITION_ID\tSTATUS\tHEALTH\n";
        auto print = [](auto const & partition)
        {
            ServiceModel::ServicePartitionInformation info;
            auto error = info.FromPublicApi(*partition.PartitionInformation);
            if (!Check(error.ToHResult(), "PartitionInformation")) { return false; }
            std::cout << info.PartitionId.ToStringA() << '\t'
                      << Common::formatString("{0}\t{1}", partition.PartitionStatus, partition.HealthState) << '\n';
            return true;
        };
        for (ULONG i = 0; i < partitions->Count; ++i)
        {
            auto const & item = partitions->Items[i];
            if (item.Kind == FABRIC_SERVICE_KIND_STATELESS)
            {
                if (!print(*static_cast<FABRIC_STATELESS_SERVICE_PARTITION_QUERY_RESULT_ITEM const *>(item.Value))) { return false; }
            }
            else if (item.Kind == FABRIC_SERVICE_KIND_STATEFUL)
            {
                if (!print(*static_cast<FABRIC_STATEFUL_SERVICE_PARTITION_QUERY_RESULT_ITEM const *>(item.Value))) { return false; }
            }
            else
            {
                std::cerr << "Unexpected partition kind: " << item.Kind << '\n';
                return false;
            }
        }
        return true;
    }

    bool ListReplicas(std::wstring const & partition)
    {
        Common::Guid id;
        if (!Common::Guid::TryParse(partition, id) || id == Common::Guid::Empty())
        {
            std::cerr << "Expected a non-empty partition GUID\n";
            return false;
        }
        ComPointer<IFabricQueryClient> client;
        ComPointer<IFabricGetReplicaListResult> result;
        FABRIC_SERVICE_REPLICA_QUERY_DESCRIPTION description = {};
        description.PartitionId = id.AsGUID();
        if (!Connect(client, IID_IFabricQueryClient) ||
            !Query(client, &IFabricQueryClient::BeginGetReplicaList, &IFabricQueryClient::EndGetReplicaList,
                &description, result))
        {
            return false;
        }
        auto replicas = result->get_ReplicaList();
        std::cout << "ID\tNODE\tROLE\tSTATUS\tHEALTH\tADDRESS\n";
        auto print = [](auto const & replica, LONGLONG id, std::string const & role)
        {
            std::cout << id << '\t' << StringUtility::Utf16ToUtf8(replica.NodeName) << '\t' << role << '\t'
                      << Common::formatString("{0}\t{1}", replica.ReplicaStatus, replica.AggregatedHealthState) << '\t'
                      << (replica.ReplicaAddress ? StringUtility::Utf16ToUtf8(replica.ReplicaAddress) : "") << '\n';
        };
        for (ULONG i = 0; i < replicas->Count; ++i)
        {
            auto const & item = replicas->Items[i];
            if (item.Kind == FABRIC_SERVICE_KIND_STATELESS)
            {
                auto & instance = *static_cast<FABRIC_STATELESS_SERVICE_INSTANCE_QUERY_RESULT_ITEM const *>(item.Value);
                print(instance, instance.InstanceId, "Stateless");
            }
            else if (item.Kind == FABRIC_SERVICE_KIND_STATEFUL)
            {
                auto & replica = *static_cast<FABRIC_STATEFUL_SERVICE_REPLICA_QUERY_RESULT_ITEM const *>(item.Value);
                print(replica, replica.ReplicaId, Common::formatString("{0}", replica.ReplicaRole));
            }
            else
            {
                std::cerr << "Unexpected replica kind: " << item.Kind << '\n';
                return false;
            }
        }
        return true;
    }

    bool ListCodePackages(std::wstring const & node, std::wstring const & application)
    {
        ComPointer<IFabricQueryClient> client;
        ComPointer<IFabricGetDeployedCodePackageListResult> result;
        FABRIC_DEPLOYED_CODE_PACKAGE_QUERY_DESCRIPTION description = {};
        description.NodeName = node.c_str();
        description.ApplicationName = application.c_str();
        if (!Connect(client, IID_IFabricQueryClient) ||
            !Query(client, &IFabricQueryClient::BeginGetDeployedCodePackageList,
                &IFabricQueryClient::EndGetDeployedCodePackageList, &description, result))
        {
            return false;
        }
        auto packages = result->get_DeployedCodePackageList();
        std::cout << "MANIFEST\tCODE_PACKAGE\tVERSION\tSTATUS\tPID\n";
        for (ULONG i = 0; i < packages->Count; ++i)
        {
            auto const & package = packages->Items[i];
            ServiceModel::DeploymentStatus::Enum status;
            auto error = ServiceModel::DeploymentStatus::FromPublicApi(package.DeployedCodePackageStatus, status);
            if (!Check(error.ToHResult(), "DeploymentStatus")) { return false; }
            std::cout << StringUtility::Utf16ToUtf8(package.ServiceManifestName) << '\t'
                      << StringUtility::Utf16ToUtf8(package.CodePackageName) << '\t'
                      << StringUtility::Utf16ToUtf8(package.CodePackageVersion) << '\t'
                      << Common::formatString("{0}", status) << '\t';
            if (package.EntryPoint) { std::cout << package.EntryPoint->ProcessId; }
            std::cout << '\n';
        }
        return true;
    }

    bool WithStore(std::string const & name, auto action)
    {
        if (!ValidStoreName(name)) { return false; }
        fs::path const root(ONEBOX_DIR);
        auto const store = root / "ImageStore";
        // Keep the upload intact while CM reads it, and exclude onebox clean.
        auto const lockPath = root.parent_path() / ".onebox.lock";
        std::unique_ptr<FILE, decltype(&std::fclose)> lock(std::fopen(lockPath.c_str(), "a"), std::fclose);
        if (!lock || flock(fileno(lock.get()), LOCK_EX | LOCK_NB) != 0)
        {
            std::perror("Cannot lock the onebox");
            return false;
        }
        if (!fs::is_regular_file(root / ".opensf-onebox") || !fs::is_directory(store) ||
            fs::is_symlink(root) || fs::is_symlink(store))
        {
            std::cerr << "No local image store. Run python3 opensf/onebox/onebox.py setup first.\n";
            return false;
        }
        return action(store, name);
    }

    bool ValidPackage(fs::path const & path)
    {
        if (fs::is_symlink(path) || !fs::is_directory(path))
        {
            std::cerr << "Expected a package directory, not a symlink or missing path: " << path << '\n';
            return false;
        }
        if (!fs::is_regular_file(path / "ApplicationManifest.xml"))
        {
            std::cerr << "Expected ApplicationManifest.xml in " << path << '\n';
            return false;
        }
        for (auto const & file : fs::recursive_directory_iterator(path))
        {
            if (file.is_symlink() || (!file.is_directory() && !file.is_regular_file()))
            {
                std::cerr << "Unsupported package entry: " << file.path() << '\n';
                return false;
            }
        }
        return true;
    }

    bool RemoveUpload(fs::path const & store, std::string const & name)
    {
        auto package = store / name;
        if (!ValidPackage(package)) { return false; }
        ComPointer<IFabricApplicationManagementClient3> client;
        if (!Connect(client, IID_IFabricApplicationManagementClient3) ||
            !Check(client->RemoveApplicationPackage(StringUtility::Utf8ToUtf16("file:" + store.string()).c_str(),
                StringUtility::Utf8ToUtf16(name).c_str()), "RemoveApplicationPackage"))
        {
            return false;
        }
        std::cout << "Removed upload " << name << '\n';
        return true;
    }

    bool Upload(fs::path const & store, std::string const & name, fs::path const & path)
    {
        auto const source = fs::canonical(path);
        auto const destination = store / name;
        // CopyApplicationPackage overwrites its destination. Keep package trees disjoint.
        if (fs::exists(destination) || fs::is_symlink(destination))
        {
            std::cerr << "Package already exists: " << destination << ". Choose a new store name.\n";
            return false;
        }
        auto const relativeStore = fs::canonical(store).lexically_relative(source);
        if (relativeStore.empty() || *relativeStore.begin() != "..")
        {
            std::cerr << "The package directory cannot contain the image store\n";
            return false;
        }
        if (!ValidPackage(path)) { return false; }

        ComPointer<IFabricApplicationManagementClient3> client;
        if (!Connect(client, IID_IFabricApplicationManagementClient3) ||
            !Check(client->CopyApplicationPackage(StringUtility::Utf8ToUtf16("file:" + store.string()).c_str(),
                StringUtility::Utf8ToUtf16(source.string()).c_str(), StringUtility::Utf8ToUtf16(name).c_str()),
                "CopyApplicationPackage"))
        {
            return false;
        }
        std::cout << "Uploaded " << destination.string() << '\n';
        return true;
    }

public:
    int Run(int argc, char ** argv)
    {
        CLI::App app{"OpenSF native client"};
        app.require_subcommand(1, 1);
        app.add_option("--gateway", gateway_, "Gateway host:port")->capture_default_str();
        auto identity = app.add_option("--identity", identity_, "Combined PEM identity directory")
            ->check(CLI::ExistingDirectory);
        auto thumbprint = [](std::string const & pin) -> std::string {
            if (pin.size() == 40 && pin.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos) return {};
            return "Expected a 40-digit hexadecimal SHA-1 thumbprint";
        };
        auto local = app.add_option("--client-thumbprint", clientPin_, "Local identity thumbprint")->check(thumbprint);
        auto remote = app.add_option("--gateway-thumbprint", gatewayPin_, "Allowed gateway thumbprint")->check(thumbprint);
        identity->needs(local)->needs(remote);
        local->needs(identity);
        remote->needs(identity);

        std::function<bool()> run;
        auto group = [&](char const * name) {
            return app.add_subcommand(name)->require_subcommand(1, 1)->fallthrough();
        };
        auto command = [&](CLI::App * parent, char const * name, std::function<bool()> action) {
            auto leaf = parent->add_subcommand(name)->fallthrough();
            // Do not issue writes until the entire command line has been validated.
            leaf->callback([&run, action = std::move(action)] { run = action; });
            return leaf;
        };
        auto wide = [](std::string const & text) { return StringUtility::Utf8ToUtf16(text); };
        std::string uri, type, version, storeName, directory, partition, node;
        std::vector<std::string> parameters;
        command(group("node"), "list", [&] { return ListNodes(); });
        command(group("cluster"), "health", [&] { return ClusterHealth(); });

        auto names = group("name");
        for (auto [verb, action] : {std::pair{"exists", NameAction::Exists}, {"create", NameAction::Create},
                                   {"delete", NameAction::Delete}})
        {
            command(names, verb, [&, action] { return Name(action, wide(uri)); })
                ->add_option("fabric-uri", uri)->required();
        }

        auto apps = group("app");
        command(apps, "list", [&] { return ListApplications(); });
        command(apps, "types", [&] { return ListApplicationTypes(); });
        auto upload = command(apps, "upload", [&] {
            return WithStore(storeName, [&](auto const & store, auto const & name) { return Upload(store, name, directory); });
        });
        upload->add_option("package-directory", directory)->required();
        upload->add_option("store-name", storeName)->required();
        command(apps, "remove-upload", [&] {
            return WithStore(storeName, [&](auto const & store, auto const & name) { return RemoveUpload(store, name); });
        })->add_option("store-name", storeName)->required();
        command(apps, "provision", [&] {
            return WithStore(storeName, [&](auto const &, auto const & name) { return Provision(name); });
        })->add_option("store-name", storeName)->required();
        auto unprovision = command(apps, "unprovision", [&] { return Unprovision(wide(type), wide(version)); });
        unprovision->add_option("type", type)->required();
        unprovision->add_option("version", version)->required();
        auto create = command(apps, "create", [&] {
            return CreateApplication(wide(uri), wide(type), wide(version), parameters);
        });
        create->add_option("fabric-uri", uri)->required();
        create->add_option("type", type)->required();
        create->add_option("version", version)->required();
        create->add_option("parameters", parameters, "Name=Value ...");
        command(apps, "delete", [&] { return DeleteApplication(wide(uri)); })->add_option("fabric-uri", uri)->required();

        auto services = group("service");
        command(services, "list", [&] { return ListServices(wide(uri)); })->add_option("fabric-uri", uri)->required();
        command(services, "resolve", [&] { return ResolveService(wide(uri)); })->add_option("service-uri", uri)->required();
        command(group("partition"), "list", [&] { return ListPartitions(wide(uri)); })->add_option("service-uri", uri)->required();
        command(group("replica"), "list", [&] { return ListReplicas(wide(partition)); })->add_option("partition-id", partition)->required();
        auto packages = command(group("code-package"), "list", [&] { return ListCodePackages(wide(node), wide(uri)); });
        packages->add_option("node-name", node)->required();
        packages->add_option("application-uri", uri)->required();

        try
        {
            app.parse(argc, argv);
        }
        catch (CLI::ParseError const & error)
        {
            return app.exit(error) == 0 ? 0 : 2;
        }
        return run() ? 0 : 1;
    }
};

int main(int argc, char ** argv)
{
    try
    {
        return Commands().Run(argc, argv);
    }
    catch (fs::filesystem_error const & error)
    {
        std::cerr << "File operation failed: " << error.what() << '\n';
        return 1;
    }
    catch (std::range_error const & error)
    {
        std::cerr << "Invalid UTF-8 in command argument: " << error.what() << '\n';
        return 1;
    }
}
