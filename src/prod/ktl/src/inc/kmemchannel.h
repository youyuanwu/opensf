// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#pragma once

#include <memory>
#include <span>
#include <vector>

class KMemChannel : public KObject<KMemChannel>
{
    K_DENY_COPY(KMemChannel);
    static constexpr std::uint32_t DefaultBlockSize = 0x1000 - KAllocatorSupport::MaxAllocationBlockOverhead;

public:
    using UPtr = KUniquePtr<KMemChannel>;
    enum { eFromBegin = 1, eBeforeEnd, eAfterCurrent, eBeforeCurrent };

    explicit KMemChannel(KAllocator& allocator, std::uint32_t firstBlockSize = DefaultBlockSize,
                         std::uint32_t minGrowBy = DefaultBlockSize, std::uint32_t maxGrowBy = DefaultBlockSize)
        : _allocator(allocator), _firstBlockSize(firstBlockSize), _minGrowBy(minGrowBy), _maxGrowBy(maxGrowBy) {}

    // The allocator is for decoded KTL objects, not channel storage.
    KAllocator& Allocator() { return _allocator; }
    void Log(ktl::StatusCode) const {}
    void SetReadFullRequired(std::uint8_t required) { _requireFull = required; }
    void Reset();
    void Reset(std::uint32_t firstBlockSize, std::uint32_t minGrowBy, std::uint32_t maxGrowBy);
    std::uint32_t Size() const { return _size; }
    std::uint32_t GetCursor() const { return _cursor; }
    std::uint32_t Remaining() const { return _size - _cursor; }
    std::uint8_t Eof() const { return _cursor == _size; }
    ktl::StatusCode SetCursor(std::uint32_t distance, std::uint32_t origin);
    ktl::StatusCode ResetCursor() { return SetCursor(0, eFromBegin); }
    ktl::StatusCode Write(std::uint32_t count, void const* source);
    ktl::StatusCode Read(std::uint32_t count, void* destination, std::uint32_t* actuallyRead = nullptr);

    std::uint32_t GetBlockCount() const { return static_cast<std::uint32_t>(_blocks.size()); }
    ktl::StatusCode GetBlock(std::uint32_t index, KMemRef& block) const;
    // Append a filled segment without copying. Its owner must keep it alive until reset.
    ktl::StatusCode CaptureBorrowed(std::span<std::uint8_t> bytes);
    ktl::StatusCode TakeBlocks(KMemChannel& source);

private:
    struct Block
    {
        std::unique_ptr<std::uint8_t[]> owner;
        std::span<std::uint8_t> bytes;
        std::uint32_t offset;
    };

    ktl::StatusCode Fail(ktl::StatusCode status) { SetStatus(status); return status; }
    ktl::StatusCode Grow(std::uint32_t hint);
    KAllocator& _allocator;
    std::uint32_t _firstBlockSize;
    std::uint32_t _minGrowBy;
    std::uint32_t _maxGrowBy;
    std::vector<Block> _blocks;
    size_t _index = 0;
    std::uint32_t _cursor = 0;
    std::uint32_t _size = 0;
    bool _requireFull = false;
};
