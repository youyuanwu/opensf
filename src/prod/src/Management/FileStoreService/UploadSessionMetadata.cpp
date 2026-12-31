// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "FileRecordTypes.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace std;
using namespace Management::FileStoreService;

UploadSessionMetadata::UploadSessionMetadata(
    std::wstring const & storeRelativePath,
    Common::Guid const & sessionId,
    std::uint64_t fileSize)
    : storeRelativePath_(storeRelativePath)
    , sessionId_(sessionId)
    , fileSize_(fileSize)
    , lastModifiedTime_(DateTime::get_Now())
{
}

UploadSessionMetadata::~UploadSessionMetadata()
{
}

void UploadSessionMetadata::GetNextExpectedRanges(/* [out] */ std::vector<UploadSessionInfo::ChunkRangePair> & nextExpectedRanges)
{
    std::uint64_t startPosition = 0;
    if (fileSize_ == 0)
    {
        nextExpectedRanges.push_back(UploadSessionInfo::ChunkRangePair(startPosition, startPosition));
        return;
    }

    if (this->edges_.empty())
    {
        nextExpectedRanges.push_back(UploadSessionInfo::ChunkRangePair(startPosition, this->fileSize_ - 1));
        return;
    }

    for (auto const & edge : this->edges_)
    {
        if (edge.first > startPosition)
        {
            nextExpectedRanges.push_back(UploadSessionInfo::ChunkRangePair(startPosition, edge.first - 1));
            if (edge.second == this->fileSize_ - 1)
            {
                return;;
            }
        }
         
        startPosition = edge.second + 1;
    }

    if (startPosition < this->fileSize_)
    {
        nextExpectedRanges.push_back(UploadSessionInfo::ChunkRangePair(startPosition, this->fileSize_ - 1));
    }
}

ErrorCode UploadSessionMetadata::GetSortedStagingLocation(/* [out] */ std::vector<std::wstring> & sortedStagingLocation)
{
    if ((this->fileSize_ != 0) && (this->edges_.size() != 1 
        || this->edges_.begin()->first != 0
        || this->edges_.begin()->second != this->fileSize_ - 1))
    {
        return ErrorCodeValue::InvalidArgument;
    }

    std::sort(this->receivedChunks_.begin(), this->receivedChunks_.end());
    GetStagingLocation(sortedStagingLocation);

    return ErrorCodeValue::Success;
}

void UploadSessionMetadata::GetStagingLocation(/* [out] */ std::vector<std::wstring> & stagingLocation)
{
    for (auto const & chunk : this->receivedChunks_)
    {
        stagingLocation.push_back(chunk.StagingLocation);
    }
}


ErrorCode UploadSessionMetadata::CheckRange(std::uint64_t startPosition, std::uint64_t endPosition)
{
    for (auto const &entry : this->edges_)
    {
        // already present
        if (entry.first <= startPosition && entry.second >= endPosition)
            return ErrorCodeValue::Success;
    }

    return ErrorCodeValue::UploadSessionRangeNotSatisfiable;
}

ErrorCode UploadSessionMetadata::AddRange(std::uint64_t startPosition, std::uint64_t endPosition, std::wstring const & stagingLocation)
{
    if (fileSize_ == 0)
    {
        if (startPosition != endPosition)
        {
            return ErrorCodeValue::InvalidArgument;
        }
    }
    else if (startPosition > endPosition)
    {
        return ErrorCodeValue::InvalidArgument;
    }

    auto positions = std::pair<std::uint64_t, std::uint64_t>(startPosition, endPosition);
    if (this->edges_.empty())
    {
        this->edges_.push_front(positions);
    }
    else
    {
        for (auto const &entry : this->edges_)
        {
            // already present
            if (entry.first <= startPosition && entry.second >= endPosition)
                return ErrorCodeValue::Success;
        }

        bool updated = false;
        RangeRelativePosition previousRelateivePosition = RangeRelativePosition::Undefined;
        for (std::list<std::pair<std::uint64_t, std::uint64_t>>::iterator it = this->edges_.begin(); it != this->edges_.end(); ++it)
        {
            auto relativePosition = this->GetRangeRelativePosition(*it, positions);
            switch (relativePosition)
            {
            case RangeRelativePosition::AdjacentAhead:
                if (previousRelateivePosition == RangeRelativePosition::AdjacentBehind)
                {
                    std::uint64_t currentEndPosition = it->second;
                    --it;
                    it->second = currentEndPosition;
                    this->edges_.erase(++it);
                }
                else
                {
                    it->first = startPosition;
                }

                updated = true;
                break;
            case RangeRelativePosition::Ahead:
                if (previousRelateivePosition == RangeRelativePosition::Undefined)
                {
                    this->edges_.push_front(std::pair<std::uint64_t, std::uint64_t>(startPosition, endPosition));
                }
                else if (previousRelateivePosition == RangeRelativePosition::Behind)
                {
                    edges_.insert(it, std::pair<std::int64_t, std::int64_t>(startPosition, endPosition));
                }
               
                updated = true;
                break;
            case RangeRelativePosition::AdjacentBehind:
                it->second = endPosition;
                break;
            case RangeRelativePosition::Behind:
                break;
            default:
                return ErrorCodeValue::UploadSessionRangeNotSatisfiable;
                break;
            }

            if (updated)
            {
                break;
            }
            else
            {
                previousRelateivePosition = relativePosition;
            }
        }

        if (previousRelateivePosition == RangeRelativePosition::Behind && !updated)
        {
            edges_.push_back(std::pair<std::uint64_t, std::uint64_t>(startPosition, endPosition));
        }
    }

    this->receivedChunks_.push_back(UploadChunk(startPosition, endPosition, stagingLocation));
    this->lastModifiedTime_ = Common::DateTime::Now();
    return ErrorCodeValue::Success;
}

void UploadSessionMetadata::WriteTo(TextWriter & w, FormatOptions const &) const
{    
    std::string builder = "[ ";
    for (auto const & chunk: this->receivedChunks_)
    {
        builder.append(Common::formatString("{0}-{1} ", chunk.StartPosition, chunk.EndPosition));
    }

    builder.append("]");
    w.Write("UploadSessionMetadata[{0}, {1}, {2}, {3}, {4}, {5}]", storeRelativePath_, fileSize_, builder, lastModifiedTime_, edges_.size(), receivedChunks_.size());
}

UploadSessionMetadata::RangeRelativePosition UploadSessionMetadata::GetRangeRelativePosition(std::pair<std::uint64_t, std::uint64_t> const & existingRange, std::pair<std::uint64_t, std::uint64_t> const & newRange)
{ 
    if (existingRange.first == newRange.second + 1)
    {
        return RangeRelativePosition::AdjacentAhead;
    }

    if (existingRange.second == newRange.first - 1)
    {
        return RangeRelativePosition::AdjacentBehind;
    }

    if (existingRange.first > newRange.second + 1)
    {
        return RangeRelativePosition::Ahead;
    }

    if (existingRange.second < newRange.first - 1)
    {
        return RangeRelativePosition::Behind;
    }

    return RangeRelativePosition::Overlapped;
}

