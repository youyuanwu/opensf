// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentConfig.h"
using namespace Common;
#include "BackupRestoreServiceConfig.h"

using namespace Management::BackupRestoreService;

DEFINE_SINGLETON_COMPONENT_CONFIG(BackupRestoreServiceConfig)

bool BackupRestoreServiceConfig::IsBackupRestoreServiceConfigured()
{
    return (GetConfig().TargetReplicaSetSize > 0);
}
