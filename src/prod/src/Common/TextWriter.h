// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <array>
#include <span>
#include <stddef.h>
#include <string>
#include <utility>
#include "Common/IntegerTypes.h"
#include "Common/StringLiteral.h"
#include "Common/macro.h"
#include "Common/Formatter.h"

namespace Common
{
    class VariableArgument;

    struct TextWriterBase { TextWriterBase & base() { return *this; }  };

    class TextWriter : public TextWriterBase
    {
        DENY_COPY(TextWriter);

        struct Writer;

    public:
        TextWriter()
        {}

        void WriteBuffer(/* [in] */ std::span<char const> buffer) { WriteAsciiBuffer(buffer); }
        void WriteBuffer(/* [in] */ std::span<wchar_t const> buffer) { WriteUnicodeBuffer(buffer); }
        void WriteChar(wchar_t ch) { WriteUnicodeBuffer({&ch, 1}); }
        void WriteChar(char ch) { WriteAsciiBuffer({&ch, 1}); }
        virtual void Flush() = 0;

        void WriteNumber(uint64 val, const FormatOptions& format, bool negative);
    	void WriteListBegin(int & itemCount)    { WriteChar('('); itemCount = 0; }
        void WriteListEnd(int &)                { WriteChar(')'); }
        void WriteElementBegin(int & itemCount) { if ( itemCount++ > 0 ) WriteChar(' '); }
        void WriteElementEnd(int &)             {}
        void WriteString(std::string const & value);
        void Write(VariableArgument const & arg);
        void WriteFormat(StringLiteral format, std::span<VariableArgument const> args);

        template <class... Args> requires (sizeof...(Args) > 0)
        void Write(StringLiteral format, Args&&... args)
        {
            std::array<VariableArgument, sizeof...(Args)> arguments{std::forward<Args>(args)...};
            WriteFormat(format, arguments);
        }

        void WriteLine(VariableArgument const & arg);
        void WriteLine();

        template <class... Args> requires (sizeof...(Args) > 0)
        void WriteLine(StringLiteral format, Args&&... args)
        {
            Write(format, std::forward<Args>(args)...);
            WriteLine();
        }
        
    protected:
        virtual ~TextWriter() {}
        virtual void WriteAsciiBuffer(/* [in] */ std::span<char const> buffer) = 0;
        virtual void WriteUnicodeBuffer(/* [in] */ std::span<wchar_t const> buffer) = 0;
    };

    class StringWriter : public TextWriter
    {
        DENY_COPY(StringWriter);

    public:
        StringWriter(std::wstring& buffer, size_t size = 256);
        void WriteAsciiBuffer(/* [in] */ std::span<char const> buffer) override;
        void WriteUnicodeBuffer(/* [in] */ std::span<wchar_t const> buffer) override;
        void Flush() override {}

    private:
        std::wstring& buffer_;
    };

    class StringWriterA : public TextWriter
    {
        DENY_COPY(StringWriterA);

    public:
        StringWriterA(std::string& buffer, size_t size = 256);
        void WriteUnicodeBuffer(/* [in] */ std::span<wchar_t const> buffer) override;
        void WriteAsciiBuffer(/* [in] */ std::span<char const> buffer) override;
        void Flush() override {}

    private:
        std::string& buffer_;
    };

    TextWriter & operator << (TextWriter & w, VariableArgument const & value);
}
