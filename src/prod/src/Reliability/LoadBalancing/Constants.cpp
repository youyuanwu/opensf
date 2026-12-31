// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/StringLiteral.h"
#include "Constants.h"

import std;

using namespace Common;
using namespace Reliability::LoadBalancingComponent;

// Configuration
Common::StringLiteral const Constants::DummyPLBSource("DummyPLB");

// TODO: verify other load metrics should not have the same name with it
Common::GlobalWString const Constants::MoveCostMetricName = make_global<std::wstring>(L"_MoveCost_");

Common::GlobalWString const Constants::FaultDomainIdScheme = make_global<std::wstring>(L"fd");
Common::GlobalWString const Constants::UpgradeDomainIdScheme = make_global<std::wstring>(L"ud");

Common::GlobalWString const Constants::ImplicitNodeType= make_global<std::wstring>(L"NodeType");
Common::GlobalWString const Constants::ImplicitNodeName= make_global<std::wstring>(L"NodeName");
Common::GlobalWString const Constants::ImplicitUpgradeDomainId= make_global<std::wstring>(L"UpgradeDomain");
Common::GlobalWString const Constants::ImplicitFaultDomainId= make_global<std::wstring>(L"FaultDomain");

double const Constants::MetricWeightHigh = 1;
double const Constants::MetricWeightMedium = 0.3;
double const Constants::MetricWeightLow = 0.1;
double const Constants::MetricWeightZero = 0.0;

double const Constants::SmallValue = 0.001;

std::vector<GlobalWString> const Constants::DefaultServicesNameList = [] {
    std::vector<GlobalWString> v;
    v.push_back(make_global<std::wstring>(L"ClusterManagerService"));
    v.push_back(make_global<std::wstring>(L"RepairManagerService"));
    v.push_back(make_global<std::wstring>(L"FileStoreService"));
    v.push_back(make_global<std::wstring>(L"TokenValidationService"));
    v.push_back(make_global<std::wstring>(L"NamingService"));
    v.push_back(make_global<std::wstring>(L"InfrastructureService"));
    return v;
} ();
