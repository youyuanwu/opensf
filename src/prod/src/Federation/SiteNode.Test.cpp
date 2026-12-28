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
    using namespace Transport;

    const wstring TestSource = L"SiteNode.Test";

    class SiteNodeTests
    {
    public:
        void MisconfigurationTestHelper(wstring host, wstring port)
        {
            FederationConfig::Test_Reset();

            NodeId seedNodeId(LargeInteger(0, 0));

            VoteConfig seedNodes;
            seedNodes.push_back(VoteEntryConfig(seedNodeId, Federation::Constants::SeedNodeVoteType, host + L":" + port));

            FederationConfig::GetConfig().Votes = seedNodes;

            SiteNodeSPtr siteNodeSPtr = SiteNodeHelper::CreateSiteNode(seedNodeId);


            FederationConfig::Test_Reset();
        }
    };

    //This is a basic Single node leak test. Most FederationTest open multiple nodes and verify there are no leaks after Close/Abort
    //which gives us coverage for the multi node leak.
    namespace SiteNodeTestsSuite
    {
    struct Cases : SiteNodeTests
    {
        void SiteNodeMemoryLeak();
        void SiteNodeOpenFailsWithAddressAlreadyInUse();
        void MisconfiguredHost();
        void MisconfiguredPort();
        void MisconfiguredSmallPort();
    };

    void Cases::SiteNodeMemoryLeak()
    {
        FederationConfig::Test_Reset();

        ManualResetEvent stopper(false);

        wstring host = SiteNodeHelper::GetLoopbackAddress();
        wstring port = SiteNodeHelper::GetFederationPort();

        VoteConfig seedNodes;
        seedNodes.push_back(VoteEntryConfig(NodeId::MinNodeId, Federation::Constants::SeedNodeVoteType, host + L":" + port));

        FederationConfig::GetConfig().Votes = seedNodes;

        SiteNodeSPtr node = SiteNodeHelper::CreateSiteNode(NodeId::MinNodeId, host, port);

        node->BeginOpen(TimeSpan::FromSeconds(60), 
            [&, node] (AsyncOperationSPtr const& asyncOperation) -> void
        {
            ErrorCode x = node->EndOpen(asyncOperation);
            ASSERT_IFNOT(x.IsSuccess(), "Open fail {0}", x);
            stopper.Set();
        } );
        stopper.WaitOne();

        stopper.Reset();
        node->BeginClose(TimeSpan::FromSeconds(60), [&, node] (AsyncOperationSPtr const& asyncOperation) -> void
        {
            ErrorCode x = node->EndClose(asyncOperation);
            ASSERT_IFNOT(x.IsSuccess(), "Close fail {0}", x);
            stopper.Set();
        } );
        stopper.WaitOne();

        std::this_thread::sleep_for(std::chrono::seconds(2));

        ASSERT_IF(
            node.use_count() != 1,
            "SiteNode smart pointer still has {0} references.",
            node.use_count());

        FederationConfig::Test_Reset();
        SiteNodeHelper::DeleteTicketFile(NodeId::MinNodeId);
    }

    void Cases::SiteNodeOpenFailsWithAddressAlreadyInUse()
    {
        FederationConfig::Test_Reset();

        ManualResetEvent stopper(false);

        wstring host = SiteNodeHelper::GetLoopbackAddress();
        wstring port = SiteNodeHelper::GetFederationPort();

        VoteConfig seedNodes;
        seedNodes.push_back(VoteEntryConfig(NodeId::MinNodeId, Federation::Constants::SeedNodeVoteType, host + L":" + port));

        FederationConfig::GetConfig().Votes = seedNodes;

        SiteNodeSPtr node = SiteNodeHelper::CreateSiteNode(NodeId::MinNodeId, host, port);

        node->BeginOpen(TimeSpan::FromSeconds(60), 
            [&, node] (AsyncOperationSPtr const& asyncOperation) -> void
        {
            ErrorCode x = node->EndOpen(asyncOperation);
            ASSERT_IFNOT(x.IsSuccess(), "Open fail {0}", x);
            stopper.Set();
        } );
        stopper.WaitOne();

        // Now open another siteNode
        stopper.Reset();
        SiteNodeSPtr node2 = SiteNodeHelper::CreateSiteNode(NodeId::MaxNodeId, host, port);

        node2->BeginOpen(TimeSpan::FromSeconds(60),
            [&, node2] (AsyncOperationSPtr const& asyncOperation) -> void
        {
            ErrorCode x = node2->EndOpen(asyncOperation);
            ASSERT_IF(x.ReadValue() != ErrorCodeValue::AddressAlreadyInUse, "Open fail {0}", x);
            stopper.Set();
        } );

        stopper.WaitOne();

        stopper.Reset();
        node->BeginClose(TimeSpan::FromSeconds(60), [&, node] (AsyncOperationSPtr const& asyncOperation) -> void
        {
            ErrorCode x = node->EndClose(asyncOperation);
            ASSERT_IFNOT(x.IsSuccess(), "Close fail {0}", x);

            stopper.Set();
        } );
        stopper.WaitOne();

        std::this_thread::sleep_for(std::chrono::seconds(2));

        ASSERT_IF(
            node.use_count() != 1,
            "SiteNode smart pointer still has {0} references.",
            node.use_count());

        ASSERT_IF(
            node2.use_count() != 1,
            "SiteNode smart pointer still has {0} references.",
            node.use_count());

        FederationConfig::Test_Reset();
    }

    void Cases::MisconfiguredHost() //, microsoft::windows_error::assertion_failure)
    {
        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { MisconfigurationTestHelper(L"137.0.0.1", L"12345"); })) << fatal;
    }

    void Cases::MisconfiguredPort() //, microsoft::windows_error::assertion_failure)
    {
        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { MisconfigurationTestHelper(L"127.0.0.1", L"22345"); })) << fatal;
    }

    void Cases::MisconfiguredSmallPort() //, microsoft::windows_error::assertion_failure)
    {
        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { MisconfigurationTestHelper(L"127.0.0.1", L"2345"); })) << fatal;
    }

    static const boost::ut::suite<"SiteNodeTestsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "SiteNodeTestsSuite/SiteNodeMemoryLeak"_test = [] { Cases().SiteNodeMemoryLeak(); };
        "SiteNodeTestsSuite/SiteNodeOpenFailsWithAddressAlreadyInUse"_test = [] { Cases().SiteNodeOpenFailsWithAddressAlreadyInUse(); };
        "SiteNodeTestsSuite/MisconfiguredHost"_test = [] { Cases().MisconfiguredHost(); };
        "SiteNodeTestsSuite/MisconfiguredPort"_test = [] { Cases().MisconfiguredPort(); };
        "SiteNodeTestsSuite/MisconfiguredSmallPort"_test = [] { Cases().MisconfiguredSmallPort(); };
    };
    }
}
