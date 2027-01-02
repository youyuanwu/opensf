// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace HttpGateway
{
    class RestartPartitionProgress : public Common::IFabricJsonSerializable
    {
    public:
        RestartPartitionProgress() = default;
        Common::ErrorCode FromInternalInterface(Api::IRestartPartitionProgressResultPtr &);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    private:
        Management::FaultAnalysisService::TestCommandProgressState::Enum state_ = Management::FaultAnalysisService::TestCommandProgressState::Invalid;
        std::shared_ptr<Management::FaultAnalysisService::RestartPartitionResult> result_;

    public:
        static constexpr auto json_fields = std::tuple{
            "State", Common::JsonWireMember<&RestartPartitionProgress::state_>{},
            "RestartPartitionResult", Common::JsonConditionalMember<&RestartPartitionProgress::result_,
                [](auto const & model) { return model.result_ != nullptr; }>{}};
    };
}
