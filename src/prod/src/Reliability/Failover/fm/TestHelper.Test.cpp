// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Parse.h"
#include <cstdint>
#include "TestStoreTypes.h"
#include "TestTypes.h"
#include "ManagerTypes.h"
#include "FailoverUnitTypes.h"
#include "ApplicationTypes.h"
#include "FederationTypes.h"
#include "client/HealthReportingTypes.h"
#include "FauxLocalStore.h"
#include "client/TestClientFactory.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Client;
using namespace FailoverManagerUnitTest;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::FailoverManagerComponent;


template void TestHelper::AssertEqual(int const& expected, int const& actual, std::wstring const& testName);
template void TestHelper::AssertEqual(std::wstring const& expected, std::wstring const& actual, std::wstring const& testName);
template void TestHelper::AssertEqual(std::vector<std::wstring> const& expected, std::vector<std::wstring> const& actual, std::wstring const& testName);

template <class T>
void TestHelper::AssertEqual(T const& expected, T const& actual, std::wstring const& testName)
{
    if (expected != actual)
    {
        expect(false) << formatString("\n{0}\nExpected:\n{1}\nActual:\n{2}\n", testName, expected, actual) << fatal;
    }
}

void TestHelper::VerifyStringContainsCaseInsensitive(std::wstring const & bigStr, std::wstring const & smallStr)
{
    expect(Common::StringUtility::ContainsCaseInsensitive(bigStr, smallStr)) << fatal;
}

void TestHelper::VerifyStringContains(std::wstring const & bigStr, std::wstring const & smallStr)
{
    expect(Common::StringUtility::Contains(bigStr, smallStr)) << fatal;
}

void TestHelper::TrimExtraSpaces(std::wstring & s)
{
    while (s.find(L"  ") != std::wstring::npos)
    {
        StringUtility::Replace<std::wstring>(s, L"  ", L" ");
    }
}

NodeId TestHelper::CreateNodeId(int id)
{
    return NodeId(LargeInteger(0, id));
}

NodeInstance TestHelper::CreateNodeInstance(int id, std::uint64_t instance)
{
    return NodeInstance(CreateNodeId(id), instance);
}

NodeInfoSPtr TestHelper::CreateNodeInfo(NodeInstance nodeInstance)
{
    return std::make_shared<NodeInfo>(nodeInstance, NodeDescription(), nodeInstance.InstanceId >= 1, true, false, DateTime::Now());
}

ReplicaStates::Enum TestHelper::ReplicaStateFromString(std::wstring const& value)
{
    if (value == L"RD")
    {
        return ReplicaStates::Ready;
    }
    else if (value == L"SB")
    {
        return ReplicaStates::StandBy;
    }
    else if (value == L"IB")
    {
        return ReplicaStates::InBuild;
    }
    else if (value == L"DD")
    {
        return ReplicaStates::Dropped;
    }
    else
    {
        Assert::CodingError("Invalid replica state: {0}", value);
    }
}

ReplicaFlags::Enum TestHelper::ReplicaFlagsFromString(std::wstring const& value)
{
    // D = ToBeDroppedByFM
    // R = ToBeDroppedByPLB
    // P = ToBePromoted
    // N = PendingRemove
    // Z = Deleted
    // L = PreferredPrimaryLocation
    // V = MoveInProgress

    ReplicaFlags::Enum flags = ReplicaFlags::None;
    if (value != L"-")
    {
        std::set<wchar_t> charSet;
        for (std::size_t i = 0; i < value.size(); i++)
        {
            charSet.insert(value[i]);
        }

        auto itEnd = charSet.end();

        if (charSet.find(L'D') != itEnd)
        {
            flags = static_cast<ReplicaFlags::Enum>(flags | ReplicaFlags::ToBeDroppedByFM);
        }

        if (charSet.find(L'R') != itEnd)
        {
            flags = static_cast<ReplicaFlags::Enum>(flags | ReplicaFlags::ToBeDroppedByPLB);
        }

        if (charSet.find(L'P') != itEnd)
        {
            flags = static_cast<ReplicaFlags::Enum>(flags | ReplicaFlags::ToBePromoted);
        }

        if (charSet.find(L'N') != itEnd)
        {
            flags = static_cast<ReplicaFlags::Enum>(flags | ReplicaFlags::PendingRemove);
        }

        if (charSet.find(L'Z') != itEnd)
        {
            flags = static_cast<ReplicaFlags::Enum>(flags | ReplicaFlags::Deleted);
        }

        if (charSet.find(L'L') != itEnd)
        {
            flags = static_cast<ReplicaFlags::Enum>(flags | ReplicaFlags::PreferredPrimaryLocation);
        }

        if (charSet.find(L'V') != itEnd)
        {
            flags = static_cast<ReplicaFlags::Enum>(flags | ReplicaFlags::MoveInProgress);
        }
    }
    return flags;
}

