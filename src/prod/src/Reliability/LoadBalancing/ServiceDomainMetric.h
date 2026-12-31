// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Accumulator.h"
#include "DynamicBitSet.h"

namespace Reliability
{
    namespace LoadBalancingComponent
    {
        class ServiceDomainLocalMetric;
        class Node;

        class ServiceDomainMetric
        {
        public:
            ServiceDomainMetric(std::wstring && name);
            ServiceDomainMetric(ServiceDomainMetric const& other);
            ServiceDomainMetric(ServiceDomainMetric && other);

            static Common::GlobalWString const FormatHeader;

            __declspec (property(get=get_Name)) std::wstring const& Name;
            std::wstring const& get_Name() const { return name_; }

            __declspec (property(get=get_ServiceCount)) size_t ServiceCount;
            size_t get_ServiceCount() const { return serviceCount_; }

            __declspec (property(get = get_ApplicationCount, put = put_ApplicationCount)) size_t & ApplicationCount;
            size_t & get_ApplicationCount() { return applicationCount_; }
            void put_ApplicationCount(size_t applicationCount) { applicationCount_ = applicationCount; }

            __declspec (property(get=get_NodeLoadSum)) std::int64_t NodeLoadSum;
            std::int64_t get_NodeLoadSum() const { return nodeLoadSum_; }

            __declspec (property(get=get_AverageWeight)) double AverageWeight;
            double get_AverageWeight() const { return serviceCount_ == 0 ? 0.0 : std::max(totalWeight_ / serviceCount_, 0.0); }

            __declspec(property(get = get_NodeLoads)) std::map<Federation::NodeId, std::int64_t> const& NodeLoads;
            std::map<Federation::NodeId, std::int64_t> const& get_NodeLoads() const { return nodeLoads_; }

            __declspec(property(get = get_ShouldDisappearNodeLoads)) std::map<Federation::NodeId, std::int64_t> const& ShouldDisappearNodeLoads;
            std::map<Federation::NodeId, std::int64_t> const& get_ShouldDisappearNodeLoads() const { return shouldDisappearNodeLoads_; }

            void IncreaseServiceCount(double metricWeightInService, bool affectsBalancing);
            void DecreaseServiceCount(double metricWeightInService, bool affectsBalancing);

            void AddLoad(Federation::NodeId, unsigned int load, bool shouldDisappear);
            void DeleteLoad(Federation::NodeId, unsigned int load, bool shouldDisappear);

            void AddTotalLoad(unsigned int load);
            void DeleteTotalLoad(unsigned int load);

            std::int64_t GetLoad(Federation::NodeId node, bool shouldDisappear = false) const;

            void UpdateBlockNodeServiceCount(std::uint64_t nodeIndex, int delta);

            DynamicBitSet GetBlockNodeList() const;

            void VerifyLoads(ServiceDomainLocalMetric const& baseLoads, bool includeDisappearingLoad) const;
            void VerifyAreZero(bool includeDisappearingLoad) const;

            bool WriteFor(Node node, Common::StringWriterA& w) const;

            //TODO::Reversible Tracing/Writeto:#1955390
            //void WriteTo(Common::TextWriter& writer, Common::FormatOptions const&) const;
            //void WriteToEtw(uint16 contextSequenceId) const;

        private:

            void AddLoadInternal(Federation::NodeId node, unsigned int load, std::map<Federation::NodeId, std::int64_t> & loads);
            void DeleteLoadInternal(Federation::NodeId node, unsigned int load, std::map<Federation::NodeId, std::int64_t> & loads);

            std::wstring name_;

            // count of services which reports this metric
            size_t serviceCount_;

            // count of stateless services that are spanned across all nodes - not important services for triggering balancing
            size_t notAffectingBalancingServiceCount_;

            size_t applicationCount_;
            double totalWeight_;
            // all replicas except MoveInProgress and ToBeDropped replicas load
            std::map<Federation::NodeId, std::int64_t> nodeLoads_;
            // MoveInProgress and ToBeDropped replicas load
            std::map<Federation::NodeId, std::int64_t> shouldDisappearNodeLoads_;
            std::int64_t nodeLoadSum_;
            // how many services have been blocked on that node
            std::map<std::uint64_t, std::int64_t> blockNodeMap_;
        };
    }
}
