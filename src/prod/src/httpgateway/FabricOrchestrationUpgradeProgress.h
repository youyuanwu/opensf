// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace HttpGateway
{
    //
    // This is type used to send the data from the internal interface as JSON stream.
    //
    class FabricOrchestrationUpgradeProgress : public Common::IFabricJsonSerializable
    {
    public:
        FabricOrchestrationUpgradeProgress();
        Common::ErrorCode FromInternalInterface(Api::IFabricOrchestrationUpgradeStatusResultPtr &upgDesc);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Enum(ServiceModel::Constants::UpgradeState, upgradeState_);
                fields.Field(ServiceModel::Constants::ProgressStatus, progressStatus_);
                fields.Field(ServiceModel::Constants::ConfigVersion, configVersion_);
                fields.Field(ServiceModel::Constants::Details, details_);
            }

    private:
        FABRIC_UPGRADE_STATE upgradeState_;
        uint32 progressStatus_;
        std::wstring configVersion_;
        std::wstring details_;
    };

}
