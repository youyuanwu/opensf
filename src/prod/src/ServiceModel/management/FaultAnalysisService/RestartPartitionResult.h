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
        class RestartPartitionResult : public ServiceModel::ClientServerMessageBody
        {
            DEFAULT_COPY_CONSTRUCTOR(RestartPartitionResult)

        public:

            RestartPartitionResult();

            RestartPartitionResult(RestartPartitionResult &&);

            __declspec(property(get = get_ErrorCode)) Common::SfResult ErrorCode;
            Common::SfResult const & get_ErrorCode() const { return errorCode_; }

            __declspec(property(get = get_SelectedPartition)) std::shared_ptr<Management::FaultAnalysisService::SelectedPartition> const& Partition;
            std::shared_ptr<Management::FaultAnalysisService::SelectedPartition> const& get_SelectedPartition() const { return selectedPartition_; }

            Common::ErrorCode FromPublicApi(FABRIC_PARTITION_RESTART_RESULT const &);
            void ToPublicApi(/* [in] */ Common::ScopedHeap &, /* [out] */ FABRIC_PARTITION_RESTART_RESULT &) const;

            FABRIC_FIELDS_02(errorCode_, selectedPartition_);


            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:
            Common::SfResult errorCode_;
            std::shared_ptr<Management::FaultAnalysisService::SelectedPartition> selectedPartition_;

        public:
            static constexpr auto json_fields = std::tuple{
                "ErrorCode", Common::JsonWireMember<&RestartPartitionResult::errorCode_>{},
                "SelectedPartition", Common::JsonConditionalMember<&RestartPartitionResult::selectedPartition_,
                    [](auto const & model) { return model.selectedPartition_ != nullptr; }>{}};
        };
    }
}
