// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

#include <cstdint>

namespace ServiceModel
{
    class NodeLoadMetricInformation 
        : public Serialization::FabricSerializable
    {
    public:
        NodeLoadMetricInformation();

        NodeLoadMetricInformation(NodeLoadMetricInformation && other);
        NodeLoadMetricInformation(NodeLoadMetricInformation const & other);

        NodeLoadMetricInformation const & operator = (NodeLoadMetricInformation const & other);
        NodeLoadMetricInformation const & operator = (NodeLoadMetricInformation && other);
        
        __declspec(property(get=get_Name, put=put_Name)) std::wstring const& Name;
        std::wstring const& get_Name() const { return name_; }
        void put_Name(std::wstring && name) { name_ = std::move(name); }
        
        __declspec(property(get=get_NodeCapacity, put=put_NodeCapacity)) std::int64_t NodeCapacity;
        std::int64_t get_NodeCapacity() const { return nodeCapacity_; }
        void put_NodeCapacity(std::int64_t nodeCapacity) { nodeCapacity_ = nodeCapacity; }
        
        __declspec(property(get=get_NodeLoad, put=put_NodeLoad)) std::int64_t NodeLoad;
        std::int64_t get_NodeLoad() const { return nodeLoad_; }
        void put_NodeLoad(std::int64_t nodeLoad) { nodeLoad_ = nodeLoad; }

        __declspec(property(get=get_NodeRemainingCapacity, put=put_NodeRemainingCapacity)) std::int64_t NodeRemainingCapacity;
        std::int64_t get_NodeRemainingCapacity() const { return nodeRemainingCapacity_; }
        void put_NodeRemainingCapacity(std::int64_t nodeRemainingCapacity) { nodeRemainingCapacity_ = nodeRemainingCapacity; }

        __declspec(property(get=get_IsCapacityViolation, put=put_IsCapacityViolation)) bool IsCapacityViolation;
        bool get_IsCapacityViolation() const { return isCapacityViolation_; }
        void put_IsCapacityViolation(bool isCapacityViolation) { isCapacityViolation_ = isCapacityViolation; }

        __declspec(property(get=get_NodeBufferedCapacity, put=put_NodeBufferedCapacity)) std::int64_t NodeBufferedCapacity;
        std::int64_t get_NodeBufferedCapacity() const { return nodeBufferedCapacity_; }
        void put_NodeBufferedCapacity(std::int64_t nodeBufferedCapacity) { nodeBufferedCapacity_ = nodeBufferedCapacity; }

        __declspec(property(get=get_NodeRemainingBufferedCapacity, put=put_NodeRemainingBufferedCapacity)) std::int64_t NodeRemainingBufferedCapacity;
        std::int64_t get_NodeRemainingBufferedCapacity() const { return nodeRemainingBufferedCapacity_; }
        void put_NodeRemainingBufferedCapacity(std::int64_t nodeRemainingBufferedCapacity) { nodeRemainingBufferedCapacity_ = nodeRemainingBufferedCapacity; }

        __declspec(property(get = get_CurrentNodeLoad, put = put_CurrentNodeLoad)) double CurrentNodeLoad;
        double get_CurrentNodeLoad() const { return currentNodeLoad_; }
        void put_CurrentNodeLoad(double currentNodeLoad) { currentNodeLoad_ = currentNodeLoad; }

        __declspec(property(get = get_NodeCapacityRemaining, put = put_NodeCapacityRemaining)) double NodeCapacityRemaining;
        double get_NodeCapacityRemaining() const { return nodeCapacityRemaining_; }
        void put_NodeCapacityRemaining(double nodeCapacityRemaining) { nodeCapacityRemaining_ = nodeCapacityRemaining; }

        __declspec(property(get = get_BufferedNodeCapacityRemaining, put = put_BufferedNodeCapacityRemaining)) double BufferedNodeCapacityRemaining;
        double get_BufferedNodeCapacityRemaining() const { return bufferedNodeCapacityRemaining_; }
        void put_BufferedNodeCapacityRemaining(double bufferednodeCapacityRemaining) { bufferedNodeCapacityRemaining_ = bufferednodeCapacityRemaining; }

        void ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_NODE_LOAD_METRIC_INFORMATION  &) const;
        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_NODE_LOAD_METRIC_INFORMATION  const &);
        
        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_10(name_,
        nodeCapacity_,
        nodeLoad_,
        nodeRemainingCapacity_,
        isCapacityViolation_,
        nodeBufferedCapacity_,
        nodeRemainingBufferedCapacity_,
        currentNodeLoad_,
        nodeCapacityRemaining_,
        bufferedNodeCapacityRemaining_);

    private:
        std::wstring name_;
        std::int64_t nodeCapacity_;
        std::int64_t nodeLoad_;
        std::int64_t nodeRemainingCapacity_;
        bool isCapacityViolation_;
        std::int64_t nodeBufferedCapacity_;
        std::int64_t nodeRemainingBufferedCapacity_;
        double currentNodeLoad_;
        double nodeCapacityRemaining_;
        double bufferedNodeCapacityRemaining_;

    public:
        static constexpr auto json_fields = std::tuple{
            "Name", &NodeLoadMetricInformation::name_,
            "NodeCapacity", Common::JsonWireMember<&NodeLoadMetricInformation::nodeCapacity_>{},
            "NodeLoad", Common::JsonWireMember<&NodeLoadMetricInformation::nodeLoad_>{},
            "NodeRemainingCapacity", Common::JsonWireMember<&NodeLoadMetricInformation::nodeRemainingCapacity_>{},
            "IsCapacityViolation", &NodeLoadMetricInformation::isCapacityViolation_,
            "NodeBufferedCapacity", Common::JsonWireMember<&NodeLoadMetricInformation::nodeBufferedCapacity_>{},
            "NodeRemainingBufferedCapacity", Common::JsonWireMember<&NodeLoadMetricInformation::nodeRemainingBufferedCapacity_>{},
            "CurrentNodeLoad", Common::JsonWireMember<&NodeLoadMetricInformation::currentNodeLoad_>{},
            "NodeCapacityRemaining", Common::JsonWireMember<&NodeLoadMetricInformation::nodeCapacityRemaining_>{},
            "BufferedNodeCapacityRemaining", Common::JsonWireMember<&NodeLoadMetricInformation::bufferedNodeCapacityRemaining_>{}};
    };
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::NodeLoadMetricInformation);

