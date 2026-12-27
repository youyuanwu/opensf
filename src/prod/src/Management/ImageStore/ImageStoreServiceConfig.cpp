// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/CommonConfig.h"
#include "ServiceModel/ReplicationConfigTypes.h"
#include "ImageStoreServiceConfig.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Management::ImageStore;

DEFINE_SINGLETON_COMPONENT_CONFIG(ImageStoreServiceConfig)
