// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <boost/test/unit_test.hpp>
#include "Common/Config.h"
#include "Common/FormatHandler.h"
#include "Common/Trace.h"
#include "ServiceModel/AssemblyType.h"
#include "ServiceModel/ClientServerTransportType.h"
#include "ServiceModel/naming/NamePropertyOperationType.h"
#include "ServiceModel/naming/UserServiceState.h"
#include "ServiceModel/reliability/failover/NodeUpgradePhase.h"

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
}
