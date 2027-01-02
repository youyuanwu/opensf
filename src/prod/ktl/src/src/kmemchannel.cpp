// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

module opensf.ktl.core;
import std;

void KMemChannel::Reset()
{
    _blocks.clear();
    _index = _cursor = _size = 0;
    _requireFull = false;
    SetStatus(ktl::status::success);
}

void KMemChannel::Reset(/* [in] */ std::uint32_t firstBlockSize, /* [in] */ std::uint32_t minGrowBy, /* [in] */ std::uint32_t maxGrowBy)
{
    Reset();
    _firstBlockSize = firstBlockSize;
    _minGrowBy = minGrowBy;
    _maxGrowBy = maxGrowBy;
}

ktl::StatusCode KMemChannel::Grow(/* [in] */ std::uint32_t hint)
{
    std::uint32_t size = _firstBlockSize;
    if (!_blocks.empty())
    {
        size = _maxGrowBy;
        if (_minGrowBy && hint <= _maxGrowBy)
        {
            auto units = (static_cast<std::uint64_t>(hint) + _minGrowBy - 1) / _minGrowBy;
            size = static_cast<std::uint32_t>(std::min<std::uint64_t>(_maxGrowBy, units * _minGrowBy));
        }
    }
    if (!size) { return Fail(ktl::status::insufficient_resources); }
    try
    {
        auto owner = std::make_unique<std::byte[]>(size);
        std::span<std::byte> bytes(owner.get(), size);
        _blocks.push_back({std::move(owner), bytes, _cursor});
        return ktl::status::success;
    }
    catch (std::bad_alloc const&) { return Fail(ktl::status::insufficient_resources); }
}

ktl::StatusCode KMemChannel::Write(/* [in] */ std::uint32_t count, /* [in][byte_count(count)] */ void const* source)
{
    if (!ktl::status::succeeded(Status())) { return Status(); }
    if (count > std::numeric_limits<std::uint32_t>::max() - _cursor) { return Fail(ktl::status::integer_overflow); }
    auto input = static_cast<std::byte const*>(source);
    while (count)
    {
        if (_index == _blocks.size() && !ktl::status::succeeded(Grow(count))) { return Status(); }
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
    return ktl::status::success;
}

ktl::StatusCode KMemChannel::Read(/* [in] */ std::uint32_t count, /* [out][byte_count(count)][bytes_written(*actuallyRead)] */ void* destination, /* [out][optional] */ std::uint32_t* actuallyRead)
{
    if (actuallyRead) { *actuallyRead = 0; }
    if (!ktl::status::succeeded(Status())) { return Status(); }
    if (_requireFull && (Eof() || count > Remaining())) { return Fail(K_STATUS_COULD_NOT_READ_STREAM); }
    if (Eof()) { return ktl::status::end_of_media; }

    count = std::min(count, Remaining());
    if (actuallyRead) { *actuallyRead = count; }
    auto output = static_cast<std::byte*>(destination);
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
    return ktl::status::success;
}

ktl::StatusCode KMemChannel::SetCursor(/* [in] */ std::uint32_t distance, /* [in] */ std::uint32_t origin)
{
    if (!ktl::status::succeeded(Status())) { return Status(); }
    std::int64_t position = distance;
    switch (origin)
    {
    case eFromBegin: break;
    case eBeforeEnd: position = _size - position; break;
    case eAfterCurrent: position += _cursor; break;
    case eBeforeCurrent: position = _cursor - position; break;
    default: return Fail(ktl::status::invalid_parameter);
    }
    if (position < 0 || position > _size) { return Fail(ktl::status::invalid_parameter); }
    _cursor = static_cast<std::uint32_t>(position);
    auto it = std::ranges::lower_bound(_blocks, _cursor, {}, [](Block const& block) {
        return block.offset + block.bytes.size() - 1;
    });
    _index = it - _blocks.begin();
    return ktl::status::success;
}

ktl::StatusCode KMemChannel::GetBlock(/* [in] */ std::uint32_t index, /* [out] */ KMemRef& result) const
{
    if (!ktl::status::succeeded(Status())) { return Status(); }
    if (index >= _blocks.size()) { return ktl::status::no_more_entries; }
    auto const& block = _blocks[index];
    result = KMemRef(static_cast<std::uint32_t>(block.bytes.size()), block.bytes.data());
    result._Param = std::min(result._Size, _size - block.offset);
    return ktl::status::success;
}

ktl::StatusCode KMemChannel::CaptureBorrowed(std::span<std::byte> bytes)
{
    if (!ktl::status::succeeded(Status())) { return Status(); }
    if (bytes.empty()) { return Fail(ktl::status::invalid_parameter_1); }
    if (bytes.size() > std::numeric_limits<std::uint32_t>::max() - _size) { return Fail(ktl::status::integer_overflow); }
    if (!_blocks.empty() && _blocks.back().owner) { return Fail(ktl::status::invalid_parameter); }
    try { _blocks.push_back({nullptr, bytes, _size}); }
    catch (std::bad_alloc const&) { return Fail(ktl::status::insufficient_resources); }
    _size += static_cast<std::uint32_t>(bytes.size());
    return ktl::status::success;
}

ktl::StatusCode KMemChannel::TakeBlocks(KMemChannel& source)
{
    if (!ktl::status::succeeded(source.Status())) { return source.Status(); }
    if (&source == this) { return ktl::status::invalid_parameter; }
    Reset();
    _blocks = std::move(source._blocks);
    _size = source._size;
    source.Reset();
    return ktl::status::success;
}
