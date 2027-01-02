// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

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
			    __super::JsonProperties(fields);
			    fields.Field(L"ResourceType", resourceType_);
			    fields.Field(L"Metadata", metadata_);
			}

			FABRIC_FIELDS_02(
				resourceType_,
				metadata_)

		private:
			std::map<std::wstring, std::wstring> metadata_;
			std::wstring resourceType_;
		};
	}
}