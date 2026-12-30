#include <cerrno>
#include <csignal>
#include <fstream>
#include <set>
#include <spawn.h>
#include <sys/wait.h>
#include "Common/Directory.h"
#include "Common/Environment.h"
#include "Common/FileChangeMonitor.h"
#include "Common/TestPortHelper.h"
#include "FabricNode/fabricnode.h"
#include "Federation/FederationConfig.h"
#include "Naming/GatewayClientTypes.h"
#include "ServiceModel/EntityHealthTypes.h"
#include "ServiceModel/HealthQueryTypes.h"
#include "api/definitions/IResolvedServicePartitionResult.h"
#include "client/ClientApiTypes.h"
#include "ktllogger/LoggerNodeTypes.h"
#include "Transport/UnreliableTransportTypes.h"
#include "Transport/UnreliableTransportConfig.h"
#include "Management/ImageModel/RunLayoutSpecification.h"
#include "Management/ImageModel/StoreLayoutSpecification.h"
#include "../../imagebuilder/NativeImageBuilder.h"

import boost.ut;
import opensf.win32.errors;
import opensf.win32.scalars;
import opensf.common.tracing;

namespace FabricNodeTests
{
    using namespace Common;
    using namespace Fabric;
    using boost::ut::eq;
    using boost::ut::expect;
    using boost::ut::fatal;

    static AsyncOperationSPtr Wait(auto begin, TimeSpan timeout = TimeSpan::FromSeconds(30))
    {
        auto done = std::make_shared<ManualResetEvent>();
        auto operation = begin([done](AsyncOperationSPtr const &) { done->Set(); });
        expect(done->WaitOne(timeout + TimeSpan::FromSeconds(5))) << fatal;
        return operation;
    }

