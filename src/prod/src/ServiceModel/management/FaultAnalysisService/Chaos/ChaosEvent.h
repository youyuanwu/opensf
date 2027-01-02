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
        class ChaosEvent 
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
        public:
            ChaosEvent();
            explicit ChaosEvent(ChaosEventBaseSPtr && chaosEvent);
            explicit ChaosEvent(ChaosEventBaseSPtr const & chaosEvent);

            ChaosEvent(ChaosEvent const & other);
            ChaosEvent & operator = (ChaosEvent const & other);

            ChaosEvent(ChaosEvent && other);
            ChaosEvent & operator = (ChaosEvent && other);

            __declspec(property(get = get_ChaosEvent)) ChaosEventBaseSPtr const & Event;
            ChaosEventBaseSPtr const & get_ChaosEvent() const { return chaosEvent_; }

            Common::ErrorCode ToPublicApi(
                /* [in] */ Common::ScopedHeap & heap,
                /* [out] */ FABRIC_CHAOS_EVENT & publicChaosEVent) const;

            Common::ErrorCode FromPublicApi(
                FABRIC_CHAOS_EVENT const & publicChaosEVent);

            std::wstring ToString() const;

            FABRIC_FIELDS_01(
                chaosEvent_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:
            ChaosEventBaseSPtr chaosEvent_;

        public:
            static constexpr auto json_fields = std::tuple{
                "ChaosEvent", Common::JsonConditionalMember<&ChaosEvent::chaosEvent_,
                    [](auto const & model) { return model.chaosEvent_ != nullptr; }>{}};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(Management::FaultAnalysisService::ChaosEvent);
