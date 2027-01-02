// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

module;
#include <cstdint>

module opensf.ktl.dom;
import std;

namespace
{
    ktl::StatusCode CopyText(KStringView text, KAllocator& allocator, KBuffer::SPtr& buffer, bool terminate)
    {
        auto view = text.AsView();
        auto bytes = (view.size() + terminate) * sizeof(wchar_t);
        if (bytes > UINT32_MAX) { return ktl::status::integer_overflow; }
        auto status = KBuffer::Create(static_cast<std::uint32_t>(bytes), buffer, allocator);
        if (!ktl::status::succeeded(status)) { return status; }
        auto target = static_cast<wchar_t*>(buffer->GetBuffer());
        std::copy(view.begin(), view.end(), target);
        if (terminate) { target[view.size()] = 0; }
        return ktl::status::success;
    }
}

bool KVariant::IsNull() const
{
    return std::visit([]<class T>(T const& value) {
        if constexpr (requires { value.RawPtr(); }) { return value.RawPtr() == nullptr; }
        else { return std::is_same_v<T, std::monostate>; }
    }, _value);
}

KVariant::operator std::int64_t() const
{
    if (auto date = std::get_if<KDateTime>(&_value)) { return *date; }
    if (auto duration = std::get_if<KDuration>(&_value)) { return *duration; }
    return Get<std::int64_t>();
}

KVariant::operator KStringView&() const
{
    if (auto uri = std::get_if<KUri::SPtr>(&_value)) { return **uri; }
    return *Get<KString::SPtr>();
}

KVariant::operator wchar_t*() const
{
    auto& text = operator KStringView&();
    ktl::Invariant(text.IsNullTerminated(), "text.IsNullTerminated()");
    return static_cast<wchar_t*>(text);
}

KVariant::operator opensf::utf16::counted_string() const
{
    auto& text = *Get<KString::SPtr>();
    ktl::Invariant(text.Length() <= opensf::utf16::max_counted_units,
        "text.Length() <= opensf::utf16::max_counted_units");
    opensf::utf16::counted_string result{};
    result.Buffer = static_cast<wchar_t*>(text);
    result.Length = static_cast<std::uint16_t>(text.Length() * sizeof(wchar_t));
    result.MaximumLength = static_cast<std::uint16_t>(std::min<std::size_t>(opensf::utf16::max_counted_units,
                                                               text.BufferSizeInChars()) * sizeof(wchar_t));
    return result;
}

bool KVariant::CloneTo(/* [out] */ KVariant& dest, /* [in] */ KAllocator& allocator) const
{
    if (!IsSPtr() || IsNull()) { dest = *this; return true; }
    auto copy = std::visit([&]<class T>(T const& source) -> KVariant {
        if constexpr (std::is_same_v<T, KString::SPtr>)
        {
            return Create(*source, Type_KString_SPtr, allocator);
        }
        else if constexpr (std::is_same_v<T, KBuffer::SPtr> || std::is_same_v<T, KUri::SPtr> || std::is_same_v<T, Dom>)
        {
            T result{};
            ktl::StatusCode status;
            if constexpr (std::is_same_v<T, KBuffer::SPtr>) { status = KBuffer::CreateOrCopy(result, source.RawPtr(), allocator); }
            else if constexpr (std::is_same_v<T, KUri::SPtr>) { status = source->Clone(allocator, result); }
            else
            {
                auto node = source;
                status = KDom::CloneAs(node, result);
            }
            if (!ktl::status::succeeded(status)) { return Failure(status); }
            return KVariant(std::move(result));
        }
        else { return Failure(ktl::status::object_type_mismatch); }
    }, _value);
    dest = std::move(copy);
    return dest.IsValid();
}

ktl::StatusCode KVariant::ToStream(/* [in] */ KIOutputStream& stream)
{
    return std::visit([&]<class T>(T& value) -> ktl::StatusCode {
        if constexpr (std::is_same_v<T, std::monostate> || std::is_same_v<T, Error> ||
                      std::is_same_v<T, KMemRef> || std::is_same_v<T, KBuffer::SPtr> || std::is_same_v<T, Dom>)
        {
            return ktl::status::not_implemented;
        }
        else { return stream.Put(value); }
    }, _value);
}

KVariant KVariant::Create(/* [in] */ KStringView text, /* [in] */ KVariantType type, /* [in] */ KAllocator& allocator)
{
    if (text.IsNull()) { return Failure(ktl::status::invalid_parameter); }
    switch (type)
    {
    case Type_KString_SPtr:
    {
        auto value = KString::Create(text, allocator, true);
        if (!value) { return Failure(ktl::status::insufficient_resources); }
        return value;
    }
    case Type_KUri_SPtr:
    {
        KUri::SPtr uri;
        auto status = KUri::Create(text, allocator, uri);
        if (!ktl::status::succeeded(status)) { return Failure(status); }
        return uri;
    }
    case Type_KIMutableDomNode_SPtr:
    {
        Dom node;
        auto status = KDom::FromString(text, allocator, node);
        if (!ktl::status::succeeded(status)) { return Failure(status); }
        return node;
    }
    case Type_KBuffer_SPtr:
    {
        KBuffer::SPtr buffer;
        auto status = CopyText(text, allocator, buffer, true);
        if (!ktl::status::succeeded(status)) { return Failure(status); }
        return buffer;
    }
    case Type_BOOLEAN:
    {
        bool value;
        if (text.ToBOOLEAN(value)) { return value; }
        return Failure(ktl::status::invalid_parameter);
    }
    case Type_KDuration: { KDuration v; if (v.FromString(text)) { return v; } break; }
    case Type_LONGLONG: { std::int64_t v; if (text.ToLONGLONG(v)) { return v; } break; }
    case Type_ULONGLONG: { std::uint64_t v; if (text.ToULONGLONG(v)) { return v; } break; }
    case Type_LONG: { std::int32_t v; if (text.ToLONG(v)) { return v; } break; }
    case Type_ULONG: { std::uint32_t v; if (text.ToULONG(v)) { return v; } break; }
    case Type_GUID: { opensf::guid v; if (text.ToGUID(v)) { return v; } break; }
    default: return Failure(ktl::status::not_supported);
    }
    return Failure(ktl::status::object_type_mismatch);
}

