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

static wchar_t gs_Null = 0;

static auto guid_text(const GUID& guid)
{
    auto text = opensf::guid_text::format<opensf::guid_text::layout::braced>(guid);
    std::array<wchar_t, KStringView::GuidLengthInChars> wide;
    std::copy(text.begin(), text.end(), wide.begin());
    return wide;
}

KWString::KWString(KAllocator&) : KWString() {}

KWString::KWString(
    const KWString& Source
    )
    : KWString()
{
    if (NT_SUCCESS(Source.Status())) {
        SetConstructorStatus(Assign(Source.AsView()));
    } else {
        SetConstructorStatus(Source.Status());
    }
}

KWString::KWString(KWString&& source) noexcept
    : _String(source._String), _storage(std::move(source._storage))
{
    SetStatus(source.Status());
    source.SetStatus(STATUS_SUCCESS);
    source.Zero();
}

KWString::KWString(
    KAllocator&,
    const UNICODE_STRING& Source
    )
    : KWString()
{
    SetConstructorStatus(Assign(View(Source)));
}

KWString::KWString(
    KAllocator&,
    /* null-terminated */ const wchar_t* Source
    )
    : KWString()
{
    SetConstructorStatus(Assign(Source ? Source : L""));
}

KWString::KWString(
    KAllocator&,
    const GUID& Guid
    )
    : KWString()
{
    SetConstructorStatus(InitializeFromGuid(Guid));
}

KWString::KWString(
    KAllocator&,
    std::uint64_t Value,
    std::uint32_t Base
    )
    : KWString()
{
    SetConstructorStatus(InitializeFromULONGLONG(Value, Base));
}

KWString&
KWString::operator=(
    const KWString& Source
    )
{
    if (NT_SUCCESS(Source.Status())) {
        SetConstructorStatus(Assign(Source.AsView()));
    } else {
        SetConstructorStatus(Source.Status());
    }
    return *this;
}


KWString&
KWString::operator=(KWString&& source) noexcept
{
    if (this != &source)
    {
        _storage = std::move(source._storage);
        _String = source._String;
        SetStatus(source.Status());
        source.SetStatus(STATUS_SUCCESS);
        source.Zero();
    }
    return *this;
}

KWString&
KWString::operator=(
    const UNICODE_STRING& Source
    )
{
    SetConstructorStatus(Assign(View(Source)));
    return *this;
}


KWString&
KWString::operator=(
    const KStringView &Src
    )
{
    SetConstructorStatus(Assign(Src.AsView()));
    return *this;
}

KWString&
KWString::operator=(
    /* null-terminated */ const wchar_t* Source
    )
{
    SetConstructorStatus(Assign(Source ? Source : L""));
    return *this;
}


KWString&
KWString::operator=(
    const GUID& Guid
    )
{
    SetConstructorStatus(InitializeFromGuid(Guid));
    return *this;
}


KWString&
KWString::operator+=(
    const KWString& Addend
    )
{
    if (NT_SUCCESS(Status())) {
        if (NT_SUCCESS(Addend.Status())) {
            *this += Addend._String;
        } else {
            SetConstructorStatus(Addend.Status());
        }
    }
    return *this;
}


KWString&
KWString::operator +=(
    const wchar_t c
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

NTSTATUS
KWString::Reserve(
    std::uint16_t MaxBytes
    )
{
    Storage buffer(new (std::nothrow) wchar_t[(MaxBytes + sizeof(wchar_t) - 1) / sizeof(wchar_t)]{}, Free);
    if (!buffer)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    _storage = std::move(buffer);
    _String.Buffer = _storage.get();
    _String.Length = 0;
    _String.MaximumLength = MaxBytes;
    return STATUS_SUCCESS;
}


KWString&
KWString::operator+=(
    const UNICODE_STRING& Addend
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
    if (NT_SUCCESS(Status()) && Addend.Length) {
        SetConstructorStatus(Assign(AsView(), View(Addend)));
    }
    return *this;
}

KWString&
KWString::operator+=(
    /* null-terminated */ const wchar_t* Addend
    )
{
    if (NT_SUCCESS(Status()) && Addend && *Addend) {
        SetConstructorStatus(Assign(AsView(), Addend));
    }
    return *this;
}

KWString&
KWString::operator+=(
    const GUID& Guid
    )
{
    auto text = guid_text(Guid);
    if (NT_SUCCESS(Status())) { SetConstructorStatus(Assign(AsView(), std::wstring_view(text))); }
    return *this;
}

KWString::operator UNICODE_STRING*(
    )
{
    return &_String;
}

KWString::operator UNICODE_STRING&(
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
    const KWString& Comparand,
    std::uint8_t CaseInsensitive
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
    const UNICODE_STRING& Comparand,
    std::uint8_t CaseInsensitive
    ) const
{
    return CompareViews(AsView(), View(Comparand), CaseInsensitive);
}

std::int32_t
KWString::CompareTo(
    /* null-terminated */ const wchar_t* Comparand,
    std::uint8_t CaseInsensitive
    ) const
{
    return CompareViews(AsView(), Comparand ? Comparand : L"", CaseInsensitive);
}

NTSTATUS
KWString::ExtractGuidSuffix(
    GUID& Guid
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
    if (text.size() < KStringView::GuidLengthInChars) { return STATUS_INVALID_PARAMETER; }
    auto suffix = text.substr(text.size() - KStringView::GuidLengthInChars);
    Guid = {};
    return suffix.front() == L'{' && suffix.back() == L'}' &&
        opensf::guid_text::parse(suffix.substr(1, suffix.size() - 2), Guid)
        ? STATUS_SUCCESS : STATUS_INVALID_PARAMETER;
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

NTSTATUS KWString::Assign(std::wstring_view first, std::wstring_view second)
{
    constexpr size_t maxChars = UINT16_MAX / sizeof(wchar_t) - 1;
    if (first.size() > maxChars || second.size() > maxChars - first.size())
    {
        return STATUS_INTEGER_OVERFLOW;
    }
    auto length = first.size() + second.size();
    Storage buffer(new (std::nothrow) wchar_t[length + 1], Free);
    if (!buffer) { return STATUS_INSUFFICIENT_RESOURCES; }

    // Either view can refer to the buffer we are replacing.
    auto end = std::copy(first.begin(), first.end(), buffer.get());
    *std::copy(second.begin(), second.end(), end) = L'\0';
    _storage = std::move(buffer);
    _String.Buffer = _storage.get();
    _String.Length = static_cast<std::uint16_t>(length * sizeof(wchar_t));
    _String.MaximumLength = _String.Length + sizeof(wchar_t);

    return STATUS_SUCCESS;
}

NTSTATUS
KWString::InitializeFromGuid(
    const GUID& Guid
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

NTSTATUS
KWString::InitializeFromULONGLONG(
    std::uint64_t Value,
    std::uint32_t Base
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
        return STATUS_INVALID_PARAMETER;
    }
    std::array<wchar_t, 64> digits;
    auto length = ktl::detail::format_integer(std::span<wchar_t>(digits), Value, Base);
    return Assign({digits.data(), length});
}
