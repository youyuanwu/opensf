// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TextWriter.h"

#include <algorithm>
#include <charconv>
#include <format>
#include <limits>
#include <span>
#include <stddef.h>
#include <string>
#include <system_error>
#include "Common/AssertWF.h"
#include "Common/FormatHandler.h"
#include "Common/Formatter.h"
#include "Common/IntegerTypes.h"
#include "Common/macro.h"
#include "Common/StdFormat.h"
#include "Common/StringLiteral.h"
#include "Common/StringUtility.h"
#include "Common/VariableArgument.h"

namespace Common
{
    StringWriter::StringWriter(std::wstring& buffer, size_t size)
        : buffer_(buffer)
    {
        buffer_.reserve(size);
    }

    StringWriterA::StringWriterA(std::string& buffer, size_t size) 
        : buffer_(buffer)
    {
        buffer_.reserve(size);
    }

    void StringWriter::WriteAsciiBuffer(char const * buf, size_t ccLen)
    {
        // LATER: asciify properly
        for (size_t i = 0; i < ccLen; ++i) buffer_.push_back(buf[i]);
    }
    void StringWriter::WriteUnicodeBuffer(wchar_t const * buf, size_t ccLen) 
    {
        buffer_.append(buf, ccLen); 
    }

    void StringWriterA::WriteUnicodeBuffer(wchar_t const * buf, size_t ccLen)
    {
        // LATER: unicodize properly
        for (size_t i = 0; i < ccLen; ++i) buffer_.push_back((char)buf[i]);
    }
    void StringWriterA::WriteAsciiBuffer(char const * buf, size_t ccLen)  
    { 
        buffer_.append(buf, ccLen);
    }

    void TextWriter::WriteNumber(uint64 val, const FormatOptions& formatOpt, bool negative)
    {
        constexpr int maxWidth = 32;
        constexpr int maxDigits = std::numeric_limits<uint64>::digits;
        ASSERT_IFNOT(formatOpt.width >= -1 && formatOpt.width <= maxWidth, "formatOpt width out of range", formatOpt.width);

        char const spec = formatOpt.formatString.empty() ? '\0' : formatOpt.formatString.front();
        bool const hex = spec == 'x' || spec == 'X';
        int const base = hex ? 16 : (spec == 'b' || spec == 'B' ? 2 : 10);
        negative = negative && !hex;

        // Leave room before the digits for SF padding and b', and after them for the closing quote.
        char buffer[2 + maxWidth + maxDigits + 1];
        char * first = buffer + 2 + maxWidth;
        auto [last, error] = std::to_chars(first, first + maxDigits, negative ? 0 - val : val, base);
        ASSERT_IFNOT(error == std::errc{}, "Integer conversion failed");

        if (spec == 'X')
        {
            for (auto p = first; p != last; ++p)
            {
                if (*p >= 'a' && *p <= 'f') *p -= 'a' - 'A';
            }
        }

        if (negative) *--first = '-';
        if (formatOpt.width > last - first)
        {
            auto padded = last - formatOpt.width;
            std::fill(padded, first, formatOpt.leadingZero ? '0' : ' ');
            first = padded;
        }
        if (spec == 'B')
        {
            *--first = '\'';
            *--first = 'b';
            *last++ = '\'';
        }

        WriteAsciiBuffer(first, last - first);
        // The legacy digit loop consumed the value before selecting the suffix.
        if (spec == 'r') WriteAsciiBuffer("th", 2);
    }

	void TextWriter::Write(VariableArgument const & arg)
	{
		arg.WriteTo(*this, null_format);
	}

	void TextWriter::WriteLine(VariableArgument const & arg)
	{
		Write(arg);
		WriteLine();
	}

    void TextWriter::WriteLine()
    {
        WriteBuffer("\r\n", 2);
        Flush();
    }

    void TextWriter::WriteString(std::string const & value)
    {
        WriteBuffer(value.c_str(), value.size());
    }

