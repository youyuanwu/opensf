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
        class ValidationFailedEvent
            : public ChaosEventBase
        {
            DENY_COPY(ValidationFailedEvent)
        public:
            ValidationFailedEvent();

            ValidationFailedEvent(
                Common::DateTime timeStampUtc,
                std::wstring const & reason);

            explicit ValidationFailedEvent(ValidationFailedEvent && other);
            ValidationFailedEvent & operator = (ValidationFailedEvent && other);

            _declspec(property(get = get_Reason)) std::wstring const & Reason;
            std::wstring const & get_Reason() const { return reason_; }

            Common::ErrorCode FromPublicApi(FABRIC_CHAOS_EVENT const &) override;
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_CHAOS_EVENT &) const override;

            FABRIC_FIELDS_03(
                kind_,
                timeStampUtc_,
                reason_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:
            std::wstring reason_;

        public:
            static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
                "Reason", &ValidationFailedEvent::reason_});
        };

        DEFINE_CHAOS_EVENT_ACTIVATOR(ValidationFailedEvent, FABRIC_CHAOS_EVENT_KIND_VALIDATION_FAILED)
    }
}
