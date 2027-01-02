// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

export module opensf.ktl.physical_log;
import std;
export import :manager;

export namespace ktl::log
{
    using LogType = std::array<wchar_t, RvdLogManager::AsyncCreateLog::MaxLogTypeLength>;

    inline LogType log_type(std::wstring_view text)
    {
        LogType result{};
        text.copy(result.data(), result.size() - 1);
        return result;
    }

    extern "C++" std::wstring default_path(const opensf::guid& id);

    inline ktl::StatusCode copy_path(std::wstring_view source, std::wstring& path)
    {
        if (source.empty() || source.contains(L'\0')) { return ktl::status::object_path_invalid; }
        try { path.assign(source); }
        catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
        return ktl::status::success;
    }
}
