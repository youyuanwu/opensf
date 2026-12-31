// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FileWriter.h"

#include "Common/ErrorCode.h"
#include "Common/File.h"

import std;

using namespace Common;

void FileWriter::WriteAsciiBuffer(/* [in] */ std::span<char const> buffer)
{
    File::require(file_.write_all(std::as_bytes(buffer)));
}

void FileWriter::WriteUnicodeBuffer(/* [in] */ std::span<wchar_t const> buffer)
{
    static_assert(sizeof(wchar_t) == 2);
    File::require(file_.write_all(std::as_bytes(buffer)));
}

Common::ErrorCode FileWriter::TryOpen(
    std::wstring const& fileName,
    FileShare::Enum share,
    FileAttributes::Enum attributes)
{
    file_.close();
    auto file = File::open(fileName, {FileMode::Create, FileAccess::Write, share, attributes});
    if (!file) { return File::ToError(file.error()); }
    file_ = std::move(*file);
    return ErrorCodeValue::Success;
}

void FileWriter::Flush() 
{
    File::require(file_.flush());
}

void FileWriter::Close()
{
    file_.close();
}

bool FileWriter::IsValid()
{
    return file_.IsValid();
}

void FileWriter::WriteUnicodeBOM()
{
    constexpr std::byte unicodeBOM[]{std::byte{0xEF}, std::byte{0xBB}, std::byte{0xBF}};
    File::require(file_.write_all(unicodeBOM));
}
