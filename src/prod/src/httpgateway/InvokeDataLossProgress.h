// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace HttpGateway
{
    class InvokeDataLossProgress : public Common::IFabricJsonSerializable
    {
    public:
        InvokeDataLossProgress() = default;
        Common::ErrorCode FromInternalInterface(Api::IInvokeDataLossProgressResultPtr &);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    private:
        Management::FaultAnalysisService::TestCommandProgressState::Enum state_ = Management::FaultAnalysisService::TestCommandProgressState::Invalid;
        std::shared_ptr<Management::FaultAnalysisService::InvokeDataLossResult> result_;

    public:
        static constexpr auto json_fields = std::tuple{
            "State", Common::JsonWireMember<&InvokeDataLossProgress::state_>{},
            "InvokeDataLossResult", Common::JsonConditionalMember<&InvokeDataLossProgress::result_,
                [](auto const & model) { return model.result_ != nullptr; }>{}};
    };
}
