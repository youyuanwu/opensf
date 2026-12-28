// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <deque>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>
#include "serialization/inc/Serialization.h"
#include "Common/FabricSerializationMacros.h"

struct FabricSerializationHelper;

namespace Serialization
{
    // The stream overrides and primitive overloads require exact KTL type identities.
    using Status = NTSTATUS;
    using Char = CHAR;
    using UChar = UCHAR;
    using Int16 = SHORT;
    using UInt16 = USHORT;
    using Int32 = LONG;
    using UInt32 = ULONG;
    using Int64 = LONG64;
    using UInt64 = ULONG64;
}

namespace Common
{
    class DateTime;
    class ErrorCode;
    struct Guid;
    struct LargeInteger;
    class StopwatchTime;
    class TimeSpan;
}

// Field macros also expand in module consumers, where NT and KTL macros are not visible.
struct FabricSerializationStatus
{
    static constexpr NTSTATUS Success = STATUS_SUCCESS;
    static constexpr NTSTATUS ScopeEnd = K_STATUS_SCOPE_END;
    static constexpr NTSTATUS InsufficientResources = STATUS_INSUFFICIENT_RESOURCES;

    static constexpr bool IsError(NTSTATUS status) { return NT_ERROR(status); }
};

template <class T>
struct FabricSerializationTraits
{
    static const bool IsBlittable = false;
};

template <class T> struct FabricSerializableTraits
{
    static const bool IsSerializable = false;
};


template <bool B, class T>
struct EnumSerializer
{
    // Implementation is not needed since a bool is specialized for true and false
};

// We will serialize enums as LONG64
template <class T>
struct EnumSerializer<true, T>
{
    static NTSTATUS Serialize(FabricSerializationHelper * helper, T & t)
    {
        return helper->Write(static_cast<LONG64>(t));
    }

    static NTSTATUS Deserialize(FabricSerializationHelper * helper, T & t)
    {
        LONG64 temp;

        NTSTATUS _status = helper->Read(temp);
        CheckReadFieldSuccess(_status);
        t = static_cast<T>(temp);

        return _status;
    }
};

// This specialization is for non-enums and the type must have a definition for serializing
template <class T>
struct EnumSerializer<false, T>
{
    static NTSTATUS Serialize(FabricSerializationHelper * helper, T & t)
    {
        static_assert(FabricSerializableTraits<T>::IsSerializable, "Type T must declare a primitive to be serialized as");

        return FabricSerializableTraits<T>::FabricSerialize(helper, t);
    }

    static NTSTATUS Deserialize(FabricSerializationHelper * helper, T & t)
    {
        static_assert(FabricSerializableTraits<T>::IsSerializable, "Type T must declare a primitive to be serialized as");

        return FabricSerializableTraits<T>::FabricDeserialize(helper, t);

    }
};


template <class T>
struct ArrayUtility
{
    static NTSTATUS WriteArray(__in Serialization::IFabricSerializableStream * stream, __in T * data, __in ULONG count)
    {
        static_assert(FabricSerializationTraits<T>::IsBlittable, "This type T is not supported in a KArray/std::vector, consider using a DEFINE_USER_ARRAY_UTILITY or DEFINE_AS_BLITTABLE macro.");

        return stream->WriteUCharArray(reinterpret_cast<UCHAR*>(data), static_cast<ULONG>(count * sizeof(T)));
    }

    static NTSTATUS ReadArray(__in Serialization::IFabricSerializableStream * stream, __out T * data, __inout ULONG & count)
    {
        static_assert(FabricSerializationTraits<T>::IsBlittable, "This type T is not supported in a KArray/std::vector, consider using a DEFINE_USER_ARRAY_UTILITY or DEFINE_AS_BLITTABLE macro.");

        NTSTATUS _status;
        ULONG byteCount = static_cast<ULONG>(count * sizeof(T));

        if (byteCount == 0)
        {
            _status = stream->ReadUCharArray(nullptr, byteCount);

            count = byteCount / static_cast<ULONG>(sizeof(T));

            return _status;
        }

        _status = stream->ReadUCharArray(reinterpret_cast<UCHAR*>(data), byteCount);

        count = byteCount / static_cast<ULONG>(sizeof(T));

        return _status;
    }
};

