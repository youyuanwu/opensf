// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

#include <cstdint>

namespace ServiceModel
{
    class LoadMetricInformation 
        : public Serialization::FabricSerializable
    {
    public:
        LoadMetricInformation();

        LoadMetricInformation(LoadMetricInformation && other);
        LoadMetricInformation(LoadMetricInformation const & other);

        LoadMetricInformation const & operator = (LoadMetricInformation const & other);
        LoadMetricInformation const & operator = (LoadMetricInformation && other);
        
        __declspec(property(get=get_Name, put=put_Name)) std::wstring const& Name;
        std::wstring const& get_Name() const { return name_; }
        void put_Name(std::wstring const& name) { name_ = name; }

        __declspec(property(get=get_IsBalancedBefore, put=put_IsBalancedBefore)) bool IsBalancedBefore;
        bool get_IsBalancedBefore() const { return isBlanacedBefore_; }
        void put_IsBalancedBefore(bool isBlanacedBefore) { isBlanacedBefore_ = isBlanacedBefore; }

        __declspec(property(get=get_IsBalancedAfter, put=put_IsBalancedAfter)) bool IsBalancedAfter;
        bool get_IsBalancedAfter() const { return isBlanacedAfter_; }
        void put_IsBalancedAfter(bool isBlanacedAfter) { isBlanacedAfter_ = isBlanacedAfter; }

        __declspec(property(get=get_DeviationBefore, put=put_DeviationBefore)) double DeviationBefore;
        double get_DeviationBefore() const { return deviationBefore_; }
        void put_DeviationBefore(double deviationBefore) { deviationBefore_ = deviationBefore; }
               
        __declspec(property(get=get_DeviationAfter, put=put_DeviationAfter)) double DeviationAfter;
        double get_DeviationAfter() const { return deviationAfter_; }
        void put_DeviationAfter(double deviationAfter) { deviationAfter_ = deviationAfter; }
        
        __declspec(property(get=get_BalancingThreshold, put=put_BalancingThreshold)) double BalancingThreshold;
        double get_BalancingThreshold() const { return balancingThreshold_; }
        void put_BalancingThreshold(double balancingThreshold) { balancingThreshold_ = balancingThreshold; }

        __declspec(property(get=get_Action, put=put_Action)) std::wstring & Action;
        std::wstring const & get_Action() const { return action_; }
        void put_Action(std::wstring const& action) { action_ = action; }

        __declspec(property(get=get_ActivityThreshold, put=put_ActivityThreshold)) unsigned int ActivityThreshold;
        unsigned int get_ActivityThreshold() const { return activityThreshold_; }
        void put_ActivityThreshold(unsigned int activityThreshold) { activityThreshold_ = activityThreshold; }

        __declspec(property(get=get_ClusterCapacity, put=put_ClusterCapacity)) std::int64_t ClusterCapacity;
        std::int64_t get_ClusterCapacity() const { return clusterCapacity_; }
        void put_ClusterCapacity(std::int64_t clusterCapacity) { clusterCapacity_ = clusterCapacity; }

        __declspec(property(get=get_ClusterLoad, put=put_ClusterLoad)) std::int64_t ClusterLoad;
        std::int64_t get_ClusterLoad() const { return clusterLoad_; }
        void put_ClusterLoad(std::int64_t clusterLoad) { clusterLoad_ = clusterLoad; }

        __declspec(property(get=get_RemainingUnbufferedCapacity, put=put_RemainingUnbufferedCapacity)) std::int64_t RemainingUnbufferedCapacity;
        std::int64_t get_RemainingUnbufferedCapacity() const { return remainingUnbufferedCapacity_; }
        void put_RemainingUnbufferedCapacity(std::int64_t remainingUnbufferedCapacity) { remainingUnbufferedCapacity_ = remainingUnbufferedCapacity; }

        __declspec(property(get=get_NodeBufferPercentage, put=put_NodeBufferPercentage)) double NodeBufferPercentage;
        double get_NodeBufferPercentage() const { return nodeBufferPercentage_; }
        void put_NodeBufferPercentage(double nodeBufferPercentage) { nodeBufferPercentage_ = nodeBufferPercentage; }

        __declspec(property(get=get_BufferedCapacity, put=put_BufferedCapacity)) std::int64_t BufferedCapacity;
        std::int64_t get_BufferedCapacity() const { return bufferedCapacity_; }
        void put_BufferedCapacity(std::int64_t bufferedCapacity) { bufferedCapacity_ = bufferedCapacity; }

        __declspec(property(get=get_RemainingBufferedCapacity, put=put_RemainingBufferedCapacity)) std::int64_t RemainingBufferedCapacity;
        std::int64_t get_RemainingBufferedCapacity() const { return remainingBufferedCapacity_; }
        void put_RemainingBufferedCapacity(std::int64_t remainingBufferedCapacity) { remainingBufferedCapacity_ = remainingBufferedCapacity; }

        __declspec(property(get=get_IsClusterCapacityViolation, put=put_IsClusterCapacityViolation)) bool IsClusterCapacityViolation;
        bool get_IsClusterCapacityViolation() const { return isClusterCapacityViolation_; }
        void put_IsClusterCapacityViolation(bool isClusterCapacityViolation) { isClusterCapacityViolation_ = isClusterCapacityViolation; }

        __declspec(property(get = get_MinNodeLoadValue, put = put_MinNodeLoadValue)) std::int64_t MinNodeLoadValue;
        std::int64_t get_MinNodeLoadValue() const { return minNodeLoadValue_; }
        void put_MinNodeLoadValue(std::int64_t minNodeLoadValue) { minNodeLoadValue_ = minNodeLoadValue; }

        __declspec(property(get = get_MinNodeLoadNodeId, put = put_MinNodeLoadNodeId)) Federation::NodeId const & MinNodeLoadNodeId;
        Federation::NodeId const & get_MinNodeLoadNodeId() const { return minNodeLoadNodeId_; }
        void put_MinNodeLoadNodeId(Federation::NodeId  minNodeLoadNodeId) { minNodeLoadNodeId_ = minNodeLoadNodeId; }

        __declspec(property(get = get_MaxNodeLoadValue, put = put_MaxNodeLoadValue)) std::int64_t MaxNodeLoadValue;
        std::int64_t get_MaxNodeLoadValue() const { return maxNodeLoadValue_; }
        void put_MaxNodeLoadValue(std::int64_t maxNodeLoadValue) { maxNodeLoadValue_ = maxNodeLoadValue; }

        __declspec(property(get = get_MaxNodeLoadNodeId, put = put_MaxNodeLoadNodeId)) Federation::NodeId const & MaxNodeLoadNodeId;
        Federation::NodeId const & get_MaxNodeLoadNodeId() const { return maxNodeLoadNodeId_; }
        void put_MaxNodeLoadNodeId(Federation::NodeId  maxNodeLoadNodeId) { maxNodeLoadNodeId_ = maxNodeLoadNodeId; }

        __declspec(property(get = get_CurrentClusterLoad, put = put_currentClusterLoad)) double CurrentClusterLoad;
        double get_CurrentClusterLoad() const { return currentClusterLoad_; }
        void put_currentClusterLoad(double value) { currentClusterLoad_ = value; }

        __declspec(property(get = get_BufferedClusterCapacityRemaining, put = put_BufferedClusterCapacityRemaining)) double BufferedClusterCapacityRemaining;
        double get_BufferedClusterCapacityRemaining() const { return bufferedClusterCapacityRemaining_; }
        void put_BufferedClusterCapacityRemaining(double value) { bufferedClusterCapacityRemaining_ = value; }

        __declspec(property(get = get_ClusterCapacityRemaining, put = put_ClusterCapacityRemaining)) double ClusterCapacityRemaining;
        double get_ClusterCapacityRemaining() const { return clusterCapacityRemaining_; }
        void put_ClusterCapacityRemaining(double value) { clusterCapacityRemaining_ = value; }

        __declspec(property(get = get_MaximumNodeLoad, put = put_MaximumNodeLoad)) double MaximumNodeLoad;
        double get_MaximumNodeLoad() const { return maximumNodeLoad_; }
        void put_MaximumNodeLoad(double value) { maximumNodeLoad_ = value; }

        __declspec(property(get = get_MinimumNodeLoad, put = put_MinimumNodeLoad)) double MinimumNodeLoad;
        double get_MinimumNodeLoad() const { return minimumNodeLoad_; }
        void put_MinimumNodeLoad(double value) { minimumNodeLoad_ = value; }

        void ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_LOAD_METRIC_INFORMATION  &) const;
        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_LOAD_METRIC_INFORMATION  const &);
        
        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_24(name_,
        isBlanacedBefore_,
        isBlanacedAfter_, 
        deviationBefore_, 
        deviationAfter_, 
        balancingThreshold_,
        action_,
        activityThreshold_,
        clusterCapacity_,
        clusterLoad_,
        remainingUnbufferedCapacity_,
        nodeBufferPercentage_,
        bufferedCapacity_,
        remainingBufferedCapacity_,
        isClusterCapacityViolation_,
        minNodeLoadValue_,
        minNodeLoadNodeId_,
        maxNodeLoadValue_,
        maxNodeLoadNodeId_,
        currentClusterLoad_,
        bufferedClusterCapacityRemaining_,
        clusterCapacityRemaining_,
        maximumNodeLoad_,
        minimumNodeLoad_);

    private:
        std::wstring name_;
        bool isBlanacedBefore_;
        bool isBlanacedAfter_;
        double deviationBefore_;
        double deviationAfter_;
        double balancingThreshold_;
        std::wstring action_;
        unsigned int activityThreshold_;
        std::int64_t clusterCapacity_;
        std::int64_t clusterLoad_;
        bool isClusterCapacityViolation_;
        std::int64_t remainingUnbufferedCapacity_;
        double nodeBufferPercentage_;
        std::int64_t bufferedCapacity_;
        std::int64_t remainingBufferedCapacity_;
        std::int64_t minNodeLoadValue_;
        Federation::NodeId minNodeLoadNodeId_;
        std::int64_t maxNodeLoadValue_;
        Federation::NodeId maxNodeLoadNodeId_;
        double currentClusterLoad_;
        double bufferedClusterCapacityRemaining_;
        double clusterCapacityRemaining_;
        double maximumNodeLoad_;
        double minimumNodeLoad_;

    public:
        static constexpr auto json_fields = std::tuple{
            "Name", &LoadMetricInformation::name_,
            "IsBalancedBefore", &LoadMetricInformation::isBlanacedBefore_,
            "IsBalancedAfter", &LoadMetricInformation::isBlanacedAfter_,
            "DeviationBefore", Common::JsonWireMember<&LoadMetricInformation::deviationBefore_>{},
            "DeviationAfter", Common::JsonWireMember<&LoadMetricInformation::deviationAfter_>{},
            "BalancingThreshold", Common::JsonWireMember<&LoadMetricInformation::balancingThreshold_>{},
            "Action", &LoadMetricInformation::action_,
            "ActivityThreshold", Common::JsonWireMember<&LoadMetricInformation::activityThreshold_>{},
            "ClusterCapacity", Common::JsonWireMember<&LoadMetricInformation::clusterCapacity_>{},
            "ClusterLoad", Common::JsonWireMember<&LoadMetricInformation::clusterLoad_>{},
            "RemainingUnbufferedCapacity", Common::JsonWireMember<&LoadMetricInformation::remainingUnbufferedCapacity_>{},
            "NodeBufferPercentage", Common::JsonWireMember<&LoadMetricInformation::nodeBufferPercentage_>{},
            "BufferedCapacity", Common::JsonWireMember<&LoadMetricInformation::bufferedCapacity_>{},
            "RemainingBufferedCapacity", Common::JsonWireMember<&LoadMetricInformation::remainingBufferedCapacity_>{},
            "IsClusterCapacityViolation", &LoadMetricInformation::isClusterCapacityViolation_,
            "MinNodeLoadValue", Common::JsonWireMember<&LoadMetricInformation::minNodeLoadValue_>{},
            "MinNodeLoadId", Common::JsonWireMember<&LoadMetricInformation::minNodeLoadNodeId_>{},
            "MaxNodeLoadValue", Common::JsonWireMember<&LoadMetricInformation::maxNodeLoadValue_>{},
            "MaxNodeLoadId", Common::JsonWireMember<&LoadMetricInformation::maxNodeLoadNodeId_>{},
            "CurrentClusterLoad", Common::JsonWireMember<&LoadMetricInformation::currentClusterLoad_>{},
            "BufferedClusterCapacityRemaining", Common::JsonWireMember<&LoadMetricInformation::bufferedClusterCapacityRemaining_>{},
            "ClusterCapacityRemaining", Common::JsonWireMember<&LoadMetricInformation::clusterCapacityRemaining_>{},
            "MaximumNodeLoad", Common::JsonWireMember<&LoadMetricInformation::maximumNodeLoad_>{},
            "MinimumNodeLoad", Common::JsonWireMember<&LoadMetricInformation::minimumNodeLoad_>{}};
    };
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::LoadMetricInformation);
