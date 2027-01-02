// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>

namespace ServiceModel
{
    struct ApplicationServiceDescription;
	struct ApplicationServiceTemplateDescription;
    struct PartitionDescription : public Common::IFabricJsonSerializable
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

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Enum(Constants::PartitionScheme, Scheme);
            fields.Field(Constants::Count, PartitionCount, ((Scheme == PartitionSchemeDescription::Enum::Named) || (Scheme == PartitionSchemeDescription::Enum::UniformInt64Range)));
            fields.Field(Constants::Names, PartitionNames, Scheme == PartitionSchemeDescription::Enum::Named);
            fields.Field(Constants::LowKey, LowKey, Scheme == PartitionSchemeDescription::Enum::UniformInt64Range);
            fields.Field(Constants::HighKey, HighKey, Scheme == PartitionSchemeDescription::Enum::UniformInt64Range);
        }

        // Describes the type of partition - Singleton, Uniform or Named
        PartitionSchemeDescription::Enum Scheme;

        // UniformInt64Partition
        unsigned int PartitionCount;
        std::int64_t LowKey;
        std::int64_t HighKey;

        // NamedPartition
        std::vector<std::wstring> PartitionNames;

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
