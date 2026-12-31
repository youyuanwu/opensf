// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FileWriter.h"

#include "Common/ErrorCode.h"
#include "Common/File.h"
#include "Common/Throw.h"

import std;

using namespace Common;

namespace
{
    void WriteBytes(File & file, std::span<std::byte const> bytes)
    {
        if (bytes.empty()) return;
        coding_error_if_not(std::in_range<int>(bytes.size()), "File write exceeds the byte count limit");
        file.Write(bytes.data(), static_cast<int>(bytes.size()));
    }
}

void FileWriter::WriteAsciiBuffer(/* [in] */ std::span<char const> buffer)
{
    WriteBytes(file_, std::as_bytes(buffer));
}

void FileWriter::WriteUnicodeBuffer(/* [in] */ std::span<wchar_t const> buffer)
{
    static_assert(sizeof(wchar_t) == 2);
    WriteBytes(file_, std::as_bytes(buffer));
}

Common::ErrorCode FileWriter::TryOpen(
    std::wstring const& fileName,
    FileShare::Enum share,
    FileAttributes::Enum attributes)
{
    return file_.TryOpen(fileName, Common::FileMode::Create, Common::FileAccess::Write, share, attributes);
}

void FileWriter::Flush() 
{
    file_.Flush();
}

void FileWriter::Close()
{
    file_.Close();
}

bool FileWriter::IsValid()
{
    return file_.IsValid();
}

void FileWriter::WriteUnicodeBOM()
{
    constexpr std::byte unicodeBOM[]{std::byte{0xEF}, std::byte{0xBB}, std::byte{0xBF}};
    file_.Write(unicodeBOM, sizeof(unicodeBOM));
}
