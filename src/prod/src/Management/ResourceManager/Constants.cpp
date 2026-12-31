// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Constants.h"

import std;
import opensf.common.tracing;

using namespace Common;

using namespace Management::ResourceManager;

GlobalWString Constants::RequestTrackerSubComponent = make_global<std::wstring>(L"ResourceReference");

GlobalWString StoreTypes::Resources = make_global<std::wstring>(L"Resources");
