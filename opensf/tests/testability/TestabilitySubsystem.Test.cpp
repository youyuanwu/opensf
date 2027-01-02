#include "Common/TestPortHelper.h"
#include <cstdint>
#include "Common/WaitHandle.h"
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
#include "Transport/UnreliableTransportTypes.h"
#include "Transport/UnreliableTransportConfig.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.ktl.scope_exit;

int main()
{
    using namespace boost::ut;
    using namespace Common;
    using namespace Federation;
    using namespace Query;
    using namespace ServiceModel;
    using namespace Testability;

    "TransportBehaviorQueries"_test = []
    {
        auto const workDir = Path::Combine(Directory::GetCurrentDirectory(), Guid::NewGuid().ToString());
        expect(Directory::Create2(workDir).IsSuccess()) << fatal;
        ktl::ScopeExit cleanup([&] { expect(Directory::Delete(workDir, true).IsSuccess()); });

        std::uint16_t port;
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
        ktl::ScopeExit abortSubsystem([&] { subsystem->Abort(); parameters.Federation->Abort(); });

        auto const timeout = TimeSpan::FromSeconds(15);
        auto wait = [](auto begin)
        {
            auto done = std::make_shared<ManualResetEvent>();
            auto operation = begin([done](AsyncOperationSPtr const &) { done->Set(); });
            expect(done->WaitOne(TimeSpan::FromSeconds(20))) << fatal;
            return operation;
        };
        auto open = [&](AsyncFabricComponent & component)
        {
            auto operation = wait([&](AsyncCallback const & callback) {
                return component.BeginOpen(timeout, callback, root->CreateAsyncOperationRoot());
            });
            return component.EndOpen(operation);
        };
        expect(open(*parameters.Federation).IsSuccess()) << fatal;

        // FabricNode normally creates the settings file before opening Testability.
        expect(!open(*subsystem).IsSuccess()) << fatal;
        auto const path = Path::Combine(workDir, Transport::UnreliableTransportConfig::SettingsFileName);
        expect(File::open(path, {FileMode::CreateNew, FileAccess::Write}).has_value()) << fatal;
        subsystem = TestabilitySubsystemFactory(parameters);
        expect(open(*subsystem).IsSuccess()) << fatal;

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
            expect(query(QueryNames::GetTransportBehaviors, {}).IsSuccess()) << fatal;
            QueryResult result;
            expect(reply && reply->GetBody(result)) << fatal;
            std::vector<std::wstring> entries;
            expect(result.MoveList(entries).IsSuccess()) << fatal;
            return entries;
        };

        expect(list().empty()) << fatal;
        QueryArgumentMap args;
        args.Insert(QueryResourceProperties::Node::Name, L"Node0");
        args.Insert(QueryResourceProperties::UnreliableTransportBehavior::Name, L"test");
        expect(query(QueryNames::AddUnreliableTransportBehavior, args).IsError(ErrorCodeValue::InvalidArgument));
        args.Insert(QueryResourceProperties::UnreliableTransportBehavior::Behavior, L"* * TestAction 1 0");
        expect(query(QueryNames::AddUnreliableTransportBehavior, args).IsSuccess()) << fatal;
        auto entries = list();
        expect(eq(entries.size(), 1u)) << fatal;
        expect(entries.front() == L"test=* * TestAction 1 0 ");
        expect(query(QueryNames::RemoveUnreliableTransportBehavior, args).IsSuccess()) << fatal;
        expect(list().empty());

        QueryArgumentMap lease;
        lease.Insert(QueryResourceProperties::UnreliableLeaseBehavior::Alias, L"test");
        expect(query(QueryNames::AddUnreliableLeaseBehavior, lease).IsError(ErrorCodeValue::InvalidArgument));
        lease.Insert(QueryResourceProperties::UnreliableLeaseBehavior::Behavior, L"* \t* request");
        expect(query(QueryNames::AddUnreliableLeaseBehavior, lease).IsError(ErrorCodeValue::NotImplemented));
        expect(query(QueryNames::RemoveUnreliableLeaseBehavior, lease).IsError(ErrorCodeValue::NotImplemented));

        auto close = [&](AsyncFabricComponent & component)
        {
            auto operation = wait([&](AsyncCallback const & callback) {
                return component.BeginClose(timeout, callback, root->CreateAsyncOperationRoot());
            });
            expect(component.EndClose(operation).IsSuccess()) << fatal;
        };
        close(*subsystem);
        close(*parameters.Federation);
    };
}
