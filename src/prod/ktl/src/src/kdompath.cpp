// Copyright (c) 2012 Microsoft Corporation
#include "KtlNumber.h"
#include <ranges>
#include <ktl.h>

import std;

namespace
{
    bool identifier(std::wstring_view name)
    {
        constexpr std::wstring_view initial = L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_";
        return !name.empty() && initial.contains(name.front()) &&
            name.find_first_not_of(L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789.") == name.npos;
    }
}

ktl::StatusCode KDomPath::Parse(std::vector<PToken>& output) const
{
    if (!_RawPath) { return ktl::status::no_data_detected; }
    std::wstring_view path(_RawPath);
    if (path.empty()) { return ktl::status::object_path_invalid; }
    try
    {
        output.clear();
        for (auto part : path | std::views::split(L'/'))
        {
            if (!output.empty() && output.back()._IdentType == eAttribute) { return ktl::status::object_path_invalid; }
            std::wstring_view name(part);
            PToken token;
            if (name.starts_with(L'@'))
            {
                token._IdentType = eAttribute;
                name.remove_prefix(1);
            }
            else if (auto bracket = name.find(L'['); bracket != name.npos)
            {
                if (!name.ends_with(L']')) { return ktl::status::object_path_invalid; }
                token._IdentType = eArrayElement;
                auto index = name.substr(bracket + 1, name.size() - bracket - 2);
                if (!index.empty() && (index.find_first_not_of(L"0123456789") != index.npos ||
                    !ktl::detail::parse_integer(index, token._LiteralIndex)))
                {
                    return ktl::status::object_path_invalid;
                }
                name = name.substr(0, bracket);
            }
            if (auto colon = name.find(L':'); colon != name.npos)
            {
                auto prefix = name.substr(0, colon);
                if (!identifier(prefix)) { return ktl::status::object_path_invalid; }
                token._NsPrefix = prefix;
                name.remove_prefix(colon + 1);
            }
            if (!identifier(name)) { return ktl::status::object_path_invalid; }
            token._Ident = name;
            output.push_back(std::move(token));
        }
        return ktl::status::success;
    }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
}
