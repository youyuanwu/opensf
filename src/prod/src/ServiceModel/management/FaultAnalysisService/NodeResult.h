// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
    namespace FaultAnalysisService
    {
        class NodeResult : public ServiceModel::ClientServerMessageBody
        {
            DEFAULT_COPY_CONSTRUCTOR(NodeResult)
        
        public:

            NodeResult();
            NodeResult(std::wstring const & nodeName, FABRIC_NODE_INSTANCE_ID const nodeInstance): nodeName_(nodeName), nodeInstanceId_(nodeInstance) {};
            NodeResult(NodeResult &&);

            __declspec(property(get = get_NodeName)) std::wstring const& NodeName;
            std::wstring const& get_NodeName() const { return nodeName_; }

            __declspec(property(get = get_NodeInstanceId)) FABRIC_NODE_INSTANCE_ID  NodeInstanceId;
            FABRIC_NODE_INSTANCE_ID get_NodeInstanceId() const { return nodeInstanceId_; }

            Common::ErrorCode FromPublicApi(FABRIC_NODE_RESULT const &);
            void ToPublicApi(/* [in] */ Common::ScopedHeap &, /* [out] */ FABRIC_NODE_RESULT &) const;

            FABRIC_FIELDS_02(nodeName_, nodeInstanceId_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:
            std::wstring nodeName_;
            FABRIC_NODE_INSTANCE_ID nodeInstanceId_;

        public:
            static constexpr auto json_fields = std::tuple{
                "NodeName", &NodeResult::nodeName_,
                "NodeInstanceId", Common::JsonWireMember<&NodeResult::nodeInstanceId_>{}};
        };
    }
}
