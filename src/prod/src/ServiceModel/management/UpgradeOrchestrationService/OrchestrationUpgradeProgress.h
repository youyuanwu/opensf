// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Management
{
    namespace UpgradeOrchestrationService
    {
        class OrchestrationUpgradeProgress : public Serialization::FabricSerializable
        {
        public:
            OrchestrationUpgradeProgress();

            OrchestrationUpgradeProgress(OrchestrationUpgradeProgress &&);

            OrchestrationUpgradeProgress & operator=(OrchestrationUpgradeProgress &&);

			OrchestrationUpgradeProgress(OrchestrationUpgradeState::Enum state, std::uint32_t progressStatus, const std::wstring &configVersion, const std::wstring &details);

            __declspec(property(get = get_State)) UpgradeOrchestrationService::OrchestrationUpgradeState::Enum State;
            OrchestrationUpgradeState::Enum const & get_State() const { return state_; }

            __declspec(property(get = get_ProgressStatus)) std::uint32_t ProgressStatus;
            std::uint32_t const & get_ProgressStatus() const { return progressStatus_; }

			__declspec(property(get = get_ConfigVersion)) std::wstring ConfigVersion;
			std::wstring const & get_ConfigVersion() const { return configVersion_; }

            __declspec(property(get = get_Details)) std::wstring Details;
            std::wstring const & get_Details() const { return details_; }

            Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_ORCHESTRATION_UPGRADE_PROGRESS const &);
			void ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_ORCHESTRATION_UPGRADE_PROGRESS &) const;

            FABRIC_FIELDS_04(state_, progressStatus_, configVersion_, details_);

        private:
            OrchestrationUpgradeState::Enum state_;
            std::uint32_t progressStatus_;
			std::wstring configVersion_;
            std::wstring details_;
        };
    }
}