#define DEFINE_ARRAY_UTILITY(TYPE, FUNCTIONNAME)                                                                \
template <> struct ArrayUtility<TYPE>                                                                           \
{                                                                                                               \
    static NTSTATUS WriteArray(__in Serialization::IFabricSerializableStream * stream, __in TYPE * data, __in ULONG count)     \
    {                                                                                                           \
        return stream->Write##FUNCTIONNAME##Array(data, count);                                                 \
    }                                                                                                           \
                                                                                                                \
    static NTSTATUS ReadArray(__in Serialization::IFabricSerializableStream * stream, __out TYPE * data, __inout ULONG & count)\
    {                                                                                                           \
        return stream->Read##FUNCTIONNAME##Array(data, count);                                                  \
    }                                                                                                           \
};                                                                                                              \

DEFINE_ARRAY_UTILITY(bool, Bool);
DEFINE_ARRAY_UTILITY(CHAR, Char);
DEFINE_ARRAY_UTILITY(UCHAR, UChar);
DEFINE_ARRAY_UTILITY(SHORT, Short);
DEFINE_ARRAY_UTILITY(USHORT, UShort);
DEFINE_ARRAY_UTILITY(LONG, Int32);
DEFINE_ARRAY_UTILITY(ULONG, UInt32);
DEFINE_ARRAY_UTILITY(LONG64, Int64);
DEFINE_ARRAY_UTILITY(ULONG64, UInt64);
DEFINE_ARRAY_UTILITY(GUID, Guid);
DEFINE_ARRAY_UTILITY(DOUBLE, Double);

template <class T>
Serialization::IFabricSerializable * DefaultActivator(Serialization::FabricTypeInformation)
{
    return new T();
}

