// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
	struct ApplicationServiceDescription;
	struct ApplicationServiceTemplateDescription;
	struct ServicePartitionDescription
	{
	public:
		ServicePartitionDescription();
		ServicePartitionDescription(PartitionSchemeDescription::Enum, std::wstring, std::wstring, std::wstring, std::vector<std::wstring> const&);
		ServicePartitionDescription(ServicePartitionDescription const & other);
		ServicePartitionDescription(ServicePartitionDescription && other);

		ServicePartitionDescription const & operator = (ServicePartitionDescription const & other);
		ServicePartitionDescription const & operator = (ServicePartitionDescription && other);

		bool operator == (ServicePartitionDescription const & other) const;
		bool operator != (ServicePartitionDescription const & other) const;

		void WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const;

		void clear();

	public:

			// Describes the type of partition - Singleton, Uniform or Named
			PartitionSchemeDescription::Enum Scheme;

		// UniformInt64Partition
		std::wstring PartitionCount;
		std::wstring LowKey;
		std::wstring HighKey;

		// NamedPartition
		std::vector<std::wstring> PartitionNames;

        static constexpr auto isNamed = [](auto const & model) { return model.Scheme == PartitionSchemeDescription::Named; };
        static constexpr auto isRange = [](auto const & model) { return model.Scheme == PartitionSchemeDescription::UniformInt64Range; };

        static constexpr auto json_fields = std::tuple{
            "PartitionScheme", Common::JsonWireMember<&ServicePartitionDescription::Scheme>{},
            "Count", Common::JsonConditionalMember<&ServicePartitionDescription::PartitionCount,
                [](auto const & model) { return isNamed(model) || isRange(model); }>{},
            "Names", Common::JsonConditionalMember<&ServicePartitionDescription::PartitionNames, isNamed>{},
            "LowKey", Common::JsonConditionalMember<&ServicePartitionDescription::LowKey, isRange>{},
            "HighKey", Common::JsonConditionalMember<&ServicePartitionDescription::HighKey, isRange>{}};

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
