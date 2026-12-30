// Copyright (c) 2010 Microsoft Corporation
#include "KtlFile.h"
#include <span>

const KTagType KTextFile::TagName = "TextFile";

KTextFile::KTextFile(std::wstring buffer, std::uint32_t maxLineLength)
    : _Buffer(std::move(buffer)), _Remaining(_Buffer), _MaxLength(maxLineLength)
{
    SetTypeTag(TagName);
    if (_Remaining.starts_with(UnicodeBom)) { _Remaining.remove_prefix(1); }
}

KTextFile::~KTextFile() = default;

ktl::StatusCode KTextFile::OpenSynchronous(/* [in] */ std::wstring_view name, /* [in] */ std::uint32_t maxLineLength, /* [out] */ SPtr& file,
    /* [in] */ std::uint32_t allocationTag, /* [in] */ KAllocator* allocator)
{
    file = nullptr;
    std::filesystem::path path;
    auto status = ktl::file::path_status(name, path);
    if (!ktl::status::succeeded(status)) { return status; }

    try
    {
        auto buffer = ktl::file::read_text(path, MaximumFileSize);
        if (!buffer)
        {
            if (buffer.error() == std::errc::file_too_large) { return ktl::status::file_too_large; }
            if (buffer.error() == std::errc::bad_message) { return ktl::status::file_invalid; }
            return LinuxError::LinuxErrorToNTStatus(buffer.error().value());
        }
        file = _new(allocationTag, *allocator) KTextFile(std::move(*buffer), maxLineLength);
        return file ? ktl::status::success : ktl::status::insufficient_resources;
    }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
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

    ktl::StatusCode start(std::wstring_view name, CompletionCallback completion, KAsyncContextBase* parent)
    {
        try { name_ = name; }
        catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
        Start(parent, completion);
        return ktl::status::pending;
    }
};

KTextFile::OpenContext::~OpenContext() = default;

ktl::StatusCode KTextFile::OpenAsynchronous(/* [in] */ std::wstring_view name, /* [in] */ std::uint32_t maxLineLength, /* [out] */ SPtr& file,
    /* [in] */ std::uint32_t allocationTag, /* [in] */ KAllocator* allocator, /* [in] */ KAsyncContextBase::CompletionCallback completion,
    /* [in][optional] */ KAsyncContextBase* parent)
{
    OpenContext::SPtr op = _new(allocationTag, *allocator) OpenContext(maxLineLength, file, allocationTag);
    if (!op) { return ktl::status::insufficient_resources; }
    if (!ktl::status::succeeded(op->Status())) { return op->Status(); }
    return op->start(name, completion, parent);
}

ktl::StatusCode KTextFile::ReadLine(/* [out] */ std::wstring& line)
{
    if (EndOfFile()) { return ktl::status::end_of_file; }
    ++_LineNumber;
    auto window = _Remaining.substr(0, _MaxLength);
    auto end = window.find_first_of(L"\r\n\0", 0, 3);
    if (end == window.npos)
    {
        if (window.size() != _Remaining.size()) { return ktl::status::rpc_string_too_long; }
    }
    else if (!window.substr(end).starts_with(L"\r\n"))
    {
        return ktl::status::file_invalid;
    }
    try { line.assign(window.substr(0, end)); }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
    _Remaining.remove_prefix(end == window.npos ? window.size() : end + 2);
    return ktl::status::success;
}

namespace
{
    ktl::StatusCode copy_bytes(std::wstring_view text, std::vector<std::byte>& result)
    {
        auto bytes = std::as_bytes(std::span(text));
        try { result.assign(bytes.begin(), bytes.end()); }
        catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
        return ktl::status::success;
    }
}

ktl::StatusCode KTextFile::ReadBinary(/* [out] */ std::vector<std::byte>& result)
{
    if (EndOfFile()) { return ktl::status::end_of_file; }
    auto status = copy_bytes(_Remaining, result);
    if (ktl::status::succeeded(status)) { _Remaining = {}; }
    return status;
}

ktl::StatusCode KTextFile::ReadRawBinary(/* [out] */ std::vector<std::byte>& result) const
{
    return copy_bytes(_Buffer, result);
}
