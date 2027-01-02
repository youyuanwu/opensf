// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
	namespace ResourceManager
	{
		class ResourceMetadata
			: public ServiceModel::ClientServerMessageBody
		{
		public:
			ResourceMetadata();
			ResourceMetadata(std::wstring const & resourceType);

			__declspec (property(get = get_ResourceType)) std::wstring const & ResourceType;
			std::wstring const & get_ResourceType() const { return resourceType_; }

			__declspec (property(get = get_Metadata)) std::map<std::wstring, std::wstring> & Metadata;
			std::map<std::wstring, std::wstring> & get_Metadata() { return this->metadata_; }

			void JsonProperties(Common::JsonFields & fields) override
			{
				fields.Reflect(*this, json_fields);
			}

			FABRIC_FIELDS_02(
				resourceType_,
				metadata_)

		private:
			std::map<std::wstring, std::wstring> metadata_;
			std::wstring resourceType_;

		public:
			static constexpr auto json_fields = std::tuple{
				"ResourceType", &ResourceMetadata::resourceType_,
				"Metadata", Common::JsonWireMember<&ResourceMetadata::metadata_>{}};
		};
	}
}