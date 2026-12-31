/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    kuri.cpp

    Description:
      Kernel Tempate Library (KTL): KUri

      URI wrapper and parser

    History:
      raymcc          7-Mar-2012         Initial version.

    Notes:

    The parser is a loose superset of RFC 3986.  The superset is to allow
    for custom macro expansion, Microsoft UNC values, XML URI Reference,
    and other slightly non-URI constructs.  The parser currently does not accept
    some types of legal URIs, such as those empty internal segments
    in the path portion.  The parser does not expand or convert escape characters,
    such as %20 vs. a space.  The string should be preprocessed/postprocessed
    if that is a concern.

--*/

#include "KtlNumber.h"
#include <ranges>
#include <ktl.h>

import std;

namespace
{
    using namespace std::literals;

    bool alpha(wchar_t c) { return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z'); }
    bool digit(wchar_t c) { return c >= L'0' && c <= L'9'; }
    bool unreserved(wchar_t c) { return alpha(c) || digit(c) || L"-._~"sv.contains(c); }
    bool path_char(wchar_t c) { return unreserved(c) || L"!$&'()*+,;=:@%{}<>^"sv.contains(c); }

    KStringView field(std::wstring_view text)
    {
        auto size = static_cast<std::uint32_t>(text.size());
        return KStringView(const_cast<wchar_t*>(text.data()), size, size);
    }

    bool authority(std::wstring_view text, KStringView& host, std::uint32_t& port)
    {
        if (text.starts_with(L'['))
        {
            auto end = text.find(L']');
            if (end == text.npos) { return false; }
            auto address = text.substr(1, end - 1);
            if (address.find_first_not_of(L"0123456789abcdefABCDEF:") != text.npos) { return false; }
            host = field(address);
            text.remove_prefix(end + 1);
        }
        else
        {
            auto name = text.substr(0, text.find(L':'));
            host = field(name);
            text.remove_prefix(name.size());
        }
        if (text.empty()) { return true; }
        if (!text.starts_with(L':') || text.size() == 1) { return false; }
        text.remove_prefix(1);
        return std::ranges::all_of(text, digit) && ktl::detail::parse_integer(text, port);
    }

    bool query(std::wstring_view text, auto* parameters)
    {
        while (!text.empty())
        {
            auto pair = text.substr(0, text.find_first_of(L"&|;+"));
            auto eq = pair.find(L'=');
            if (!eq || eq == pair.npos || !std::ranges::all_of(pair.substr(0, eq), unreserved)) { break; }
            if (parameters) { parameters->emplace_back(pair.substr(0, eq), pair.substr(eq + 1)); }
            if (pair.size() == text.size()) { return true; }
            text.remove_prefix(pair.size() + 1);
        }
        if (parameters) { parameters->clear(); }
        return false;
    }
}

void KUriView::Initialize(const KStringView& source, std::vector<std::wstring_view>* segments,
                          Parameters* parameters)
{
    auto raw = source;
    Clear();
    _Raw = raw;
    auto text = raw.AsView();
    if (text.empty() || text.starts_with(L'?') || text.starts_with(L'#')) { return; }

    auto scheme = text.substr(0, text.find(L':'));
    if (scheme.size() < text.size() && !scheme.empty() && alpha(scheme.front()) &&
        std::ranges::all_of(scheme, [](wchar_t c) { return alpha(c) || digit(c) || L"+-."sv.contains(c); }))
    {
        _Scheme = field(scheme);
        text.remove_prefix(scheme.size() + 1);
    }
    if (text.starts_with(L"//"))
    {
        text.remove_prefix(2);
        auto value = text.substr(0, text.find_first_of(L"/?#"));
        _Authority = field(value);
        if (!authority(value, _Host, _PortVal))
        {
            _ErrorPos = static_cast<std::uint32_t>(value.data() - raw.AsView().data() + value.size());
            return;
        }
        text.remove_prefix(value.size());
    }
    if (text.starts_with(L'/')) { text.remove_prefix(1); }
    auto path = text.substr(0, text.find_first_of(L"?#"));
    if (!path.empty())
    {
        for (auto part : path | std::views::split(L'/'))
        {
            std::wstring_view segment(part);
            auto bad = std::ranges::find_if_not(segment, path_char);
            if (bad != segment.end())
            {
                _ErrorPos = static_cast<std::uint32_t>(std::to_address(bad) - raw.AsView().data());
                return;
            }
            if (segments) { segments->push_back(segment); }
        }
        _Path = field(path);
        text.remove_prefix(path.size());
    }
    if (text.starts_with(L'?'))
    {
        text.remove_prefix(1);
        auto value = text.substr(0, text.find(L'#'));
        _QueryString = field(value);
        _StandardQueryString = query(value, parameters);
        text.remove_prefix(value.size());
    }
    if (text.starts_with(L'#')) { _Fragment = field(text.substr(1)); }
    _IsValid = true;
}

void KUriView::Clear()
{
    *this = KUriView{};
}

KStringView&
KUriView::Get(
    /* [in] */ UriFieldType Field
)
{
    switch (Field)
    {
    case eScheme:
        return _Scheme;
    case eHost:
        return _Host;
    case eAuthority:
        return _Authority;
    case ePath:
        return _Path;
    case eQueryString:
        return _QueryString;
    case eFragment:
        return _Fragment;
    }
    return _Raw;
}


//
//  KUriView::Get const
//
const KStringView&
KUriView::Get(
    /* [in] */ UriFieldType Field
    ) const
{
    switch (Field)
    {
        case eScheme:
            return _Scheme;
        case eHost:
            return _Host;
        case eAuthority:
            return _Authority;
        case ePath:
            return _Path;
        case eQueryString:
            return _QueryString;
        case eFragment:
            return _Fragment;
    }
    return _Raw;
}


//
//  KUriView::Has
//
//  Tests for presence of the various URI elements.
//
bool
KUriView::Has(
   /* [in] */ std::uint32_t Fields
   ) const
{
    if (Fields & eScheme)
    {
        if (_Scheme.IsEmpty())
        {
            return false;
        }
    }

    if (Fields & eHost)
    {
        if (_Host.IsEmpty())
        {
            return false;
        }
    }

    if (Fields & eAuthority)
    {
        if (_Authority.IsEmpty())
        {
            return false;
        }
    }

    if (Fields & ePath)
    {
        if (_Path.IsEmpty())
        {
            return false;
        }
    }

    if (Fields & eQueryString)
    {
        if (_QueryString.IsEmpty())
        {
            return false;
        }
    }

    if (Fields & eFragment)
    {
        if (_Fragment.IsEmpty())
        {
            return false;
        }
    }

    if (Fields & ePort)
    {
        if (_PortVal == 0)
        {
            return false;
        }
    }

    return true;
}


bool
KUriView::HostIsWildcard() const
{
    if (_Host.Compare(KStringView(L"*")) == 0 ||
        _Host.Compare(KStringView(L"+")) == 0
        )
    {
        return true;
    }
    return false;
}


//
// KUriView::Compare
//
bool
KUriView::Compare(
   /* [in] */ std::uint32_t FieldsToCompare,
   /* [in] */ KUriView const & Comparand
   ) const
{
    if (FieldsToCompare & eScheme)
    {
        if (_Scheme.Compare(Comparand._Scheme) != 0)
        {
            return false;
        }
    }

    if (FieldsToCompare & eHost)
    {
        if (!HostIsWildcard())
        {
            if (_Host.CompareNoCase(Comparand._Host) != 0)
            {
                return false;
            }
        }
    }

    if (FieldsToCompare & eLiteralHost)
    {
        if (_Host.CompareNoCase(Comparand._Host) != 0)
        {
            return false;
        }
    }

    if (FieldsToCompare & eAuthority)
    {
        if (_Authority.Compare(Comparand._Authority) != 0)
        {
            return false;
        }
    }


    if (FieldsToCompare & ePath)
    {
        if (_Path.Compare(Comparand._Path) != 0)
        {
            return false;
        }
    }

    if (FieldsToCompare & eQueryString)
    {
        if (_QueryString.Compare(Comparand._QueryString) != 0)
        {
            return false;
        }
    }

    if (FieldsToCompare & eFragment)
    {
        if (_Fragment.Compare(Comparand._Fragment) != 0)
        {
            return false;
        }
    }

    if (FieldsToCompare & ePort)
    {
        if (_PortVal != Comparand._PortVal)
        {
            return false;
        }
    }

    if (FieldsToCompare & eRaw)
    {
        if (_Raw.Compare(Comparand._Raw) != 0)
        {
            return false;
        }
    }

    return true;
}



KDynUri::KDynUri(/* [in] */ KStringView source, /* [in] */ KAllocator&)
{
    auto status = Set(source);
    if (status == ktl::status::insufficient_resources) { SetConstructorStatus(status); }
}

void KDynUri::Clear()
{
    KUriView::Clear();
    _Segments.clear();
    _QueryStrParams.clear();
    _src_Raw.clear();
}

ktl::StatusCode KDynUri::Set(/* [in] */ KStringView source)
{
    try
    {
        _src_Raw.assign(source.AsView());
        _Segments.clear();
        _QueryStrParams.clear();
        auto size = static_cast<std::uint32_t>(_src_Raw.size());
        Initialize(KStringView(_src_Raw.data(), size + 1, size), &_Segments, &_QueryStrParams);
        return IsValid() ? ktl::status::success : ktl::status::object_path_syntax_bad;
    }
    catch (const std::bad_alloc&)
    {
        Clear();
        return ktl::status::insufficient_resources;
    }
}

bool KDynUri::GetSegment(/* [in] */ std::uint32_t index, /* [out] */ KStringView& segment) const
{
    if (index >= _Segments.size()) { return false; }
    segment = field(_Segments[index]);
    return true;
}

bool KDynUri::GetQueryStringParam(/* [in] */ std::uint32_t index, /* [out] */ KStringView& name, /* [out] */ KStringView& value) const
{
    if (index >= _QueryStrParams.size()) { return false; }
    name = field(_QueryStrParams[index].first);
    value = field(_QueryStrParams[index].second);
    return true;
}

bool KDynUri::IsPrefixFor(/* [in] */ KDynUri& candidate)
{
    return Compare(eScheme | eAuthority, candidate) && std::ranges::starts_with(candidate._Segments, _Segments);
}

ktl::StatusCode KDynUri::GetSuffix(/* [in] */ KDynUri& candidate, /* [out] */ KDynUri& suffix)
{
    if (!candidate.IsValid()) { suffix.Clear(); return ktl::status::invalid_parameter; }
    if (!Compare(eScheme | eHost, candidate) || !std::ranges::starts_with(candidate._Segments, _Segments))
    {
        suffix.Clear();
        return ktl::status::unsuccessful;
    }
    try
    {
        std::wstring text;
        for (size_t i = _Segments.size(); i < candidate._Segments.size(); ++i)
        {
            if (i != _Segments.size()) { text += L'/'; }
            text += candidate._Segments[i];
        }
        if (candidate.Has(eQueryString)) { text.append(L"?").append(candidate._QueryString.AsView()); }
        if (candidate.Has(eFragment)) { text.append(L"#").append(candidate._Fragment.AsView()); }
        if (text.empty()) { suffix.Clear(); return ktl::status::success; }
        return suffix.Set(field(text));
    }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
}

KUri::KUri(
    /* [in] */ KAllocator& Alloc
    )
    : KDynUri(Alloc)
{
}

KUri::KUri(
    /* [in] */ const KStringView& Src,
    /* [in] */ KAllocator& Alloc
    )
    : KDynUri(Src, Alloc)
{
}

KUri::KUri(
    /* [in] */ KUriView& Src,
    /* [in] */ KAllocator& Alloc
    )
    : KDynUri(Src, Alloc)
{
}

KUri::~KUri()
{
}

ktl::StatusCode
KUri::Create(
     /* [in] */ const KStringView& RawString,
     /* [in] */ KAllocator& Alloc,
    /* [out] */ KUri::SPtr& Uri
    )
{
    Uri = _new(KTL_TAG_URI, Alloc) KUri(RawString, Alloc);
    if (!Uri)
    {
        return ktl::status::insufficient_resources;
    }
    if (!ktl::status::succeeded(Uri->KDynUri::Status())) { Uri = nullptr; return ktl::status::insufficient_resources; }
    return ktl::status::success;
}

ktl::StatusCode
KUri::Create(
     /* [in] */ const KStringView& RawString,
     /* [in] */ KAllocator& Alloc,
    /* [out] */ KUri::CSPtr& Uri
    )
{
    Uri = _new(KTL_TAG_URI, Alloc) KUri(RawString, Alloc);
    if (!Uri)
    {
        return ktl::status::insufficient_resources;
    }
    if (!ktl::status::succeeded(Uri->KDynUri::Status())) { Uri = nullptr; return ktl::status::insufficient_resources; }
    return ktl::status::success;
}

ktl::StatusCode
KUri::Create(
     /* [in] */ KUriView& ExistingUri,
     /* [in] */ KAllocator& Alloc,
    /* [out] */ KUri::SPtr& Uri
    )
{
    Uri = _new(KTL_TAG_URI, Alloc) KUri(ExistingUri, Alloc);
    if (!Uri)
    {
        return ktl::status::insufficient_resources;
    }
    if (!ktl::status::succeeded(Uri->KDynUri::Status())) { Uri = nullptr; return ktl::status::insufficient_resources; }
    return ktl::status::success;
}

ktl::StatusCode
KUri::Create(
     /* [in] */ KUriView& ExistingUri,
     /* [in] */ KAllocator& Alloc,
    /* [out] */ KUri::CSPtr& Uri
    )
{
    Uri = _new(KTL_TAG_URI, Alloc) KUri(ExistingUri, Alloc);
    if (!Uri)
    {
        return ktl::status::insufficient_resources;
    }
    if (!ktl::status::succeeded(Uri->KDynUri::Status())) { Uri = nullptr; return ktl::status::insufficient_resources; }
    return ktl::status::success;
}

ktl::StatusCode
KUri::Create(
     /* [in] */ KAllocator& Alloc,
    /* [out] */ KUri::SPtr& Uri
    )
{
    Uri = _new(KTL_TAG_URI, Alloc) KUri(Alloc);
    if (!Uri)
    {
        return ktl::status::insufficient_resources;
    }
    if (!ktl::status::succeeded(Uri->KDynUri::Status())) { Uri = nullptr; return ktl::status::insufficient_resources; }
    return ktl::status::success;
}

// Clone
//
// Convenience function for simple clone of entire URI.
//
ktl::StatusCode
KUri::Clone(
    /* [out] */ KUri::SPtr& NewCopy
    )
{
    return KUri::Create(*this, GetThisAllocator(), NewCopy);
}


ktl::StatusCode
KUri::Create(
    /* [in] */ KUriView& PrefixUri,
    /* [in] */ KUriView& RelativeUri,
    /* [in] */ KAllocator& Alloc,
    /* [out] */ KUri::SPtr& NewCompositeUri
    )
{
    if (!PrefixUri.IsValid() || !RelativeUri.IsValid())
    {
        return ktl::status::invalid_parameter;
    }

    if (!RelativeUri.IsRelative())
    {
        return ktl::status::invalid_parameter;
    }

    if (PrefixUri.Has(KUriView::eQueryString | KUriView::eFragment))
    {
        return ktl::status::invalid_parameter;
    }

    try
    {
        std::wstring text(PrefixUri.Get(eRaw).AsView());
        text.append(L"/").append(RelativeUri.Get(eRaw).AsView());
        return Create(field(text), Alloc, NewCompositeUri);
    }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
}
