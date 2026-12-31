//------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation. All rights reserved.
//------------------------------------------------------------------------------

import std;
import opensf.common.tracing;
import opensf.clustermanager.rollout;

using namespace Common;
using namespace Management::ClusterManager;

StoreDataVolume::StoreDataVolume(
    std::wstring const & volumeName)
    : volumeName_(volumeName)
    , volumeDescription_()
{
}

StoreDataVolume::StoreDataVolume(
    Management::ClusterManager::VolumeDescriptionSPtr const & volumeDescription)
    : volumeName_((volumeDescription == nullptr) ? L"" : volumeDescription->VolumeName)
    , volumeDescription_(volumeDescription)
{
}

std::wstring const & StoreDataVolume::get_Type() const
{
    return Constants::StoreType_Volume;
}

std::wstring StoreDataVolume::ConstructKey() const
{
    return volumeName_;
}

void StoreDataVolume::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
{
    w.Write("StoreDataVolume({0})", volumeDescription_);
}
