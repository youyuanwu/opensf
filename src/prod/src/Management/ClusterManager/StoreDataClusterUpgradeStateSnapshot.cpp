// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.tracing;
import opensf.clustermanager.rollout;

using namespace Common;

using namespace Management::HealthManager;
using namespace Management::ClusterManager;

StoreDataClusterUpgradeStateSnapshot::StoreDataClusterUpgradeStateSnapshot()
    : StoreData()
    , stateSnapshot_()
{
}

StoreDataClusterUpgradeStateSnapshot::StoreDataClusterUpgradeStateSnapshot(
    StoreDataClusterUpgradeStateSnapshot && other)
    : StoreData(std::move(other))
    , stateSnapshot_(std::move(other.stateSnapshot_))
{
}

StoreDataClusterUpgradeStateSnapshot::StoreDataClusterUpgradeStateSnapshot(
    ClusterUpgradeStateSnapshot && snapshot)
    : StoreData()
    , stateSnapshot_(std::move(snapshot))
{
}

std::wstring const & StoreDataClusterUpgradeStateSnapshot::get_Type() const
{
    return Constants::StoreType_FabricUpgradeStateSnapshot;
}

std::wstring StoreDataClusterUpgradeStateSnapshot::ConstructKey() const
{
    return Constants::StoreKey_FabricUpgradeStateSnapshot;
}

void StoreDataClusterUpgradeStateSnapshot::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
{
    w.Write("ClusterUpgradeStateSnapshot[{0}]", stateSnapshot_);
}