Reliability::ReplicaRole::Enum TestHelper::ReplicaRoleFromString(std::wstring const& value)
{
    if (value == L"N")
    {
        return Reliability::ReplicaRole::None;
    }
    else if (value == L"I")
    {
        return Reliability::ReplicaRole::Idle;
    }
    else if (value == L"S")
    {
        return Reliability::ReplicaRole::Secondary;
    }
    else if (value == L"P")
    {
        return Reliability::ReplicaRole::Primary;
    }
    else
    {
        Assert::CodingError("Invalid replica status: {0}", value);
    }
}

std::wstring TestHelper::ReplicaRoleToString(Reliability::ReplicaRole::Enum replicaRole)
{
    switch (replicaRole)
    {
    case Reliability::ReplicaRole::None:
        return L"N";
    case Reliability::ReplicaRole::Idle:
        return L"I";
    case Reliability::ReplicaRole::Primary:
        return L"P";
    case Reliability::ReplicaRole::Secondary:
        return L"S";
    default:
        Common::Assert::CodingError("Unknown ReplicaRole");
    }
}


ReplicaInfo TestHelper::ReplicaInfoFromString(std::wstring const& replicaInfoStr, /* [out] */ ReplicaFlags::Enum & flags, /* [out] */ bool & isCreating)
{
    std::vector<std::wstring> tempStrings;
    StringUtility::Split<std::wstring>(replicaInfoStr, tempStrings, L" ");

    int replicaNodeId;
    std::uint64_t replicaNodeInstance = 1;
    std::int64_t replicaInstanceId = 1;
    if (tempStrings[0].find(L':') != std::wstring::npos)
    {
        std::vector<std::wstring> temp;
        StringUtility::Split<std::wstring>(tempStrings[0], temp, L":");

        replicaNodeId = Int32_Parse(temp[0]);
        replicaNodeInstance = static_cast<std::uint64_t>(Int32_Parse(temp[1]));
        if (temp.size() > 2)
        {
            replicaInstanceId = Int64_Parse(temp[2]);
        }
    }
    else
    {
        replicaNodeId = Int32_Parse(tempStrings[0]);
    }

    std::vector<std::wstring> roles;
    StringUtility::Split<std::wstring>(tempStrings[1], roles, L"/");

    ReplicaRole::Enum pcRole, icRole, ccRole;
    if (roles.size() == 3)
    {
        pcRole = ReplicaRoleFromString(roles[0]);
        icRole = ReplicaRoleFromString(roles[1]);
        ccRole = ReplicaRoleFromString(roles[2]);
    }
    else if (roles.size() == 2)
    {
        pcRole = ReplicaRoleFromString(roles[0]);
        icRole = ReplicaRoleFromString(roles[1]);
        ccRole = icRole;
    }
    else
    {
        pcRole = ReplicaRole::None;
        icRole = ReplicaRole::None;
        ccRole = ReplicaRoleFromString(roles[0]);
    }

    auto state = ReplicaStateFromString(tempStrings[2]);
    flags = ReplicaFlagsFromString(tempStrings[3]);

    isCreating = tempStrings[3].find('C') != std::wstring::npos;

    bool isReplicaUp = (tempStrings[4] == L"Up");

    NodeInstance nodeInstance = CreateNodeInstance(replicaNodeId, replicaNodeInstance);
    std::int64_t replicaId = replicaNodeId;

    return ReplicaInfo(
        ReplicaDescription(
            nodeInstance,
            replicaId,
            replicaInstanceId,
            pcRole,
            ccRole,
            state,
            isReplicaUp,
            tempStrings.size() > 5 ? Int64_Parse(tempStrings[5]) : FABRIC_INVALID_SEQUENCE_NUMBER,
            tempStrings.size() > 6 ? Int64_Parse(tempStrings[6]) : FABRIC_INVALID_SEQUENCE_NUMBER,
            L"",
            L"",
            ServiceModel::ServicePackageVersionInstance()),
        icRole);
}

