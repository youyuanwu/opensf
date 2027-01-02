// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace HttpGateway
{
    //
    // This is type used to send the data from the internal interface as JSON stream.
    //
    class FabricOrchestrationUpgradeProgress
    {
    public:
        FabricOrchestrationUpgradeProgress() = default;
        Common::ErrorCode FromInternalInterface(Api::IFabricOrchestrationUpgradeStatusResultPtr &upgDesc);

    private:
        FABRIC_UPGRADE_STATE upgradeState_ = FABRIC_UPGRADE_STATE_INVALID;
        std::uint32_t progressStatus_{};
        std::wstring configVersion_;
        std::wstring details_;

    public:
        static constexpr auto json_fields = std::tuple{
            "UpgradeState", Common::JsonWireMember<&FabricOrchestrationUpgradeProgress::upgradeState_>{},
            "ProgressStatus", Common::JsonWireMember<&FabricOrchestrationUpgradeProgress::progressStatus_>{},
            "ConfigVersion", &FabricOrchestrationUpgradeProgress::configVersion_,
            "Details", &FabricOrchestrationUpgradeProgress::details_};
    };
}
