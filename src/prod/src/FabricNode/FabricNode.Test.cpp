#include <cerrno>
#include <csignal>
#include <fstream>
#include <set>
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
        BOOST_REQUIRE_MESSAGE(error.IsSuccess(), formatString("CreateName: {0}", error));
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
            CreateName(names, name);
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

    class NodeProcess
    {
        DENY_COPY(NodeProcess)

    public:
        NodeProcess(std::wstring const & root, USHORT firstPort, int index, int count)
            : address(wformatString("127.0.0.1:{0}", firstPort + index * 3 + 2))
        {
            auto const folder = Path::Combine(root, wformatString("Node{0}", index));
            BOOST_REQUIRE(Directory::Create2(Path::Combine(folder, L"ImageStore")).IsSuccess());
            dir_ = StringUtility::Utf16ToUtf8(folder);
            auto const port = firstPort + index * 3;
            std::ifstream settings(StringUtility::Utf16ToUtf8(Environment::GetExecutableFileName()) +
                (count == 1 ? ".exe.cfg" : ".cluster.cfg"));
            BOOST_REQUIRE(settings);
            std::ofstream config(dir_ + "/Fabric.cfg");
            config << settings.rdbuf()
                   << "\n[FabricNode]\nNodeId=" << index << "\nInstanceName=nodeid:" << index
                   << "\nWorkingDir=Data\nIPAddressOrFQDN=127.0.0.1"
                   << "\nNodeAddress=127.0.0.1:" << port << "\nLeaseAgentAddress=127.0.0.1:" << port + 1
                   << "\nClientConnectionAddress=127.0.0.1:" << port + 2
                   << "\nRuntimeServiceAddress=127.0.0.1:0\nGatewayIpcAddress=127.0.0.1:0\n[Votes]\n";
            for (int seed = 0; seed < count; ++seed)
            {
                config << seed << "=SeedNode,127.0.0.1:" << firstPort + seed * 3 << "\n";
            }
            config << "[Management]\nImageStoreConnectionString=file:./ImageStore\n";
            config.close();
            BOOST_REQUIRE(config);
        }

        ~NodeProcess()
        {
            if (pid_ > 0 && waitpid(pid_, nullptr, WNOHANG) == 0)
            {
                BOOST_CHECK_EQUAL(kill(pid_, SIGKILL), 0);
                while (waitpid(pid_, nullptr, 0) < 0 && errno == EINTR) {}
            }
        }

        void Start()
        {
            BOOST_REQUIRE_EQUAL(pid_, -1);
            posix_spawn_file_actions_t actions;
            BOOST_REQUIRE_EQUAL(posix_spawn_file_actions_init(&actions), 0);
            KFinally([&] { posix_spawn_file_actions_destroy(&actions); });
            BOOST_REQUIRE_EQUAL(posix_spawn_file_actions_addchdir_np(&actions, dir_.c_str()), 0);
            std::string dataRoot = "FabricDataRoot=" + dir_;
            std::string logRoot = "FabricLogRoot=" + dir_;
            std::string configFile = "FabricConfigFileName=" + dir_ + "/Fabric.cfg";
            char * env[] = {dataRoot.data(), logRoot.data(), configFile.data(), nullptr};
            char executable[] = SF_NODE_EXE;
            char * args[] = {executable, nullptr};
            BOOST_REQUIRE_EQUAL(posix_spawn(&pid_, executable, &actions, nullptr, args, env), 0);
        }

        void Stop(int signal = SIGTERM)
        {
            BOOST_REQUIRE(pid_ > 0);
            BOOST_REQUIRE_EQUAL(kill(pid_, signal), 0);
        }

        void WaitForExit(int expectedSignal = 0)
        {
            int status = 0;
            TimeoutHelper deadline(TimeSpan::FromSeconds(45));
            pid_t result;
            do
            {
                result = waitpid(pid_, &status, WNOHANG);
                if (result == 0) { Sleep(100); }
            }
            while ((result == 0 || (result < 0 && errno == EINTR)) && !deadline.IsExpired);
            BOOST_REQUIRE_EQUAL(result, pid_);
            pid_ = -1;
            if (expectedSignal)
            {
                BOOST_REQUIRE(WIFSIGNALED(status));
                BOOST_REQUIRE_EQUAL(WTERMSIG(status), expectedSignal);
            }
            else
            {
                BOOST_REQUIRE(WIFEXITED(status));
                BOOST_REQUIRE_EQUAL(WEXITSTATUS(status), 0);
            }
        }

        std::wstring const address;

    private:
        std::string dir_;
        pid_t pid_ = -1;
    };

    BOOST_AUTO_TEST_CASE(NamingSurvivesProcessRestart)
    {
        auto const root = Path::Combine(Directory::GetCurrentDirectory(), Guid::NewGuid().ToString());
        KFinally([&] { BOOST_CHECK(Directory::Delete(root, true).IsSuccess()); });
        USHORT port;
        TestPortHelper::GetPorts(3, port);
        NodeProcess node(root, port, 0, 1);
        NamingUri const name(L"/PersistentName");
        for (int boot = 0; boot < 2; ++boot)
        {
            node.Start();
            Api::IClientFactoryPtr factory;
            BOOST_REQUIRE(Client::ClientFactory::CreateClientFactory({node.address}, factory).IsSuccess());
            Api::IPropertyManagementClientPtr names;
            BOOST_REQUIRE(factory->CreatePropertyManagementClient(names).IsSuccess());
            BOOST_REQUIRE_EQUAL(NameExists(names, name, TimeSpan::FromSeconds(90)), boot == 1);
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
                        BOOST_REQUIRE_EQUAL(result.primary, -1);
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
                    BOOST_TEST_MESSAGE("Naming primary: nodeid:" << result.primary << ", ready replicas: " << ready.size());
                    return result;
                }
            }
            else
            {
                BOOST_REQUIRE_MESSAGE(error.IsError(ErrorCodeValue::PartitionNotFound) ||
                    error.IsError(ErrorCodeValue::OperationCanceled) || error.IsError(ErrorCodeValue::Timeout) ||
                    error.IsError(ErrorCodeValue::GatewayUnreachable), formatString("GetReplicaList: {0}", error));
            }
            Sleep(500);
        }
        BOOST_FAIL("Naming replica set did not converge");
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
        BOOST_REQUIRE_MESSAGE(error.IsSuccess(), formatString("GetDeployedServiceReplicaDetail: {0}", error));
        FABRIC_DEPLOYED_SERVICE_REPLICA_DETAIL_QUERY_RESULT_ITEM item = {};
        BOOST_REQUIRE(details.ToPublicApi(heap, item).IsSuccess());
        BOOST_REQUIRE(item.Kind == FABRIC_SERVICE_KIND_STATEFUL && item.Value);
        auto detail = static_cast<FABRIC_DEPLOYED_STATEFUL_SERVICE_REPLICA_DETAIL_QUERY_RESULT_ITEM const *>(item.Value);
        auto status = detail->ReplicatorStatus;
        BOOST_REQUIRE(status && status->Role == FABRIC_REPLICA_ROLE_PRIMARY && status->Value);
        auto info = static_cast<FABRIC_PRIMARY_REPLICATOR_STATUS_QUERY_RESULT const *>(status->Value);
        BOOST_REQUIRE(info->ReplicationQueueStatus && info->RemoteReplicators);
        BOOST_REQUIRE(!info->RemoteReplicators->Count || info->RemoteReplicators->Items);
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
                BOOST_TEST_MESSAGE("Replicas caught up: " << applied.size() << ", committed LSN: " << committed);
                return committed;
            }
            Sleep(200);
        }
        BOOST_FAIL("Naming secondaries did not acknowledge the committed sequence number");
        return 0;
    }

    static void VerifyIsolatedPrimary(
        int primary, std::wstring const & address, NodeProcess & secondary1, NodeProcess & secondary2,
        NamingUri const & before, NamingUri const & pending)
    {
        Api::IClientFactoryPtr factory;
        BOOST_REQUIRE(Client::ClientFactory::CreateClientFactory({address}, factory).IsSuccess());
        Api::IPropertyManagementClientPtr names;
        BOOST_REQUIRE(factory->CreatePropertyManagementClient(names).IsSuccess());
        Api::IQueryClientPtr query;
        BOOST_REQUIRE(factory->CreateQueryClient(query).IsSuccess());
        BOOST_REQUIRE(NameExists(names, before, TimeSpan::FromSeconds(30)));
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
        BOOST_REQUIRE_MESSAGE(error.IsError(ErrorCodeValue::Timeout) || error.IsError(ErrorCodeValue::OperationCanceled),
            formatString("CreateName without quorum: {0}", error));
        auto const & end = *GetPrimaryStatus(query, primary, probe, heap).ReplicationQueueStatus;
        BOOST_TEST_MESSAGE(formatString("CreateName without quorum: {0}, last LSN: {1}, committed: {2}",
            error, end.LastSequenceNumber, end.CommittedSequenceNumber));
        BOOST_REQUIRE_GT(end.LastSequenceNumber, start.LastSequenceNumber);
        BOOST_REQUIRE_EQUAL(end.CommittedSequenceNumber, start.CommittedSequenceNumber);
    }

    enum class NamingFailure { Graceful, Crash, QuorumLoss, QuorumLossWithoutPrimary };

    static void VerifyNamingFailover(NamingFailure failure)
    {
        auto const root = Path::Combine(Directory::GetCurrentDirectory(), Guid::NewGuid().ToString());
        KFinally([&] { BOOST_CHECK(Directory::Delete(root, true).IsSuccess()); });
        USHORT port;
        TestPortHelper::GetPorts(9, port);
        std::vector<std::unique_ptr<NodeProcess>> nodes;
        for (int i = 0; i < 3; ++i)
        {
            nodes.push_back(std::make_unique<NodeProcess>(root, port, i, 3));
            nodes.back()->Start();
        }

        Api::IClientFactoryPtr first;
        BOOST_REQUIRE(Client::ClientFactory::CreateClientFactory({nodes[0]->address}, first).IsSuccess());
        Api::IQueryClientPtr query;
        BOOST_REQUIRE(first->CreateQueryClient(query).IsSuccess());
        auto initial = WaitForNamingReplicas(query);
        bool const crash = failure != NamingFailure::Graceful;
        if (crash)
        {
            // Fresh seed voters need a full lease and arbitration history to decide a crash.
            auto const & federation = Federation::FederationConfig::GetConfig();
            auto const history = federation.MaxLeaseDuration + federation.MaxArbitrationTimeout;
            Sleep(history.TotalPositiveMilliseconds());
            initial = WaitForNamingReplicas(query);
        }
        auto primary = initial.primary;

        auto & secondary1 = *nodes[(primary + 1) % 3];
        auto & secondary2 = *nodes[(primary + 2) % 3];
        Api::IClientFactoryPtr survivor;
        BOOST_REQUIRE(Client::ClientFactory::CreateClientFactory({secondary1.address}, survivor).IsSuccess());
        Api::IQueryClientPtr liveQuery;
        BOOST_REQUIRE(survivor->CreateQueryClient(liveQuery).IsSuccess());
        Api::IPropertyManagementClientPtr names;
        BOOST_REQUIRE(survivor->CreatePropertyManagementClient(names).IsSuccess());
        auto const timeout = TimeSpan::FromSeconds(30);
        NamingUri const before(L"/BeforeFailover");
        NamingUri const after(L"/AfterFailover");
        NamingUri const pending(L"/WithoutQuorum");
        BOOST_REQUIRE(!NameExists(names, before, timeout));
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
            BOOST_REQUIRE(NameExists(names, before, TimeSpan::FromSeconds(120)));
        }
        auto remaining = WaitForNamingReplicas(liveQuery, restartAll ? -1 : primary);
        if (!quorumLoss) { BOOST_REQUIRE(NameExists(names, before, timeout)); }
        // A timed-out request can still commit once quorum returns. Reconcile
        // it through reads, never by resending the create.
        bool const pendingExists = quorumLoss && NameExists(names, pending, timeout);
        if (quorumLoss) { BOOST_TEST_MESSAGE("Isolated name after recovery: " << pendingExists); }
        // Neither surviving log could have received the isolated write.
        if (quorumLoss && !restartAll) { BOOST_REQUIRE(!pendingExists); }
        auto recoveredCommit = WaitForReplication(liveQuery, remaining);
        BOOST_REQUIRE_GE(recoveredCommit, firstCommit);
        CreateName(names, after);
        auto quorumCommit = WaitForReplication(liveQuery, remaining);
        BOOST_REQUIRE_GT(quorumCommit, recoveredCommit);

        if (!restartAll)
        {
            nodes[primary]->Start();
            auto restored = WaitForNamingReplicas(liveQuery);
            BOOST_REQUIRE_GE(WaitForReplication(liveQuery, restored), quorumCommit);
        }
        Api::IClientFactoryPtr recovered;
        BOOST_REQUIRE(Client::ClientFactory::CreateClientFactory({nodes[primary]->address}, recovered).IsSuccess());
        Api::IPropertyManagementClientPtr recoveredNames;
        BOOST_REQUIRE(recovered->CreatePropertyManagementClient(recoveredNames).IsSuccess());
        BOOST_REQUIRE(NameExists(recoveredNames, before, timeout));
        BOOST_REQUIRE(NameExists(recoveredNames, after, timeout));
        if (quorumLoss) { BOOST_REQUIRE_EQUAL(NameExists(recoveredNames, pending, timeout), pendingExists); }
        for (auto & node : nodes) { node->Stop(); }
        for (auto & node : nodes) { node->WaitForExit(); }
    }

    BOOST_AUTO_TEST_CASE(NamingPrimaryFailover)
    {
        VerifyNamingFailover(NamingFailure::Graceful);
    }

    BOOST_AUTO_TEST_CASE(NamingPrimaryFailoverAfterCrash)
    {
        VerifyNamingFailover(NamingFailure::Crash);
    }

    BOOST_AUTO_TEST_CASE(NamingQuorumLoss)
    {
        VerifyNamingFailover(NamingFailure::QuorumLoss);
    }

    BOOST_AUTO_TEST_CASE(NamingQuorumLossWithoutPrimary)
    {
        VerifyNamingFailover(NamingFailure::QuorumLossWithoutPrimary);
    }
}