Reliability::Epoch TestHelper::EpochFromString(std::wstring const& value)
{
    std::size_t len = value.size();
    std::int64_t v0 = (len >= 1 ? value[len - 1] - L'0' : 0);
    std::int64_t v1 = (len >= 2 ? value[len - 2] - L'0' : 0);
    std::int64_t v2 = (len >= 3 ? value[len - 3] - L'0' : 0);

    return Reliability::Epoch(v2, (v1 << 32) + v0);
}

std::wstring TestHelper::EpochToString(Reliability::Epoch const& epoch)
{
    std::wstring result;
    result.push_back(static_cast<wchar_t>(L'0' + epoch.DataLossVersion));
    result.push_back(static_cast<wchar_t>(L'0' + (epoch.ConfigurationVersion >> 32)));
    result.push_back(static_cast<wchar_t>(L'0' + (epoch.ConfigurationVersion & 0xffffffff)));

    return result;
}

FailoverUnitFlags::Flags TestHelper::FailoverUnitFlagsFromString(std::wstring const& value)
{
    // S:IsStateful, P:HasPersistedState, E:IsNoData, D:IsToBeDeleted
    bool isStateful = false;
    bool hasPersistedState = false;
    bool isNoData = false;
    bool isToBeDeleted = false;
    bool isSwappingPrimary = false;

    if (value != L"-")
    {
        std::set<wchar_t> charSet;
        for (std::size_t i = 0; i < value.size(); i++)
        {
            charSet.insert(value[i]);
        }

        auto itEnd = charSet.end();
        isStateful = (charSet.find(L'S') != itEnd);
        hasPersistedState = (charSet.find(L'P') != itEnd);
        isNoData = (charSet.find(L'E') != itEnd);
        isToBeDeleted = (charSet.find(L'D') != itEnd);
        isSwappingPrimary = (charSet.find(L'W') != itEnd);
    }

    return FailoverUnitFlags::Flags(isStateful, hasPersistedState, isNoData, isToBeDeleted, isSwappingPrimary);
}

LoadBalancingComponent::FailoverUnitMovementType::Enum TestHelper::PlbMovementActionTypeFromString(std::wstring const & value)
{
    if (value == L"SwapPrimarySecondary")
    {
        return LoadBalancingComponent::FailoverUnitMovementType::SwapPrimarySecondary;
    }
    else if (value == L"MoveSecondary")
    {
        return LoadBalancingComponent::FailoverUnitMovementType::MoveSecondary;
    }
    else if (value == L"MoveInstance")
    {
        return LoadBalancingComponent::FailoverUnitMovementType::MoveInstance;
    }
    else if (value == L"MovePrimary")
    {
        return LoadBalancingComponent::FailoverUnitMovementType::MovePrimary;
    }
    else if (value == L"AddPrimary")
    {
        return LoadBalancingComponent::FailoverUnitMovementType::AddPrimary;
    }
    else if (value == L"AddSecondary")
    {
        return LoadBalancingComponent::FailoverUnitMovementType::AddSecondary;
    }
    else if (value == L"AddInstance")
    {
        return LoadBalancingComponent::FailoverUnitMovementType::AddInstance;
    }
    else if (value == L"PromoteSecondary")
    {
        return LoadBalancingComponent::FailoverUnitMovementType::PromoteSecondary;
    }
    else if (value == L"RequestedPlacementNotPossible")
    {
        return LoadBalancingComponent::FailoverUnitMovementType::RequestedPlacementNotPossible;
    }
    else if (value == L"DropPrimary")
    {
        return LoadBalancingComponent::FailoverUnitMovementType::DropPrimary;
    }
    else if (value == L"DropSecondary")
    {
        return LoadBalancingComponent::FailoverUnitMovementType::DropSecondary;
    }
    else if (value == L"DropInstance")
    {
        return LoadBalancingComponent::FailoverUnitMovementType::DropInstance;
    }
    else
    {
        Assert::CodingError("Invalid PLB movement action: {0}", value);
    }
}

