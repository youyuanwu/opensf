// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    struct ApplicationServiceDescription;
	struct ApplicationServiceTemplateDescription;
    struct PartitionDescription
    {
    public:
        PartitionDescription();
        PartitionDescription(PartitionSchemeDescription::Enum , int ,std::int64_t , std::int64_t, std::vector<std::wstring> const&);
        PartitionDescription(PartitionDescription const & other);
        PartitionDescription(PartitionDescription && other);

        PartitionDescription const & operator = (PartitionDescription const & other);
        PartitionDescription const & operator = (PartitionDescription && other);

        bool operator == (PartitionDescription const & other) const;
        bool operator != (PartitionDescription const & other) const;

        void WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const;

        void clear();

    public:

        // Describes the type of partition - Singleton, Uniform or Named
        PartitionSchemeDescription::Enum Scheme;

        // UniformInt64Partition
        unsigned int PartitionCount;
        std::int64_t LowKey;
        std::int64_t HighKey;

        // NamedPartition
        std::vector<std::wstring> PartitionNames;

        static constexpr auto isNamed = [](auto const & model) { return model.Scheme == PartitionSchemeDescription::Named; };
        static constexpr auto isRange = [](auto const & model) { return model.Scheme == PartitionSchemeDescription::UniformInt64Range; };

        static constexpr auto json_fields = std::tuple{
            "PartitionScheme", Common::JsonWireMember<&PartitionDescription::Scheme>{},
            "Count", Common::JsonConditionalMember<&PartitionDescription::PartitionCount,
                [](auto const & model) { return isNamed(model) || isRange(model); }>{},
            "Names", Common::JsonConditionalMember<&PartitionDescription::PartitionNames, isNamed>{},
            "LowKey", Common::JsonConditionalMember<&PartitionDescription::LowKey, isRange>{},
            "HighKey", Common::JsonConditionalMember<&PartitionDescription::HighKey, isRange>{}};

    private:
        friend struct ApplicationServiceDescription;
		friend struct ApplicationServiceTemplateDescription;

        void ReadFromXml(Common::XmlReaderUPtr const &, PartitionSchemeDescription::Enum);
        void ReadSingletonPartitionFromXml(Common::XmlReaderUPtr const & xmlReader);
        void ReadUniformInt64PartitionFromXml(Common::XmlReaderUPtr const & xmlReader);
        void ReadNamedPartitionFromXml(Common::XmlReaderUPtr const & xmlReader);


		Common::ErrorCode WriteToXml(Common::XmlWriterUPtr const & xmlWriter);
    };
}
