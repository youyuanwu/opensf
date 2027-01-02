// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Management
{
    namespace FaultAnalysisService
    {
        class NodeTransitionResult : public ServiceModel::ClientServerMessageBody
        {
            DEFAULT_COPY_CONSTRUCTOR(NodeTransitionResult)

        public:

            NodeTransitionResult();

            NodeTransitionResult(NodeTransitionResult &&);

            __declspec(property(get = get_ErrorCode)) Common::SfResult ErrorCode;
            Common::SfResult const & get_ErrorCode() const { return errorCode_; }

            __declspec(property(get = get_NodeResult)) std::shared_ptr<Management::FaultAnalysisService::NodeResult> const& NodeResult;
            std::shared_ptr<Management::FaultAnalysisService::NodeResult> const& get_NodeResult() const { return nodeResult_; }
                   

            Common::ErrorCode FromPublicApi(FABRIC_NODE_TRANSITION_RESULT const &);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_NODE_TRANSITION_RESULT & publicResult);
            
            void ToPublicApi();

            FABRIC_FIELDS_02(errorCode_, nodeResult_);


            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Field(ServiceModel::Constants::ErrorCode, errorCode_);
                fields.Field(ServiceModel::Constants::NodeResult, nodeResult_);
            }

        private:
            Common::SfResult errorCode_;
            std::shared_ptr<Management::FaultAnalysisService::NodeResult> nodeResult_;
        };
    }
}
