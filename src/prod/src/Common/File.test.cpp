// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/File.h"
#include "Common/Directory.h"
#include "Common/Guid.h"
#include "Common/Path.h"

import std;
import boost.ut;
import opensf.os.error;
import opensf.win32.errors;

namespace Common::FileTestsSuite
{
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    struct TestDirectory
    {
        std::wstring root = L"FileTest-" + Guid::NewGuid().ToString();

        TestDirectory() { expect(Directory::Create2(root).IsSuccess()) << fatal; }
        ~TestDirectory() { expect(Directory::Delete(root, true, true).IsSuccess()); }

        std::wstring path(std::wstring const & name) const { return Path::Combine(root, name); }

        std::wstring write(std::wstring const & name, std::string_view contents) const
        {
            auto file = path(name);
            expect(File::write_file(file, std::as_bytes(std::span(contents))).has_value()) << fatal;
            return file;
        }
    };

    static const boost::ut::suite<"FileTestsSuite"> tests = []
    {
        "FileTestsSuite/OpenModesAndSeek"_test = []
        {
            TestDirectory test;
            auto path = test.path(L"data");
            expect(!File::open(path)) << fatal;
            auto created = File::open(path, {FileMode::CreateNew, FileAccess::Write});
            expect(created.has_value()) << fatal;
            expect(created->write_all(std::as_bytes(std::span("abcd", 4))).has_value()) << fatal;
            expect(created->close().has_value() && !created->IsValid()) << fatal;
            expect(!File::open(path, {FileMode::CreateNew, FileAccess::Write})) << fatal;
            auto file = File::open(path, {FileMode::OpenOrCreate, FileAccess::ReadWrite});
            expect(file.has_value()) << fatal;
            expect(file->seek(1, SeekOrigin::Begin) == 1u) << fatal;
            expect(file->seek(1, SeekOrigin::Current) == 2u) << fatal;
            expect(file->seek(-1, SeekOrigin::End) == 3u) << fatal;
            std::byte last[1]{};
            expect(file->read(last) == 1u && last[0] == std::byte{'d'}) << fatal;
            expect(file->read(last) == 0u) << fatal;
            expect(file->seek(0, SeekOrigin::Begin) == 0u) << fatal;
            expect(file->read(last) == 1u && last[0] == std::byte{'a'}) << fatal;
            constexpr std::int64_t largeOffset = (std::int64_t{1} << 32) + 17;
            expect(file->seek(largeOffset, SeekOrigin::Begin) == largeOffset) << fatal;
            expect(file->seek(-largeOffset, SeekOrigin::Current) == 0u) << fatal;
            expect(file->size() == 4u) << fatal;
            auto invalid = file->seek(std::numeric_limits<std::int64_t>::min(), SeekOrigin::End);
            expect(!invalid && invalid.error().IsWin32Error(opensf::win32::NegativeSeek));
            expect(file->seek(0, SeekOrigin::Current) == 0u) << fatal;
            expect(file->close().has_value()) << fatal;
            auto truncated = File::open(path, {FileMode::Truncate, FileAccess::Write});
            expect(truncated && truncated->size() == 0u) << fatal;
            expect(truncated->close().has_value()) << fatal;
            expect(File::Delete2(path).IsSuccess());
        };

        "FileTestsSuite/RequirePreservesWin32Error"_test = []
        {
            Result<File> opened = File::open(nullptr);
            expect(!opened && opened.error().IsError(ErrorCodeValue::InvalidArgument)) << fatal;
            try
            {
                File::require(std::move(opened));
                expect(false) << "Expected a system error";
            }
            catch (std::system_error const & error)
            {
                expect(error.code() == opensf::os::windows_error_code(opensf::win32::InvalidParameter));
            }
        };

        "FileTestsSuite/CreateHardLink"_test = []
        {
            TestDirectory test;
            auto source = test.write(L"source", "data");
            auto link = test.path(L"alias");
            expect(File::create_hard_link(link, source)) << fatal;
            expect(!File::create_hard_link(link, source));
            expect(File::Delete2(source).IsSuccess()) << fatal;
            expect(!File::Exists(source) && File::Exists(link));
            expect(File::read_text(link) == "data");
            expect(File::Delete2(link).IsSuccess() && !File::Exists(link));
        };

        "FileTestsSuite/DescriptorOwnership"_test = []
        {
            TestDirectory test;
            auto owner = File::require(File::open(test.path(L"first"), {FileMode::CreateNew, FileAccess::ReadWrite}));
            expect(owner.write_all(std::as_bytes(std::span("abc", 3))).has_value()) << fatal;
            File borrowed(owner.GetHandle());
            expect(borrowed.close().has_value() && !borrowed.IsValid());
            expect(owner.size() == 3u);

            auto second = test.path(L"second");
            auto other = File::require(File::open(second, {FileMode::CreateNew, FileAccess::Write}));
            other = std::move(owner);
            expect(!owner.IsValid() && other.size() == 3u);
            expect(File::open(second).has_value()) << fatal;
            File moved(std::move(other));
            expect(!other.IsValid() && moved.size() == 3u);
            std::byte byte[1]{};
            expect(moved.seek(0, SeekOrigin::Begin) == 0u && moved.read(byte) == 1u && byte[0] == std::byte{'a'});
        };

        "FileTestsSuite/ExactAndPartialTransfers"_test = []
        {
            TestDirectory test;
            auto name = test.path(L"data");
            std::vector<std::byte> data{std::byte{'a'}, std::byte{}, std::byte{'b'}};
            expect(File::write_file(name, data).has_value()) << fatal;
            expect(File::read_file(name) == data);
            expect(File::read_text(name, 3) == std::string("a\0b", 3));
            auto limited = File::read_text(name, 2);
            expect(!limited && limited.error().IsWin32Error(opensf::win32::FileTooLarge));

            auto file = File::open(name);
            expect(file.has_value()) << fatal;
            std::byte buffer[4]{};
            expect(file->read(buffer) == 3u && file->read(buffer) == 0u);
            expect(file->seek(0, SeekOrigin::Begin) == 0u) << fatal;
            auto shortRead = file->read_exact(buffer);
            expect(!shortRead && shortRead.error().IsWin32Error(opensf::win32::ReadFault));
            expect(file->read_exact({}).has_value());
            expect(file->close().has_value());
            expect(!file->read(buffer) && !file->write_all(data));
            expect(File::write_file(name, {}).has_value()) << fatal;
            expect(File::read_file(name) == std::vector<std::byte>{});
        };

        "FileTestsSuite/ResizeAndUtf16"_test = []
        {
            TestDirectory test;
            auto path = test.path(L"data");
            expect(File::size(path) == 0u);
            auto file = File::open(path, {FileMode::Create, FileAccess::ReadWrite});
            expect(file.has_value()) << fatal;
            std::wstring text = L"\ufeff\u03a9B";
            expect(file->write_all(std::as_bytes(std::span(text))).has_value()) << fatal;
            expect(file->resize(4).has_value() && file->size() == 4u);
            expect(file->seek(0, SeekOrigin::Current) == 6u);
            expect(file->seek(0, SeekOrigin::Begin) == 0u) << fatal;
            expect(file->read_utf16(true) == L"\u03a9");
            expect(file->resize(3).has_value()) << fatal;
            auto malformed = file->read_utf16(false);
            expect(!malformed && malformed.error().IsWin32Error(opensf::win32::NoUnicodeTranslation));
        };

        "FileTestsSuite/FailedOpenPreservesContents"_test = []
        {
            TestDirectory test;
            auto path = test.write(L"data", "abc");
            auto owner = File::open(path);
            expect(owner.has_value()) << fatal;
            auto writer = File::open(path, {FileMode::Create, FileAccess::Write});
            expect(!writer && writer.error().IsWin32Error(opensf::win32::SharingViolation));
            expect(!writer && owner->size() == 3u);
            expect(owner->close().has_value()) << fatal;
            expect(File::read_text(path) == "abc");
        };

        "FileTestsSuite/TemporaryFileKeepsReplacement"_test = []
        {
            TestDirectory test;
            auto path = test.path(L"tmp");
            auto moved = test.path(L"moved");
            {
                temporary_file temporary(path);
                expect(File::Move(path, moved, false).IsSuccess()) << fatal;
                test.write(L"tmp", "replacement");
            }
            expect(File::Exists(moved));
            expect(File::read_text(path) == "replacement");
        };

        "FileTestsSuite/CopyProtectsExistingFiles"_test = []
        {
            TestDirectory test;
            std::string contents(40000, 'x');
            auto source = test.write(L"source", contents);
            auto target = test.write(L"target", "old");
            auto alias = test.path(L"alias");
            expect(File::create_hard_link(alias, source)) << fatal;
            expect(!File::Copy(source, target).IsSuccess());
            expect(!File::Copy(source, alias, true).IsSuccess());
            expect(File::read_text(source) == contents);
            auto locked = File::open(target);
            expect(locked.has_value()) << fatal;
            expect(File::Copy(source, target, true).IsWin32Error(opensf::win32::SharingViolation));
            expect(locked->close().has_value()) << fatal;
            expect(File::read_text(target) == "old");
            expect(File::Copy(source, target, true).IsSuccess()) << fatal;
            expect(File::read_text(target) == contents);
        };

        "FileTestsSuite/MoveFailurePreservesTarget"_test = []
        {
            TestDirectory test;
            auto source = test.write(L"source", "new");
            auto target = test.write(L"target", "old");
            expect(!File::MoveTransacted(test.path(L"missing"), target, true).IsSuccess());
            expect(!File::MoveTransacted(source, target, false).IsSuccess());
            expect(File::read_text(target) == "old");
            expect(File::read_text(source) == "new");
        };

        "FileTestsSuite/OverwriteReadOnlyFile"_test = []
        {
            TestDirectory test;
            auto source = test.write(L"source", "new");
            auto target = test.write(L"target", "old");
            expect(File::SetAttributes(target, FileAttributes::ReadOnly).IsSuccess()) << fatal;
            expect(File::MoveTransacted(source, target, true).IsSuccess()) << fatal;
            expect(File::read_text(target) == "new");
            FileAttributes::Enum attributes{};
            expect(File::GetAttributes(target, attributes).IsSuccess() && (attributes & FileAttributes::ReadOnly));
            expect(File::RemoveReadOnlyAttribute(target).IsSuccess());
        };

        "FileTestsSuite/ReplaceFileNoBackup"_test = []
        {
            TestDirectory test;
            auto original = test.write(L"original", "old");
            auto replacement = test.write(L"replacement", "new");
            expect(File::Replace(original, replacement, L"", true).IsSuccess()) << fatal;
            expect(!File::Exists(replacement));
            expect(File::read_text(original) == "new");
        };

        "FileTestsSuite/ReplaceFileWithBackup"_test = []
        {
            TestDirectory test;
            auto original = test.write(L"original", "old");
            auto replacement = test.write(L"replacement", "new");
            auto backup = test.path(L"backup");
            expect(File::Replace(original, replacement, backup, true).IsSuccess()) << fatal;
            expect(!File::Exists(replacement));
            expect(File::read_text(original) == "new");
            expect(File::read_text(backup) == "old");
        };

        "FileTestsSuite/FailedReplacementPreservesBothFiles"_test = []
        {
            TestDirectory test;
            auto original = test.write(L"old", "old");
            auto replacement = test.write(L"new", "replacement");
            auto backup = Path::Combine(test.path(L"missing"), L"backup");
            expect(!File::Replace(original, replacement, backup, false).IsSuccess());
            expect(File::read_text(original) == "old");
            expect(File::read_text(replacement) == "replacement");
        };

        "FileTestsSuite/UnicodeFileProperties"_test = []
        {
            TestDirectory test;
            std::wstring name = L"\u4e2d-\U0001f30d.dat";
            auto path = test.write(name, "data");
            DateTime modified;
            expect(File::GetLastWriteTime(path, modified).IsSuccess()) << fatal;
            auto files = Directory::FindWithFileProperties(test.root, L"*.dat", 1, false);
            expect(files.size() == 1u && files.contains(path)) << fatal;
            auto const & properties = files.at(path);
            expect(properties.name == name && properties.size == 4u);
            expect(properties.lastWriteTime == modified);
            auto search = File::Search(test.path(L"*.dat"));
            expect(search.MoveNext().IsSuccess()) << fatal;
            expect(File::Delete2(path).IsSuccess()) << fatal;
            expect(search.GetCurrentPath() == name && search.GetCurrent().lastWriteTime == modified);
        };
    };
}
