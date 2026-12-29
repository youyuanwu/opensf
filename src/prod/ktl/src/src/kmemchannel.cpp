// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#include <ktl.h>
#include <algorithm>
#include <cstring>

void KMemChannel::Reset()
{
    _blocks.clear();
    _index = _cursor = _size = 0;
    _requireFull = false;
    SetStatus(STATUS_SUCCESS);
}

void KMemChannel::Reset(std::uint32_t firstBlockSize, std::uint32_t minGrowBy, std::uint32_t maxGrowBy)
{
    Reset();
    _firstBlockSize = firstBlockSize;
    _minGrowBy = minGrowBy;
    _maxGrowBy = maxGrowBy;
}

NTSTATUS KMemChannel::Grow(std::uint32_t hint)
{
    std::uint32_t size = _firstBlockSize;
    if (!_blocks.empty())
    {
        size = _maxGrowBy;
        if (_minGrowBy && hint <= _maxGrowBy)
        {
            auto units = (static_cast<uint64_t>(hint) + _minGrowBy - 1) / _minGrowBy;
            size = static_cast<std::uint32_t>(std::min<uint64_t>(_maxGrowBy, units * _minGrowBy));
        }
    }
    if (!size) { return Fail(STATUS_INSUFFICIENT_RESOURCES); }
    try
    {
        auto owner = std::make_unique<std::uint8_t[]>(size);
        std::span<std::uint8_t> bytes(owner.get(), size);
        _blocks.push_back({std::move(owner), bytes, _cursor});
        return STATUS_SUCCESS;
    }
    catch (std::bad_alloc const&) { return Fail(STATUS_INSUFFICIENT_RESOURCES); }
}

NTSTATUS KMemChannel::Write(std::uint32_t count, void const* source)
{
    if (!NT_SUCCESS(Status())) { return Status(); }
    if (count > UINT32_MAX - _cursor) { return Fail(STATUS_INTEGER_OVERFLOW); }
    auto input = static_cast<std::uint8_t const*>(source);
    while (count)
    {
        if (_index == _blocks.size() && !NT_SUCCESS(Grow(count))) { return Status(); }
        auto const& block = _blocks[_index];
        auto tail = block.bytes.subspan(_cursor - block.offset);
        auto n = std::min(count, static_cast<std::uint32_t>(tail.size()));
        std::memcpy(tail.data(), input, n);
        input += n;
        count -= n;
        _cursor += n;
        _size = std::max(_size, _cursor);
        if (n == tail.size()) { ++_index; }
    }
    return STATUS_SUCCESS;
}

NTSTATUS KMemChannel::Read(std::uint32_t count, void* destination, std::uint32_t* actuallyRead)
{
    if (actuallyRead) { *actuallyRead = 0; }
    if (!NT_SUCCESS(Status())) { return Status(); }
    if (_requireFull && (Eof() || count > Remaining())) { return Fail(K_STATUS_COULD_NOT_READ_STREAM); }
    if (Eof()) { return STATUS_END_OF_MEDIA; }

    count = std::min(count, Remaining());
    if (actuallyRead) { *actuallyRead = count; }
    auto output = static_cast<std::uint8_t*>(destination);
    while (count)
    {
        auto const& block = _blocks[_index];
        auto tail = block.bytes.subspan(_cursor - block.offset);
        auto n = std::min(count, static_cast<std::uint32_t>(tail.size()));
        std::memcpy(output, tail.data(), n);
        output += n;
        count -= n;
        _cursor += n;
        if (n == tail.size()) { ++_index; }
    }
    return STATUS_SUCCESS;
}

NTSTATUS KMemChannel::SetCursor(std::uint32_t distance, std::uint32_t origin)
{
    if (!NT_SUCCESS(Status())) { return Status(); }
    int64_t position = distance;
    switch (origin)
    {
    case eFromBegin: break;
    case eBeforeEnd: position = _size - position; break;
    case eAfterCurrent: position += _cursor; break;
    case eBeforeCurrent: position = _cursor - position; break;
    default: return Fail(STATUS_INVALID_PARAMETER);
    }
    if (position < 0 || position > _size) { return Fail(STATUS_INVALID_PARAMETER); }
    _cursor = static_cast<std::uint32_t>(position);
    auto it = std::ranges::lower_bound(_blocks, _cursor, {}, [](Block const& block) {
        return block.offset + block.bytes.size() - 1;
    });
    _index = it - _blocks.begin();
    return STATUS_SUCCESS;
}

NTSTATUS KMemChannel::GetBlock(std::uint32_t index, KMemRef& result) const
{
    if (!NT_SUCCESS(Status())) { return Status(); }
    if (index >= _blocks.size()) { return STATUS_NO_MORE_ENTRIES; }
    auto const& block = _blocks[index];
    result = KMemRef(static_cast<std::uint32_t>(block.bytes.size()), block.bytes.data());
    result._Param = std::min(result._Size, _size - block.offset);
    return STATUS_SUCCESS;
}

NTSTATUS KMemChannel::CaptureBorrowed(std::span<std::uint8_t> bytes)
{
    if (!NT_SUCCESS(Status())) { return Status(); }
    if (bytes.empty()) { return Fail(STATUS_INVALID_PARAMETER_1); }
    if (bytes.size() > UINT32_MAX - _size) { return Fail(STATUS_INTEGER_OVERFLOW); }
    if (!_blocks.empty() && _blocks.back().owner) { return Fail(STATUS_INVALID_PARAMETER); }
    try { _blocks.push_back({nullptr, bytes, _size}); }
    catch (std::bad_alloc const&) { return Fail(STATUS_INSUFFICIENT_RESOURCES); }
    _size += static_cast<std::uint32_t>(bytes.size());
    return STATUS_SUCCESS;
}

NTSTATUS KMemChannel::TakeBlocks(KMemChannel& source)
{
    if (!NT_SUCCESS(source.Status())) { return source.Status(); }
    if (&source == this) { return STATUS_INVALID_PARAMETER; }
    Reset();
    _blocks = std::move(source._blocks);
    _size = source._size;
    source.Reset();
    return STATUS_SUCCESS;
}