    static void ReadWhenReady(char const * operation, TimeSpan timeout, auto read)
    {
        // The gateway can be ready before service primaries finish recovery. It maps
        // NotPrimary to OperationCanceled. Retry reads only, never writes.
        TimeoutHelper deadline(timeout);
        for (;;)
        {
            auto result = read(deadline.GetRemainingTime());
            bool retry = result.IsError(ErrorCodeValue::OperationCanceled) ||
                result.IsError(ErrorCodeValue::GatewayUnreachable) ||
                result.IsError(ErrorCodeValue::ServiceOffline) ||
                result.IsError(ErrorCodeValue::HealthEntityNotFound);
            if (!retry || deadline.IsExpired)
            {
                expect(result.IsSuccess()) << formatString("{0}: {1}", operation, result) << fatal;
                return;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
    }

    static bool NameExists(Api::IPropertyManagementClientPtr const & names, NamingUri const & name, TimeSpan timeout)
    {
        bool found = false;
        ReadWhenReady("NameExists", timeout, [&](TimeSpan remaining) {
            auto check = Wait([&](AsyncCallback const & callback) {
                return names->BeginNameExists(name, remaining, callback, nullptr);
            }, remaining);
            return names->EndNameExists(check, found);
        });
        return found;
    }

    static ErrorCode TryCreateName(Api::IPropertyManagementClientPtr const & names, NamingUri const & name, TimeSpan timeout)
    {
        auto create = Wait([&](AsyncCallback const & callback) {
            return names->BeginCreateName(name, timeout, callback, nullptr);
        }, timeout);
        return names->EndCreateName(create);
    }

    static void CreateName(Api::IPropertyManagementClientPtr const & names, NamingUri const & name)
    {
        auto error = TryCreateName(names, name, TimeSpan::FromSeconds(30));
        expect(error.IsSuccess()) << formatString("CreateName: {0}", error) << fatal;
    }

    static void CheckInstanceManifests(std::wstring const & imageStore)
    {
        std::wstring const type = L"OpenSfEchoApp";
        std::wstring const id = L"OpenSfEchoApp_App0";
        Management::ImageModel::StoreLayoutSpecification output(Path::Combine(imageStore, L"Build"));
        expect(Directory::Create2(output.GetApplicationInstanceFolder(type, id)).IsSuccess()) << fatal;
        OpenSF::NativeImageBuilder builder;
        expect(builder.PrepareInstance(type, L"1.0", id, NamingUri(L"/Example")).IsSuccess()) << fatal;
        expect(builder.WriteInstance(output).IsSuccess()) << fatal;

        ServiceModel::ApplicationInstanceDescription instance;
        expect(instance.FromXml(output.GetApplicationInstanceFile(type, id, L"1")).IsSuccess()) << fatal;
        expect(instance.NameUri == L"fabric:/Example");
        expect(instance.ServiceTemplates.empty());
        expect(eq(instance.DefaultServices.size(), 1u)) << fatal;
        expect(instance.DefaultServices.front().Name == L"OpenSfEcho");
        expect(eq(instance.DefaultServices.front().DefaultService.InstanceCount, 1));
        expect(eq(instance.ServicePackageReferences.size(), 1u)) << fatal;
        auto const & reference = instance.ServicePackageReferences.front();
        ServiceModel::ServicePackageDescription service;
        expect(service.FromXml(output.GetServicePackageFile(type, id, reference.Name,
            reference.RolloutVersionValue.ToString())).IsSuccess()) << fatal;
        expect(service.DigestedResources.DigestedEndpoints.empty());
        expect(eq(service.DigestedCodePackages.size(), 1u)) << fatal;
        auto const & entry = service.DigestedCodePackages.front().CodePackage.EntryPoint.ExeEntryPoint;
        expect(entry.Program == L"FabricTypeHost");
        expect(entry.Arguments == L"-type:OpenSfEchoType");

        ServiceModel::ApplicationPackageDescription app;
        expect(ServiceModel::Parser::ParseApplicationPackage(output.GetApplicationPackageFile(type, id,
            instance.ApplicationPackageReference.RolloutVersionValue.ToString()), app).IsSuccess()) << fatal;
        expect(app.ApplicationId == id);
        expect(app.DigestedEnvironment.Principals.Users.empty());
        expect(app.DigestedEnvironment.Principals.Groups.empty());

        OpenSF::NativeImageBuilder scaled;
        expect(scaled.PrepareInstance(type, L"1.0", id, NamingUri(L"/Example"), {{L"Count", L"2"}}).IsSuccess()) << fatal;
        expect(scaled.WriteInstance(output).IsSuccess()) << fatal;
        ServiceModel::ApplicationInstanceDescription updated;
        expect(updated.FromXml(output.GetApplicationInstanceFile(type, id, L"1")).IsSuccess()) << fatal;
        expect(eq(updated.DefaultServices.size(), 1u)) << fatal;
        expect(eq(updated.DefaultServices.front().DefaultService.InstanceCount, 2));
        for (auto const & parameter : std::map<std::wstring, std::wstring>{{L"Count", L"0"}, {L"Unknown", L"1"}})
        {
            OpenSF::NativeImageBuilder invalid;
            auto error = invalid.PrepareInstance(type, L"1.0", id, NamingUri(L"/Example"), {parameter});
            expect(error.IsError(ErrorCodeValue::ImageBuilderValidationError));
        }
    }

    static void CheckManagement(
        Api::IClientFactoryPtr const & factory,
        Api::IQueryClientPtr const & client,
        std::wstring const & nodeName,
        std::wstring const & imageStore)
    {
        auto const timeout = TimeSpan::FromSeconds(30);
        std::vector<ServiceModel::ApplicationTypeQueryResult> types;
        ReadWhenReady("GetApplicationTypeList", timeout, [&](TimeSpan remaining) {
            auto query = Wait([&](AsyncCallback const & callback) {
                return client->BeginGetApplicationTypeList(L"", remaining, callback, nullptr);
            }, remaining);
            return client->EndGetApplicationTypeList(query, types);
        });
        expect(types.empty());

        Api::IApplicationManagementClientPtr apps;
        expect(factory->CreateApplicationManagementClient(apps).IsSuccess()) << fatal;
        FABRIC_PROVISION_APPLICATION_TYPE_DESCRIPTION description = { L"TestPackage", false, nullptr };
        Management::ClusterManager::ProvisionApplicationTypeDescription provision;
        expect(provision.FromPublicApi(description).IsSuccess()) << fatal;
        auto provisionType = [&] {
            auto request = Wait([&](AsyncCallback const & callback) {
                return apps->BeginProvisionApplicationType(provision, timeout, callback, nullptr);
            });
            return apps->EndProvisionApplicationType(request);
        };
        auto package = Path::Combine(imageStore, L"TestPackage");
        expect(Directory::Copy(StringUtility::Utf8ToUtf16(SF_TEST_PACKAGE), package, false).IsSuccess()) << fatal;
        auto program = Path::Combine(package, L"Echo/Code/FabricTypeHost");
        expect(File::Delete2(program).IsSuccess()) << fatal;
        auto error = provisionType();
        expect(error.IsError(ErrorCodeValue::ImageBuilderValidationError)) << formatString("Missing code: {0}", error) << fatal;
        auto original = Path::Combine(StringUtility::Utf8ToUtf16(SF_TEST_PACKAGE), L"Echo/Code/FabricTypeHost");
        expect(File::Copy(original, program, false).IsSuccess()) << fatal;
        error = provisionType();
        expect(error.IsSuccess()) << formatString("Provision: {0}", error) << fatal;
        auto query = Wait([&](AsyncCallback const & callback) {
            return client->BeginGetApplicationTypeList(L"", timeout, callback, nullptr);
        });
        expect(client->EndGetApplicationTypeList(query, types).IsSuccess()) << fatal;
        expect(eq(types.size(), 1u)) << fatal;
        expect(types.front().ApplicationTypeName == L"OpenSfEchoApp");
        expect(types.front().ApplicationTypeVersion == L"1.0");
        expect(types.front().Status == ServiceModel::ApplicationTypeStatus::Available);

        std::wstring manifest;
        auto getApp = Wait([&](AsyncCallback const & callback) {
            return apps->BeginGetApplicationManifest(L"OpenSfEchoApp", L"1.0", timeout, callback, nullptr);
        });
        expect(apps->EndGetApplicationManifest(getApp, manifest).IsSuccess()) << fatal;
        expect(manifest.find(L"OpenSfEchoApp") != std::wstring::npos);
        Api::IServiceManagementClientPtr services;
        expect(factory->CreateServiceManagementClient(services).IsSuccess()) << fatal;
        auto getService = Wait([&](AsyncCallback const & callback) {
            return services->BeginGetServiceManifest(L"OpenSfEchoApp", L"1.0", L"Echo", timeout, callback, nullptr);
        });
        expect(services->EndGetServiceManifest(getService, manifest).IsSuccess()) << fatal;
        expect(manifest.find(L"OpenSfEchoType") != std::wstring::npos);
        CheckInstanceManifests(imageStore);

        // A new manifest version can still share the first version's executable.
        auto updateVersion = [&](std::wstring const & file, std::string const & attribute)
        {
            auto path = StringUtility::Utf16ToUtf8(Path::Combine(package, file));
            std::ifstream input(path);
            std::string xml(std::istreambuf_iterator<char>(input), {});
            input.close();
            StringUtility::Replace(xml, attribute + "=\"1.0\"", attribute + "=\"2.0\"");
            std::ofstream output(path);
            output << xml;
            output.close();
            expect(output.good()) << fatal;
        };
        updateVersion(L"ApplicationManifest.xml", "ApplicationTypeVersion");
        updateVersion(L"ApplicationManifest.xml", "ServiceManifestVersion");
        updateVersion(L"Echo/ServiceManifest.xml", "Name=\"Echo\" Version");
        expect(provisionType().IsSuccess()) << fatal;
        auto unprovision = [&](std::wstring const & version)
        {
            Management::ClusterManager::UnprovisionApplicationTypeDescription remove(L"OpenSfEchoApp", version, false);
            auto request = Wait([&](AsyncCallback const & callback) {
                return apps->BeginUnprovisionApplicationType(remove, timeout, callback, nullptr);
            });
            auto result = apps->EndUnprovisionApplicationType(request);
            expect(result.IsSuccess()) << formatString("Unprovision: {0}", result) << fatal;
        };
        Management::ImageModel::StoreLayoutSpecification layout(imageStore);
        unprovision(L"1.0");
        expect(!File::Exists(layout.GetApplicationManifestFile(L"OpenSfEchoApp", L"1.0")));
        expect(!File::Exists(layout.GetServiceManifestFile(L"OpenSfEchoApp", L"Echo", L"1.0")));
        expect(File::Exists(layout.GetServiceManifestFile(L"OpenSfEchoApp", L"Echo", L"2.0")));
        expect(File::Exists(Path::Combine(layout.GetCodePackageFolder(L"OpenSfEchoApp", L"Echo", L"Code", L"1.0"), L"FabricTypeHost")));
        unprovision(L"2.0");
        expect(!Directory::Exists(layout.GetApplicationTypeFolder(L"OpenSfEchoApp")));
        expect(File::Exists(program));

        Api::IHealthClientPtr health;
        expect(factory->CreateHealthClient(health).IsSuccess()) << fatal;
        ServiceModel::NodeHealthQueryDescription nodeQuery(std::wstring(nodeName), nullptr);
        ServiceModel::NodeHealth nodeHealth;
        ReadWhenReady("GetNodeHealth", timeout, [&](TimeSpan remaining) {
            auto check = Wait([&](AsyncCallback const & callback) {
                return health->BeginGetNodeHealth(nodeQuery, remaining, callback, nullptr);
            }, remaining);
            return health->EndGetNodeHealth(check, nodeHealth);
        });
        expect(nodeHealth.NodeName == nodeQuery.NodeName);
        expect(!nodeHealth.Events.empty());
        expect(nodeHealth.AggregatedHealthState == FABRIC_HEALTH_STATE_OK ||
            nodeHealth.AggregatedHealthState == FABRIC_HEALTH_STATE_WARNING ||
            nodeHealth.AggregatedHealthState == FABRIC_HEALTH_STATE_ERROR);
    }

    static void RejectInvalidSharedLogSize()
    {
        auto root = std::make_shared<ComponentRoot>();
        auto config = std::make_shared<FabricNodeConfig>();
        config->WorkingDir = Directory::GetCurrentDirectory();
        config->SharedLogFileSizeInMB = 1;
        auto logger = std::make_shared<KtlLogger::KtlLoggerNode>(*root, config->WorkingDir, config);
        KFinally([&] { logger->Abort(); });
        auto open = Wait([&](AsyncCallback const & callback) {
            return logger->BeginOpen(TimeSpan::FromSeconds(10), callback, root->CreateAsyncOperationRoot());
        });
        expect(logger->EndOpen(open).ToHResult() == opensf::win32::FromNt(STATUS_INVALID_PARAMETER));
    }

    static void SingleNodeLoopback()
    {
        auto const relativeRoot = Guid::NewGuid().ToString();
        auto const root = Path::Combine(Directory::GetCurrentDirectory(), relativeRoot);
        expect(Directory::Create2(root).IsSuccess()) << fatal;
        KFinally([&] { expect(Directory::Delete(root, true).IsSuccess()); });
        expect(unsetenv("FabricActivatorAddress") == 0) << fatal;
        expect(Environment::SetEnvironmentVariable(L"FabricDataRoot", root)) << fatal;
        expect(Environment::SetEnvironmentVariable(L"FabricLogRoot", root)) << fatal;
        auto const imageStore = Path::Combine(root, L"ImageStore");
        expect(Directory::Create2(imageStore).IsSuccess()) << fatal;
        Management::ManagementConfig::GetConfig().ImageStoreConnectionString = SecureString(L"file:" + imageStore);

        USHORT port;
        TestPortHelper::GetPorts(3, port);
        auto config = std::make_shared<FabricNodeConfig>();
        config->WorkingDir = Path::Combine(relativeRoot, L"Node0");
        config->InstanceName = L"nodeid:0";
        config->IPAddressOrFQDN = L"127.0.0.1";
        config->NodeAddress = wformatString("127.0.0.1:{0}", port);
        config->LeaseAgentAddress = wformatString("127.0.0.1:{0}", port + 1);
        config->ClientConnectionAddress = wformatString("127.0.0.1:{0}", port + 2);
        config->RuntimeServiceAddress = L"127.0.0.1:0";
        config->GatewayIpcAddress = L"127.0.0.1:0";
        Federation::VoteConfig votes;
        votes.emplace_back(Federation::NodeId::MinNodeId, Federation::Constants::SeedNodeVoteType, config->NodeAddress);
        Federation::FederationConfig::GetConfig().Votes = votes;
        KFinally([&] {
            expect(Transport::UnreliableTransportConfig::GetConfig().Test_StopMonitoring(config->NodeId).IsSuccess());
        });

        auto failed = std::make_shared<ManualResetEvent>();
        auto ready = std::make_shared<ManualResetEvent>();
        auto const timeout = TimeSpan::FromSeconds(30);
        auto open = Wait([&](AsyncCallback const & callback) {
            return FabricNode::BeginCreateAndOpen(config, timeout, callback,
                [failed](EventArgs const &) { failed->Set(); },
                [ready](EventArgs const &) { ready->Set(); });
        });
        FabricNodeSPtr node;
        auto error = FabricNode::EndCreateAndOpen(open, node);
        expect(error.IsSuccess()) << formatString("FabricNode open: {0}", error) << fatal;
        KFinally([&] { node->Abort(); });
        expect(!node->IsInZombieMode) << fatal;
        expect(ready->WaitOne(timeout)) << fatal;
        {
            Api::IClientFactoryPtr factory;
            expect(Client::ClientFactory::CreateClientFactory({config->ClientConnectionAddress}, factory).IsSuccess()) << fatal;
            Api::IQueryClientPtr client;
            expect(factory->CreateQueryClient(client).IsSuccess()) << fatal;
            auto request = Wait([&](AsyncCallback const & callback) {
                return client->BeginGetNodeList(L"", L"", TimeSpan::FromSeconds(10), callback, nullptr);
            });
            std::vector<ServiceModel::NodeQueryResult> nodes;
            ServiceModel::PagingStatusUPtr paging;
            error = client->EndGetNodeList(request, nodes, paging);
            expect(error.IsSuccess()) << formatString("GetNodeList: {0}", error) << fatal;
            expect(eq(nodes.size(), 1u)) << fatal;
            expect(nodes.front().NodeId == node->Id);
            expect(nodes.front().NodeName == config->InstanceName);
            expect(nodes.front().NodeStatus == FABRIC_QUERY_NODE_STATUS_UP);

            Api::IPropertyManagementClientPtr names;
            expect(factory->CreatePropertyManagementClient(names).IsSuccess()) << fatal;
            NamingUri const name(L"/Loopback");
            expect(!NameExists(names, name, timeout)) << fatal;
            CreateName(names, name);
            expect(NameExists(names, name, timeout));
            auto remove = Wait([&](AsyncCallback const & callback) {
                return names->BeginDeleteName(name, timeout, callback, nullptr);
            });
            expect(names->EndDeleteName(remove).IsSuccess()) << fatal;
            expect(!NameExists(names, name, timeout));
            CheckManagement(factory, client, config->InstanceName, imageStore);
        }
        auto close = Wait([&](AsyncCallback const & callback) {
            return node->BeginClose(timeout, callback, nullptr);
        });
        error = node->EndClose(close);
        expect(error.IsSuccess()) << formatString("FabricNode close: {0}", error) << fatal;
        expect(node->State.Value == FabricComponentState::Closed);
        expect(!failed->WaitOne(TimeSpan::Zero));
    }

    class ChildProcess
    {
        DENY_COPY(ChildProcess)

    public:
        ChildProcess(std::wstring const & folder, std::string executable)
            : directory(folder), executable_(std::move(executable))
        {
            expect(Directory::Create2(folder).IsSuccess()) << fatal;
        }

        ~ChildProcess()
        {
            if (pid_ > 0 && waitpid(pid_, nullptr, WNOHANG) == 0)
            {
                expect(eq(kill(pid_, SIGKILL), 0));
                while (waitpid(pid_, nullptr, 0) < 0 && errno == EINTR) {}
            }
        }

        void Start()
        {
            expect(eq(pid_, -1)) << fatal;
            auto const dir = StringUtility::Utf16ToUtf8(directory);
            posix_spawn_file_actions_t actions;
            expect(eq(posix_spawn_file_actions_init(&actions), 0)) << fatal;
            KFinally([&] { posix_spawn_file_actions_destroy(&actions); });
            expect(eq(posix_spawn_file_actions_addchdir_np(&actions, dir.c_str()), 0)) << fatal;
            std::string dataRoot = "FabricDataRoot=" + dir;
            std::string logRoot = "FabricLogRoot=" + dir;
            std::string configFile = "FabricConfigFileName=" + dir + "/Fabric.cfg";
            char * env[] = {dataRoot.data(), logRoot.data(), configFile.data(), nullptr};
            char * args[] = {executable_.data(), nullptr};
            expect(eq(posix_spawn(&pid_, executable_.c_str(), &actions, nullptr, args, env), 0)) << fatal;
        }

        void Stop(int signal = SIGTERM)
        {
            expect(pid_ > 0) << fatal;
            expect(eq(kill(pid_, signal), 0)) << fatal;
        }

        void WaitForExit(int expectedSignal = 0)
        {
            int status = 0;
            TimeoutHelper deadline(TimeSpan::FromSeconds(45));
            pid_t result;
            do
            {
                result = waitpid(pid_, &status, WNOHANG);
                if (result == 0) { std::this_thread::sleep_for(std::chrono::milliseconds(100)); }
            }
            while ((result == 0 || (result < 0 && errno == EINTR)) && !deadline.IsExpired);
            expect(eq(result, pid_)) << fatal;
            pid_ = -1;
            if (expectedSignal)
            {
                expect(WIFSIGNALED(status)) << fatal;
                expect(eq(WTERMSIG(status), expectedSignal)) << fatal;
            }
            else
            {
                expect(WIFEXITED(status)) << fatal;
                expect(eq(WEXITSTATUS(status), 0)) << fatal;
            }
        }

        void WaitForRegistration()
        {
            TimeoutHelper deadline(TimeSpan::FromSeconds(30));
            auto const marker = Path::Combine(directory, L"Registered");
            while (!File::Exists(marker))
            {
                int status;
                auto result = waitpid(pid_, &status, WNOHANG);
                if (result == pid_)
                {
                    pid_ = -1;
                    expect(false) << "Service host exited before registration, wait status: " << status << fatal;
                }
                expect(result == 0 || errno == EINTR) << fatal;
                expect(!deadline.IsExpired) << "Service factory registration timed out" << fatal;
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }

        std::wstring const directory;

    private:
        std::string executable_;
        pid_t pid_ = -1;
    };

    class NodeProcess : public ChildProcess
    {
    public:
        NodeProcess(std::wstring const & root, USHORT firstPort, int index, int count, USHORT runtimePort = 0)
            : ChildProcess(Path::Combine(root, wformatString("Node{0}", index)), SF_NODE_EXE)
            , address(wformatString("127.0.0.1:{0}", firstPort + index * 3 + 2))
        {
            expect(Directory::Create2(Path::Combine(directory, L"ImageStore")).IsSuccess()) << fatal;
            auto const port = firstPort + index * 3;
            std::ifstream settings(StringUtility::Utf16ToUtf8(Environment::GetExecutableFileName()) +
                (count == 1 ? ".exe.cfg" : ".cluster.cfg"));
            expect(settings.good()) << fatal;
            std::ofstream config(StringUtility::Utf16ToUtf8(directory) + "/Fabric.cfg");
            config << settings.rdbuf()
                   << "\n[FabricNode]\nNodeId=" << index << "\nInstanceName=nodeid:" << index
                   << "\nWorkingDir=Data\nIPAddressOrFQDN=127.0.0.1"
                   << "\nNodeAddress=127.0.0.1:" << port << "\nLeaseAgentAddress=127.0.0.1:" << port + 1
                   << "\nClientConnectionAddress=127.0.0.1:" << port + 2
                   << "\nRuntimeServiceAddress=127.0.0.1:" << runtimePort << "\nGatewayIpcAddress=127.0.0.1:0\n[Votes]\n";
            for (int seed = 0; seed < count; ++seed)
            {
                config << seed << "=SeedNode,127.0.0.1:" << firstPort + seed * 3 << "\n";
            }
            config << "[Management]\nImageStoreConnectionString=file:./ImageStore\n";
            config.close();
            expect(config.good()) << fatal;
        }

        std::wstring const address;
    };

    static void CheckEcho(std::wstring const & address)
    {
        using namespace Transport;
        auto root = std::make_shared<ComponentRoot>();
        auto client = DatagramTransportFactory::CreateTcpClient();
        RequestReply requests(*root, client);
        Demuxer demuxer(*root, client);
        requests.Open();
        demuxer.SetReplyHandler(requests);
        KFinally([&] { client->Stop(); demuxer.Abort(); requests.Close(); });
        expect(demuxer.Open().IsSuccess()) << fatal;
        expect(client->Start().IsSuccess()) << fatal;
        auto target = client->ResolveTarget(address);
        expect(target != nullptr) << fatal;
        auto message = std::make_unique<Message>();
        message->Headers.Add(ActionHeader(L"Echo"));
        auto request = Wait([&](AsyncCallback const & callback) {
            return requests.BeginRequest(std::move(message), target, TimeSpan::FromSeconds(10), callback);
        });
        MessageUPtr reply;
        auto error = requests.EndRequest(request, reply);
        expect(error.IsSuccess()) << formatString("Echo: {0}", error) << fatal;
        expect(reply && reply->Action == L"EchoReply") << fatal;
    }

    static void StatelessServiceHost()
    {
        auto const root = Path::Combine(Directory::GetCurrentDirectory(), Guid::NewGuid().ToString());
        KFinally([&] { expect(Directory::Delete(root, true).IsSuccess()); });
        USHORT port;
        TestPortHelper::GetPorts(4, port);
        NodeProcess node(root, port, 0, 1, port + 3);
        node.Start();
        Api::IClientFactoryPtr factory;
        expect(Client::ClientFactory::CreateClientFactory({node.address}, factory).IsSuccess()) << fatal;
        Api::IPropertyManagementClientPtr names;
        expect(factory->CreatePropertyManagementClient(names).IsSuccess()) << fatal;
        NamingUri const name(L"/OpenSfEcho");
        expect(!NameExists(names, name, TimeSpan::FromSeconds(60))) << fatal;

        auto const folder = Path::Combine(root, L"Host");
        ChildProcess host(folder, SF_HOST_EXE);
        std::ofstream config(StringUtility::Utf16ToUtf8(folder) + "/Fabric.cfg");
        config << "[FabricNode]\nRuntimeServiceAddress=127.0.0.1:" << port + 3
               << "\n[Trace/File]\nLevel=4\nPath=Host\n";
        config.close();
        expect(config.good()) << fatal;
        host.Start();
        host.WaitForRegistration();

        Api::IServiceManagementClientPtr services;
        expect(factory->CreateServiceManagementClient(services).IsSuccess()) << fatal;
        FABRIC_STATELESS_SERVICE_DESCRIPTION service = {};
        service.ServiceName = L"fabric:/OpenSfEcho";
        service.ServiceTypeName = L"OpenSfEchoType";
        service.PartitionScheme = FABRIC_PARTITION_SCHEME_SINGLETON;
        service.InstanceCount = 1;
        ServiceModel::PartitionedServiceDescWrapper description;
        expect(description.FromPublicApi({FABRIC_SERVICE_DESCRIPTION_KIND_STATELESS, &service}).IsSuccess()) << fatal;
        auto const timeout = TimeSpan::FromSeconds(30);
        auto create = Wait([&](AsyncCallback const & callback) {
            return services->BeginCreateService(description, timeout, callback, nullptr);
        });
        auto error = services->EndCreateService(create);
        expect(error.IsSuccess()) << formatString("CreateService: {0}", error) << fatal;

        Api::IResolvedServicePartitionResultPtr result;
        Naming::PartitionKey key;
        ReadWhenReady("ResolveServicePartition", timeout, [&](TimeSpan remaining) {
            auto resolve = Wait([&](AsyncCallback const & callback) {
                return services->BeginResolveServicePartition(name, key, nullptr, remaining, callback, nullptr);
            }, remaining);
            return services->EndResolveServicePartition(resolve, result);
        });
        expect(result.get() != nullptr) << fatal;
        auto const & locations = result->GetServiceReplicaSet().ReplicaLocations;
        expect(eq(locations.size(), 1u)) << fatal;
        std::clog << formatString("Resolved stateless service: {0}", locations.front()) << '\n';
        CheckEcho(locations.front());

        ServiceModel::DeleteServiceDescription deletion(name);
        auto remove = Wait([&](AsyncCallback const & callback) {
            return services->BeginDeleteService(deletion, timeout, callback, nullptr);
        });
        error = services->EndDeleteService(remove);
        expect(error.IsSuccess()) << formatString("DeleteService: {0}", error) << fatal;
        host.WaitForExit();
        node.Stop();
        node.WaitForExit();
    }

    static void NamingSurvivesProcessRestart()
    {
        auto const root = Path::Combine(Directory::GetCurrentDirectory(), Guid::NewGuid().ToString());
        KFinally([&] { expect(Directory::Delete(root, true).IsSuccess()); });
        USHORT port;
        TestPortHelper::GetPorts(3, port);
        NodeProcess node(root, port, 0, 1);
        NamingUri const name(L"/PersistentName");
        for (int boot = 0; boot < 2; ++boot)
        {
            node.Start();
            Api::IClientFactoryPtr factory;
            expect(Client::ClientFactory::CreateClientFactory({node.address}, factory).IsSuccess()) << fatal;
            Api::IPropertyManagementClientPtr names;
            expect(factory->CreatePropertyManagementClient(names).IsSuccess()) << fatal;
            expect(eq(NameExists(names, name, TimeSpan::FromSeconds(90)), boot == 1)) << fatal;
            if (boot == 0) { CreateName(names, name); }
            node.Stop();
            node.WaitForExit();
        }
    }

    struct NamingReplicaSet
    {
        int primary = -1;
        std::set<FABRIC_REPLICA_ID> secondaries;
    };

    static NamingReplicaSet WaitForNamingReplicas(Api::IQueryClientPtr const & client, int stopped = -1)
    {
        auto const partition = Reliability::ConsistencyUnitId::NamingIdRange->CreateReservedGuid(0);
        std::set<std::wstring> expected;
        for (int i = 0; i < 3; ++i)
        {
            if (i != stopped) { expected.insert(wformatString("nodeid:{0}", i)); }
        }
        TimeoutHelper deadline(TimeSpan::FromSeconds(120));
        while (!deadline.IsExpired)
        {
            auto query = Wait([&](AsyncCallback const & callback) {
                return client->BeginGetReplicaList(partition, 0, FABRIC_QUERY_SERVICE_REPLICA_STATUS_FILTER_READY,
                    L"", TimeSpan::FromSeconds(10), callback, nullptr);
            });
            std::vector<ServiceModel::ServiceReplicaQueryResult> replicas;
            ServiceModel::PagingStatusUPtr paging;
            auto error = client->EndGetReplicaList(query, replicas, paging);
            if (error.IsSuccess())
            {
                NamingReplicaSet result;
                std::set<std::wstring> ready;
                for (auto const & replica : replicas)
                {
                    if (replica.ReplicaRole == FABRIC_REPLICA_ROLE_PRIMARY)
                    {
                        expect(eq(result.primary, -1)) << fatal;
                        for (int i = 0; i < 3; ++i)
                        {
                            if (replica.NodeName == wformatString("nodeid:{0}", i)) { result.primary = i; }
                        }
                    }
                    else if (replica.ReplicaRole == FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY)
                    {
                        result.secondaries.insert(replica.ReplicaId);
                    }
                    else { continue; }
                    ready.insert(replica.NodeName);
                }
                if (result.primary >= 0 && ready == expected && result.secondaries.size() + 1 == expected.size())
                {
                    std::clog << "Naming primary: nodeid:" << result.primary << ", ready replicas: " << ready.size() << '\n';
                    return result;
                }
            }
            else
            {
                expect(error.IsError(ErrorCodeValue::PartitionNotFound) ||
                    error.IsError(ErrorCodeValue::OperationCanceled) || error.IsError(ErrorCodeValue::Timeout) ||
                    error.IsError(ErrorCodeValue::GatewayUnreachable)) << formatString("GetReplicaList: {0}", error) << fatal;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        expect(false) << "Naming replica set did not converge" << fatal;
        return {};
    }

    static FABRIC_PRIMARY_REPLICATOR_STATUS_QUERY_RESULT const & GetPrimaryStatus(
        Api::IQueryClientPtr const & client, int node, TimeSpan timeout, ScopedHeap & heap)
    {
        auto const partition = Reliability::ConsistencyUnitId::NamingIdRange->CreateReservedGuid(0);
        auto const primary = wformatString("nodeid:{0}", node);
        auto query = Wait([&](AsyncCallback const & callback) {
            return client->BeginGetDeployedServiceReplicaDetail(primary, partition, 0, timeout, callback, nullptr);
        }, timeout);
        ServiceModel::DeployedServiceReplicaDetailQueryResult details;
        auto error = client->EndGetDeployedServiceReplicaDetail(query, details);
        expect(error.IsSuccess()) << formatString("GetDeployedServiceReplicaDetail: {0}", error) << fatal;
        FABRIC_DEPLOYED_SERVICE_REPLICA_DETAIL_QUERY_RESULT_ITEM item = {};
        expect(details.ToPublicApi(heap, item).IsSuccess()) << fatal;
        expect(item.Kind == FABRIC_SERVICE_KIND_STATEFUL && item.Value) << fatal;
        auto detail = static_cast<FABRIC_DEPLOYED_STATEFUL_SERVICE_REPLICA_DETAIL_QUERY_RESULT_ITEM const *>(item.Value);
        auto status = detail->ReplicatorStatus;
        expect(status && status->Role == FABRIC_REPLICA_ROLE_PRIMARY && status->Value) << fatal;
        auto info = static_cast<FABRIC_PRIMARY_REPLICATOR_STATUS_QUERY_RESULT const *>(status->Value);
        expect(info->ReplicationQueueStatus && info->RemoteReplicators) << fatal;
        expect(!info->RemoteReplicators->Count || info->RemoteReplicators->Items) << fatal;
        return *info;
    }

    static FABRIC_SEQUENCE_NUMBER WaitForReplication(Api::IQueryClientPtr const & client, NamingReplicaSet const & replicas)
    {
        // A gateway read alone does not demonstrate that a rejoining secondary caught up.
        TimeoutHelper deadline(TimeSpan::FromSeconds(30));
        while (!deadline.IsExpired)
        {
            ScopedHeap heap;
            auto const & info = GetPrimaryStatus(client, replicas.primary, deadline.GetRemainingTime(), heap);
            auto committed = info.ReplicationQueueStatus->CommittedSequenceNumber;
            std::set<FABRIC_REPLICA_ID> applied;
            for (ULONG i = 0; i < info.RemoteReplicators->Count; ++i)
            {
                auto const & remote = info.RemoteReplicators->Items[i];
                if (!remote.IsInBuild && remote.LastAppliedReplicationSequenceNumber >= committed)
                {
                    applied.insert(remote.ReplicaId);
                }
            }
            if (committed > 0 && applied == replicas.secondaries)
            {
                std::clog << "Replicas caught up: " << applied.size() << ", committed LSN: " << committed << '\n';
                return committed;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        expect(false) << "Naming secondaries did not acknowledge the committed sequence number" << fatal;
        return 0;
    }

    static void VerifyIsolatedPrimary(
        int primary, std::wstring const & address, NodeProcess & secondary1, NodeProcess & secondary2,
        NamingUri const & before, NamingUri const & pending)
    {
        Api::IClientFactoryPtr factory;
        expect(Client::ClientFactory::CreateClientFactory({address}, factory).IsSuccess()) << fatal;
        Api::IPropertyManagementClientPtr names;
        expect(factory->CreatePropertyManagementClient(names).IsSuccess()) << fatal;
        Api::IQueryClientPtr query;
        expect(factory->CreateQueryClient(query).IsSuccess()) << fatal;
        expect(NameExists(names, before, TimeSpan::FromSeconds(30))) << fatal;
        secondary1.Stop(SIGKILL);
        secondary2.Stop(SIGKILL);
        secondary1.WaitForExit(SIGKILL);
        secondary2.WaitForExit(SIGKILL);

        // Probe while the primary still has its lease. A client timeout alone
        // does not prove the write reached the replicator or failed to commit.
        auto const probe = TimeSpan::FromSeconds(3);
        ScopedHeap heap;
        auto const & start = *GetPrimaryStatus(query, primary, probe, heap).ReplicationQueueStatus;
        auto error = TryCreateName(names, pending, probe);
        expect(error.IsError(ErrorCodeValue::Timeout) || error.IsError(ErrorCodeValue::OperationCanceled)) <<
            formatString("CreateName without quorum: {0}", error) << fatal;
        auto const & end = *GetPrimaryStatus(query, primary, probe, heap).ReplicationQueueStatus;
        std::clog << formatString("CreateName without quorum: {0}, last LSN: {1}, committed: {2}",
            error, end.LastSequenceNumber, end.CommittedSequenceNumber) << '\n';
        expect(end.LastSequenceNumber > start.LastSequenceNumber) << fatal;
        expect(eq(end.CommittedSequenceNumber, start.CommittedSequenceNumber)) << fatal;
    }

    enum class NamingFailure { Graceful, Crash, QuorumLoss, QuorumLossWithoutPrimary };

    static void VerifyNamingFailover(NamingFailure failure)
    {
        auto const root = Path::Combine(Directory::GetCurrentDirectory(), Guid::NewGuid().ToString());
        KFinally([&] { expect(Directory::Delete(root, true).IsSuccess()); });
        USHORT port;
        TestPortHelper::GetPorts(9, port);
        std::vector<std::unique_ptr<NodeProcess>> nodes;
        for (int i = 0; i < 3; ++i)
        {
            nodes.push_back(std::make_unique<NodeProcess>(root, port, i, 3));
            nodes.back()->Start();
        }

        Api::IClientFactoryPtr first;
        expect(Client::ClientFactory::CreateClientFactory({nodes[0]->address}, first).IsSuccess()) << fatal;
        Api::IQueryClientPtr query;
        expect(first->CreateQueryClient(query).IsSuccess()) << fatal;
        auto initial = WaitForNamingReplicas(query);
        bool const crash = failure != NamingFailure::Graceful;
        if (crash)
        {
            // Fresh seed voters need a full lease and arbitration history to decide a crash.
            auto const & federation = Federation::FederationConfig::GetConfig();
            auto const history = federation.MaxLeaseDuration + federation.MaxArbitrationTimeout;
            std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<std::uint32_t>(history.TotalPositiveMilliseconds())));
            initial = WaitForNamingReplicas(query);
        }
        auto primary = initial.primary;

        auto & secondary1 = *nodes[(primary + 1) % 3];
        auto & secondary2 = *nodes[(primary + 2) % 3];
        Api::IClientFactoryPtr survivor;
        expect(Client::ClientFactory::CreateClientFactory({secondary1.address}, survivor).IsSuccess()) << fatal;
        Api::IQueryClientPtr liveQuery;
        expect(survivor->CreateQueryClient(liveQuery).IsSuccess()) << fatal;
        Api::IPropertyManagementClientPtr names;
        expect(survivor->CreatePropertyManagementClient(names).IsSuccess()) << fatal;
        auto const timeout = TimeSpan::FromSeconds(30);
        NamingUri const before(L"/BeforeFailover");
        NamingUri const after(L"/AfterFailover");
        NamingUri const pending(L"/WithoutQuorum");
        expect(!NameExists(names, before, timeout)) << fatal;
        CreateName(names, before);
        auto firstCommit = WaitForReplication(liveQuery, initial);
        bool const restartAll = failure == NamingFailure::QuorumLoss;
        bool const quorumLoss = restartAll || failure == NamingFailure::QuorumLossWithoutPrimary;
        if (quorumLoss)
        {
            VerifyIsolatedPrimary(primary, nodes[primary]->address, secondary1, secondary2, before, pending);
        }
        nodes[primary]->Stop(crash ? SIGKILL : SIGTERM);
        nodes[primary]->WaitForExit(crash ? SIGKILL : 0);
        if (quorumLoss)
        {
            secondary1.Start();
            secondary2.Start();
            if (restartAll) { nodes[primary]->Start(); }
            // FM can initially report the persisted, pre-crash replica roles.
            // Wait for a live Naming primary before querying the new placement.
            expect(NameExists(names, before, TimeSpan::FromSeconds(120))) << fatal;
        }
        auto remaining = WaitForNamingReplicas(liveQuery, restartAll ? -1 : primary);
        if (!quorumLoss) { expect(NameExists(names, before, timeout)) << fatal; }
        // A timed-out request can still commit once quorum returns. Reconcile
        // it through reads, never by resending the create.
        bool const pendingExists = quorumLoss && NameExists(names, pending, timeout);
        if (quorumLoss) { std::clog << "Isolated name after recovery: " << pendingExists << '\n'; }
        // Neither surviving log could have received the isolated write.
        if (quorumLoss && !restartAll) { expect(!pendingExists) << fatal; }
        auto recoveredCommit = WaitForReplication(liveQuery, remaining);
        expect(recoveredCommit >= firstCommit) << fatal;
        CreateName(names, after);
        auto quorumCommit = WaitForReplication(liveQuery, remaining);
        expect(quorumCommit > recoveredCommit) << fatal;

        if (!restartAll)
        {
            nodes[primary]->Start();
            auto restored = WaitForNamingReplicas(liveQuery);
            expect(WaitForReplication(liveQuery, restored) >= quorumCommit) << fatal;
        }
        Api::IClientFactoryPtr recovered;
        expect(Client::ClientFactory::CreateClientFactory({nodes[primary]->address}, recovered).IsSuccess()) << fatal;
        Api::IPropertyManagementClientPtr recoveredNames;
        expect(recovered->CreatePropertyManagementClient(recoveredNames).IsSuccess()) << fatal;
        expect(NameExists(recoveredNames, before, timeout)) << fatal;
        expect(NameExists(recoveredNames, after, timeout)) << fatal;
        if (quorumLoss) { expect(eq(NameExists(recoveredNames, pending, timeout), pendingExists)) << fatal; }
        for (auto & node : nodes) { node->Stop(); }
        for (auto & node : nodes) { node->WaitForExit(); }
    }

}

int main(int argc, char ** argv)
{
    using namespace boost::ut;
    using namespace FabricNodeTests;

    if (argc == 1)
    {
        "RejectInvalidSharedLogSize"_test = RejectInvalidSharedLogSize;
        "SingleNodeLoopback"_test = SingleNodeLoopback;
        "NamingSurvivesProcessRestart"_test = NamingSurvivesProcessRestart;
        return 0;
    }

    if (argc != 2) { return 1; }
    std::string_view group(argv[1]);
    if (group == "hosting")
    {
        "StatelessServiceHost"_test = StatelessServiceHost;
    }
    else if (group == "failover")
    {
        "NamingPrimaryFailover"_test = [] { VerifyNamingFailover(NamingFailure::Graceful); };
        "NamingPrimaryFailoverAfterCrash"_test = [] { VerifyNamingFailover(NamingFailure::Crash); };
    }
    else if (group == "quorum")
    {
        "NamingQuorumLoss"_test = [] { VerifyNamingFailover(NamingFailure::QuorumLoss); };
        "NamingQuorumLossWithoutPrimary"_test = [] { VerifyNamingFailover(NamingFailure::QuorumLossWithoutPrimary); };
    }
    else
    {
        return 1;
    }
}
