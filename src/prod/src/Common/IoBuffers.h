#pragma once

#if !defined(PLATFORM_UNIX)
#include "Common/IoBuffers.Windows.h"
#else

#include <cstddef>
#include "Common/Throw.h"

import opensf.asio;

namespace Common
{
    class FormatOptions;
    class TextWriter;

    struct const_buffer
    {
        const_buffer() = default;
        const_buffer(void const* data, std::size_t size) : buffer_(data, size) {}
        const_buffer(void const* first, void const* last)
        {
            auto length = static_cast<unsigned char const*>(last) - static_cast<unsigned char const*>(first);
            coding_error_assert(length >= 0);
            buffer_ = asio::const_buffer(first, static_cast<std::size_t>(length));
        }

        const_buffer& operator+=(std::size_t increment)
        {
            coding_error_assert(increment <= size());
            buffer_ += increment;
            return *this;
        }

        unsigned char const* data() const { return static_cast<unsigned char const*>(buffer_.data()); }
        unsigned char const* cbegin() const { return data(); }
        unsigned char const* cend() const { return data() + size(); }
        std::size_t size() const { return buffer_.size(); }

        void WriteTo(TextWriter& w, FormatOptions const& option) const;

    private:
        asio::const_buffer buffer_;
    };

    using mutable_buffer = asio::mutable_buffer;
    inline const_buffer operator+(const_buffer buffer, std::size_t offset) { return buffer += offset; }
}
#endif
