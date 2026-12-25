#include <fstream>
#include <spawn.h>
#include <sys/wait.h>
#include "FabricNode/fabricnode.h"
#include "Federation/FederationConfig.h"
#include "Transport/UnreliableTransportSpecification.h"
#include "Transport/UnreliableTransportConfig.h"
#include <boost/test/unit_test.hpp>

namespace FabricNodeTests
{
    using namespace Common;
    using namespace Fabric;

    static AsyncOperationSPtr Wait(auto begin, TimeSpan timeout = TimeSpan::FromSeconds(30))
    {
        auto done = std::make_shared<ManualResetEvent>();
        auto operation = begin([done](AsyncOperationSPtr const &) { done->Set(); });
        BOOST_REQUIRE(done->WaitOne(timeout + TimeSpan::FromSeconds(5)));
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
                result.IsError(ErrorCodeValue::HealthEntityNotFound);
            if (!retry || deadline.IsExpired)
            {
                BOOST_REQUIRE_MESSAGE(result.IsSuccess(), formatString("{0}: {1}", operation, result));
                return;
            }
            Sleep(200);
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

    static void CheckManagement(
        Api::IClientFactoryPtr const & factory,
        Api::IQueryClientPtr const & client,
        std::wstring const & nodeName)
    {
        auto const timeout = TimeSpan::FromSeconds(30);
        std::vector<ServiceModel::ApplicationTypeQueryResult> types;
        ReadWhenReady("GetApplicationTypeList", timeout, [&](TimeSpan remaining) {
            auto query = Wait([&](AsyncCallback const & callback) {
                return client->BeginGetApplicationTypeList(L"", remaining, callback, nullptr);
            }, remaining);
            return client->EndGetApplicationTypeList(query, types);
        });
        BOOST_CHECK(types.empty());

        Api::IApplicationManagementClientPtr apps;
        BOOST_REQUIRE(factory->CreateApplicationManagementClient(apps).IsSuccess());
        FABRIC_PROVISION_APPLICATION_TYPE_DESCRIPTION description = { L"TestPackage", FALSE, nullptr };
        Management::ClusterManager::ProvisionApplicationTypeDescription provision;
        BOOST_REQUIRE(provision.FromPublicApi(description).IsSuccess());
        auto request = Wait([&](AsyncCallback const & callback) {
            return apps->BeginProvisionApplicationType(provision, timeout, callback, nullptr);
        });
        auto error = apps->EndProvisionApplicationType(request);
        BOOST_CHECK_MESSAGE(error.IsError(ErrorCodeValue::NotImplemented), formatString("Provision: {0}", error));

        Api::IHealthClientPtr health;
        BOOST_REQUIRE(factory->CreateHealthClient(health).IsSuccess());
        ServiceModel::NodeHealthQueryDescription nodeQuery(std::wstring(nodeName), nullptr);
        ServiceModel::NodeHealth nodeHealth;
        ReadWhenReady("GetNodeHealth", timeout, [&](TimeSpan remaining) {
            auto check = Wait([&](AsyncCallback const & callback) {
                return health->BeginGetNodeHealth(nodeQuery, remaining, callback, nullptr);
            }, remaining);
            return health->EndGetNodeHealth(check, nodeHealth);
        });
        BOOST_CHECK(nodeHealth.NodeName == nodeQuery.NodeName);
        BOOST_CHECK(!nodeHealth.Events.empty());
        BOOST_CHECK(nodeHealth.AggregatedHealthState == FABRIC_HEALTH_STATE_OK ||
            nodeHealth.AggregatedHealthState == FABRIC_HEALTH_STATE_WARNING ||
            nodeHealth.AggregatedHealthState == FABRIC_HEALTH_STATE_ERROR);
    }

    BOOST_AUTO_TEST_CASE(RejectInvalidSharedLogSize)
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
        BOOST_CHECK(logger->EndOpen(open).ToHResult() == HRESULT_FROM_NT(STATUS_INVALID_PARAMETER));
    }

