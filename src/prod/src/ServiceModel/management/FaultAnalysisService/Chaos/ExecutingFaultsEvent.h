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
        class ExecutingFaultsEvent : public ChaosEventBase
        {
            DENY_COPY(ExecutingFaultsEvent)
        public:
            ExecutingFaultsEvent();
            ExecutingFaultsEvent(
                Common::DateTime timeStampUtc,
                std::vector<std::wstring> const & faults);

            explicit ExecutingFaultsEvent(ExecutingFaultsEvent &&);
            ExecutingFaultsEvent & operator = (ExecutingFaultsEvent && other);

            __declspec(property(get = get_Faults)) std::vector<std::wstring> & Faults;
            std::vector<std::wstring> & get_Faults() { return faults_; }

            Common::ErrorCode FromPublicApi(FABRIC_CHAOS_EVENT const &) override;
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_CHAOS_EVENT &) const override;

            FABRIC_FIELDS_03(
                kind_,
                timeStampUtc_,
                faults_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:
            std::vector<std::wstring> faults_;

        public:
            static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
                "Faults", &ExecutingFaultsEvent::faults_});
        };

        DEFINE_CHAOS_EVENT_ACTIVATOR(ExecutingFaultsEvent, FABRIC_CHAOS_EVENT_KIND_EXECUTING_FAULTS)
    }
}

DEFINE_USER_ARRAY_UTILITY(Management::FaultAnalysisService::ExecutingFaultsEvent);
