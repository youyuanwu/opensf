// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/CommonConfig.h"
#include "ServiceModel/ReplicationConfigTypes.h"
#include "FileStoreServiceConfig.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Management::FileStoreService;

DEFINE_SINGLETON_COMPONENT_CONFIG(FileStoreServiceConfig)
