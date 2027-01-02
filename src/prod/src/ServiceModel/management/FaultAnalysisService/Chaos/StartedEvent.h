// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Management
{
    namespace FaultAnalysisService
    {
        class StartedEvent : public ChaosEventBase
        {
            DENY_COPY(StartedEvent)
        public:
            StartedEvent();

            explicit StartedEvent(StartedEvent &&);
            StartedEvent & operator = (StartedEvent && other);

            __declspec(property(get = get_ChaosParameters)) std::unique_ptr<ChaosParameters> const & ChaosParametersUPtr;
            std::unique_ptr<ChaosParameters> const & get_ChaosParameters() const { return chaosParametersUPtr_; }

            Common::ErrorCode FromPublicApi(FABRIC_CHAOS_EVENT const &) override;
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_CHAOS_EVENT &) const override;

            FABRIC_FIELDS_03(
                kind_,
                timeStampUtc_,
                chaosParametersUPtr_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                __super::JsonProperties(fields);
                fields.Field(ServiceModel::Constants::ChaosParameters, chaosParametersUPtr_);
            }

        private:

            std::unique_ptr<ChaosParameters> chaosParametersUPtr_;
        };

        DEFINE_CHAOS_EVENT_ACTIVATOR(StartedEvent, FABRIC_CHAOS_EVENT_KIND_STARTED)
    }
}
