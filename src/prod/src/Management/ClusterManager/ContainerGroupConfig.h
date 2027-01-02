//------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation. All rights reserved.
//------------------------------------------------------------------------------

#pragma once

#include <string>

namespace Management::ClusterManager
{
    struct ContainerGroupConfig
    {
        bool RemoveServiceFabricRuntimeAccess;
        int ReplicaRestartWaitDurationSeconds;
        int QuorumLossWaitDurationSeconds;
        std::wstring AzureFilePluginName;
        std::wstring ContainersRetentionCount;
        std::wstring IsolationLevel;
    };
}