    // Restrictions of the formatting:
    // - A string cannot end on "{"
    // - "{" must be followed by a number
    // - Others
    void TextWriter::WriteFormat(StringLiteral format, std::span<VariableArgument const> args)
    {
        const char* chunk_beg = format.begin();
        const char* p = chunk_beg;

        while (*p)
        {
            if (*p == '{')
            {
                WriteBuffer(chunk_beg, p - chunk_beg);

                ++p;

                if (*p == 0)
                {
                    *this << " ** Bad Format String **";
                    return;
                }

                if (*p == '{') { 
                    chunk_beg = p;
                    p++;
                    continue;
                }

                Common::FormatOptions formatOpt(0, false, "");

                int index = *p - '0';
                if (index < 0 || index > 9)
                {
                    *this << " ** Bad insert {" << *p << "} **";
                    return;
                }

                ++p;
                while (*p >= '0' && *p <= '9')
                {
                    index = index * 10 + (*p - '0');
                    p++;
                }

                bool alignmentParsed = false;

                // =========== Read Alignment if exists
                if (*p == ',') {
                    int sign = 1;

                    ++p;

                    if (*p == '-') { ++p; sign = -1; }
                    else if (*p == '0') { ++p; formatOpt.leadingZero = true; }

                    while ( (*p >= '0') && (*p <= '9') )
                    {
                        formatOpt.width = formatOpt.width * 10 + (*p - '0');
                        ++p;
                    }
                    formatOpt.width *= sign;
                    alignmentParsed = true;
                }

                // ======== Combine width and type modifier
                if (*p == ':')
                {
                    if (!alignmentParsed)
                    {
                        int sign = 1;

                        ++p;

                        if (*p == '-') { ++p; sign = -1; }
                        else if (*p == '0') { ++p; formatOpt.leadingZero = true; }

                        while ( (*p >= '0') && (*p <= '9') )
                        {
                            formatOpt.width = formatOpt.width * 10 + (*p - '0');
                            ++p;
                        }

                        formatOpt.width *= sign;
                        --p; // code below will do ++p
                    }

                    const char* beg = ++p;
                    for ( ; *p != '}' ; ++p )
                    {
                        if (*p == 0) {
                            *this << "** Bad formatOpt string **";
                            return;
                        }
                    }
                    formatOpt.formatString.assign(beg, p);
                }

                if (*p != '}')
                {
                    *this << "** Bad insert {" << index << "} **";
                    return;
                }

                if (static_cast<size_t>(index) < args.size() && args[index].IsValid())
                {
                    args[index].WriteTo(*this, formatOpt);
                }
                else
                {
                    *this << ">> " << index << " ** insert index too big <<";
                }

                chunk_beg = p + 1;
            }
            ++p;
        } // for:

        WriteBuffer(chunk_beg, p - chunk_beg);
    }

    TextWriter & operator << (TextWriter & w, VariableArgument const & value) 
    {
        value.WriteTo(w, null_format);
        return w;
    }

    std::string detail::wformat_handler::ToUtf8(std::wstring const & format)
    {
        return StringUtility::Utf16ToUtf8(format);
    }
}

std::wstring opensf::text_argument::to_utf16() const
{
    return Common::wformatString(value);
}

std::string opensf::text_argument::to_utf8() const
{
    return Common::StringUtility::Utf16ToUtf8(to_utf16());
}

std::wformat_context::iterator std::formatter<opensf::text_argument, wchar_t>::format(
    opensf::text_argument const & arg, std::wformat_context & context) const
{
    if (useString_)
    {
        return stringFormatter_.format(arg.to_utf16(), context);
    }

    class FormatWriter final : public Common::TextWriter
    {
    public:
        explicit FormatWriter(std::wformat_context::iterator & out) : out_(out) {}
        void Flush() override {}
        void WriteAsciiBuffer(char const * buffer, size_t count) override
        {
            out_ = std::copy_n(buffer, count, out_);
        }
        void WriteUnicodeBuffer(wchar_t const * buffer, size_t count) override
        {
            out_ = std::copy_n(buffer, count, out_);
        }

    private:
        std::wformat_context::iterator & out_;
    };

    auto out = context.out();
    FormatWriter writer(out);
    writer.Write(arg.value);
    return out;
}