FailoverUnitUPtr TestHelper::FailoverUnitFromString(std::wstring const& failoverUnitStr, std::vector<Reliability::ServiceScalingPolicyDescription> scalingPolicies)
{
    std::vector<std::wstring> tokens;
    StringUtility::Split<std::wstring>(failoverUnitStr, tokens, L" ");

    std::wstring const serviceName = L"TestService";
    int targetReplicaSetSize = Int32_Parse(tokens[0]);
    int minReplicaSetSize = Int32_Parse(tokens[1]);
    FailoverUnitFlags::Flags flags = FailoverUnitFlagsFromString(tokens[2]);

    std::vector<std::wstring> versions;
    StringUtility::Split<std::wstring>(tokens[3], versions, L"/");

    Reliability::Epoch pcEpoch = EpochFromString(versions[0]);
    Reliability::Epoch ccEpoch = EpochFromString(versions[1]);

    ServiceModel::ApplicationIdentifier appId;
    ServiceModel::ApplicationIdentifier::FromString(L"TestApp_App0", appId);
    ApplicationInfoSPtr applicationInfo = std::make_shared<ApplicationInfo>(appId, NamingUri(L"fabric:/TestApp"), 1);
    ApplicationEntrySPtr applicationEntry = std::make_shared<CacheEntry<ApplicationInfo>>(std::move(applicationInfo));
    std::wstring serviceTypeName = L"TestServiceType";
    ServiceModel::ServiceTypeIdentifier typeId(ServiceModel::ServicePackageIdentifier(appId, L"TestPackage"), serviceTypeName);
    std::wstring placementConstraints = L"";
    int scaleoutCount = 0;
    auto serviceType = std::make_shared<ServiceType>(typeId, applicationEntry);
    auto serviceInfo = std::make_shared<ServiceInfo>(
        ServiceDescription(serviceName, 0, 0, 1, targetReplicaSetSize, minReplicaSetSize, flags.IsStateful(), 
            flags.HasPersistedState(), TimeSpan::FromSeconds(60.0), TimeSpan::MaxValue, TimeSpan::FromSeconds(300.0), typeId,
            std::vector<ServiceCorrelationDescription>(), placementConstraints, scaleoutCount, std::vector<ServiceLoadMetricDescription>(),
            0, std::vector<std::byte>(), L"", std::vector<ServiceModel::ServicePlacementPolicyDescription>(), ServiceModel::ServicePackageActivationMode::SharedProcess,
            L"", std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicies)),
        serviceType,
        FABRIC_INVALID_SEQUENCE_NUMBER,
        false);

    serviceInfo->AddFailoverUnitId(FailoverUnitId());

    FailoverUnitUPtr failoverUnit = FailoverUnitUPtr(new FailoverUnit(
        FailoverUnitId(),
        ConsistencyUnitDescription(),
        serviceInfo,
        flags,
        pcEpoch,
        ccEpoch,
        0,
        DateTime::Now(),
        0,
        0,
        PersistenceState::ToBeInserted));

    if (tokens.size() > 4)
    {
        tokens.clear();
        StringUtility::Split<std::wstring>(failoverUnitStr, tokens, L"[");

        for (std::size_t i = 1; i < tokens.size(); i++)
        {
            StringUtility::TrimSpaces(tokens[i]);
            StringUtility::Trim<std::wstring>(tokens[i], L"]");

            bool isCreating = false;
            ReplicaFlags::Enum flags1;
            ReplicaInfo replicaInfo = ReplicaInfoFromString(tokens[i], flags1, isCreating);
            ReplicaDescription const & replica = replicaInfo.Description;
            NodeInstance const & nodeInstance = replica.FederationNodeInstance;

            NodeInfoSPtr nodeInfo = TestHelper::CreateNodeInfo(nodeInstance);

            auto fmReplica = failoverUnit->AddReplica(
                std::move(nodeInfo),
                replica.ReplicaId,
                replica.InstanceId,
                replica.State,
                flags1,
                replica.PreviousConfigurationRole,
                replica.CurrentConfigurationRole,
                replica.IsUp,
                serviceInfo->ServiceDescription.UpdateVersion,
                ServiceModel::ServicePackageVersionInstance(),
                PersistenceState::NoChange,
                DateTime::Now());

            fmReplica->ReplicaDescription.LastAcknowledgedLSN = replica.LastAcknowledgedLSN;
            fmReplica->ReplicaDescription.FirstAcknowledgedLSN = replica.FirstAcknowledgedLSN;

            if (isCreating)
            {
                fmReplica->VersionInstance = ServiceModel::ServicePackageVersionInstance::Invalid;
            }
        }

        failoverUnit->PostUpdate(DateTime::Now());
        failoverUnit->PostCommit(failoverUnit->OperationLSN + 1);
    }

    return failoverUnit;
}