bool KVariant::ToString(/* [in] */ KAllocator& allocator, /* [out] */ KString::SPtr& result) const
{
    if (IsSPtr() && IsNull()) { return false; }
    switch (Type())
    {
    case Type_ERROR: result = KString::Create(L"!ERROR!", allocator, true); break;
    case Type_EMPTY: return ktl::status::succeeded(KString::Create(result, allocator, L""));
    case Type_BOOLEAN: result = KString::Create(Get<bool>() ? L"TRUE" : L"FALSE", allocator, true); break;
    case Type_KString_SPtr: result = Get<KString::SPtr>()->Clone(); break;
    case Type_KUri_SPtr: result = KString::Create(operator KStringView&(), allocator, true); break;
    case Type_KDateTime: return ktl::status::succeeded(Get<KDateTime>().ToString(allocator, result));
    case Type_KDuration: return ktl::status::succeeded(Get<KDuration>().ToString(allocator, result));
    case Type_KIMutableDomNode_SPtr:
    {
        auto node = Get<Dom>();
        return ktl::status::succeeded(KDom::ToString(node, allocator, result));
    }
    case Type_GUID:
        result = KString::Create(allocator, KStringView::MaxGuidString);
        return result && result->FromGUID(Get<opensf::guid>());
    case Type_LONG:
    case Type_ULONG:
    case Type_LONGLONG:
    case Type_ULONGLONG:
        result = KString::Create(allocator, KStringView::Max64BitNumString);
        if (!result) { return false; }
        if (Type() == Type_LONG) { return result->FromLONG(Get<std::int32_t>()); }
        if (Type() == Type_ULONG) { return result->FromULONG(Get<std::uint32_t>()); }
        if (Type() == Type_LONGLONG) { return result->FromLONGLONG(Get<std::int64_t>()); }
        return result->FromULONGLONG(Get<std::uint64_t>());
    default: return false;
    }
    return result != nullptr;
}

template<class T>
bool KVariant::ConvertNumber(T& result) const
{
    return std::visit([&]<class U>(U const& value) -> bool {
        if constexpr (std::is_integral_v<U> && !std::is_same_v<U, bool>)
        {
            result = static_cast<T>(value);
            return true;
        }
        else if constexpr (std::is_same_v<U, KDuration> || std::is_same_v<U, KDateTime>)
        {
            result = static_cast<T>(static_cast<std::int64_t>(value));
            return true;
        }
        else if constexpr (std::is_same_v<U, KString::SPtr>)
        {
            if (!value) { return false; }
            if constexpr (std::is_same_v<T, std::int32_t>) { return value->ToLONG(result); }
            if constexpr (std::is_same_v<T, std::uint32_t>) { return value->ToULONG(result); }
            if constexpr (std::is_same_v<T, std::int64_t>) { return value->ToLONGLONG(result); }
            if constexpr (std::is_same_v<T, std::uint64_t>) { return value->ToULONGLONG(result); }
        }
        return false;
    }, _value);
}

bool KVariant::Convert(/* [out] */ std::int32_t& value) const { return ConvertNumber(value); }
bool KVariant::Convert(/* [out] */ std::uint32_t& value) const { return ConvertNumber(value); }
bool KVariant::Convert(/* [out] */ std::int64_t& value) const { return ConvertNumber(value); }
bool KVariant::Convert(/* [out] */ std::uint64_t& value) const { return ConvertNumber(value); }

bool KVariant::Convert(/* [out] */ opensf::guid& value) const
{
    if (auto guid = std::get_if<opensf::guid>(&_value)) { value = *guid; return true; }
    auto text = std::get_if<KString::SPtr>(&_value);
    return text && *text && (*text)->ToGUID(value);
}

bool KVariant::Convert(/* [out] */ KDateTime& value) const
{
    std::int64_t ticks;
    if (!Convert(ticks)) { return false; }
    value = KDateTime(ticks);
    return true;
}

bool KVariant::Convert(/* [out] */ KDuration& value) const
{
    if (auto text = std::get_if<KString::SPtr>(&_value)) { return *text && value.FromString(**text); }
    std::int64_t ticks;
    if (!Convert(ticks)) { return false; }
    value = KDuration(ticks);
    return true;
}

bool KVariant::Convert(/* [in] */ KAllocator& allocator, /* [out] */ KUri::SPtr& uri) const
{
    auto text = std::get_if<KString::SPtr>(&_value);
    return text && *text && ktl::status::succeeded(KUri::Create(**text, allocator, uri));
}

bool KVariant::Convert(/* [in] */ KAllocator& allocator, /* [out] */ KBuffer::SPtr& buffer, /* [in] */ bool includeNull) const
{
    auto text = std::get_if<KString::SPtr>(&_value);
    return text && *text && ktl::status::succeeded(CopyText(**text, allocator, buffer, includeNull));
}
