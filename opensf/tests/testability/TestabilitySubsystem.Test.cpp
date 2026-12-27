#include "Common/TestPortHelper.h"
#include "Reliability/Failover/fm/FederationTypes.h"
#include "Common/FileChangeMonitor.h"
#include "Common/Path.h"
#include "Common/File.h"
#include "Common/Directory.h"
#include "Common/FileLock.h"
#include "Common/FileWriterLock.h"
#include "Common/FileReaderLock.h"
#include "Testability/Testability.Public.h"
#include "Federation/FederationConfig.h"
#include "Transport/UnreliableTransportSpecification.h"
#include "Transport/UnreliableTransportConfig.h"
#include <boost/test/unit_test.hpp>

import std;
import opensf.common.tracing;

namespace TestabilityTests
{
    using namespace Common;
    using namespace Federation;
    using namespace Query;
    using namespace ServiceModel;
    using namespace Testability;

    BOOST_AUTO_TEST_CASE(TransportBehaviorQueries)
    {
        auto const workDir = Path::Combine(Directory::GetCurrentDirectory(), Guid::NewGuid().ToString());
        BOOST_REQUIRE(Directory::Create2(workDir).IsSuccess());
        KFinally([&] { BOOST_CHECK(Directory::Delete(workDir, true).IsSuccess()); });

        USHORT port;
        TestPortHelper::GetPorts(2, port);
        auto const address = wformatString("127.0.0.1:{0}", port);
        auto const nodeId = NodeId::MinNodeId;
        VoteConfig votes;
        votes.emplace_back(nodeId, Federation::Constants::SeedNodeVoteType, address);
        FederationConfig::GetConfig().Votes = votes;
        NodeConfig config(nodeId, address, wformatString("127.0.0.1:{0}", port + 1), workDir);

        auto root = std::make_shared<ComponentRoot>();
        TestabilitySubsystemConstructorParameters parameters{};
        parameters.Root = root.get();
        parameters.NodeConfig = std::make_shared<FabricNodeConfig>();
        parameters.NodeConfig->WorkingDir = workDir;
        parameters.Federation = std::make_shared<FederationSubsystem>(
            config, FabricCodeVersion(), nullptr, Uri(), Transport::SecuritySettings(), *root);
        auto subsystem = TestabilitySubsystemFactory(parameters);
        KFinally([&] { subsystem->Abort(); parameters.Federation->Abort(); });

        auto const timeout = TimeSpan::FromSeconds(15);
        auto wait = [](auto begin)
        {
            auto done = std::make_shared<ManualResetEvent>();
            auto operation = begin([done](AsyncOperationSPtr const &) { done->Set(); });
            BOOST_REQUIRE(done->WaitOne(TimeSpan::FromSeconds(20)));
            return operation;
        };
        auto open = [&](AsyncFabricComponent & component)
        {
            auto operation = wait([&](AsyncCallback const & callback) {
                return component.BeginOpen(timeout, callback, root->CreateAsyncOperationRoot());
            });
            return component.EndOpen(operation);
        };
        BOOST_REQUIRE(open(*parameters.Federation).IsSuccess());

        // FabricNode normally creates the settings file before opening Testability.
        BOOST_REQUIRE(!open(*subsystem).IsSuccess());
        File settings;
        auto const path = Path::Combine(workDir, Transport::UnreliableTransportConfig::SettingsFileName);
        BOOST_REQUIRE(settings.TryOpen(path, FileMode::CreateNew, FileAccess::Write).IsSuccess());
        settings.Close();
        subsystem = TestabilitySubsystemFactory(parameters);
        BOOST_REQUIRE(open(*subsystem).IsSuccess());

        Transport::MessageUPtr reply;
        auto query = [&](QueryNames::Enum name, QueryArgumentMap const & args)
        {
            auto operation = wait([&](AsyncCallback const & callback) {
                return subsystem->BeginTestabilityOperation(
                    name, args, ActivityId(Guid::NewGuid()), timeout, callback, root->CreateAsyncOperationRoot());
            });
            reply.reset();
            return subsystem->EndTestabilityOperation(operation, reply);
        };
        auto list = [&]()
        {
            BOOST_REQUIRE(query(QueryNames::GetTransportBehaviors, {}).IsSuccess());
            QueryResult result;
            BOOST_REQUIRE(reply && reply->GetBody(result));
            std::vector<std::wstring> entries;
            BOOST_REQUIRE(result.MoveList(entries).IsSuccess());
            return entries;
        };

        BOOST_REQUIRE(list().empty());
        QueryArgumentMap args;
        args.Insert(QueryResourceProperties::Node::Name, L"Node0");
        args.Insert(QueryResourceProperties::UnreliableTransportBehavior::Name, L"test");
        BOOST_CHECK(query(QueryNames::AddUnreliableTransportBehavior, args).IsError(ErrorCodeValue::InvalidArgument));
        args.Insert(QueryResourceProperties::UnreliableTransportBehavior::Behavior, L"* * TestAction 1 0");
        BOOST_REQUIRE(query(QueryNames::AddUnreliableTransportBehavior, args).IsSuccess());
        auto entries = list();
        BOOST_REQUIRE_EQUAL(entries.size(), 1u);
        BOOST_CHECK(entries.front() == L"test=* * TestAction 1 0 ");
        BOOST_REQUIRE(query(QueryNames::RemoveUnreliableTransportBehavior, args).IsSuccess());
        BOOST_CHECK(list().empty());

        QueryArgumentMap lease;
        lease.Insert(QueryResourceProperties::UnreliableLeaseBehavior::Alias, L"test");
        BOOST_CHECK(query(QueryNames::AddUnreliableLeaseBehavior, lease).IsError(ErrorCodeValue::InvalidArgument));
        lease.Insert(QueryResourceProperties::UnreliableLeaseBehavior::Behavior, L"* \t* request");
        BOOST_CHECK(query(QueryNames::AddUnreliableLeaseBehavior, lease).IsError(ErrorCodeValue::NotImplemented));
        BOOST_CHECK(query(QueryNames::RemoveUnreliableLeaseBehavior, lease).IsError(ErrorCodeValue::NotImplemented));

        auto close = [&](AsyncFabricComponent & component)
        {
            auto operation = wait([&](AsyncCallback const & callback) {
                return component.BeginClose(timeout, callback, root->CreateAsyncOperationRoot());
            });
            BOOST_REQUIRE(component.EndClose(operation).IsSuccess());
        };
        close(*subsystem);
        close(*parameters.Federation);
    }
}
