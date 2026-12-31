/*++

Module Name:

    kwstring.cpp

Abstract:

    This file contains the user mode and kernel mode implementations of a KWString object.

Author:

    Norbert P. Kusters (norbertk) 11-Oct-2010

Environment:

    Kernel mode and User mode

Notes:

Revision History:

--*/

#include "KtlNumber.h"
#include <opensf/detail/guid_text.h>
#include <ktl.h>

import std;

static wchar_t gs_Null = 0;

static auto guid_text(const opensf::guid& guid)
{
    auto text = opensf::guid_text::format<opensf::guid_text::layout::braced>(guid);
    std::array<wchar_t, KStringView::GuidLengthInChars> wide;
    std::copy(text.begin(), text.end(), wide.begin());
    return wide;
}

KWString::KWString(/* [in] */ KAllocator&) : KWString() {}

KWString::KWString(
    /* [in] */ const KWString& Source
    )
    : KWString()
{
    if (ktl::status::succeeded(Source.Status())) {
        SetConstructorStatus(Assign(Source.AsView()));
    } else {
        SetConstructorStatus(Source.Status());
    }
}

KWString::KWString(/* [in] */ KWString&& source) noexcept
    : _String(source._String), _storage(std::move(source._storage))
{
    SetStatus(source.Status());
    source.SetStatus(ktl::status::success);
    source.Zero();
}

KWString::KWString(
    /* [in] */ KAllocator&,
    /* [in] */ const opensf::utf16::counted_string& Source
    )
    : KWString()
{
    SetConstructorStatus(Assign(opensf::utf16::as_view(Source)));
}

KWString::KWString(
    /* [in] */ KAllocator&,
    /* [in][string] */ const wchar_t* Source
    )
    : KWString()
{
    SetConstructorStatus(Assign(Source ? Source : L""));
}

KWString::KWString(
    /* [in] */ KAllocator&,
    /* [in] */ const opensf::guid& Guid
    )
    : KWString()
{
    SetConstructorStatus(InitializeFromGuid(Guid));
}

KWString::KWString(
    /* [in] */ KAllocator&,
    /* [in] */ std::uint64_t Value,
    /* [in] */ std::uint32_t Base
    )
    : KWString()
{
    SetConstructorStatus(InitializeFromULONGLONG(Value, Base));
}

KWString&
KWString::operator=(
    /* [in] */ const KWString& Source
    )
{
    if (ktl::status::succeeded(Source.Status())) {
        SetConstructorStatus(Assign(Source.AsView()));
    } else {
        SetConstructorStatus(Source.Status());
    }
    return *this;
}


KWString&
KWString::operator=(/* [in] */ KWString&& source) noexcept
{
    if (this != &source)
    {
        _storage = std::move(source._storage);
        _String = source._String;
        SetStatus(source.Status());
        source.SetStatus(ktl::status::success);
        source.Zero();
    }
    return *this;
}

KWString&
KWString::operator=(
    /* [in] */ const opensf::utf16::counted_string& Source
    )
{
    SetConstructorStatus(Assign(opensf::utf16::as_view(Source)));
    return *this;
}


KWString&
KWString::operator=(
    /* [in] */ const KStringView &Src
    )
{
    SetConstructorStatus(Assign(Src.AsView()));
    return *this;
}

KWString&
KWString::operator=(
    /* [in][string] */ const wchar_t* Source
    )
{
    SetConstructorStatus(Assign(Source ? Source : L""));
    return *this;
}


KWString&
KWString::operator=(
    /* [in] */ const opensf::guid& Guid
    )
{
    SetConstructorStatus(InitializeFromGuid(Guid));
    return *this;
}


KWString&
KWString::operator+=(
    /* [in] */ const KWString& Addend
    )
{
    if (ktl::status::succeeded(Status())) {
        if (ktl::status::succeeded(Addend.Status())) {
            *this += Addend._String;
        } else {
            SetConstructorStatus(Addend.Status());
        }
    }
    return *this;
}


KWString&
KWString::operator +=(
    /* [in] */ const wchar_t c
    )
{
    if (_String.Length + 2 < _String.MaximumLength)
    {
        _String.Buffer[_String.Length/2] = c;
        _String.Buffer[(_String.Length/2)+1] = 0;    // Null terminate it (!)
        _String.Length += 2;
    }
    else
    {
        // We have to expand the current string in this
        // case as there is not enough room for one more wchar.

        wchar_t Buf[2];
        Buf[0] = c;
        Buf[1] = 0;
        *this += Buf;
    }
    return *this;
}

ktl::StatusCode
KWString::Reserve(
    /* [in] */ std::uint16_t MaxBytes
    )
{
    Storage buffer(new (std::nothrow) wchar_t[(MaxBytes + sizeof(wchar_t) - 1) / sizeof(wchar_t)]{}, Free);
    if (!buffer)
    {
        return ktl::status::insufficient_resources;
    }
    _storage = std::move(buffer);
    _String.Buffer = _storage.get();
    _String.Length = 0;
    _String.MaximumLength = MaxBytes;
    return ktl::status::success;
}


KWString&
KWString::operator+=(
    /* [in] */ const opensf::utf16::counted_string& Addend
    )

/*++

Routine Description:

    This routine appends the given string to this string.

Arguments:

    Addend  - Supplies the string to append to this one.

Return Value:

    NTSTATUS

--*/

{
    if (ktl::status::succeeded(Status()) && Addend.Length) {
        SetConstructorStatus(Assign(AsView(), opensf::utf16::as_view(Addend)));
    }
    return *this;
}