    BOOST_AUTO_TEST_CASE(SingleNodeLoopback)
    {
        auto const relativeRoot = Guid::NewGuid().ToString();
        auto const root = Path::Combine(Directory::GetCurrentDirectory(), relativeRoot);
        BOOST_REQUIRE(Directory::Create2(root).IsSuccess());
        KFinally([&] { BOOST_CHECK(Directory::Delete(root, true).IsSuccess()); });
        BOOST_REQUIRE(unsetenv("FabricActivatorAddress") == 0);
        BOOST_REQUIRE(Environment::SetEnvironmentVariable(L"FabricDataRoot", root));
        BOOST_REQUIRE(Environment::SetEnvironmentVariable(L"FabricLogRoot", root));
        auto const imageStore = Path::Combine(root, L"ImageStore");
        BOOST_REQUIRE(Directory::Create2(imageStore).IsSuccess());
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
            BOOST_CHECK(Transport::UnreliableTransportConfig::GetConfig().Test_StopMonitoring(config->NodeId).IsSuccess());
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
        BOOST_REQUIRE_MESSAGE(error.IsSuccess(), formatString("FabricNode open: {0}", error));
        KFinally([&] { node->Abort(); });
        BOOST_REQUIRE(!node->IsInZombieMode);
        BOOST_REQUIRE(ready->WaitOne(timeout));
        {
            Api::IClientFactoryPtr factory;
            BOOST_REQUIRE(Client::ClientFactory::CreateClientFactory({config->ClientConnectionAddress}, factory).IsSuccess());
            Api::IQueryClientPtr client;
            BOOST_REQUIRE(factory->CreateQueryClient(client).IsSuccess());
            auto request = Wait([&](AsyncCallback const & callback) {
                return client->BeginGetNodeList(L"", L"", TimeSpan::FromSeconds(10), callback, nullptr);
            });
            std::vector<ServiceModel::NodeQueryResult> nodes;
            ServiceModel::PagingStatusUPtr paging;
            error = client->EndGetNodeList(request, nodes, paging);
            BOOST_REQUIRE_MESSAGE(error.IsSuccess(), formatString("GetNodeList: {0}", error));
            BOOST_REQUIRE_EQUAL(nodes.size(), 1u);
            BOOST_CHECK(nodes.front().NodeId == node->Id);
            BOOST_CHECK(nodes.front().NodeName == config->InstanceName);
            BOOST_CHECK(nodes.front().NodeStatus == FABRIC_QUERY_NODE_STATUS_UP);

            Api::IPropertyManagementClientPtr names;
            BOOST_REQUIRE(factory->CreatePropertyManagementClient(names).IsSuccess());
            NamingUri const name(L"/Loopback");
            BOOST_REQUIRE(!NameExists(names, name, timeout));
            auto create = Wait([&](AsyncCallback const & callback) {
                return names->BeginCreateName(name, timeout, callback, nullptr);
            });
            error = names->EndCreateName(create);
            BOOST_REQUIRE_MESSAGE(error.IsSuccess(), formatString("CreateName: {0}", error));
            BOOST_CHECK(NameExists(names, name, timeout));
            auto remove = Wait([&](AsyncCallback const & callback) {
                return names->BeginDeleteName(name, timeout, callback, nullptr);
            });
            BOOST_REQUIRE(names->EndDeleteName(remove).IsSuccess());
            BOOST_CHECK(!NameExists(names, name, timeout));
            CheckManagement(factory, client, config->InstanceName);
        }
        auto close = Wait([&](AsyncCallback const & callback) {
            return node->BeginClose(timeout, callback, nullptr);
        });
        error = node->EndClose(close);
        BOOST_REQUIRE_MESSAGE(error.IsSuccess(), formatString("FabricNode close: {0}", error));
        BOOST_CHECK(node->State.Value == FabricComponentState::Closed);
        BOOST_CHECK(!failed->WaitOne(TimeSpan::Zero));
    }

