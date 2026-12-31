#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace Common
{
    using ByteBuffer = std::vector<std::byte>;
    using ByteBufferUPtr = std::unique_ptr<ByteBuffer>;
    using ByteBufferSPtr = std::shared_ptr<ByteBuffer>;

    bool operator == (ByteBuffer const & b1, ByteBuffer const & b2);
    bool operator != (ByteBuffer const & b1, ByteBuffer const & b2);
    bool operator < (ByteBuffer const & b1, ByteBuffer const & b2);

    ByteBuffer StringToByteBuffer(std::wstring const & str);
    std::wstring ByteBufferToString(ByteBuffer const & buffer);
}
