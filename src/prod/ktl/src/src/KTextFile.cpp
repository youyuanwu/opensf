// Copyright (c) 2010 Microsoft Corporation
#include "KtlFile.h"
#include <cstdio>
#include <memory>
#include <sys/stat.h>

const KTagType KTextFile::TagName = "TextFile";

KTextFile::KTextFile(std::wstring buffer, ULONG maxLineLength, ULONG allocationTag)
    : _Buffer(std::move(buffer)), _Remaining(_Buffer), _MaxLength(maxLineLength), _AllocationTag(allocationTag)
{
    SetTypeTag(TagName);
    if (_Remaining.starts_with(UnicodeBom)) { _Remaining.remove_prefix(1); }
}

KTextFile::~KTextFile() = default;

NTSTATUS KTextFile::OpenSynchronous(std::wstring_view name, ULONG maxLineLength, SPtr& file,
    ULONG allocationTag, KAllocator* allocator)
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
        std::wstring buffer((bytes + sizeof(WCHAR) - 1) / sizeof(WCHAR), L'\0');
        if (std::fread(buffer.data(), 1, bytes, input.get()) != bytes)
        {
            return std::ferror(input.get()) ? LinuxError::LinuxErrorToNTStatus(errno) : STATUS_FILE_INVALID;
        }
        if (buffer.front() == UnicodeBom)
        {
            if (bytes % sizeof(WCHAR)) { return STATUS_FILE_INVALID; }
        }
        else
        {
            buffer = Utf8To16(std::string_view(reinterpret_cast<const char*>(buffer.data()), bytes));
        }
        file = _new(allocationTag, *allocator) KTextFile(std::move(buffer), maxLineLength, allocationTag);
        return file ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;
    }
    catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }
    catch (const std::range_error&) { return STATUS_FILE_INVALID; }
}

class KTextFile::OpenContext final : public KAsyncContextBase, public KThreadPool::WorkItem
{
    K_FORCE_SHARED(OpenContext);

    std::wstring name_;
    ULONG maxLineLength_;
    KTextFile::SPtr& file_;
    ULONG allocationTag_;

    void OnStart() override
    {
        GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);
    }

    void Execute() override
    {
        Complete(KTextFile::OpenSynchronous(name_, maxLineLength_, file_, allocationTag_, &GetThisAllocator()));
    }

public:
    OpenContext(ULONG maxLineLength, KTextFile::SPtr& file, ULONG allocationTag)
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

NTSTATUS KTextFile::OpenAsynchronous(std::wstring_view name, ULONG maxLineLength, SPtr& file,
    ULONG allocationTag, KAllocator* allocator, KAsyncContextBase::CompletionCallback completion,
    KAsyncContextBase* parent)
{
    OpenContext::SPtr op = _new(allocationTag, *allocator) OpenContext(maxLineLength, file, allocationTag);
    if (!op) { return STATUS_INSUFFICIENT_RESOURCES; }
    if (!NT_SUCCESS(op->Status())) { return op->Status(); }
    return op->start(name, completion, parent);
}

NTSTATUS KTextFile::ReadLine(KWString& line)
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
    line = window.substr(0, end);
    if (!NT_SUCCESS(line.Status())) { return line.Status(); }
    _Remaining.remove_prefix(end == window.npos ? window.size() : end + 2);
    return STATUS_SUCCESS;
}

NTSTATUS KTextFile::ReadBinary(KBuffer::SPtr& result)
{
    if (EndOfFile()) { return STATUS_END_OF_FILE; }
    result = nullptr;
    auto status = KBuffer::CreateOrCopy(result, _Remaining.data(),
        static_cast<ULONG>(_Remaining.size() * sizeof(WCHAR)), GetThisAllocator(), _AllocationTag);
    if (NT_SUCCESS(status)) { _Remaining = {}; }
    return status;
}

NTSTATUS KTextFile::ReadRawBinary(KBuffer::SPtr& result)
{
    result = nullptr;
    return KBuffer::CreateOrCopy(result, _Buffer.data(),
        static_cast<ULONG>(_Buffer.size() * sizeof(WCHAR)), GetThisAllocator(), _AllocationTag);
}
