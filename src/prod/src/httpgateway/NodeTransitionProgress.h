// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace HttpGateway
{
    class NodeTransitionProgress : public Common::IFabricJsonSerializable
    {
    public:
        NodeTransitionProgress() = default;
        Common::ErrorCode FromInternalInterface(Api::INodeTransitionProgressResultPtr &);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    private:
        Management::FaultAnalysisService::TestCommandProgressState::Enum state_ = Management::FaultAnalysisService::TestCommandProgressState::Invalid;
        std::shared_ptr<Management::FaultAnalysisService::NodeTransitionResult> result_;

    public:
        static constexpr auto json_fields = std::tuple{
            "State", Common::JsonWireMember<&NodeTransitionProgress::state_>{},
            "NodeTransitionResult", Common::JsonConditionalMember<&NodeTransitionProgress::result_,
                [](auto const & model) { return model.result_ != nullptr; }>{}};
    };
}
