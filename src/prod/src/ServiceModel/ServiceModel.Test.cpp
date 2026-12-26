// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <boost/test/unit_test.hpp>
#include "Common/Config.h"
#include "Common/ErrorCode.h"
#include "ServiceModel/AssemblyType.h"
#include "ServiceModel/ClientServerTransportType.h"
#include "ServiceModel/management/RepairManager/RepairImpactKind.h"
#include "ServiceModel/management/RepairManager/RepairTaskFlags.h"
#include "ServiceModel/naming/NamePropertyOperationType.h"
#include "ServiceModel/naming/UserServiceState.h"
#include "ServiceModel/reliability/failover/NodeUpgradePhase.h"

import opensf.common.tracing;

namespace ServiceModelTests
{
    using namespace Common;

    struct ModuleSetup
    {
        ModuleSetup()
        {
            // load tracing configuration
            Config cfg;
            TraceProvider::LoadConfiguration(cfg);
        }
    };

    BOOST_GLOBAL_FIXTURE(ModuleSetup);

    ErrorCode RoundTripModelV2Endpoint(std::wstring const & json, std::wstring & output);

    BOOST_AUTO_TEST_CASE(ImportedModelV2EndpointRoundTrip)
    {
        std::wstring const json = LR"({"name":"listener","port":8080})";
        std::wstring output;
        BOOST_REQUIRE(RoundTripModelV2Endpoint(json, output).IsSuccess());
        BOOST_CHECK(output == json);
    }

    BOOST_AUTO_TEST_CASE(EnumDiagnosticsUseDeclaredNames)
    {
        using namespace ServiceModel;
        BOOST_CHECK(wformatString("{0} {1} {2}", DllHostHostedDllKind::Managed,
            DllHostHostedDllKind::Unmanaged, Reliability::NodeUpgradePhase::Upgrading)
            == L"Managed Unmanaged Upgrading");
        BOOST_CHECK_EQUAL(formatString("{0}/{1}/{2}", ClientServerTransportType::TcpTransport,
            Naming::NamePropertyOperationType::GetProperty, Naming::UserServiceState::Deleting),
            "TcpTransport/GetProperty/Deleting");
    }

    BOOST_AUTO_TEST_CASE(EnumDiagnosticsPrintUnnamedValuesNumerically)
    {
        auto unnamed = static_cast<ServiceModel::DllHostHostedDllKind::Enum>(3);
        BOOST_CHECK_EQUAL(formatString("kind={0}", unnamed), "kind=3");
    }

    BOOST_AUTO_TEST_CASE(StructuredEnumAndFlagDiagnostics)
    {
        namespace Impact = Management::RepairManager::RepairImpactKind;
        namespace Flags = Management::RepairManager::RepairTaskFlags;
        auto flags = Flags::CancelRequested | Flags::ForcedApproval;
        BOOST_CHECK_EQUAL(formatString("{0}/{1}", Impact::Trace(Impact::Node), Flags::Trace(flags)),
            "Node/CancelRequested|ForcedApproval");
        BOOST_CHECK_EQUAL(formatString("{0}/{1}", Impact::LAST_ENUM_PLUS_ONE, Flags::None), "0x2/None");
    }
}
