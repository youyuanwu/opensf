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
        class UploadSessionMetadata
        {
            DEFAULT_COPY_CONSTRUCTOR(UploadSessionMetadata)
            DEFAULT_MOVE_CONSTRUCTOR(UploadSessionMetadata)
        public:
            UploadSessionMetadata();
            UploadSessionMetadata(
                std::wstring const & storeRelativePath,
                Common::Guid const & sessionId, 
                std::uint64_t fileSize);

            virtual ~UploadSessionMetadata();

            __declspec(property(get=get_RelativePath)) std::wstring const & StoreRelativePath;
            std::wstring const & get_RelativePath() const { return storeRelativePath_; }

            __declspec(property(get=get_SessionId)) Common::Guid const & SessionId;
            Common::Guid const & get_SessionId() const { return sessionId_; }

            __declspec(property(get=get_FileSize)) std::uint64_t FileSize;
            std::uint64_t get_FileSize() const { return fileSize_; }
    
            __declspec(property(get = get_LastModifiedTime)) Common::DateTime const & LastModifiedTime;
            Common::DateTime const & get_LastModifiedTime() const { return lastModifiedTime_; }
          
            void GetNextExpectedRanges(/* [out] */ std::vector<UploadSessionInfo::ChunkRangePair> & nextExpectedRanges);
            Common::ErrorCode GetSortedStagingLocation(/* [out] */ std::vector<std::wstring> & sortedStagingLocation);
            void GetStagingLocation(/* [out] */ std::vector<std::wstring> & stagingLocation);
            Common::ErrorCode AddRange(std::uint64_t startPosition, std::uint64_t endPosition, std::wstring const & stagingLocation);
            Common::ErrorCode CheckRange(std::uint64_t startPosition, std::uint64_t endPosition);

            void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        private:

            typedef enum 
            {
                Undefined = 0,
                Overlapped,
                Ahead,
                Behind,
                AdjacentAhead,
                AdjacentBehind
            } RangeRelativePosition;

            struct UploadChunk
            {
                std::uint64_t StartPosition;
                std::uint64_t EndPosition;
                std::wstring StagingLocation;

                UploadChunk(
                    std::uint64_t startPosition,
                    std::uint64_t endPosition,
                    std::wstring const & stagingLocation)
                    : StartPosition(startPosition)
                    , EndPosition(endPosition)
                    , StagingLocation(stagingLocation)
                {
                }

                bool operator <(const UploadChunk & rhs) const
                {
                    return StartPosition < rhs.StartPosition;
                }
            };

            RangeRelativePosition GetRangeRelativePosition(
                std::pair<std::uint64_t, std::uint64_t> const & existingRange,
                std::pair<std::uint64_t, std::uint64_t> const & newRange);

            Common::Guid sessionId_;
            std::wstring storeRelativePath_;
            std::uint64_t fileSize_;
            std::vector<UploadChunk> receivedChunks_;
            std::list<std::pair<std::uint64_t, std::uint64_t>> edges_;
            Common::DateTime lastModifiedTime_;
        };
    }
}
