// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace HttpGateway
{
    class RestartPartitionProgress : public Common::IFabricJsonSerializable
    {
    public:
        RestartPartitionProgress();
        Common::ErrorCode FromInternalInterface(Api::IRestartPartitionProgressResultPtr &);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Enum(ServiceModel::Constants::State, state_);
            fields.Field(ServiceModel::Constants::RestartPartitionResult, result_);
        }

    private:
        Management::FaultAnalysisService::TestCommandProgressState::Enum state_;
        std::shared_ptr<Management::FaultAnalysisService::RestartPartitionResult> result_;
    };
}
