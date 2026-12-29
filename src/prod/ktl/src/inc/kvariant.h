// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#pragma once

#include <variant>

class KIMutableDomNode;

class KVariant
{
    struct Error { NTSTATUS status; };
    using Dom = KSharedPtr<KIMutableDomNode>;
    using Value = std::variant<std::monostate, Error, BOOLEAN, LONG, ULONG, LONGLONG, ULONGLONG,
                               GUID, KMemRef, KDateTime, KDuration, KBuffer::SPtr, KString::SPtr, KUri::SPtr, Dom>;
    Value _value;

public:
    // The network serializer writes these tags, never the variant's index.
    enum KVariantType : ULONG
    {
        Type_ERROR = 0, Type_EMPTY = 1, Type_BOOLEAN = 2, Type_LONG = 3, Type_ULONG = 4,
        Type_LONGLONG = 5, Type_ULONGLONG = 6, Type_GUID = 7, Type_KMemRef = 8,
        Type_KDateTime = 9, Type_KDuration = 10,
        Type_SPtr = 0x80000000, Type_KBuffer_SPtr = 0x80000002, Type_KString_SPtr = 0x80000003,
        Type_KUri_SPtr = 0x80000004, Type_KIMutableDomNode_SPtr = 0x80000005
    };

    KVariant() = default;
    KVariant(BOOLEAN value) : _value(value) {}
    KVariant(LONG value) : _value(value) {}
    KVariant(ULONG value) : _value(value) {}
    KVariant(LONGLONG value) : _value(value) {}
    KVariant(ULONGLONG value) : _value(value) {}
    KVariant(GUID value) : _value(value) {}
    KVariant(KMemRef value) : _value(value) {}
    KVariant(KDateTime value) : _value(value) {}
    KVariant(KDuration value) : _value(value) {}
    KVariant(KBuffer::SPtr value) : _value(std::move(value)) {}
    KVariant(KString::SPtr value) : _value(std::move(value)) {}
    KVariant(KUri::SPtr value) : _value(std::move(value)) {}
    KVariant(Dom value) : _value(std::move(value)) {}
    KVariant(LPCWSTR) = delete;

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
    NTSTATUS Status() const
    {
        if (auto error = std::get_if<Error>(&_value)) { return error->status; }
        return STATUS_SUCCESS;
    }

    static KVariant Create(LPCWSTR text, KAllocator& allocator)
    {
        return Create(KStringView(text), Type_KString_SPtr, allocator);
    }
    static KVariant Create(UNICODE_STRING& text, KAllocator& allocator)
    {
        return Create(KStringView(text), Type_KString_SPtr, allocator);
    }
    static KVariant Create(KStringView text, KAllocator& allocator)
    {
        return Create(text, Type_KString_SPtr, allocator);
    }
    static KVariant Create(KStringView text, KVariantType type, KAllocator& allocator);

    BOOLEAN ToString(KAllocator& allocator, KString::SPtr& result) const;
    NTSTATUS ToStream(KIOutputStream& stream);
    BOOLEAN CloneTo(KVariant& dest, KAllocator& allocator) const;
    BOOLEAN CloneFrom(KVariant const& src, KAllocator& allocator) { return src.CloneTo(*this, allocator); }

    BOOLEAN Convert(LONGLONG& value) const;
    BOOLEAN Convert(ULONGLONG& value) const;
    BOOLEAN Convert(LONG& value) const;
    BOOLEAN Convert(ULONG& value) const;
    BOOLEAN Convert(GUID& value) const;
    BOOLEAN Convert(KDateTime& value) const;
    BOOLEAN Convert(KDuration& value) const;
    BOOLEAN Convert(KAllocator& allocator, KUri::SPtr& uri) const;
    BOOLEAN Convert(KAllocator& allocator, KBuffer::SPtr& buffer, BOOLEAN includeNull = TRUE) const;

    operator BOOLEAN() const { return Get<BOOLEAN>(); }
    operator LONG() const { return Get<LONG>(); }
    operator ULONG() const { return Get<ULONG>(); }
    operator LONGLONG() const;
    operator ULONGLONG() const { return Get<ULONGLONG>(); }
    operator GUID() const { return Get<GUID>(); }
    operator GUID*() { return &std::get<GUID>(_value); }
    operator KMemRef() const { return Get<KMemRef>(); }
    operator PWSTR() const;
    operator LPCWSTR() const { return operator PWSTR(); }
    operator KUriView() const { return *Get<KUri::SPtr>(); }
    operator KStringView&() const;
    operator KString::SPtr() const { return Get<KString::SPtr>(); }
    operator KUri::SPtr() const { return Get<KUri::SPtr>(); }
    operator KBuffer::SPtr() const { return Get<KBuffer::SPtr>(); }
    operator Dom() const { return Get<Dom>(); }
    operator UNICODE_STRING() const;

private:
    template<class T> T const& Get() const
    {
        KFatal(std::holds_alternative<T>(_value));
        return std::get<T>(_value);
    }

    static KVariant Failure(NTSTATUS status)
    {
        KVariant result;
        result._value = Error{status};
        return result;
    }

    template<class T> BOOLEAN ConvertNumber(T& result) const;
};
