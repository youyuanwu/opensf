// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class NodeLoadInformationQueryResult
      : public Serialization::FabricSerializable
    {
    public:
        NodeLoadInformationQueryResult();

        NodeLoadInformationQueryResult(
            std::wstring const & nodeName,
            std::vector<ServiceModel::NodeLoadMetricInformation> && nodeLoadMetricInformation);

        NodeLoadInformationQueryResult(NodeLoadInformationQueryResult const & other) = default;
        NodeLoadInformationQueryResult(NodeLoadInformationQueryResult && other) = default;

        NodeLoadInformationQueryResult & operator = (NodeLoadInformationQueryResult const & other) = default;
        NodeLoadInformationQueryResult & operator = (NodeLoadInformationQueryResult && other) = default;
        
        __declspec(property(get=get_NodeName, put=put_NodeName)) std::wstring const& NodeName;
        std::wstring const& get_NodeName() const { return nodeName_; }
        void put_NodeName(std::wstring const& nodeName) { nodeName_ = nodeName; }
        
        __declspec(property(get=get_NodeLoadMetricInformation, put=put_NodeLoadMetricInformation)) std::vector<ServiceModel::NodeLoadMetricInformation> & NodeLoadMetricInformation;
        std::vector<ServiceModel::NodeLoadMetricInformation> & get_NodeLoadMetricInformation() { return nodeLoadMetricInformation_; }        
        void put_NodeLoadMetricInformation(std::vector<ServiceModel::NodeLoadMetricInformation> && nodeLoadMetricInformation) { nodeLoadMetricInformation_ = move(nodeLoadMetricInformation); }

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_NODE_LOAD_INFORMATION & publicNodeQueryResult) const ;

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_NODE_LOAD_INFORMATION const& publicNodeQueryResult);

        FABRIC_FIELDS_02(
            nodeName_,
            nodeLoadMetricInformation_)

    private:
        std::wstring nodeName_;
        std::vector<ServiceModel::NodeLoadMetricInformation> nodeLoadMetricInformation_;

    public:
        static constexpr auto json_fields = std::tuple{
            "NodeName", &NodeLoadInformationQueryResult::nodeName_,
            "NodeLoadMetricInformation", &NodeLoadInformationQueryResult::nodeLoadMetricInformation_};
    };

}
