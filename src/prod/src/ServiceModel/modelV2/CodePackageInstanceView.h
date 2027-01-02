//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    namespace ModelV2
    {
        class InstanceState
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
            , public Common::ISizeEstimator
        {
        public:
            InstanceState() = default;
            InstanceState(
                std::wstring const & state,
                std::uint32_t const exitCode);

            __declspec(property(get=get_state)) std::wstring const & state;
            std::wstring const & get_state() const { return state_; }

            __declspec(property(get=get_exitCode)) std::uint32_t exitCode;
            std::uint32_t get_exitCode() const { return exitCode_; }

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(state_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(exitCode_)
            END_DYNAMIC_SIZE_ESTIMATION()

            FABRIC_FIELDS_02(
                state_,
                exitCode_);

        private:
            std::wstring state_;
            std::uint32_t exitCode_;

        public:
            static constexpr auto json_fields = std::tuple{
                "state", &InstanceState::state_,
                "exitCode", Common::JsonWireMember<&InstanceState::exitCode_>{}};
        };
 
        class CodePackageInstanceView
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
        public:
            CodePackageInstanceView() = default;
            CodePackageInstanceView(
                int restartCount,
                InstanceState const & currentState,
                InstanceState const & previousState);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_03(restartCount_, currentState_, previousState_);

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(restartCount_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(currentState_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(previousState_)
            END_DYNAMIC_SIZE_ESTIMATION()

        private:
            int restartCount_;
            InstanceState currentState_;
            InstanceState previousState_;

        public:
            static constexpr auto json_fields = std::tuple{
                "restartCount", Common::JsonWireMember<&CodePackageInstanceView::restartCount_>{},
                "currentState", &CodePackageInstanceView::currentState_,
                "previousState", &CodePackageInstanceView::previousState_};
        };
    }
}

