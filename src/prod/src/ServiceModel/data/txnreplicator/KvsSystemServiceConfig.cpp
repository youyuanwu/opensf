// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/CommonConfig.h"
#include "Common/ComponentConfig.h"
#include "Common/Global.h"
#include "ServiceModel/data/txnreplicator/SLConfigPointers.h"
#include "ServiceModel/data/txnreplicator/SLConfigMacros.h"
#include "ServiceModel/data/txnreplicator/SLConfigBase.h"
#include "ServiceModel/data/txnreplicator/SLConfigValues.h"
#include "ServiceModel/data/txnreplicator/KvsSystemServiceConfig.h"

using namespace std;
using namespace Common;
using namespace TxnReplicator;

DEFINE_SINGLETON_COMPONENT_CONFIG(KvsSystemServiceConfig)
