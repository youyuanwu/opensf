// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "VersionManager.h"
#include "data/utilities/PartitionedReplicaId.h"
#include "VersionManagerFactory.h"

import std;
import opensf.common.tracing;

using namespace Data::Utilities;
using namespace Data::LoggingReplicator;

ktl::StatusCode VersionManagerFactory::Create(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ TxnReplicator::IVersionProvider & versionProvider,
    /* [in] */ KAllocator & allocator,
    /* [out] */ TxnReplicator::IVersionManager::SPtr & versionManager)
{
    (void)traceId;

    VersionManager::SPtr tmpVersionManager = VersionManager::Create(allocator);

    if (ktl::status::succeeded(tmpVersionManager->Status()) == false)
    {
        return tmpVersionManager->Status();
    }

    tmpVersionManager->Initialize(versionProvider);
    versionManager = tmpVersionManager.RawPtr();

    return tmpVersionManager->Status();
}
