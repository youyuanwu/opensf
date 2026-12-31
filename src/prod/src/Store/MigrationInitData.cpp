// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricSerializer.h"
#include "Common/Guid.h"
#include "Common/TimeSpan.h"
#include "Common/X509StoreLocation.h"
#include "ServiceModel/store/MigrationPhase.h"

import std;
import opensf.common.formatting;
import opensf.store.config;

namespace Store { using std::byte; }
#include "MigrationSettings.h"
#include "MigrationInitData.h"

using namespace Common;

using namespace Store;

//
// PartitionInitData
//

MigrationInitData::PartitionInitData::PartitionInitData()
    : TargetPhase(MigrationPhase::Inactive)
{
}

void MigrationInitData::PartitionInitData::WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const
{
    w << "[phase=" << TargetPhase << "]";
}

//
// MigrationInitData
//

MigrationInitData::MigrationInitData()
    : targetReplicaSetSize_(0)
    , minReplicaSetSize_(0)
    , partitionPhaseMap_()
    , settings_()
{ 
}

ErrorCode MigrationInitData::FromBytes(std::vector<std::byte> const & buffer)
{
    return FabricSerializer::Deserialize(*this, const_cast<std::vector<std::byte>&>(buffer));
}

ErrorCode MigrationInitData::ToBytes(/* [out] */ std::vector<std::byte> & buffer)
{
    return FabricSerializer::Serialize(this, buffer);
}

void MigrationInitData::Initialize(MigrationSettings const & settings)
{
    settings_ = std::make_unique<MigrationSettings>(settings);
}

void MigrationInitData::Initialize(int targetReplicaSetSize, int minReplicaSetSize) 
{
    targetReplicaSetSize_ = targetReplicaSetSize;
    minReplicaSetSize_ = minReplicaSetSize;
}

void MigrationInitData::SetPhase(Common::Guid partitionId, MigrationPhase::Enum phase)
{
    auto initData = std::make_shared<PartitionInitData>();
    initData->TargetPhase = phase;
    partitionPhaseMap_[partitionId] = std::move(initData);
}

MigrationPhase::Enum MigrationInitData::GetPhase(Common::Guid partitionId)
{
    auto findIt = partitionPhaseMap_.find(partitionId);
    if (findIt == partitionPhaseMap_.end())
    {
        return MigrationPhase::Inactive;
    }
    else
    {
        return findIt->second->TargetPhase;
    }
}

void MigrationInitData::WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const
{
    w << "replicas(target/min)=" << targetReplicaSetSize_ << "/" << minReplicaSetSize_;
    w << " phases=" << partitionPhaseMap_;

    if (settings_)
    {
        w << " settings=[" << *settings_ << "]";
    }
}
