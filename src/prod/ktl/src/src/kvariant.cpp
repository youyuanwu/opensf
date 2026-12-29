// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#include <ktl.h>

namespace
{
    NTSTATUS CopyText(KStringView text, KAllocator& allocator, KBuffer::SPtr& buffer, bool terminate)
    {
        auto view = text.AsView();
        auto bytes = (view.size() + terminate) * sizeof(WCHAR);
        if (bytes > UINT32_MAX) { return STATUS_INTEGER_OVERFLOW; }
        auto status = KBuffer::Create(static_cast<ULONG>(bytes), buffer, allocator);
        if (!NT_SUCCESS(status)) { return status; }
        auto target = static_cast<WCHAR*>(buffer->GetBuffer());
        std::copy(view.begin(), view.end(), target);
        if (terminate) { target[view.size()] = 0; }
        return STATUS_SUCCESS;
    }
}

bool KVariant::IsNull() const
{
    return std::visit([]<class T>(T const& value) {
        if constexpr (requires { value.RawPtr(); }) { return value.RawPtr() == nullptr; }
        else { return std::is_same_v<T, std::monostate>; }
    }, _value);
}

KVariant::operator LONGLONG() const
{
    if (auto date = std::get_if<KDateTime>(&_value)) { return *date; }
    if (auto duration = std::get_if<KDuration>(&_value)) { return *duration; }
    return Get<LONGLONG>();
}

KVariant::operator KStringView&() const
{
    if (auto uri = std::get_if<KUri::SPtr>(&_value)) { return **uri; }
    return *Get<KString::SPtr>();
}

KVariant::operator PWSTR() const
{
    auto& text = operator KStringView&();
    KFatal(text.IsNullTerminated());
    return PWSTR(text);
}

KVariant::operator UNICODE_STRING() const
{
    auto& text = *Get<KString::SPtr>();
    KFatal(text.Length() <= UINT16_MAX / sizeof(WCHAR));
    UNICODE_STRING result{};
    result.Buffer = PWSTR(text);
    result.Length = static_cast<USHORT>(text.Length() * sizeof(WCHAR));
    result.MaximumLength = static_cast<USHORT>(std::min<size_t>(UINT16_MAX / sizeof(WCHAR),
                                                               text.BufferSizeInChars()) * sizeof(WCHAR));
    return result;
}

BOOLEAN KVariant::CloneTo(KVariant& dest, KAllocator& allocator) const
{
    if (!IsSPtr() || IsNull()) { dest = *this; return TRUE; }
    auto copy = std::visit([&]<class T>(T const& source) -> KVariant {
        if constexpr (std::is_same_v<T, KString::SPtr>)
        {
            return Create(*source, Type_KString_SPtr, allocator);
        }
        else if constexpr (std::is_same_v<T, KBuffer::SPtr> || std::is_same_v<T, KUri::SPtr> || std::is_same_v<T, Dom>)
        {
            T result{};
            NTSTATUS status;
            if constexpr (std::is_same_v<T, KBuffer::SPtr>) { status = KBuffer::CreateOrCopy(result, source.RawPtr(), allocator); }
            else if constexpr (std::is_same_v<T, KUri::SPtr>) { status = source->Clone(allocator, result); }
            else
            {
                auto node = source;
                status = KDom::CloneAs(node, result);
            }
            if (!NT_SUCCESS(status)) { return Failure(status); }
            return KVariant(std::move(result));
        }
        else { return Failure(STATUS_OBJECT_TYPE_MISMATCH); }
    }, _value);
    dest = std::move(copy);
    return dest.IsValid();
}

NTSTATUS KVariant::ToStream(KIOutputStream& stream)
{
    return std::visit([&]<class T>(T& value) -> NTSTATUS {
        if constexpr (std::is_same_v<T, std::monostate> || std::is_same_v<T, Error> ||
                      std::is_same_v<T, KMemRef> || std::is_same_v<T, KBuffer::SPtr> || std::is_same_v<T, Dom>)
        {
            return STATUS_NOT_IMPLEMENTED;
        }
        else { return stream.Put(value); }
    }, _value);
}

KVariant KVariant::Create(KStringView text, KVariantType type, KAllocator& allocator)
{
    if (text.IsNull()) { return Failure(STATUS_INVALID_PARAMETER); }
    switch (type)
    {
    case Type_KString_SPtr:
    {
        auto value = KString::Create(text, allocator, TRUE);
        if (!value) { return Failure(STATUS_INSUFFICIENT_RESOURCES); }
        return value;
    }
    case Type_KUri_SPtr:
    {
        KUri::SPtr uri;
        auto status = KUri::Create(text, allocator, uri);
        if (!NT_SUCCESS(status)) { return Failure(status); }
        return uri;
    }
    case Type_KIMutableDomNode_SPtr:
    {
        Dom node;
        auto status = KDom::FromString(text, allocator, node);
        if (!NT_SUCCESS(status)) { return Failure(status); }
        return node;
    }
    case Type_KBuffer_SPtr:
    {
        KBuffer::SPtr buffer;
        auto status = CopyText(text, allocator, buffer, true);
        if (!NT_SUCCESS(status)) { return Failure(status); }
        return buffer;
    }
    case Type_BOOLEAN:
        if (!text.CompareNoCase(KStringView(L"TRUE")) || text.AsView() == L"1") { return BOOLEAN(TRUE); }
        if (!text.CompareNoCase(KStringView(L"FALSE")) || text.AsView() == L"0") { return BOOLEAN(FALSE); }
        return Failure(STATUS_INVALID_PARAMETER);
    case Type_KDuration: { KDuration v; if (v.FromString(text)) { return v; } break; }
    case Type_LONGLONG: { LONGLONG v; if (text.ToLONGLONG(v)) { return v; } break; }
    case Type_ULONGLONG: { ULONGLONG v; if (text.ToULONGLONG(v)) { return v; } break; }
    case Type_LONG: { LONG v; if (text.ToLONG(v)) { return v; } break; }
    case Type_ULONG: { ULONG v; if (text.ToULONG(v)) { return v; } break; }
    case Type_GUID: { GUID v; if (text.ToGUID(v)) { return v; } break; }
    default: return Failure(STATUS_NOT_SUPPORTED);
    }
    return Failure(STATUS_OBJECT_TYPE_MISMATCH);
}

