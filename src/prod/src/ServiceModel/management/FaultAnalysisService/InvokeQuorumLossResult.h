// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Management
{
    namespace FaultAnalysisService
    {
        class InvokeQuorumLossResult : public ServiceModel::ClientServerMessageBody
        {
            DEFAULT_COPY_CONSTRUCTOR(InvokeQuorumLossResult)
            
        public:

            InvokeQuorumLossResult();

            InvokeQuorumLossResult(InvokeQuorumLossResult &&);

            __declspec(property(get = get_ErrorCode)) Common::SfResult ErrorCode;
            Common::SfResult const & get_ErrorCode() const { return errorCode_; }

            __declspec(property(get = get_SelectedPartition)) std::shared_ptr<Management::FaultAnalysisService::SelectedPartition> const& Partition;
            std::shared_ptr<Management::FaultAnalysisService::SelectedPartition> const& get_SelectedPartition() const { return selectedPartition_; }
            
            Common::ErrorCode FromPublicApi(FABRIC_PARTITION_QUORUM_LOSS_RESULT const &);
            void ToPublicApi(/* [in] */ Common::ScopedHeap &, /* [out] */ FABRIC_PARTITION_QUORUM_LOSS_RESULT &) const;

            FABRIC_FIELDS_02(errorCode_, selectedPartition_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Field(ServiceModel::Constants::ErrorCode, errorCode_);
                fields.Field(ServiceModel::Constants::SelectedPartition, selectedPartition_);
            }

        private:
            Common::SfResult errorCode_;
            std::shared_ptr<Management::FaultAnalysisService::SelectedPartition> selectedPartition_;
        };
    }
}