std::wstring TestHelper::FailoverUnitToString(FailoverUnitUPtr const& failoverUnit, ServiceDescription const& serviceDescription)
{
    std::wstring result;
    StringWriter s(result);

    s <<
        (failoverUnit->ServiceInfoObj ? failoverUnit->TargetReplicaSetSize : serviceDescription.TargetReplicaSetSize) << L' ' <<
        (failoverUnit->ServiceInfoObj ? failoverUnit->MinReplicaSetSize : serviceDescription.MinReplicaSetSize) << L' ' <<
        failoverUnit->FailoverUnitFlags << L' ';

    s.Write("{0}/{1}", EpochToString(failoverUnit->PreviousConfigurationEpoch), EpochToString(failoverUnit->CurrentConfigurationEpoch));

    for (auto it = failoverUnit->BeginIterator; it != failoverUnit->EndIterator; it++)
    {
        std::wstring flags = wformatString(it->Flags);
        if (it->IsCreating)
        {
            if (it->Flags == ReplicaFlags::None)
            {
                flags = L"C";
            }
            else
            {
                flags.append(L"C");
            }
        }

        s <<
            L" [" <<
            it->FederationNodeId.IdValue << // only low will be written when high = 0
            (it->FederationNodeInstance.InstanceId == 1 && it->InstanceId == 1 ? L"" : wformatString(":{0}", it->FederationNodeInstance.InstanceId)) <<
            (it->InstanceId == 1 ? L" " : wformatString(":{0} ", it->InstanceId)) <<
            ReplicaRoleToString(it->PreviousConfigurationRole) << L'/' <<
            ReplicaRoleToString(it->CurrentConfigurationRole) << L' ' <<
            it->ReplicaState << L' ' <<
            flags << L' ' <<
            (it->IsUp ? L"Up" : L"Down") <<
            L"]";
    }

    return result;
}

std::vector<std::wstring> TestHelper::ActionsToString(std::vector<StateMachineActionUPtr> const& actions)
{
    std::vector<std::wstring> result;

    for (StateMachineActionUPtr const& action : actions)
    {
        std::wstring actionStr;
        StringWriter writer(actionStr);
        writer.Write("{0:s}", *action);
        result.push_back(actionStr);
    }

    std::sort(result.begin(), result.end());

    return result;
}

