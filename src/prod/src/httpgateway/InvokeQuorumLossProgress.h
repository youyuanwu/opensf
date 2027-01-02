// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace HttpGateway
{
    class InvokeQuorumLossProgress : public Common::IFabricJsonSerializable
    {
    public:
        InvokeQuorumLossProgress();
        Common::ErrorCode FromInternalInterface(Api::IInvokeQuorumLossProgressResultPtr &);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Enum(ServiceModel::Constants::State, state_);
            fields.Field(ServiceModel::Constants::InvokeQuorumLossResult, result_);
        }

    private:
        Management::FaultAnalysisService::TestCommandProgressState::Enum state_;
        std::shared_ptr<Management::FaultAnalysisService::InvokeQuorumLossResult> result_;
    };
}
