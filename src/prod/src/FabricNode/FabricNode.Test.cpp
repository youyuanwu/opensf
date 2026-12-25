#include "FabricNode/fabricnode.h"
#include "Federation/FederationConfig.h"
#include "Transport/UnreliableTransportSpecification.h"
#include "Transport/UnreliableTransportConfig.h"
#include <boost/test/unit_test.hpp>

namespace FabricNodeTests
{
    using namespace Common;
    using namespace Fabric;

    static AsyncOperationSPtr Wait(auto begin)
    {
        auto done = std::make_shared<ManualResetEvent>();
        auto operation = begin([done](AsyncOperationSPtr const &) { done->Set(); });
        BOOST_REQUIRE(done->WaitOne(TimeSpan::FromSeconds(35)));
        return operation;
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
        config->InstanceName = L"Node0";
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
            auto exists = [&] {
                // The FM can be ready before the Naming primary finishes recovery.
                // A NotPrimary response is surfaced to clients as OperationCanceled.
                TimeoutHelper deadline(timeout);
                bool found = false;
                for (;;)
                {
                    auto check = Wait([&](AsyncCallback const & callback) {
                        return names->BeginNameExists(name, deadline.GetRemainingTime(), callback, nullptr);
                    });
                    auto result = names->EndNameExists(check, found);
                    if (!result.IsError(ErrorCodeValue::OperationCanceled) || deadline.IsExpired)
                    {
                        BOOST_REQUIRE_MESSAGE(result.IsSuccess(), formatString("NameExists: {0}", result));
                        return found;
                    }
                    Sleep(200);
                }
            };
            BOOST_REQUIRE(!exists());
            auto create = Wait([&](AsyncCallback const & callback) {
                return names->BeginCreateName(name, timeout, callback, nullptr);
            });
            error = names->EndCreateName(create);
            BOOST_REQUIRE_MESSAGE(error.IsSuccess(), formatString("CreateName: {0}", error));
            BOOST_CHECK(exists());
            auto remove = Wait([&](AsyncCallback const & callback) {
                return names->BeginDeleteName(name, timeout, callback, nullptr);
            });
            BOOST_REQUIRE(names->EndDeleteName(remove).IsSuccess());
            BOOST_CHECK(!exists());
        }
        auto close = Wait([&](AsyncCallback const & callback) {
            return node->BeginClose(timeout, callback, nullptr);
        });
        error = node->EndClose(close);
        BOOST_REQUIRE_MESSAGE(error.IsSuccess(), formatString("FabricNode close: {0}", error));
        BOOST_CHECK(node->State.Value == FabricComponentState::Closed);
        BOOST_CHECK(!failed->WaitOne(TimeSpan::Zero));
    }
}