    BOOST_AUTO_TEST_CASE(NamingSurvivesProcessRestart)
    {
        auto const root = Path::Combine(Directory::GetCurrentDirectory(), Guid::NewGuid().ToString());
        BOOST_REQUIRE(Directory::Create2(Path::Combine(root, L"ImageStore")).IsSuccess());
        KFinally([&] { BOOST_CHECK(Directory::Delete(root, true).IsSuccess()); });
        USHORT port;
        TestPortHelper::GetPorts(3, port);
        auto const dir = StringUtility::Utf16ToUtf8(root);
        std::ifstream settings(StringUtility::Utf16ToUtf8(Environment::GetExecutableFileName()) + ".exe.cfg");
        BOOST_REQUIRE(settings);
        std::ofstream config(dir + "/Fabric.cfg");
        config << settings.rdbuf()
               << "\n[FabricNode]\nNodeId=0\nInstanceName=nodeid:0\nWorkingDir=Node0\nIPAddressOrFQDN=127.0.0.1"
               << "\nNodeAddress=127.0.0.1:" << port << "\nLeaseAgentAddress=127.0.0.1:" << port + 1
               << "\nClientConnectionAddress=127.0.0.1:" << port + 2
               << "\nRuntimeServiceAddress=127.0.0.1:0\nGatewayIpcAddress=127.0.0.1:0"
               << "\n[Votes]\n0=SeedNode,127.0.0.1:" << port
               << "\n[Management]\nImageStoreConnectionString=file:./ImageStore\n";
        config.close();
        BOOST_REQUIRE(config);

        posix_spawn_file_actions_t actions;
        BOOST_REQUIRE_EQUAL(posix_spawn_file_actions_init(&actions), 0);
        KFinally([&] { posix_spawn_file_actions_destroy(&actions); });
        BOOST_REQUIRE_EQUAL(posix_spawn_file_actions_addchdir_np(&actions, dir.c_str()), 0);
        std::string dataRoot = "FabricDataRoot=" + dir;
        std::string logRoot = "FabricLogRoot=" + dir;
        std::string configFile = "FabricConfigFileName=" + dir + "/Fabric.cfg";
        char * env[] = {dataRoot.data(), logRoot.data(), configFile.data(), nullptr};
        char executable[] = SF_NODE_EXE;
        char * args[] = {executable, nullptr};
        NamingUri const name(L"/PersistentName");
        for (int boot = 0; boot < 2; ++boot)
        {
            pid_t pid = -1;
            BOOST_REQUIRE_EQUAL(posix_spawn(&pid, executable, &actions, nullptr, args, env), 0);
            KFinally([&] {
                if (pid > 0 && waitpid(pid, nullptr, WNOHANG) == 0)
                {
                    BOOST_CHECK_EQUAL(kill(pid, SIGKILL), 0);
                    while (waitpid(pid, nullptr, 0) < 0 && errno == EINTR) {}
                }
            });
            Api::IClientFactoryPtr factory;
            BOOST_REQUIRE(Client::ClientFactory::CreateClientFactory({wformatString("127.0.0.1:{0}", port + 2)}, factory).IsSuccess());
            Api::IPropertyManagementClientPtr names;
            BOOST_REQUIRE(factory->CreatePropertyManagementClient(names).IsSuccess());
            BOOST_REQUIRE_EQUAL(NameExists(names, name, TimeSpan::FromSeconds(90)), boot == 1);
            if (boot == 0)
            {
                auto create = Wait([&](AsyncCallback const & callback) {
                    return names->BeginCreateName(name, TimeSpan::FromSeconds(30), callback, nullptr);
                });
                BOOST_REQUIRE(names->EndCreateName(create).IsSuccess());
            }

            BOOST_REQUIRE_EQUAL(kill(pid, SIGTERM), 0);
            int status = 0;
            TimeoutHelper deadline(TimeSpan::FromSeconds(45));
            pid_t result;
            do
            {
                result = waitpid(pid, &status, WNOHANG);
                if (result == 0) { Sleep(100); }
            }
            while ((result == 0 || (result < 0 && errno == EINTR)) && !deadline.IsExpired);
            BOOST_REQUIRE_EQUAL(result, pid);
            pid = -1;
            BOOST_REQUIRE(WIFEXITED(status));
            BOOST_REQUIRE_EQUAL(WEXITSTATUS(status), 0);
        }
    }
}