#define DEFINE_WRITE_READ(TYPE, FUNCTIONTYPE, FUNCTIONNAME)                                 \
    NTSTATUS Write(TYPE field) { return this->stream_->Write##FUNCTIONNAME  (field); }      \
                                                                                            \
    NTSTATUS Read(TYPE & field)                                                             \
    {                                                                                       \
        FUNCTIONTYPE temp;                                                                  \
                                                                                            \
        NTSTATUS _status =  this->stream_->Read##FUNCTIONNAME  (temp);                      \
        CheckReadFieldSuccess(_status);                                                     \
        field = temp;                                                                       \
                                                                                            \
        return _status;                                                                     \
    }                                                                                       \

struct FabricSerializationHelper
{
    FabricSerializationHelper(FabricSerializationHelper const &);
    FabricSerializationHelper & operator=(FabricSerializationHelper const &);

public:
    FabricSerializationHelper(Serialization::IFabricSerializableStream * stream)
        : stream_(stream)
    {
    }

    NTSTATUS Write(Common::DateTime & value);
    NTSTATUS Read(Common::DateTime & value);
    NTSTATUS Write(Common::ErrorCode & value);
    NTSTATUS Read(Common::ErrorCode & value);
    NTSTATUS Write(Common::Guid & value);
    NTSTATUS Read(Common::Guid & value);
    NTSTATUS Write(Common::LargeInteger & value);
    NTSTATUS Read(Common::LargeInteger & value);
    NTSTATUS Write(Common::StopwatchTime & value);
    NTSTATUS Read(Common::StopwatchTime & value);
    NTSTATUS Write(Common::TimeSpan & value);
    NTSTATUS Read(Common::TimeSpan & value);

    NTSTATUS Write(Serialization::IFabricSerializable * object)
    {
        return this->stream_->WritePointer(object);
    }

    NTSTATUS Read(__out Serialization::IFabricSerializable ** object, __in  Serialization::FabricActivatorFunction activator)
    {
        return this->stream_->ReadPointer(object, activator);
    }

    template <class T>
    NTSTATUS Write(std::deque<T> & field)
    {
        std::vector<T> items;

        for(T item : field)
        {
            items.push_back(item);
        }

        return this->Write(items);
    }

    template <class T>
    NTSTATUS Read(std::deque<T> & field)
    {
        std::vector<T> items;

        NTSTATUS _status = this->Read(items);

        CheckReadFieldSuccess(_status);

        field.clear();

        for(T item : items)
        {
            field.push_back(item);
        }

        return _status;
    }    
    
    template <class TKey, class TValue>
    NTSTATUS Write(std::map<TKey, TValue> & field)
    {
        std::vector<ArrayPair<TKey, TValue>> items;

        for(auto &item : field)
        {
            ArrayPair<TKey, TValue> arrayPair;

            arrayPair.key = item.first;
            arrayPair.value = item.second;

            items.push_back(arrayPair);
        }

        return this->Write(items);
    }

    template <class TKey, class TValue>
    NTSTATUS Read(std::map<TKey, TValue> & field)
    {
        std::vector<ArrayPair<TKey, TValue>> items;

        NTSTATUS _status = this->Read(items);

        CheckReadFieldSuccess(_status);

        field.clear();

        for(auto & arrayPair : items)
        {
            std::pair<TKey, TValue> item;

            item.first = arrayPair.key;
            item.second = arrayPair.value;

            field.insert(item);
        }

        return _status;
    }

    template <class TKey, class TValue>
    NTSTATUS Write(KHashTable<TKey, TValue> & field)
    {
        field.Reset();

        std::vector<ArrayPair<TKey, TValue>> items;

        NTSTATUS _status = STATUS_SUCCESS;
        
        do
        {
            ArrayPair<TKey, TValue> arrayPair;

            _status = field.Next(arrayPair.key, arrayPair.value);

            if (NT_SUCCESS(_status))
            {
                items.push_back(arrayPair);
            }

        } while (NT_SUCCESS(_status));

        return this->Write(items);
    }

    template <class TKey, class TValue>
    NTSTATUS Read(KHashTable<TKey, TValue> & field)
    {
        std::vector<ArrayPair<TKey, TValue>> items;

        NTSTATUS _status = this->Read(items);

        CheckReadFieldSuccess(_status);

        field.Clear();

        for (ArrayPair<TKey, TValue> const & arrayPair : items)
        {
            _status = field.Put((TKey&)arrayPair.key, (TValue&)arrayPair.value, TRUE);

            CheckReadFieldSuccess(_status);
        }

        return _status;
    }

    template <class TElem>
    NTSTATUS Write(std::set<TElem> & field)
    {
        std::vector<TElem> items;

        for (TElem const & item : field)
        {
            items.push_back(item);
        }

        return this->Write(items);
    }

    template <class TElem>
    NTSTATUS Read(std::set<TElem> & field)
    {
        std::vector<TElem> items;

        NTSTATUS _status = this->Read(items);

        CheckReadFieldSuccess(_status);

        field.clear();

        for (TElem const & item : items)
        {
            field.insert(item);
        }

        return _status;
    }

	template <class TElem>
	NTSTATUS Write(std::unordered_set<TElem> & field)
	{
		std::vector<TElem> items;

		for (TElem const & item : field)
		{
			items.push_back(item);
		}

		return this->Write(items);
	}

	template <class TElem>
	NTSTATUS Read(std::unordered_set<TElem> & field)
	{
		std::vector<TElem> items;

		NTSTATUS _status = this->Read(items);

		CheckReadFieldSuccess(_status);

		field.clear();

		for (TElem const & item : items)
		{
			field.insert(item);
		}

		return _status;
	}

    template <class T>
    NTSTATUS Write(std::unique_ptr<T> & object)
    {
        return this->stream_->WritePointer(object.get());
    }

    template <class T>
    NTSTATUS Read(std::unique_ptr<T> & object, __in  Serialization::FabricActivatorFunction activator = nullptr)
    {
        Serialization::IFabricSerializable * pointer = nullptr;

        if (activator == nullptr)
        {
            __if_exists(T::FabricSerializerActivator)
            {
                activator = T::FabricSerializerActivator;
            }
            __if_not_exists(T::FabricSerializerActivator)
            {
                activator = DefaultActivator<T>;
            }
        }

        NTSTATUS _status = this->stream_->ReadPointer(&pointer, activator);

        CheckReadFieldSuccess(_status);

        object = std::unique_ptr<T>(static_cast<T*>(pointer));

        return _status;
    }

    template <class T>
    NTSTATUS Write(std::shared_ptr<T> & object)
    {
        __if_exists(T::GetTypeInformation)
        {
            return this->stream_->WritePointer(object.get());
        }
        __if_not_exists(T::GetTypeInformation)
        {
            std::shared_ptr<PointerWrapper<T>> wrapper;
            if (object) 
            { 
                wrapper = std::make_shared<PointerWrapper<T>>(*object); 
            }

            return this->stream_->WritePointer(wrapper.get());
        }
    }

//shared_ptr<bool> is needed for nullable bool
#if defined(PLATFORM_UNIX)
    template <>
    NTSTATUS Write(std::shared_ptr<bool> & object)
    {
        std::shared_ptr<PointerWrapper<bool>> wrapper;
        if (object)
        {
            wrapper = std::make_shared<PointerWrapper<bool>>(*object);
        }

        return this->stream_->WritePointer(wrapper.get());
    }
#endif

    template <class T>
    NTSTATUS Read(std::shared_ptr<T> & object, __in  Serialization::FabricActivatorFunction activator = nullptr)
    {
        Serialization::IFabricSerializable * pointer = nullptr;
        NTSTATUS _status = STATUS_SUCCESS;

        __if_exists(T::GetTypeInformation)
        {
            if (activator == nullptr)
            {
                __if_exists(T::FabricSerializerActivator)
                {
                    activator = T::FabricSerializerActivator;
                }
                __if_not_exists(T::FabricSerializerActivator)
                {
                    activator = DefaultActivator<T>;
                }
            }

            _status = this->stream_->ReadPointer(&pointer, activator);
            
            if (NT_SUCCESS(_status))
            {
                object = std::shared_ptr<T>(static_cast<T*>(pointer));
            }
        }
        __if_not_exists(T::GetTypeInformation)
        {
            if (activator == nullptr)
            {
                activator = DefaultActivator<PointerWrapper<T>>;
            }

            _status = this->stream_->ReadPointer(&pointer, activator);

            if (NT_SUCCESS(_status))
            {
                if (pointer != nullptr)
                {
                    object = std::make_shared<T>(static_cast<PointerWrapper<T>*>(pointer)->GetValue());
                }
                else
                {
                    object = std::shared_ptr<T>();
                }
            }
        }

        return _status;
    }
#if defined(PLATFORM_UNIX)
    template <>
    NTSTATUS Read<bool>(std::shared_ptr<bool> & object, __in  Serialization::FabricActivatorFunction activator)
    {
        Serialization::IFabricSerializable * pointer = nullptr;
        NTSTATUS _status;
        if (activator == nullptr)
        {
            activator = DefaultActivator < PointerWrapper<bool> >;
        }
        _status = this->stream_->ReadPointer(&pointer, activator);
        if (NT_SUCCESS(_status))
        {
            if (pointer != nullptr)
            {
                object = std::make_shared<bool>(static_cast<PointerWrapper<bool>*>(pointer)->GetValue());
            }
            else
            {
                object = std::shared_ptr<bool>();
            }
        }
        return _status;
    }

    NTSTATUS Read(std::shared_ptr<bool> & object)
    {
        return Read(object, nullptr);
    }
#endif

    template <class T>
    NTSTATUS Write(std::vector<std::shared_ptr<T>> & field)
    {
        NTSTATUS _status = this->Write(static_cast<ULONG>(field.size()));

        if (NT_ERROR(_status))
        {
            return _status;
        }

        for (ULONG i = 0; i < field.size(); ++i)
        {
            _status = this->Write(field[i]);

            if (NT_ERROR(_status))
            {
                return _status;
            }
        }

        return _status;
    }

    template <class T>
    NTSTATUS Write(std::vector<std::unique_ptr<T>> & field)
    {
        NTSTATUS _status = this->Write(static_cast<ULONG>(field.size()));

        if (NT_ERROR(_status))
        {
            return _status;
        }

        for (ULONG i = 0; i < field.size(); ++i)
        {
            _status = this->Write(field[i]);

            if (NT_ERROR(_status))
            {
                return _status;
            }
        }

        return _status;
    }

    template <class T>
    NTSTATUS Read(std::vector<std::shared_ptr<T>> & field)
    {
        ULONG size = 0;

        NTSTATUS _status = this->Read(size);

        CheckReadFieldSuccess(_status);

        field.resize(size);

        for (ULONG i = 0; i < size; ++i)
        {
            _status = this->Read(field[i]);

            if (NT_ERROR(_status))
            {
                return _status;
            }
        }

        return _status;
    }

    template <class T>
    NTSTATUS Read(std::vector<std::unique_ptr<T>> & field)
    {
        ULONG size = 0;

        NTSTATUS _status = this->Read(size);

        CheckReadFieldSuccess(_status);

        field.resize(size);

        for (ULONG i = 0; i < size; ++i)
        {
            _status = this->Read(field[i]);

            if (NT_ERROR(_status))
            {
                return _status;
            }
        }

        return _status;
    }
    template<class T>
    NTSTATUS Write(T & object)
    {
        __if_exists(T::GetTypeInformation)
        {
            return this->stream_->WriteSerializable(&object);
        }
        __if_not_exists(T::GetTypeInformation)
        {
            __if_exists(T::FabricSerialize)
            {
                return object.FabricSerialize(this);
            }
            __if_not_exists(T::FabricSerialize)
            {
                // This object does not define serialization.  This specialization will serialize enums correctly with compression,
                // anything else must have a special serialize as type or be blittable
                return EnumSerializer<std::is_enum<T>::value, T>::Serialize(this, object);
            }
        }
    }

    template<class T>
    NTSTATUS Read(T & object)
    {
        __if_exists(T::GetTypeInformation)
        {
            return this->stream_->ReadSerializable(&object);
        }
        __if_not_exists(T::GetTypeInformation)
        {
            __if_exists(T::FabricDeserialize)
            {
                return object.FabricDeserialize(this);
            }
            __if_not_exists(T::FabricDeserialize)
            {
                return EnumSerializer<std::is_enum<T>::value, T>::Deserialize(this, object);
            }
        }
    }

    NTSTATUS Write(Serialization::IFabricSerializable & object)
    {
        return this->stream_->WriteSerializable(&object);
    }

    NTSTATUS Read(Serialization::IFabricSerializable & object)
    {
        return this->stream_->ReadSerializable(&object);
    }

    NTSTATUS Write(std::vector<std::wstring> & field)
    {
        NTSTATUS _status = this->Write(static_cast<ULONG>(field.size()));

        if (NT_ERROR(_status))
        {
            return _status;
        }

        for (ULONG i = 0; i < field.size(); ++i)
        {
            _status = this->Write(field[i]);

            if (NT_ERROR(_status))
            {
                return _status;
            }
        }

        return _status;
    }

    NTSTATUS Read(std::vector<std::wstring> & field)
    {
        ULONG size = 0;

        NTSTATUS _status = this->Read(size);

        CheckReadFieldSuccess(_status);

        field.resize(size);

        for (ULONG i = 0; i < size; ++i)
        {
            _status = this->Read(field[i]);

            if (NT_ERROR(_status))
            {
                return _status;
            }
        }

        return _status;
    }


    NTSTATUS Write(std::wstring & field)
    {
        return this->stream_->WriteString(const_cast<wchar_t*>(field.c_str()), static_cast<ULONG>(field.size()));
    }

    NTSTATUS Read(std::wstring & field)
    {
        ULONG size = 0;

        NTSTATUS _status = this->stream_->ReadString(nullptr, size);

        if (K_STATUS_BUFFER_TOO_SMALL == _status)
        {
            field.resize(size);
        }
        else if (NT_SUCCESS(_status) && K_STATUS_SCOPE_END != _status)
        {
            field = L"";
            return STATUS_SUCCESS;
        }
        else
        {
            return _status;
        }

        return this->stream_->ReadString(const_cast<wchar_t*>(field.c_str()), size);
    }

    NTSTATUS WriteByteArray(void * field, ULONG size)
    {
        return this->stream_->WriteUCharArray(static_cast<UCHAR*>(field), size);
    }

    NTSTATUS ReadByteArray(void * field, ULONG size)
    {
        NTSTATUS _status = this->stream_->ReadUCharArray(static_cast<UCHAR*>(field), size);

        if (K_STATUS_BUFFER_TOO_SMALL == _status)
        {
            return K_STATUS_INVALID_STREAM_FORMAT;
        }

        return _status;
    }

    NTSTATUS Write(std::vector<byte> & field)
    {
        return this->stream_->WriteUCharArray(const_cast<UCHAR*>(field.data()), static_cast<ULONG>(field.size()));
    }

    NTSTATUS Read(std::vector<byte> & field)
    {
        ULONG size = 0;

        NTSTATUS _status = this->stream_->ReadUCharArray(nullptr, size);

        if (K_STATUS_BUFFER_TOO_SMALL == _status)
        {
            field.resize(size);
        }
        else if (NT_SUCCESS(_status) && K_STATUS_SCOPE_END != _status)
        {
            field.clear();
            return STATUS_SUCCESS;
        }
        else
        {
            return _status;
        }

        return this->stream_->ReadUCharArray(const_cast<UCHAR*>(field.data()), size);
    }

    template <class T>
    NTSTATUS Write(std::vector<T> & field)
    {
        ULONG size = static_cast<ULONG>(field.size());
        return ArrayUtility<T>::WriteArray(this->stream_, field.data(), size);
    }

    template <class T>
    NTSTATUS Read(std::vector<T> & field)
    {
        field.resize(field.capacity());
        ULONG size = static_cast<ULONG>(field.capacity());
        NTSTATUS _status = ArrayUtility<T>::ReadArray(this->stream_, field.data(), size);

        if (K_STATUS_BUFFER_TOO_SMALL == _status)
        {
            field.resize(size);
        }
        else if (NT_SUCCESS(_status) && K_STATUS_SCOPE_END != _status)
        {
            field.resize(size);

            return STATUS_SUCCESS;
        }
        else
        {
            return _status;
        }

        size = static_cast<ULONG>(field.size());

        _status = ArrayUtility<T>::ReadArray(this->stream_, field.data(), size);

        if (NT_ERROR(_status))
        {
            return _status;
        }

        return _status;
    }

    template <class T>
    NTSTATUS Write(KArray<T> & field)
    {
        ULONG size = field.Count();
        return ArrayUtility<T>::WriteArray(this->stream_, field.Data(), size);
    }

    template <class T>
    NTSTATUS Read(KArray<T> & field)
    {
        field.SetCount(field.Max());
        ULONG size = field.Count();
        NTSTATUS _status = ArrayUtility<T>::ReadArray(this->stream_, field.Data(), size);

        if (K_STATUS_BUFFER_TOO_SMALL == _status)
        {
            CheckStatus(field.Reserve(size));
            ASSERT_IFNOT(TRUE == field.SetCount(size), "Setting the size of the array to the reserved size failed");
        }
        else if (NT_SUCCESS(_status) && K_STATUS_SCOPE_END != _status)
        {
            ASSERT_IFNOT(TRUE == field.SetCount(size), "Reducing the size of the array failed.");

            return STATUS_SUCCESS;
        }
        else
        {
            return _status;
        }

        size = field.Count();

        _status = ArrayUtility<T>::ReadArray(this->stream_, field.Data(), size);

        if (NT_ERROR(_status))
        {
            return _status;
        }

        return _status;
    }

    NTSTATUS WriteStartType() { return this->stream_->WriteStartType(); };

    NTSTATUS WriteEndType(Serialization::FabricCompletionCallback callback = nullptr, VOID * state = nullptr) { return this->stream_->WriteEndType(callback, state); };

    NTSTATUS Write(bool field) { return this->stream_->WriteBool(field); };

    NTSTATUS Write(CHAR field) { return this->stream_->WriteChar(field); };

    NTSTATUS Write(UCHAR field) { return this->stream_->WriteUChar(field); };

    NTSTATUS Write(SHORT field) { return this->stream_->WriteShort(field); };

    NTSTATUS Write(USHORT field) { return this->stream_->WriteUShort(field); };

    NTSTATUS Write(LONG field) { return this->stream_->WriteInt32(field); };

    NTSTATUS Write(ULONG field) { return this->stream_->WriteUInt32(field); };

    NTSTATUS Write(LONG64 field) { return this->stream_->WriteInt64(field); };

    NTSTATUS Write(ULONG64 field) { return this->stream_->WriteUInt64(field); };

    NTSTATUS Write(GUID field) { return this->stream_->WriteGuid(field); };

    NTSTATUS Write(DOUBLE field) { return this->stream_->WriteDouble(field); };

    NTSTATUS ReadStartType() { return this->stream_->ReadStartType(); };

    NTSTATUS ReadEndType() { return this->stream_->ReadEndType(); };

    NTSTATUS Read(bool & field) { return this->stream_->ReadBool(field); };

    NTSTATUS Read(CHAR & field) { return this->stream_->ReadChar(field); };

    NTSTATUS Read(UCHAR & field) { return this->stream_->ReadUChar(field); };

    NTSTATUS Read(SHORT & field) { return this->stream_->ReadShort(field); };

    NTSTATUS Read(USHORT & field) { return this->stream_->ReadUShort(field); };

    NTSTATUS Read(LONG & field) { return this->stream_->ReadInt32(field); };

    NTSTATUS Read(ULONG & field) { return this->stream_->ReadUInt32(field); };

    NTSTATUS Read(LONG64 & field) { return this->stream_->ReadInt64(field); };

    NTSTATUS Read(ULONG64 & field) { return this->stream_->ReadUInt64(field); };

    NTSTATUS Read(GUID & field) { return this->stream_->ReadGuid(field); };

    NTSTATUS Read(DOUBLE & field) { return this->stream_->ReadDouble(field); };

    // Other typedefs for things defined in Types.h
#if !defined(PLATFORM_UNIX)
    DEFINE_WRITE_READ(int, LONG, Int32);
    DEFINE_WRITE_READ(uint, ULONG, UInt32);
#endif

private:

    // For supporting serialization of types that are not IFabricSerializable
    //
    template <typename T>
    class PointerWrapper : public Serialization::FabricSerializable
    {
    public:
        PointerWrapper() : field_() { }
        explicit PointerWrapper(T const & value) : field_(value) { }

        T GetValue() const { return field_; }

        FABRIC_FIELDS_01(field_);

    private:
        T field_;
    };

private:

    Serialization::IFabricSerializableStream * stream_;
};

// Moving ArrayPair down here for using the constructor
template <class TKey, class TValue>
struct ArrayPair : public Serialization::FabricSerializable
{
    TKey key;
    TValue value;

    FABRIC_FIELDS_02(key, value);
};

#if defined(PLATFORM_UNIX)
// ArrayPair::IsBlittable is false in clang compilation.
template <class TKey, class TValue>
struct FabricSerializationTraits<ArrayPair<TKey, TValue> >
{
    static const bool IsBlittable = true;
};
#endif

// Without this macro, the comma has issues in the template
#define DEFINE_ARRAY_PAIR(TKey, TValue)  ArrayPair<TKey, TValue>
#define DEFINE_USER_MAP_UTILITY(TKey, TValue)   DEFINE_USER_ARRAY_UTILITY(DEFINE_ARRAY_PAIR(TKey, TValue));

DEFINE_USER_MAP_UTILITY(std::wstring, std::wstring);

