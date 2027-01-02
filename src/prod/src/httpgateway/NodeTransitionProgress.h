// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace HttpGateway
{
    class NodeTransitionProgress : public Common::IFabricJsonSerializable
    {
    public:
        NodeTransitionProgress();
        Common::ErrorCode FromInternalInterface(Api::INodeTransitionProgressResultPtr &);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Enum(ServiceModel::Constants::State, state_);
            fields.Field(ServiceModel::Constants::NodeTransitionResult, result_);
        }

    private:
        Management::FaultAnalysisService::TestCommandProgressState::Enum state_;
        std::shared_ptr<Management::FaultAnalysisService::NodeTransitionResult> result_;
    };
}
