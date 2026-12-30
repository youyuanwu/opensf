// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <iosfwd>
#include <span>
#include "Common/File.h"
#include "Common/macro.h"
#include "Common/TextWriter.h"

namespace Common
{
    class ErrorCode;

    class FileWriter : public Common::TextWriter
    {
        DENY_COPY(FileWriter);
    public:

        FileWriter()
            :file_()
        {
        }

        void WriteUnicodeBOM();

        void WriteAsciiBuffer(/* [in] */ std::span<char const> buffer) override;

        void WriteUnicodeBuffer(/* [in] */ std::span<wchar_t const> buffer) override;

        Common::ErrorCode TryOpen(
            std::wstring const& fileName,
            FileShare::Enum share = FileShare::None,
            FileAttributes::Enum attributes = FileAttributes::None);

        void Flush() override;

        void Close();

        bool IsValid();

    private:
        Common::File file_;
    };
};
