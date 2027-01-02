// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Reliability
{
    class UpgradeSafetyCheck;
    typedef std::shared_ptr<UpgradeSafetyCheck> UpgradeSafetyCheckSPtr;

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    class UpgradeSafetyCheckWrapper
        : public Serialization::FabricSerializable
    {
    public:

        UpgradeSafetyCheckWrapper();
        explicit UpgradeSafetyCheckWrapper(UpgradeSafetyCheckSPtr && safetyCheck);
        explicit UpgradeSafetyCheckWrapper(UpgradeSafetyCheckSPtr const& safetyCheck);

        UpgradeSafetyCheckWrapper(UpgradeSafetyCheckWrapper const& other);
        UpgradeSafetyCheckWrapper & operator=(UpgradeSafetyCheckWrapper const& other);

        UpgradeSafetyCheckWrapper(UpgradeSafetyCheckWrapper && other);
        UpgradeSafetyCheckWrapper & operator=(UpgradeSafetyCheckWrapper && other);

        __declspec(property(get = get_UpgradeSafetyCheck)) UpgradeSafetyCheckSPtr const& SafetyCheck;
        UpgradeSafetyCheckSPtr const& get_UpgradeSafetyCheck() const { return safetyCheck_; }

        bool operator==(UpgradeSafetyCheckWrapper const & other) const;
        bool operator!=(UpgradeSafetyCheckWrapper const & other) const;
        bool Equals(UpgradeSafetyCheckWrapper const & other, bool ignoreDynamicContent) const;

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_UPGRADE_SAFETY_CHECK & safetyCheck) const;
        Common::ErrorCode FromPublicApi(
            FABRIC_UPGRADE_SAFETY_CHECK const &);

        FABRIC_FIELDS_01(safetyCheck_);

    private:

        UpgradeSafetyCheckSPtr safetyCheck_;

    public:
        static constexpr auto json_fields = std::tuple{
            "SafetyCheck", Common::JsonConditionalMember<&UpgradeSafetyCheckWrapper::safetyCheck_,
                [](auto const & model) { return model.safetyCheck_ != nullptr; }>{}};
    };

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    class UpgradeSafetyCheck
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
    public:

        UpgradeSafetyCheck();
        UpgradeSafetyCheck(UpgradeSafetyCheckKind::Enum kind);

        __declspec (property(get = get_Kind)) UpgradeSafetyCheckKind::Enum Kind;
        UpgradeSafetyCheckKind::Enum get_Kind() const { return kind_; }

        virtual bool Equals(UpgradeSafetyCheck const & other, bool ignoreDynamicContent) const;

        virtual void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_UPGRADE_SAFETY_CHECK & safetyCheck) const;
        virtual Common::ErrorCode FromPublicApi(
            FABRIC_UPGRADE_SAFETY_CHECK const & safetyCheck);

        static Serialization::IFabricSerializable * FabricSerializerActivator(
            Serialization::FabricTypeInformation typeInformation);

        virtual Common::SfStatus GetTypeInformation(
            /* [out] */ Serialization::FabricTypeInformation & typeInformation) const;

        static UpgradeSafetyCheckSPtr CreateSPtr(UpgradeSafetyCheckKind::Enum kind);

        virtual void WriteTo(Common::TextWriter & w, Common::FormatOptions const&) const;

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_base_fields);
        }

        JSON_TYPE_ACTIVATOR_METHOD(UpgradeSafetyCheck, UpgradeSafetyCheckKind::Enum, kind_, CreateSPtr);

        FABRIC_FIELDS_01(kind_);

    protected:

        UpgradeSafetyCheckKind::Enum kind_;

        static constexpr auto json_base_fields = std::tuple{
            "Kind", Common::JsonWireMember<&UpgradeSafetyCheck::kind_>{}};
    };

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    class SeedNodeUpgradeSafetyCheck : public UpgradeSafetyCheck
    {
    public:

        SeedNodeUpgradeSafetyCheck();
        SeedNodeUpgradeSafetyCheck(UpgradeSafetyCheckKind::Enum kind);

        virtual bool Equals(UpgradeSafetyCheck const & other, bool ignoreDynamicContent) const override;

        virtual void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_UPGRADE_SAFETY_CHECK & safetyCheck) const override;
        virtual Common::ErrorCode FromPublicApi(
            FABRIC_UPGRADE_SAFETY_CHECK const &) override;

        virtual void WriteTo(Common::TextWriter & w, Common::FormatOptions const&) const;

        static constexpr auto json_fields = json_base_fields;
    };

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    class PartitionUpgradeSafetyCheck : public UpgradeSafetyCheck
    {
    public:

        PartitionUpgradeSafetyCheck();
        PartitionUpgradeSafetyCheck(UpgradeSafetyCheckKind::Enum kind, Common::Guid partitionId);

        __declspec (property(get = get_PartitionId)) Common::Guid PartitionId;
        Common::Guid get_PartitionId() const { return partitionId_; }

        virtual bool Equals(UpgradeSafetyCheck const & other, bool ignoreDynamicContent) const override;

        virtual void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_UPGRADE_SAFETY_CHECK & safetyCheck) const override;
        virtual Common::ErrorCode FromPublicApi(
            FABRIC_UPGRADE_SAFETY_CHECK const &) override;

        virtual void WriteTo(Common::TextWriter & w, Common::FormatOptions const&) const;

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    FABRIC_FIELDS_01(partitionId_);

    private:

        Common::Guid partitionId_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "PartitionId", Common::JsonWireMember<&PartitionUpgradeSafetyCheck::partitionId_>{}});
    };
}

DEFINE_USER_ARRAY_UTILITY(Reliability::UpgradeSafetyCheckWrapper);