NodeInstance TestHelper::FailoverUnitInfoFromString(std::wstring const& report, /* [out] */ std::unique_ptr<FailoverUnitInfo> & failoverUnitInfo)
{
    std::vector<std::wstring> temp;
    StringUtility::Split<std::wstring>(report, temp, L"|");

    int nodeId;
    std::int64_t nodeInstanceId;

    if (temp[0].find(L':') != std::wstring::npos)
    {
        std::vector<std::wstring> tempStrings;
        StringUtility::Split<std::wstring>(temp[0], tempStrings, L":");

        nodeId = Int32_Parse(tempStrings[0]);
        nodeInstanceId = Int64_Parse(tempStrings[1]);
    }
    else
    {
        nodeId = Int32_Parse(temp[0]);
        nodeInstanceId = 1;
    }

    NodeInstance orign = CreateNodeInstance(nodeId, nodeInstanceId);

    if (temp.size() > 1)
    {
        std::vector<std::wstring> tokens;
        StringUtility::Split<std::wstring>(temp[1], tokens, L" ");

        std::wstring const serviceName = L"TestService";
        int targetReplicaSetSize = Int32_Parse(tokens[0]);
        int minReplicaSetSize = Int32_Parse(tokens[1]);
        FailoverUnitFlags::Flags flags = FailoverUnitFlagsFromString(tokens[2]);

        std::vector<std::wstring> versions;
        StringUtility::Split<std::wstring>(tokens[3], versions, L"/");

        Reliability::Epoch pcEpoch, icEpoch, ccEpoch;
        if (versions.size() == 3)
        {
            pcEpoch = EpochFromString(versions[0]);
            icEpoch = EpochFromString(versions[1]);
            ccEpoch = EpochFromString(versions[2]);
        }
        else if (versions.size() == 2)
        {
            pcEpoch = EpochFromString(versions[0]);
            icEpoch = EpochFromString(versions[1]);
            ccEpoch = icEpoch;
        }
        else
        {
            pcEpoch = Epoch::InvalidEpoch();
            icEpoch = Epoch::InvalidEpoch();
            ccEpoch = EpochFromString(versions[0]);
        }

        bool isReportFromPrimary = tokens[4] == L"T" ? true : false;

        std::wstring serviceTypeName = L"TestServiceType";
        ServiceModel::ServiceTypeIdentifier typeId(ServiceModel::ServicePackageIdentifier(L"TestApp_App0", L"TestPackage"), serviceTypeName);
        std::wstring placementConstraints = L"";
        int scaleoutCount = 0;
        ServiceDescription serviceDescription(
            serviceName,
            0,
            0,
            1,
            targetReplicaSetSize,
            minReplicaSetSize,
            flags.IsStateful(),
            flags.HasPersistedState(),
            TimeSpan::FromSeconds(60.0),
            TimeSpan::MaxValue,
            TimeSpan::FromSeconds(300.0),
            typeId,
            std::vector<ServiceCorrelationDescription>(),
            placementConstraints,
            scaleoutCount,
            std::vector<ServiceLoadMetricDescription>(),
            0,
            std::vector<std::byte>());

        std::vector<ReplicaInfo> replicas;
        if (tokens.size() > 5)
        {
            tokens.clear();
            StringUtility::Split<std::wstring>(temp[1], tokens, L"[");

            for (std::size_t i = 1; i < tokens.size(); i++)
            {
                StringUtility::TrimSpaces(tokens[i]);
                StringUtility::Trim<std::wstring>(tokens[i], L"]");

                bool isCreating = false;
                ReplicaFlags::Enum flags1;
                replicas.push_back(ReplicaInfoFromString(tokens[i], flags1, isCreating));
            }
        }

        FailoverUnitDescription failoverUnitDescription(
            FailoverUnitId(),
            ConsistencyUnitDescription(),
            ccEpoch,
            pcEpoch);

        failoverUnitInfo = std::make_unique<FailoverUnitInfo>(
            std::move(serviceDescription),
            std::move(failoverUnitDescription),
            icEpoch,
            isReportFromPrimary,
            false, // local replica deleted
            std::move(replicas));
    }

    return orign;
}

