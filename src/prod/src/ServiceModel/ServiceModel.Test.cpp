// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Config.h"
#include "Common/ErrorCode.h"
#include "ServiceModel/AssemblyType.h"
#include "ServiceModel/ClientServerTransportType.h"
#include "ServiceModel/management/RepairManager/RepairImpactKind.h"
#include "ServiceModel/management/RepairManager/RepairTaskFlags.h"
#include "ServiceModel/naming/NamePropertyOperationType.h"
#include "ServiceModel/naming/UserServiceState.h"
#include "ServiceModel/reliability/failover/NodeUpgradePhase.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace ServiceModelTests
{
    using namespace Common;

    ErrorCode RoundTripModelV2Endpoint(std::wstring const & json, std::wstring & output);

    static void ImportedModelV2EndpointRoundTrip()
    {
        std::wstring const json = LR"({"name":"listener","port":8080})";
        std::wstring output;
        expect(RoundTripModelV2Endpoint(json, output).IsSuccess()) << fatal;
        expect(output == json);
    }

    static void EnumDiagnosticsUseDeclaredNames()
    {
        using namespace ServiceModel;
        expect(wformatString("{0} {1} {2}", DllHostHostedDllKind::Managed,
            DllHostHostedDllKind::Unmanaged, Reliability::NodeUpgradePhase::Upgrading)
            == L"Managed Unmanaged Upgrading");
        expect(formatString("{0}/{1}/{2}", ClientServerTransportType::TcpTransport,
            Naming::NamePropertyOperationType::GetProperty, Naming::UserServiceState::Deleting) == "TcpTransport/GetProperty/Deleting");
    }

    static void EnumDiagnosticsPrintUnnamedValuesNumerically()
    {
        auto unnamed = static_cast<ServiceModel::DllHostHostedDllKind::Enum>(3);
        expect(formatString("kind={0}", unnamed) == "kind=3");
    }

    static void StructuredEnumAndFlagDiagnostics()
    {
        namespace Impact = Management::RepairManager::RepairImpactKind;
        namespace Flags = Management::RepairManager::RepairTaskFlags;
        auto flags = Flags::CancelRequested | Flags::ForcedApproval;
        expect(formatString("{0}/{1}", Impact::Trace(Impact::Node), Flags::Trace(flags)) == "Node/CancelRequested|ForcedApproval");
        expect(formatString("{0}/{1}", Impact::LAST_ENUM_PLUS_ONE, Flags::None) == "0x2/None");
    }

    static const boost::ut::suite<"ServiceModel"> tests = []
    {
        using boost::ut::operator""_test;
        "ImportedModelV2EndpointRoundTrip"_test = ImportedModelV2EndpointRoundTrip;
        "EnumDiagnosticsUseDeclaredNames"_test = EnumDiagnosticsUseDeclaredNames;
        "EnumDiagnosticsPrintUnnamedValuesNumerically"_test = EnumDiagnosticsPrintUnnamedValuesNumerically;
        "StructuredEnumAndFlagDiagnostics"_test = StructuredEnumAndFlagDiagnostics;
    };
}
