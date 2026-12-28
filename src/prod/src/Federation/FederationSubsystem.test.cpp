// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Federation/ComponentImports.h"
#include "Federation/SiteNodeTypes.h"
#include "Federation/SerializableWithActivation.h"
#include "Federation/GlobalStoreProvider.h"
#include "Federation/FederationSubsystem.h"
#include "Federation/FederationConfig.h"
#include "Federation/SiteNodeHelper.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace FederationUnitTests
{
    using namespace std;
    using namespace Common;
    using namespace Federation;

    const StringLiteral TraceType("FederationSubsystemTest");

    class FederationSubsystemTests
    {
    };

    class Root;
    typedef shared_ptr<Root> RootSPtr;

    class Root : public ComponentRoot
    {
    public:
        static RootSPtr Create(NodeId nodeId)
        {
            RootSPtr root = make_shared<Root>();

            wstring host = SiteNodeHelper::GetLoopbackAddress();
            wstring port = SiteNodeHelper::GetFederationPort();

            VoteConfig seedNodes;
            seedNodes.push_back(VoteEntryConfig(NodeId::MinNodeId, Federation::Constants::SeedNodeVoteType, host + L":" + port));
            FederationConfig & federationConfig = FederationConfig::GetConfig();
            federationConfig.Votes = seedNodes;

            wstring addr = SiteNodeHelper::BuildAddress(host, port);
            wstring laAddr = SiteNodeHelper::BuildAddress(host, SiteNodeHelper::GetLeaseAgentPort());
            NodeConfig config(nodeId, addr, laAddr, SiteNodeHelper::GetWorkingDir());

            Transport::SecuritySettings defaultSettings;
            root->FS = make_shared<FederationSubsystem>(config, FabricCodeVersion(), nullptr, Common::Uri(), defaultSettings, *root);

            return root;
        }

        FederationSubsystemSPtr FS;
    };

    namespace FederationSubsystemTestsSuite
    {
    struct Cases : FederationSubsystemTests
    {
        void OpenCloseTest();
    };

    void Cases::OpenCloseTest()
    {
        NodeId nodeId = NodeId::MinNodeId;
        SiteNodeHelper::DeleteTicketFile(nodeId);
        FederationConfig::Test_Reset();
        AutoResetEvent closeCompleted(false);

        {
            RootSPtr root = Root::Create(nodeId);

            AutoResetEvent openCompleted(false);
            root->FS->BeginOpen(
                TimeSpan::MaxValue,
                [&root, &openCompleted] (AsyncOperationSPtr const& operation)
                { 
                    expect(root->FS->EndOpen(operation).IsSuccess()) << fatal;
                    openCompleted.Set();
                },
                root->FS->Root.CreateAsyncOperationRoot());
            Trace.WriteInfo(TraceType, "Waiting for open to complete ...");
            expect(openCompleted.WaitOne(TimeSpan::FromMinutes(5))) << fatal;

            root->FS->BeginClose(
                TimeSpan::FromSeconds(60),
                [weakRoot = weak_ptr<Root>(root), &closeCompleted] (AsyncOperationSPtr const& operation)
                { 
                    std::this_thread::sleep_for(std::chrono::seconds(1)); // The close operation must keep the root alive.
                    auto closingRoot = weakRoot.lock();
                    expect(closingRoot != nullptr) << fatal;
                    ErrorCode error = closingRoot->FS->EndClose(operation);
                    expect(error.IsSuccess()) << fatal;
                    closeCompleted.Set();
                },
                root->FS->Root.CreateAsyncOperationRoot());
        }

        Trace.WriteInfo(TraceType, "Waiting for close to complete ...");
        expect(closeCompleted.WaitOne(TimeSpan::FromMinutes(5))) << fatal;

        FederationConfig::Test_Reset();
        SiteNodeHelper::DeleteTicketFile(NodeId::MinNodeId);
    }

    static const boost::ut::suite<"FederationSubsystemTestsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "FederationSubsystemTestsSuite/OpenCloseTest"_test = [] { Cases().OpenCloseTest(); };
    };
    }

}
