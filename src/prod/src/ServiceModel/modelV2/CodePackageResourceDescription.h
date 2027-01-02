//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    namespace ModelV2
    {
        class CodePackageResources
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
        public:
            CodePackageResources() = default;

            bool operator==(CodePackageResources const & other) const;

            DEFAULT_MOVE_ASSIGNMENT(CodePackageResources)
            DEFAULT_MOVE_CONSTRUCTOR(CodePackageResources)
            DEFAULT_COPY_ASSIGNMENT(CodePackageResources)
            DEFAULT_COPY_CONSTRUCTOR(CodePackageResources)

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            __declspec(property(get=get_MemoryInGB)) double MemoryInGB;
            double get_MemoryInGB() const { return memoryInGB_; }

            __declspec(property(get=get_Cpu)) double Cpu;
            double get_Cpu() const { return cpu_; }

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(memoryInGB_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(cpu_)
            END_DYNAMIC_SIZE_ESTIMATION()

            FABRIC_FIELDS_02(
                memoryInGB_,
                cpu_);

        private:
            double memoryInGB_;
            double cpu_;

        public:
            static constexpr auto json_fields = std::tuple{
                "memoryInGB", Common::JsonWireMember<&CodePackageResources::memoryInGB_>{},
                "cpu", Common::JsonWireMember<&CodePackageResources::cpu_>{}};
        };


        class CodePackageResourceDescription
        : public ModelType
        {
        public:
            CodePackageResourceDescription() = default;

            bool operator==(CodePackageResourceDescription const & other) const;

            DEFAULT_MOVE_ASSIGNMENT(CodePackageResourceDescription)
            DEFAULT_MOVE_CONSTRUCTOR(CodePackageResourceDescription)
            DEFAULT_COPY_ASSIGNMENT(CodePackageResourceDescription)
            DEFAULT_COPY_CONSTRUCTOR(CodePackageResourceDescription)

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            Common::ErrorCode TryValidate(std::wstring const &traceId) const override;

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(resourceRequests_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(resourceLimitsPtr_)
            END_DYNAMIC_SIZE_ESTIMATION()

            FABRIC_FIELDS_02(resourceRequests_, resourceLimitsPtr_);

        private:
            CodePackageResources resourceRequests_;
            std::shared_ptr<CodePackageResources> resourceLimitsPtr_;

        public:
            static constexpr auto json_fields = std::tuple{
                "requests", &CodePackageResourceDescription::resourceRequests_,
                "limits", Common::JsonConditionalMember<&CodePackageResourceDescription::resourceLimitsPtr_,
                    [](auto const & model) { return model.resourceLimitsPtr_ != nullptr; }>{}};
        };
    }
}
