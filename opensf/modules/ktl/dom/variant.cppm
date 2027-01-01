// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

module;
#define OPENSF_KTL_ABI
#include <ktlcommon.h>

export module opensf.ktl.dom:variant;
import std;
import opensf.ktl.uri;
import :nodes;
import :output;

export class KVariant
{
    struct Error { ktl::StatusCode status; };
    using Dom = KSharedPtr<KIMutableDomNode>;
    using Value = std::variant<std::monostate, Error, bool, std::int32_t, std::uint32_t, std::int64_t, std::uint64_t,
                               opensf::guid, KMemRef, KDateTime, KDuration, KBuffer::SPtr, KString::SPtr, KUri::SPtr, Dom>;
    Value _value;

public:
    // The network serializer writes these tags, never the variant's index.
    enum KVariantType : std::uint32_t
    {
        Type_ERROR = 0, Type_EMPTY = 1, Type_BOOLEAN = 2, Type_LONG = 3, Type_ULONG = 4,
        Type_LONGLONG = 5, Type_ULONGLONG = 6, Type_GUID = 7, Type_KMemRef = 8,
        Type_KDateTime = 9, Type_KDuration = 10,
        Type_SPtr = 0x80000000, Type_KBuffer_SPtr = 0x80000002, Type_KString_SPtr = 0x80000003,
        Type_KUri_SPtr = 0x80000004, Type_KIMutableDomNode_SPtr = 0x80000005
    };

    KVariant() = default;
    // Accept bool without also accepting arbitrary pointers as true.
    template<std::same_as<bool> T>
    KVariant(/* [in] */ T value) : _value(value) {}
    KVariant(/* [in] */ std::uint8_t value) : _value(value != 0) {}
    KVariant(/* [in] */ std::int32_t value) : _value(value) {}
    KVariant(/* [in] */ std::uint32_t value) : _value(value) {}
    KVariant(/* [in] */ std::int64_t value) : _value(value) {}
    KVariant(/* [in] */ std::uint64_t value) : _value(value) {}
    KVariant(/* [in] */ opensf::guid value) : _value(value) {}
    KVariant(/* [in] */ KMemRef value) : _value(value) {}
    KVariant(/* [in] */ KDateTime value) : _value(value) {}
    KVariant(/* [in] */ KDuration value) : _value(value) {}
    KVariant(/* [in] */ KBuffer::SPtr value) : _value(std::move(value)) {}
    KVariant(/* [in] */ KString::SPtr value) : _value(std::move(value)) {}
    KVariant(/* [in] */ KUri::SPtr value) : _value(std::move(value)) {}
    KVariant(/* [in] */ Dom value) : _value(std::move(value)) {}
    KVariant(const wchar_t*) = delete;

    KVariantType Type() const
    {
        static constexpr KVariantType tags[] = {
            Type_EMPTY, Type_ERROR, Type_BOOLEAN, Type_LONG, Type_ULONG, Type_LONGLONG, Type_ULONGLONG,
            Type_GUID, Type_KMemRef, Type_KDateTime, Type_KDuration, Type_KBuffer_SPtr, Type_KString_SPtr,
            Type_KUri_SPtr, Type_KIMutableDomNode_SPtr
        };
        static_assert(std::size(tags) == std::variant_size_v<Value>);
        return tags[_value.index()];
    }

    void Clear() { _value.emplace<std::monostate>(); }
    bool IsValid() const { return !std::holds_alternative<Error>(_value); }
    bool operator!() const { return !IsValid(); }
    bool IsEmpty() const { return std::holds_alternative<std::monostate>(_value); }
    bool IsSPtr() const { return (Type() & Type_SPtr) != 0; }
    bool IsNull() const;
    ktl::StatusCode Status() const
    {
        if (auto error = std::get_if<Error>(&_value)) { return error->status; }
        return ktl::status::success;
    }

    static KVariant Create(/* [in] */ const wchar_t* text, /* [in] */ KAllocator& allocator)
    {
        return Create(KStringView(text), Type_KString_SPtr, allocator);
    }
    static KVariant Create(/* [in] */ opensf::utf16::counted_string& text, /* [in] */ KAllocator& allocator)
    {
        return Create(KStringView(text), Type_KString_SPtr, allocator);
    }
    static KVariant Create(/* [in] */ KStringView text, /* [in] */ KAllocator& allocator)
    {
        return Create(text, Type_KString_SPtr, allocator);
    }
    static KVariant Create(/* [in] */ KStringView text, /* [in] */ KVariantType type, /* [in] */ KAllocator& allocator);

    bool ToString(/* [in] */ KAllocator& allocator, /* [out] */ KString::SPtr& result) const;
    ktl::StatusCode ToStream(/* [in] */ KIOutputStream& stream);
    bool CloneTo(/* [out] */ KVariant& dest, /* [in] */ KAllocator& allocator) const;
    bool CloneFrom(/* [in] */ KVariant const& src, /* [in] */ KAllocator& allocator) { return src.CloneTo(*this, allocator); }

    bool Convert(/* [out] */ std::int64_t& value) const;
    bool Convert(/* [out] */ std::uint64_t& value) const;
    bool Convert(/* [out] */ std::int32_t& value) const;
    bool Convert(/* [out] */ std::uint32_t& value) const;
    bool Convert(/* [out] */ opensf::guid& value) const;
    bool Convert(/* [out] */ KDateTime& value) const;
    bool Convert(/* [out] */ KDuration& value) const;
    bool Convert(/* [in] */ KAllocator& allocator, /* [out] */ KUri::SPtr& uri) const;
    bool Convert(/* [in] */ KAllocator& allocator, /* [out] */ KBuffer::SPtr& buffer, /* [in] */ bool includeNull = true) const;

    operator bool() const { return Get<bool>(); }
    operator std::uint8_t() const { return Get<bool>(); }
    operator std::int32_t() const { return Get<std::int32_t>(); }
    operator std::uint32_t() const { return Get<std::uint32_t>(); }
    operator std::int64_t() const;
    operator std::uint64_t() const { return Get<std::uint64_t>(); }
    operator opensf::guid() const { return Get<opensf::guid>(); }
    // A non-const pointer conversion would otherwise win over operator bool() const.
    template<class T> requires std::same_as<std::remove_cv_t<T>, opensf::guid>
    operator T*() { return &std::get<opensf::guid>(_value); }
    operator KMemRef() const { return Get<KMemRef>(); }
    operator wchar_t*() const;
    operator const wchar_t*() const { return operator wchar_t*(); }
    operator KUriView() const { return *Get<KUri::SPtr>(); }
    operator KStringView&() const;
    operator KString::SPtr() const { return Get<KString::SPtr>(); }
    operator KUri::SPtr() const { return Get<KUri::SPtr>(); }
    operator KBuffer::SPtr() const { return Get<KBuffer::SPtr>(); }
    operator Dom() const { return Get<Dom>(); }
    operator opensf::utf16::counted_string() const;

private:
    template<class T> T const& Get() const
    {
        KFatal(std::holds_alternative<T>(_value));
        return std::get<T>(_value);
    }

    static KVariant Failure(ktl::StatusCode status)
    {
        KVariant result;
        result._value = Error{status};
        return result;
    }

    template<class T> bool ConvertNumber(T& result) const;
};
