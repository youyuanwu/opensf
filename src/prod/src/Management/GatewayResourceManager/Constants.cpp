// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Utility.h"
#include "Constants.h"

import std;

using namespace Common;
using namespace Management::GatewayResourceManager;

// -------------------------------
// Service Description
// -------------------------------

GlobalWString Constants::GatewayResourceManagerPrimaryCountName = make_global<std::wstring>(L"__GatewayResourceManagerPrimaryCount__");
GlobalWString Constants::GatewayResourceManagerReplicaCountName = make_global<std::wstring>(L"__GatewayResourceManagerReplicaCount__");
GlobalWString Constants::CreateGatewayResourceAction = make_global<std::wstring>(L"CreateGatewayResourceAction");
GlobalWString Constants::DeleteGatewayResourceAction = make_global<std::wstring>(L"DeleteGatewayResourceAction");
GlobalWString Constants::QueryGatewayResourceAction = make_global<std::wstring>(L"QueryGatewayResourceAction");