KWString&
KWString::operator+=(
    /* [in][string] */ const wchar_t* Addend
    )
{
    if (ktl::status::succeeded(Status()) && Addend && *Addend) {
        SetConstructorStatus(Assign(AsView(), Addend));
    }
    return *this;
}

KWString&
KWString::operator+=(
    /* [in] */ const opensf::guid& Guid
    )
{
    auto text = guid_text(Guid);
    if (ktl::status::succeeded(Status())) { SetConstructorStatus(Assign(AsView(), std::wstring_view(text))); }
    return *this;
}

KWString::operator opensf::utf16::counted_string*(
    )
{
    return &_String;
}

KWString::operator opensf::utf16::counted_string&(
    )
{
    return _String;
}

KWString::operator wchar_t*(
    ) const
{
    return _String.Buffer;
}

std::int32_t
KWString::CompareTo(
    /* [in] */ const KWString& Comparand,
    /* [in] */ bool CaseInsensitive
    ) const
{
    return CompareTo(Comparand._String, CaseInsensitive);
}

static std::int32_t CompareViews(std::wstring_view left, std::wstring_view right, bool caseInsensitive)
{
    if (!caseInsensitive) { return left.compare(right); }
    auto upper = KStringView::CharToUpper;
    auto [a, b] = std::mismatch(left.begin(), left.end(), right.begin(), right.end(),
        [upper](wchar_t x, wchar_t y) { return upper(x) == upper(y); });
    if (a == left.end() || b == right.end()) { return std::int32_t(left.size()) - std::int32_t(right.size()); }
    return std::int32_t(upper(*a)) - std::int32_t(upper(*b));
}

std::int32_t
KWString::CompareTo(
    /* [in] */ const opensf::utf16::counted_string& Comparand,
    /* [in] */ bool CaseInsensitive
    ) const
{
    return CompareViews(AsView(), opensf::utf16::as_view(Comparand), CaseInsensitive);
}

std::int32_t
KWString::CompareTo(
    /* [in][string] */ const wchar_t* Comparand,
    /* [in] */ bool CaseInsensitive
    ) const
{
    return CompareViews(AsView(), Comparand ? Comparand : L"", CaseInsensitive);
}

ktl::StatusCode
KWString::ExtractGuidSuffix(
    /* [out] */ opensf::guid& Guid
    )

/*++

Routine Description:

    This routine will extract a GUID from the end of this string.  If the format does not match then an error is returned.

Arguments:

    Guid    - Returns the guid found at the end of the given string.

Return Value:

    NTSTATUS

--*/

{
    auto text = AsView();
    if (text.size() < KStringView::GuidLengthInChars) { return ktl::status::invalid_parameter; }
    auto suffix = text.substr(text.size() - KStringView::GuidLengthInChars);
    Guid = {};
    return suffix.front() == L'{' && suffix.back() == L'}' &&
        opensf::guid_text::parse(suffix.substr(1, suffix.size() - 2), Guid)
        ? ktl::status::success : ktl::status::invalid_parameter;
}

void
KWString::Zero(
    )
{
    _String.Buffer = &gs_Null;
    _String.Length = 0;
    _String.MaximumLength = sizeof(wchar_t);
}

void
KWString::Cleanup(
    )
{
    _storage.reset();
    Zero();
}

ktl::StatusCode KWString::Assign(std::wstring_view first, std::wstring_view second)
{
    constexpr size_t maxChars = opensf::utf16::max_counted_units - 1;
    if (first.size() > maxChars || second.size() > maxChars - first.size())
    {
        return ktl::status::integer_overflow;
    }
    auto length = first.size() + second.size();
    Storage buffer(new (std::nothrow) wchar_t[length + 1], Free);
    if (!buffer) { return ktl::status::insufficient_resources; }

    // Either view can refer to the buffer we are replacing.
    auto end = std::copy(first.begin(), first.end(), buffer.get());
    *std::copy(second.begin(), second.end(), end) = L'\0';
    _storage = std::move(buffer);
    _String.Buffer = _storage.get();
    _String.Length = static_cast<std::uint16_t>(length * sizeof(wchar_t));
    _String.MaximumLength = _String.Length + sizeof(wchar_t);

    return ktl::status::success;
}

ktl::StatusCode
KWString::InitializeFromGuid(
    /* [in] */ const opensf::guid& Guid
    )

/*++

Routine Description:

    This routine initializes this string to be the character version of the given GUID.

Arguments:

    Guid    - Supplies the GUID.

Return Value:

    NTSTATUS

--*/

{
    auto text = guid_text(Guid);
    return Assign(std::wstring_view(text));
}

ktl::StatusCode
KWString::InitializeFromULONGLONG(
    /* [in] */ std::uint64_t Value,
    /* [in] */ std::uint32_t Base
    )

/*++

Routine Description:

    This routine initializes this string to be the character version of the given ULONGLONG value.

Arguments:

    Value   - Supplies the value.

    Base    - Specifies the base to use when converting Value to a string. The possible values are:
                16: Hexadecimal; 8 : Octal; 2 : Binary; 0 or 10 : Decimal

Return Value:

    NTSTATUS

--*/

{
    if (Base == 0) { Base = 10; }
    if (Base != 2 && Base != 8 && Base != 10 && Base != 16)
    {
        return ktl::status::invalid_parameter;
    }
    std::array<wchar_t, 64> digits;
    auto length = ktl::detail::format_integer(std::span<wchar_t>(digits), Value, Base);
    return Assign({digits.data(), length});
}
