#pragma once

#include <memory>
#include <string>
#include <vector>

#ifndef __RPCNDR_H__
typedef unsigned char byte;
#endif

namespace Common
{
    using ::byte;
    using ByteBuffer = std::vector<unsigned char>;
    using ByteBufferUPtr = std::unique_ptr<ByteBuffer>;
    using ByteBufferSPtr = std::shared_ptr<ByteBuffer>;

    bool operator == (ByteBuffer const & b1, ByteBuffer const & b2);
    bool operator != (ByteBuffer const & b1, ByteBuffer const & b2);
    bool operator < (ByteBuffer const & b1, ByteBuffer const & b2);

    ByteBuffer StringToByteBuffer(std::wstring const & str);
    std::wstring ByteBufferToString(ByteBuffer const & buffer);
}
