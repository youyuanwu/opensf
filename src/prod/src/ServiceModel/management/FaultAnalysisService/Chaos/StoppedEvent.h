// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Management
{
    namespace FaultAnalysisService
    {
        class StoppedEvent
            : public ChaosEventBase
        {
            DENY_COPY(StoppedEvent)

        public:
            StoppedEvent();

            StoppedEvent(
                Common::DateTime timeStampUtc,
                std::wstring const & reason);

            explicit StoppedEvent(StoppedEvent && other);
            StoppedEvent & operator = (StoppedEvent && other);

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
                __super::JsonProperties(fields);
                fields.Field(ServiceModel::Constants::Reason, reason_);
            }

        private:
            std::wstring reason_;
        };

        DEFINE_CHAOS_EVENT_ACTIVATOR(StoppedEvent, FABRIC_CHAOS_EVENT_KIND_STOPPED)
    }
}
