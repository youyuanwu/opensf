// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace Management
{
    namespace FileStoreService
    {
        class UploadSessionInfo
            : public Serialization::FabricSerializable
        {
           
        public:

            struct ChunkRangePair
                : public Serialization::FabricSerializable
            {
                std::uint64_t StartPosition;
                std::uint64_t EndPosition;

                ChunkRangePair() :StartPosition(), EndPosition() {}

                ChunkRangePair(std::uint64_t startPosition, std::uint64_t endPosition)
                    : StartPosition(startPosition), EndPosition(endPosition) {}

                FABRIC_FIELDS_02(StartPosition, EndPosition)
                
                static constexpr auto json_fields = std::tuple{
                    "StartPosition", Common::JsonWireMember<&ChunkRangePair::StartPosition>{},
                    "EndPosition", Common::JsonWireMember<&ChunkRangePair::EndPosition>{}};
            };

        public:

            UploadSessionInfo();
            UploadSessionInfo(
                std::wstring storeRelativeLocation,
                Common::Guid sessionId,
                std::uint64_t fileSize,
                Common::DateTime modifiedDate,
                std::vector<ChunkRangePair> && expectedRanges);

            UploadSessionInfo(UploadSessionInfo const & other);
            UploadSessionInfo const & operator = (UploadSessionInfo const & other);

            UploadSessionInfo(UploadSessionInfo && other);
            UploadSessionInfo const & operator = (UploadSessionInfo && other);

            __declspec(property(get = get_StoreRelativeLocation)) std::wstring const & StoreRelativeLocation;
            std::wstring const & get_StoreRelativeLocation() const { return storeRelativeLocation_; }
          
            __declspec(property(get = get_SessionId)) Common::Guid const & SessionId;
            Common::Guid const & get_SessionId() const { return sessionId_; }

            __declspec(property(get = get_FileSize)) std::uint64_t FileSize;
            std::uint64_t get_FileSize() const { return fileSize_; }

            __declspec(property(get = get_ModifiedDate)) Common::DateTime const & ModifiedDate;
            Common::DateTime const & get_ModifiedDate() const { return modifiedDate_; }

            __declspec(property(get = get_ExpectedRanges)) std::vector<ChunkRangePair> const & ExpectedRanges;
            std::vector<ChunkRangePair> const & get_ExpectedRanges() const { return expectedRanges_; }
        
            virtual void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

            FABRIC_FIELDS_05(storeRelativeLocation_, sessionId_, fileSize_, modifiedDate_, expectedRanges_);

        private:
            std::wstring storeRelativeLocation_;
            Common::Guid sessionId_;
            std::uint64_t fileSize_;
            Common::DateTime modifiedDate_;
            std::vector<ChunkRangePair> expectedRanges_;

        public:
            static constexpr auto json_fields = std::tuple{
                "StoreRelativePath", &UploadSessionInfo::storeRelativeLocation_,
                "SessionId", Common::JsonWireMember<&UploadSessionInfo::sessionId_>{},
                "FileSize", Common::JsonWireMember<&UploadSessionInfo::fileSize_>{},
                "ModifiedDate", Common::JsonWireMember<&UploadSessionInfo::modifiedDate_>{},
                "ExpectedRanges", &UploadSessionInfo::expectedRanges_};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(Management::FileStoreService::UploadSessionInfo::ChunkRangePair);

