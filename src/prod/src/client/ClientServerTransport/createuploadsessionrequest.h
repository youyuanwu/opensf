// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Management
{
    namespace FileStoreService
    {
        class CreateUploadSessionRequest 
            : public ServiceModel::ClientServerMessageBody
        {
        public:

            CreateUploadSessionRequest();

            CreateUploadSessionRequest(
                std::wstring const & storeRelativePath,
                Common::Guid const & sessionId,
                std::uint64_t fileSize);
                
            __declspec(property(get = get_StoreRelativePath)) std::wstring const & StoreRelativePath;
            inline std::wstring const & get_StoreRelativePath() const { return storeRelativePath_; }

            __declspec(property(get = get_SessionId)) Common::Guid const & SessionId;
            inline Common::Guid const & get_SessionId() const { return sessionId_; }

            __declspec(property(get = get_FileSize)) std::uint64_t FileSize;
            inline std::uint64_t get_FileSize() const { return fileSize_; }

            void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

            FABRIC_FIELDS_03(storeRelativePath_, sessionId_, fileSize_);

        private:
            std::wstring storeRelativePath_;
            Common::Guid sessionId_;
            std::uint64_t fileSize_;
        };
    }
}