FailoverManagerSPtr TestHelper::CreateFauxFM(ComponentRoot const& root, bool useFauxStore)
{
    FailoverManagerSPtr fm;

    // HealthReportingComponent borrows the transport for the lifetime of the FM.
    auto healthTransport = std::make_shared<TestHelper::DummyHealthReportingTransport>(root);
    std::shared_ptr<HealthReportingComponent> healthClient(
        new HealthReportingComponent(*healthTransport, L"Dummy", false),
        [healthTransport](HealthReportingComponent * client) { delete client; });

    Federation::NodeConfig nodeConfig(Federation::NodeId(), L"TestAddress", L"TestAddress", L"");
    Transport::SecuritySettings defaultSettings;
    auto fs = std::make_shared<FederationSubsystem>(nodeConfig, FabricCodeVersion(), nullptr, Common::Uri(), defaultSettings, root);

    std::unique_ptr<Store::IReplicatedStore> replicatedStore;
    if (useFauxStore)
    {
        replicatedStore = std::make_unique<FauxLocalStore>();
    }
    else
    {
        std::wstring const & directory = FailoverConfig::GetConfig().FMStoreDirectory;
        std::wstring const & fileName = FailoverConfig::GetConfig().FMStoreFilename;

        replicatedStore = Store::KeyValueStoreReplica::CreateForUnitTests(
            Guid::NewGuid(),
            0,
            Store::EseLocalStoreSettings(fileName, directory),
            root);
        auto error = replicatedStore->InitializeLocalStoreForUnittests();
        if (!error.IsSuccess())
        {
            Assert::CodingError("InitializeLocalStoreForUnittests failed: {0}", error);
        }
    }

    auto fmStore = std::make_unique<FailoverManagerStore>(std::move(replicatedStore));
    ComPointer<IFabricStatefulServicePartition> servicePartition;

    auto fabricNodeConfig = std::make_shared<FabricNodeConfig>();
    Api::IClientFactoryPtr clientFactoryPtr;
    auto error = ClientTest::TestClientFactory::CreateLocalClientFactory(fabricNodeConfig, clientFactoryPtr);
    if (!error.IsSuccess())
    {
        Assert::CodingError("Failed to create local client factory: error={0}", error);
    }

    fm = FailoverManager::CreateFM(
        fs->shared_from_this(),
        healthClient,
        Api::IServiceManagementClientPtr(),
        clientFactoryPtr,
        fabricNodeConfig,
        std::move(fmStore),
        servicePartition,
        Guid(),
        0);

    auto wait = std::make_shared<AutoResetEvent>(false);
    auto handler = fm->RegisterFailoverManagerReadyEvent([wait](EventArgs const &) { wait->Set(); });

    fm->Open(EventHandler(), EventHandler());
    wait->WaitOne();
    fm->UnRegisterFailoverManagerReadyEvent(handler);

    return fm;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

TestHelper::DummyHealthReportingTransport::DummyHealthReportingTransport(ComponentRoot const& root)
    : HealthReportingTransport(root)
{
}

AsyncOperationSPtr TestHelper::DummyHealthReportingTransport::BeginReport(
    Transport::MessageUPtr && message,
    TimeSpan timeout,
    AsyncCallback const& callback,
    AsyncOperationSPtr const& parent)
{
    (void)message;
    (void)timeout;

    return std::make_shared<CompletedAsyncOperation>(ErrorCodeValue::OperationCanceled, callback, parent);
}

ErrorCode TestHelper::DummyHealthReportingTransport::EndReport(
    AsyncOperationSPtr const& operation,
    /* [out] */ Transport::MessageUPtr & reply)
{
    (void)reply;

    return CompletedAsyncOperation::End(operation);
}
