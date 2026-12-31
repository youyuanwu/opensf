// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"

import std;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;

GlobalWString HealthAttributeNames::IpAddressOrFqdn = make_global<std::wstring>(L"IpAddressOrFqdn");
GlobalWString HealthAttributeNames::UpgradeDomain = make_global<std::wstring>(L"UpgradeDomain");
GlobalWString HealthAttributeNames::FaultDomain = make_global<std::wstring>(L"FaultDomain");

GlobalWString HealthAttributeNames::ApplicationName = make_global<std::wstring>(L"AppName");
GlobalWString HealthAttributeNames::ApplicationDefinitionKind = make_global<std::wstring>(L"ApplicationDefinitionKind");
GlobalWString HealthAttributeNames::ApplicationTypeName = make_global<std::wstring>(L"AppType");
GlobalWString HealthAttributeNames::ServiceTypeName = make_global<std::wstring>(L"SvcTypeName");
GlobalWString HealthAttributeNames::ServiceManifestName = make_global<std::wstring>(L"SvcManifestName");
GlobalWString HealthAttributeNames::ServicePackageActivationId = make_global<std::wstring>(L"ServicePackageActivationId");
GlobalWString HealthAttributeNames::ServiceName = make_global<std::wstring>(L"SvcName");

GlobalWString HealthAttributeNames::NodeId = make_global<std::wstring>(L"NodeId");
GlobalWString HealthAttributeNames::NodeName = make_global<std::wstring>(L"NodeName");
GlobalWString HealthAttributeNames::NodeInstanceId = make_global<std::wstring>(L"NodeInstanceId");
GlobalWString HealthAttributeNames::ProcessId = make_global<std::wstring>(L"PID");
GlobalWString HealthAttributeNames::ProcessName = make_global<std::wstring>(L"ProcName");

GlobalWString HealthAttributeNames::ApplicationHealthPolicy = make_global<std::wstring>(L"AppHealthPolicy");
GlobalWString HealthAttributeNames::ClusterHealthPolicy = make_global<std::wstring>(L"ClusterHealthPolicy");
GlobalWString HealthAttributeNames::ClusterUpgradeHealthPolicy = make_global<std::wstring>(L"ClusterUpgradeHealthPolicy");
GlobalWString HealthAttributeNames::ApplicationHealthPolicies = make_global<std::wstring>(L"ApplicationHealthPolicies");

