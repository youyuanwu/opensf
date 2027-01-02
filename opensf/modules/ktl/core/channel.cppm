// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

export module opensf.ktl.core:channel;
import std;
import opensf.ktl.memory;

// KVariant stores the constructor-free base in a union. Neither type owns the bytes.
export struct _KMemRef
{
    std::uint32_t _Size;
    std::uint32_t _Param;
    void* _Address;
};

export struct KMemRef : _KMemRef
{
    KMemRef() : _KMemRef{} {}
    KMemRef(_KMemRef& source) : _KMemRef(source) {}
    KMemRef(std::uint32_t size, void* address, std::uint32_t param = 0)
        : _KMemRef{size, param, address} {}
    ~KMemRef() {}
};

export class KMemChannel : public KObject<KMemChannel>
{
    KMemChannel(KMemChannel const&) = delete;
    KMemChannel& operator=(KMemChannel const&) = delete;
    static constexpr std::uint32_t DefaultBlockSize = 0x1000 - KAllocatorSupport::MaxAllocationBlockOverhead;

public:
    using UPtr = KUniquePtr<KMemChannel>;
    enum { eFromBegin = 1, eBeforeEnd, eAfterCurrent, eBeforeCurrent };

    explicit KMemChannel(/* [in] */ KAllocator& allocator, /* [in] */ std::uint32_t firstBlockSize = DefaultBlockSize,
                         /* [in] */ std::uint32_t minGrowBy = DefaultBlockSize, /* [in] */ std::uint32_t maxGrowBy = DefaultBlockSize)
        : _allocator(allocator), _firstBlockSize(firstBlockSize), _minGrowBy(minGrowBy), _maxGrowBy(maxGrowBy) {}

    // The allocator is for decoded KTL objects, not channel storage.
    KAllocator& Allocator() { return _allocator; }
    void Log(ktl::StatusCode) const {}
    void SetReadFullRequired(bool required) { _requireFull = required; }
    void Reset();
    void Reset(/* [in] */ std::uint32_t firstBlockSize, /* [in] */ std::uint32_t minGrowBy, /* [in] */ std::uint32_t maxGrowBy);
    std::uint32_t Size() const { return _size; }
    std::uint32_t GetCursor() const { return _cursor; }
    std::uint32_t Remaining() const { return _size - _cursor; }
    bool Eof() const { return _cursor == _size; }
    ktl::StatusCode SetCursor(/* [in] */ std::uint32_t distance, /* [in] */ std::uint32_t origin);
    ktl::StatusCode ResetCursor() { return SetCursor(0, eFromBegin); }
    ktl::StatusCode Write(/* [in] */ std::uint32_t count, /* [in][byte_count(count)] */ void const* source);
    ktl::StatusCode Read(/* [in] */ std::uint32_t count, /* [out][byte_count(count)][bytes_written(*actuallyRead)] */ void* destination, /* [out][optional] */ std::uint32_t* actuallyRead = nullptr);

    std::uint32_t GetBlockCount() const { return static_cast<std::uint32_t>(_blocks.size()); }
    ktl::StatusCode GetBlock(/* [in] */ std::uint32_t index, /* [out] */ KMemRef& block) const;
    // Append a filled segment without copying. Its owner must keep it alive until reset.
    ktl::StatusCode CaptureBorrowed(std::span<std::byte> bytes);
    ktl::StatusCode TakeBlocks(KMemChannel& source);

private:
    struct Block
    {
        std::unique_ptr<std::byte[]> owner;
        std::span<std::byte> bytes;
        std::uint32_t offset;
    };

    ktl::StatusCode Fail(ktl::StatusCode status) { SetStatus(status); return status; }
    ktl::StatusCode Grow(/* [in] */ std::uint32_t hint);
    KAllocator& _allocator;
    std::uint32_t _firstBlockSize;
    std::uint32_t _minGrowBy;
    std::uint32_t _maxGrowBy;
    std::vector<Block> _blocks;
    std::size_t _index = 0;
    std::uint32_t _cursor = 0;
    std::uint32_t _size = 0;
    bool _requireFull = false;
};
