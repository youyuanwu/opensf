// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <map>
#include "ServiceModel/federation/NodeId.h"

namespace Reliability
{
    namespace LoadBalancingComponent
    {
        class ReservationLoad
        {

        public:
            explicit ReservationLoad();

            ReservationLoad(ReservationLoad && other);

            static std::wstring const FormatHeader;

            __declspec(property(get = get_NodeReservedLoad)) std::map<Federation::NodeId, std::int64_t> const& NodeReservedLoad;
            std::map<Federation::NodeId, std::int64_t> const& get_NodeReservedLoad() const { return nodeReservedLoad_; }

            __declspec(property(get = get_TotalReservedLoadUsed)) std::int64_t TotalReservedLoadUsed;
             std::int64_t get_TotalReservedLoadUsed() const { return totalReservedLoadUsed_; }

            // add load for metrics -> affects totalReservedLoadUsed_
            void UpdateTotalReservedLoadUsed(std::int64_t load);

            // update on specific node load -> affects nodeReservedLoadUsed_
            void AddNodeReservedLoadForAllApps(Federation::NodeId node, std::int64_t load);
            void DeleteNodeReservedLoadForAllApps(Federation::NodeId node, std::int64_t load);
            
            std::int64_t GetNodeReservedLoadUsed(Federation::NodeId nodeId) const;

            void MergeReservedLoad(ReservationLoad& other);

        private:
            // NodeID to reservation load for all applications on that node
            std::map<Federation::NodeId, std::int64_t> nodeReservedLoad_;

            // metric to total reserved load map for all applications, for all nodes
            // Total equal to the sum of all application reserved load (actual load if less than capacity)
            std::int64_t totalReservedLoadUsed_;
        };
    }
}
