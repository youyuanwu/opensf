// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/SizeEstimationMacros.h"
#include "Common/StringLiteral.h"
#include "Common/Win32Types.h"

import std;
import opensf.common.json;
import opensf.common.serialization;
import opensf.common.formatting;
import opensf.servicemodel.health;

using namespace std;
using namespace Common;
using namespace ServiceModel;

INITIALIZE_BASE_DYNAMIC_SIZE_ESTIMATION(HealthStateChunkList)

StringLiteral const TraceSource("HealthStateChunkList");

HealthStateChunkList::HealthStateChunkList()
    : Common::IFabricJsonSerializable()
    , Serialization::FabricSerializable()
    , totalCount_(0)
{
}

HealthStateChunkList::HealthStateChunkList(Common::Win32ULong totalCount)
    : Common::IFabricJsonSerializable()
    , Serialization::FabricSerializable()
    , totalCount_(totalCount)
{
}

HealthStateChunkList::~HealthStateChunkList()
{
}
