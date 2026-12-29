// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#pragma once

#include <memory>
#include <span>
#include <vector>

class KMemChannel : public KObject<KMemChannel>
{
    K_DENY_COPY(KMemChannel);
    static constexpr ULONG DefaultBlockSize = 0x1000 - KAllocatorSupport::MaxAllocationBlockOverhead;

public:
    using UPtr = KUniquePtr<KMemChannel>;
    enum { eFromBegin = 1, eBeforeEnd, eAfterCurrent, eBeforeCurrent };

    explicit KMemChannel(KAllocator& allocator, ULONG firstBlockSize = DefaultBlockSize,
                         ULONG minGrowBy = DefaultBlockSize, ULONG maxGrowBy = DefaultBlockSize)
        : _allocator(allocator), _firstBlockSize(firstBlockSize), _minGrowBy(minGrowBy), _maxGrowBy(maxGrowBy) {}

    // The allocator is for decoded KTL objects, not channel storage.
    KAllocator& Allocator() { return _allocator; }
    void Log(NTSTATUS) const {}
    void SetReadFullRequired(BOOLEAN required) { _requireFull = required; }
    void Reset();
    void Reset(ULONG firstBlockSize, ULONG minGrowBy, ULONG maxGrowBy);
    ULONG Size() const { return _size; }
    ULONG GetCursor() const { return _cursor; }
    ULONG Remaining() const { return _size - _cursor; }
    BOOLEAN Eof() const { return _cursor == _size; }
    NTSTATUS SetCursor(ULONG distance, ULONG origin);
    NTSTATUS ResetCursor() { return SetCursor(0, eFromBegin); }
    NTSTATUS Write(ULONG count, void const* source);
    NTSTATUS Read(ULONG count, void* destination, ULONG* actuallyRead = nullptr);

    ULONG GetBlockCount() const { return static_cast<ULONG>(_blocks.size()); }
    NTSTATUS GetBlock(ULONG index, KMemRef& block) const;
    // Append a filled segment without copying. Its owner must keep it alive until reset.
    NTSTATUS CaptureBorrowed(std::span<UCHAR> bytes);
    NTSTATUS TakeBlocks(KMemChannel& source);

private:
    struct Block
    {
        std::unique_ptr<UCHAR[]> owner;
        std::span<UCHAR> bytes;
        ULONG offset;
    };

    NTSTATUS Fail(NTSTATUS status) { SetStatus(status); return status; }
    NTSTATUS Grow(ULONG hint);
    KAllocator& _allocator;
    ULONG _firstBlockSize;
    ULONG _minGrowBy;
    ULONG _maxGrowBy;
    std::vector<Block> _blocks;
    size_t _index = 0;
    ULONG _cursor = 0;
    ULONG _size = 0;
    bool _requireFull = false;
};
