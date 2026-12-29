// Copyright (c) 2010 Microsoft Corporation
#include "KtlFile.h"
#include <cstdio>
#include <memory>
#include <span>
#include <sys/stat.h>

const KTagType KTextFile::TagName = "TextFile";

KTextFile::KTextFile(std::wstring buffer, std::uint32_t maxLineLength)
    : _Buffer(std::move(buffer)), _Remaining(_Buffer), _MaxLength(maxLineLength)
{
    SetTypeTag(TagName);
    if (_Remaining.starts_with(UnicodeBom)) { _Remaining.remove_prefix(1); }
}

KTextFile::~KTextFile() = default;

NTSTATUS KTextFile::OpenSynchronous(std::wstring_view name, std::uint32_t maxLineLength, SPtr& file,
    std::uint32_t allocationTag, KAllocator* allocator)
{
    file = nullptr;
    std::filesystem::path path;
    auto status = ktl::file::native_path(name, path);
    if (!NT_SUCCESS(status)) { return status; }

    std::unique_ptr<std::FILE, decltype(&std::fclose)> input(std::fopen(path.c_str(), "rbe"), &std::fclose);
    if (!input) { return LinuxError::LinuxErrorToNTStatus(errno); }
    struct stat info;
    if (fstat(fileno(input.get()), &info) != 0) { return LinuxError::LinuxErrorToNTStatus(errno); }
    if (S_ISDIR(info.st_mode)) { return STATUS_FILE_IS_A_DIRECTORY; }
    if (info.st_size < 2 || info.st_size > MaximumFileSize) { return STATUS_FILE_TOO_LARGE; }
    auto bytes = static_cast<size_t>(info.st_size);
    try
    {
        // Read directly into the final buffer for BOM-tagged UTF-16.
        std::wstring buffer((bytes + sizeof(wchar_t) - 1) / sizeof(wchar_t), L'\0');
        if (std::fread(buffer.data(), 1, bytes, input.get()) != bytes)
        {
            return std::ferror(input.get()) ? LinuxError::LinuxErrorToNTStatus(errno) : STATUS_FILE_INVALID;
        }
        if (buffer.front() == UnicodeBom)
        {
            if (bytes % sizeof(wchar_t)) { return STATUS_FILE_INVALID; }
        }
        else
        {
            buffer = Utf8To16(std::string_view(reinterpret_cast<const char*>(buffer.data()), bytes));
        }
        file = _new(allocationTag, *allocator) KTextFile(std::move(buffer), maxLineLength);
        return file ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;
    }
    catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }
    catch (const std::range_error&) { return STATUS_FILE_INVALID; }
}

class KTextFile::OpenContext final : public KAsyncContextBase, public KThreadPool::WorkItem
{
    K_FORCE_SHARED(OpenContext);

    std::wstring name_;
    std::uint32_t maxLineLength_;
    KTextFile::SPtr& file_;
    std::uint32_t allocationTag_;

    void OnStart() override
    {
        GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);
    }

    void Execute() override
    {
        Complete(KTextFile::OpenSynchronous(name_, maxLineLength_, file_, allocationTag_, &GetThisAllocator()));
    }

public:
    OpenContext(std::uint32_t maxLineLength, KTextFile::SPtr& file, std::uint32_t allocationTag)
        : maxLineLength_(maxLineLength), file_(file), allocationTag_(allocationTag) {}

    NTSTATUS start(std::wstring_view name, CompletionCallback completion, KAsyncContextBase* parent)
    {
        try { name_ = name; }
        catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }
        Start(parent, completion);
        return STATUS_PENDING;
    }
};

KTextFile::OpenContext::~OpenContext() = default;

NTSTATUS KTextFile::OpenAsynchronous(std::wstring_view name, std::uint32_t maxLineLength, SPtr& file,
    std::uint32_t allocationTag, KAllocator* allocator, KAsyncContextBase::CompletionCallback completion,
    KAsyncContextBase* parent)
{
    OpenContext::SPtr op = _new(allocationTag, *allocator) OpenContext(maxLineLength, file, allocationTag);
    if (!op) { return STATUS_INSUFFICIENT_RESOURCES; }
    if (!NT_SUCCESS(op->Status())) { return op->Status(); }
    return op->start(name, completion, parent);
}

NTSTATUS KTextFile::ReadLine(std::wstring& line)
{
    if (EndOfFile()) { return STATUS_END_OF_FILE; }
    ++_LineNumber;
    auto window = _Remaining.substr(0, _MaxLength);
    auto end = window.find_first_of(L"\r\n\0", 0, 3);
    if (end == window.npos)
    {
        if (window.size() != _Remaining.size()) { return RPC_NT_STRING_TOO_LONG; }
    }
    else if (!window.substr(end).starts_with(L"\r\n"))
    {
        return STATUS_FILE_INVALID;
    }
    try { line.assign(window.substr(0, end)); }
    catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }
    _Remaining.remove_prefix(end == window.npos ? window.size() : end + 2);
    return STATUS_SUCCESS;
}

namespace
{
    NTSTATUS copy_bytes(std::wstring_view text, std::vector<std::byte>& result)
    {
        auto bytes = std::as_bytes(std::span(text));
        try { result.assign(bytes.begin(), bytes.end()); }
        catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }
        return STATUS_SUCCESS;
    }
}

NTSTATUS KTextFile::ReadBinary(std::vector<std::byte>& result)
{
    if (EndOfFile()) { return STATUS_END_OF_FILE; }
    auto status = copy_bytes(_Remaining, result);
    if (NT_SUCCESS(status)) { _Remaining = {}; }
    return status;
}

NTSTATUS KTextFile::ReadRawBinary(std::vector<std::byte>& result) const
{
    return copy_bytes(_Buffer, result);
}
