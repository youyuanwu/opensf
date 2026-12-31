// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.tracing;
import opensf.clustermanager.rollout;

using namespace Common;

using namespace Management::ClusterManager;

StoreDataVerifiedFabricUpgradeDomains::StoreDataVerifiedFabricUpgradeDomains()
    : StoreData()
    , upgradeDomains_()
{
}

StoreDataVerifiedFabricUpgradeDomains::StoreDataVerifiedFabricUpgradeDomains(
    std::vector<std::wstring> && verifiedDomains)
    : StoreData()
    , upgradeDomains_(std::move(verifiedDomains))
{
}

std::wstring const & StoreDataVerifiedFabricUpgradeDomains::get_Type() const
{
    return Constants::StoreType_VerifiedFabricUpgradeDomains;
}

std::wstring StoreDataVerifiedFabricUpgradeDomains::ConstructKey() const
{
    return Constants::StoreKey_VerifiedFabricUpgradeDomains;
}

void StoreDataVerifiedFabricUpgradeDomains::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
{
    w.Write("VerifiedFabricUpgradeDomains: {0}", upgradeDomains_);
}