BOOLEAN KVariant::ToString(KAllocator& allocator, KString::SPtr& result) const
{
    if (IsSPtr() && IsNull()) { return FALSE; }
    switch (Type())
    {
    case Type_ERROR: result = KString::Create(L"!ERROR!", allocator, TRUE); break;
    case Type_EMPTY: return NT_SUCCESS(KString::Create(result, allocator, L""));
    case Type_BOOLEAN: result = KString::Create(Get<BOOLEAN>() ? L"TRUE" : L"FALSE", allocator, TRUE); break;
    case Type_KString_SPtr: result = Get<KString::SPtr>()->Clone(); break;
    case Type_KUri_SPtr: result = KString::Create(operator KStringView&(), allocator, TRUE); break;
    case Type_KDateTime: return NT_SUCCESS(Get<KDateTime>().ToString(allocator, result));
    case Type_KDuration: return NT_SUCCESS(Get<KDuration>().ToString(allocator, result));
    case Type_KIMutableDomNode_SPtr:
    {
        auto node = Get<Dom>();
        return NT_SUCCESS(KDom::ToString(node, allocator, result));
    }
    case Type_GUID:
        result = KString::Create(allocator, KStringView::MaxGuidString);
        return result && result->FromGUID(Get<GUID>());
    case Type_LONG:
    case Type_ULONG:
    case Type_LONGLONG:
    case Type_ULONGLONG:
        result = KString::Create(allocator, KStringView::Max64BitNumString);
        if (!result) { return FALSE; }
        if (Type() == Type_LONG) { return result->FromLONG(Get<LONG>()); }
        if (Type() == Type_ULONG) { return result->FromULONG(Get<ULONG>()); }
        if (Type() == Type_LONGLONG) { return result->FromLONGLONG(Get<LONGLONG>()); }
        return result->FromULONGLONG(Get<ULONGLONG>());
    default: return FALSE;
    }
    return result != nullptr;
}

template<class T>
BOOLEAN KVariant::ConvertNumber(T& result) const
{
    return std::visit([&]<class U>(U const& value) -> BOOLEAN {
        if constexpr (std::is_integral_v<U> && !std::is_same_v<U, BOOLEAN>)
        {
            result = static_cast<T>(value);
            return TRUE;
        }
        else if constexpr (std::is_same_v<U, KDuration> || std::is_same_v<U, KDateTime>)
        {
            result = static_cast<T>(static_cast<LONGLONG>(value));
            return TRUE;
        }
        else if constexpr (std::is_same_v<U, KString::SPtr>)
        {
            if (!value) { return FALSE; }
            if constexpr (std::is_same_v<T, LONG>) { return value->ToLONG(result); }
            if constexpr (std::is_same_v<T, ULONG>) { return value->ToULONG(result); }
            if constexpr (std::is_same_v<T, LONGLONG>) { return value->ToLONGLONG(result); }
            if constexpr (std::is_same_v<T, ULONGLONG>) { return value->ToULONGLONG(result); }
        }
        return FALSE;
    }, _value);
}

BOOLEAN KVariant::Convert(LONG& value) const { return ConvertNumber(value); }
BOOLEAN KVariant::Convert(ULONG& value) const { return ConvertNumber(value); }
BOOLEAN KVariant::Convert(LONGLONG& value) const { return ConvertNumber(value); }
BOOLEAN KVariant::Convert(ULONGLONG& value) const { return ConvertNumber(value); }

BOOLEAN KVariant::Convert(GUID& value) const
{
    if (auto guid = std::get_if<GUID>(&_value)) { value = *guid; return TRUE; }
    auto text = std::get_if<KString::SPtr>(&_value);
    return text && *text && (*text)->ToGUID(value);
}

BOOLEAN KVariant::Convert(KDateTime& value) const
{
    LONGLONG ticks;
    if (!Convert(ticks)) { return FALSE; }
    value = KDateTime(ticks);
    return TRUE;
}

BOOLEAN KVariant::Convert(KDuration& value) const
{
    if (auto text = std::get_if<KString::SPtr>(&_value)) { return *text && value.FromString(**text); }
    LONGLONG ticks;
    if (!Convert(ticks)) { return FALSE; }
    value = KDuration(ticks);
    return TRUE;
}

BOOLEAN KVariant::Convert(KAllocator& allocator, KUri::SPtr& uri) const
{
    auto text = std::get_if<KString::SPtr>(&_value);
    return text && *text && NT_SUCCESS(KUri::Create(**text, allocator, uri));
}

BOOLEAN KVariant::Convert(KAllocator& allocator, KBuffer::SPtr& buffer, BOOLEAN includeNull) const
{
    auto text = std::get_if<KString::SPtr>(&_value);
    return text && *text && NT_SUCCESS(CopyText(**text, allocator, buffer, includeNull));
}
