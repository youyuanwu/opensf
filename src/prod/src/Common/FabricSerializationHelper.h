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
#include "Common/Win32Types.h"

struct FabricSerializationHelper;
template <class TKey, class TValue> struct ArrayPair;

namespace Serialization
{
    // The stream overrides and primitive overloads require exact KTL type identities.
    using Status = Common::SfStatus;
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
    static constexpr Common::SfStatus Success = STATUS_SUCCESS;
    static constexpr Common::SfStatus ScopeEnd = K_STATUS_SCOPE_END;
    static constexpr Common::SfStatus InsufficientResources = STATUS_INSUFFICIENT_RESOURCES;

    static constexpr bool IsError(Common::SfStatus status) { return ktl::status::is_error(status); }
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
    static Common::SfStatus Serialize(FabricSerializationHelper * helper, T & t);
    static Common::SfStatus Deserialize(FabricSerializationHelper * helper, T & t);
};

// This specialization is for non-enums and the type must have a definition for serializing
template <class T>
struct EnumSerializer<false, T>
{
    static Common::SfStatus Serialize(FabricSerializationHelper * helper, T & t)
    {
        static_assert(FabricSerializableTraits<T>::IsSerializable, "Type T must declare a primitive to be serialized as");

        return FabricSerializableTraits<T>::FabricSerialize(helper, t);
    }

    static Common::SfStatus Deserialize(FabricSerializationHelper * helper, T & t)
    {
        static_assert(FabricSerializableTraits<T>::IsSerializable, "Type T must declare a primitive to be serialized as");

        return FabricSerializableTraits<T>::FabricDeserialize(helper, t);

    }
};


template <class T>
struct ArrayUtility
{
    static Common::SfStatus WriteArray(Serialization::IFabricSerializableStream * stream, T * data, ULONG count)
    {
        static_assert(FabricSerializationTraits<T>::IsBlittable, "This type T is not supported in a KArray/std::vector, consider using a DEFINE_USER_ARRAY_UTILITY or DEFINE_AS_BLITTABLE macro.");

        return stream->WriteUCharArray(reinterpret_cast<UCHAR*>(data), static_cast<ULONG>(count * sizeof(T)));
    }

    static Common::SfStatus ReadArray(Serialization::IFabricSerializableStream * stream, T * data, ULONG & count)
    {
        static_assert(FabricSerializationTraits<T>::IsBlittable, "This type T is not supported in a KArray/std::vector, consider using a DEFINE_USER_ARRAY_UTILITY or DEFINE_AS_BLITTABLE macro.");

        Common::SfStatus _status;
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
    static Common::SfStatus WriteArray(Serialization::IFabricSerializableStream * stream, TYPE * data, ULONG count)     \
    {                                                                                                           \
        return stream->Write##FUNCTIONNAME##Array(data, count);                                                 \
    }                                                                                                           \
                                                                                                                \
    static Common::SfStatus ReadArray(Serialization::IFabricSerializableStream * stream, TYPE * data, ULONG & count)\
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
    Common::SfStatus Write(TYPE field) { return this->stream_->Write##FUNCTIONNAME  (field); }      \
                                                                                            \
    Common::SfStatus Read(TYPE & field)                                                             \
    {                                                                                       \
        FUNCTIONTYPE temp;                                                                  \
                                                                                            \
        Common::SfStatus _status =  this->stream_->Read##FUNCTIONNAME  (temp);                      \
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

    Common::SfStatus Write(Common::DateTime & value);
    Common::SfStatus Read(Common::DateTime & value);
    Common::SfStatus Write(Common::ErrorCode & value);
    Common::SfStatus Read(Common::ErrorCode & value);
    Common::SfStatus Write(Common::Guid & value);
    Common::SfStatus Read(Common::Guid & value);
    Common::SfStatus Write(Common::LargeInteger & value);
    Common::SfStatus Read(Common::LargeInteger & value);
    Common::SfStatus Write(Common::StopwatchTime & value);
    Common::SfStatus Read(Common::StopwatchTime & value);
    Common::SfStatus Write(Common::TimeSpan & value);
    Common::SfStatus Read(Common::TimeSpan & value);

    Common::SfStatus Write(Serialization::IFabricSerializable * object)
    {
        return this->stream_->WritePointer(object);
    }

    Common::SfStatus Read(Serialization::IFabricSerializable ** object,  Serialization::FabricActivatorFunction activator)
    {
        return this->stream_->ReadPointer(object, activator);
    }

    template <class T>
    Common::SfStatus Write(std::deque<T> & field)
    {
        std::vector<T> items;

        for(T item : field)
        {
            items.push_back(item);
        }

        return this->Write(items);
    }

    template <class T>
    Common::SfStatus Read(std::deque<T> & field)
    {
        std::vector<T> items;

        Common::SfStatus _status = this->Read(items);

        CheckReadFieldSuccess(_status);

        field.clear();

        for(T item : items)
        {
            field.push_back(item);
        }

        return _status;
    }    
    
    template <class TKey, class TValue>
    Common::SfStatus Write(std::map<TKey, TValue> & field)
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
    Common::SfStatus Read(std::map<TKey, TValue> & field)
    {
        std::vector<ArrayPair<TKey, TValue>> items;

        Common::SfStatus _status = this->Read(items);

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
    Common::SfStatus Write(KHashTable<TKey, TValue> & field)
    {
        field.Reset();

        std::vector<ArrayPair<TKey, TValue>> items;

        Common::SfStatus _status = STATUS_SUCCESS;
        
        do
        {
            ArrayPair<TKey, TValue> arrayPair;

            _status = field.Next(arrayPair.key, arrayPair.value);

            if (ktl::status::succeeded(_status))
            {
                items.push_back(arrayPair);
            }

        } while (ktl::status::succeeded(_status));

        return this->Write(items);
    }

    template <class TKey, class TValue>
    Common::SfStatus Read(KHashTable<TKey, TValue> & field)
    {
        std::vector<ArrayPair<TKey, TValue>> items;

        Common::SfStatus _status = this->Read(items);

        CheckReadFieldSuccess(_status);

        field.Clear();

        for (ArrayPair<TKey, TValue> const & arrayPair : items)
        {
            _status = field.Put((TKey&)arrayPair.key, (TValue&)arrayPair.value, true);

            CheckReadFieldSuccess(_status);
        }

        return _status;
    }

    template <class TElem>
    Common::SfStatus Write(std::set<TElem> & field)
    {
        std::vector<TElem> items;

        for (TElem const & item : field)
        {
            items.push_back(item);
        }

        return this->Write(items);
    }

    template <class TElem>
    Common::SfStatus Read(std::set<TElem> & field)
    {
        std::vector<TElem> items;

        Common::SfStatus _status = this->Read(items);

        CheckReadFieldSuccess(_status);

        field.clear();

        for (TElem const & item : items)
        {
            field.insert(item);
        }

        return _status;
    }

	template <class TElem>
	Common::SfStatus Write(std::unordered_set<TElem> & field)
	{
		std::vector<TElem> items;

		for (TElem const & item : field)
		{
			items.push_back(item);
		}

		return this->Write(items);
	}

	template <class TElem>
	Common::SfStatus Read(std::unordered_set<TElem> & field)
	{
		std::vector<TElem> items;

		Common::SfStatus _status = this->Read(items);

		CheckReadFieldSuccess(_status);

		field.clear();

		for (TElem const & item : items)
		{
			field.insert(item);
		}

		return _status;
	}

    template <class T>
    Common::SfStatus Write(std::unique_ptr<T> & object)
    {
        return this->stream_->WritePointer(object.get());
    }

    template <class T>
    Common::SfStatus Read(std::unique_ptr<T> & object,  Serialization::FabricActivatorFunction activator = nullptr)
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

        Common::SfStatus _status = this->stream_->ReadPointer(&pointer, activator);

        CheckReadFieldSuccess(_status);

        object = std::unique_ptr<T>(static_cast<T*>(pointer));

        return _status;
    }

    template <class T>
    Common::SfStatus Write(std::shared_ptr<T> & object)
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
    Common::SfStatus Write(std::shared_ptr<bool> & object)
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
    Common::SfStatus Read(std::shared_ptr<T> & object,  Serialization::FabricActivatorFunction activator = nullptr)
    {
        Serialization::IFabricSerializable * pointer = nullptr;
        Common::SfStatus _status = STATUS_SUCCESS;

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
            
            if (ktl::status::succeeded(_status))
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

            if (ktl::status::succeeded(_status))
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
    Common::SfStatus Read<bool>(std::shared_ptr<bool> & object,  Serialization::FabricActivatorFunction activator)
    {
        Serialization::IFabricSerializable * pointer = nullptr;
        Common::SfStatus _status;
        if (activator == nullptr)
        {
            activator = DefaultActivator < PointerWrapper<bool> >;
        }
        _status = this->stream_->ReadPointer(&pointer, activator);
        if (ktl::status::succeeded(_status))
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

    Common::SfStatus Read(std::shared_ptr<bool> & object)
    {
        return Read(object, nullptr);
    }
#endif

    template <class T>
    Common::SfStatus Write(std::vector<std::shared_ptr<T>> & field)
    {
        Common::SfStatus _status = this->Write(static_cast<ULONG>(field.size()));

        if (ktl::status::is_error(_status))
        {
            return _status;
        }

        for (ULONG i = 0; i < field.size(); ++i)
        {
            _status = this->Write(field[i]);

            if (ktl::status::is_error(_status))
            {
                return _status;
            }
        }

        return _status;
    }

    template <class T>
    Common::SfStatus Write(std::vector<std::unique_ptr<T>> & field)
    {
        Common::SfStatus _status = this->Write(static_cast<ULONG>(field.size()));

        if (ktl::status::is_error(_status))
        {
            return _status;
        }

        for (ULONG i = 0; i < field.size(); ++i)
        {
            _status = this->Write(field[i]);

            if (ktl::status::is_error(_status))
            {
                return _status;
            }
        }

        return _status;
    }

    template <class T>
    Common::SfStatus Read(std::vector<std::shared_ptr<T>> & field)
    {
        ULONG size = 0;

        Common::SfStatus _status = this->Read(size);

        CheckReadFieldSuccess(_status);

        field.resize(size);

        for (ULONG i = 0; i < size; ++i)
        {
            _status = this->Read(field[i]);

            if (ktl::status::is_error(_status))
            {
                return _status;
            }
        }

        return _status;
    }

    template <class T>
    Common::SfStatus Read(std::vector<std::unique_ptr<T>> & field)
    {
        ULONG size = 0;

        Common::SfStatus _status = this->Read(size);

        CheckReadFieldSuccess(_status);

        field.resize(size);

        for (ULONG i = 0; i < size; ++i)
        {
            _status = this->Read(field[i]);

            if (ktl::status::is_error(_status))
            {
                return _status;
            }
        }

        return _status;
    }
    template<class T>
    Common::SfStatus Write(T & object)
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
    Common::SfStatus Read(T & object)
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

    Common::SfStatus Write(Serialization::IFabricSerializable & object)
    {
        return this->stream_->WriteSerializable(&object);
    }

    Common::SfStatus Read(Serialization::IFabricSerializable & object)
    {
        return this->stream_->ReadSerializable(&object);
    }

    Common::SfStatus Write(std::vector<std::wstring> & field)
    {
        Common::SfStatus _status = this->Write(static_cast<ULONG>(field.size()));

        if (ktl::status::is_error(_status))
        {
            return _status;
        }

        for (ULONG i = 0; i < field.size(); ++i)
        {
            _status = this->Write(field[i]);

            if (ktl::status::is_error(_status))
            {
                return _status;
            }
        }

        return _status;
    }

    Common::SfStatus Read(std::vector<std::wstring> & field)
    {
        ULONG size = 0;

        Common::SfStatus _status = this->Read(size);

        CheckReadFieldSuccess(_status);

        field.resize(size);

        for (ULONG i = 0; i < size; ++i)
        {
            _status = this->Read(field[i]);

            if (ktl::status::is_error(_status))
            {
                return _status;
            }
        }

        return _status;
    }


    Common::SfStatus Write(std::wstring & field)
    {
        return this->stream_->WriteString(const_cast<wchar_t*>(field.c_str()), static_cast<ULONG>(field.size()));
    }

    Common::SfStatus Read(std::wstring & field)
    {
        ULONG size = 0;

        Common::SfStatus _status = this->stream_->ReadString(nullptr, size);

        if (K_STATUS_BUFFER_TOO_SMALL == _status)
        {
            field.resize(size);
        }
        else if (ktl::status::succeeded(_status) && K_STATUS_SCOPE_END != _status)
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

    Common::SfStatus WriteByteArray(void * field, ULONG size)
    {
        return this->stream_->WriteUCharArray(static_cast<UCHAR*>(field), size);
    }

    Common::SfStatus ReadByteArray(void * field, ULONG size)
    {
        Common::SfStatus _status = this->stream_->ReadUCharArray(static_cast<UCHAR*>(field), size);

        if (K_STATUS_BUFFER_TOO_SMALL == _status)
        {
            return K_STATUS_INVALID_STREAM_FORMAT;
        }

        return _status;
    }

    Common::SfStatus Write(std::vector<byte> & field)
    {
        return this->stream_->WriteUCharArray(const_cast<UCHAR*>(field.data()), static_cast<ULONG>(field.size()));
    }

    Common::SfStatus Read(std::vector<byte> & field)
    {
        ULONG size = 0;

        Common::SfStatus _status = this->stream_->ReadUCharArray(nullptr, size);

        if (K_STATUS_BUFFER_TOO_SMALL == _status)
        {
            field.resize(size);
        }
        else if (ktl::status::succeeded(_status) && K_STATUS_SCOPE_END != _status)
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
    Common::SfStatus Write(std::vector<T> & field)
    {
        ULONG size = static_cast<ULONG>(field.size());
        return ArrayUtility<T>::WriteArray(this->stream_, field.data(), size);
    }

    template <class T>
    Common::SfStatus Read(std::vector<T> & field)
    {
        field.resize(field.capacity());
        ULONG size = static_cast<ULONG>(field.capacity());
        Common::SfStatus _status = ArrayUtility<T>::ReadArray(this->stream_, field.data(), size);

        if (K_STATUS_BUFFER_TOO_SMALL == _status)
        {
            field.resize(size);
        }
        else if (ktl::status::succeeded(_status) && K_STATUS_SCOPE_END != _status)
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

        if (ktl::status::is_error(_status))
        {
            return _status;
        }

        return _status;
    }

    template <class T>
    Common::SfStatus Write(KArray<T> & field)
    {
        ULONG size = field.Count();
        return ArrayUtility<T>::WriteArray(this->stream_, field.Data(), size);
    }

    template <class T>
    Common::SfStatus Read(KArray<T> & field)
    {
        field.SetCount(field.Max());
        ULONG size = field.Count();
        Common::SfStatus _status = ArrayUtility<T>::ReadArray(this->stream_, field.Data(), size);

        if (K_STATUS_BUFFER_TOO_SMALL == _status)
        {
            CheckStatus(field.Reserve(size));
            ASSERT_IFNOT(true == field.SetCount(size), "Setting the size of the array to the reserved size failed");
        }
        else if (ktl::status::succeeded(_status) && K_STATUS_SCOPE_END != _status)
        {
            ASSERT_IFNOT(true == field.SetCount(size), "Reducing the size of the array failed.");

            return STATUS_SUCCESS;
        }
        else
        {
            return _status;
        }

        size = field.Count();

        _status = ArrayUtility<T>::ReadArray(this->stream_, field.Data(), size);

        if (ktl::status::is_error(_status))
        {
            return _status;
        }

        return _status;
    }

    Common::SfStatus WriteStartType() { return this->stream_->WriteStartType(); };

    Common::SfStatus WriteEndType(Serialization::FabricCompletionCallback callback = nullptr, VOID * state = nullptr) { return this->stream_->WriteEndType(callback, state); };

    Common::SfStatus Write(bool field) { return this->stream_->WriteBool(field); };

    Common::SfStatus Write(CHAR field) { return this->stream_->WriteChar(field); };

    Common::SfStatus Write(UCHAR field) { return this->stream_->WriteUChar(field); };

    Common::SfStatus Write(SHORT field) { return this->stream_->WriteShort(field); };

    Common::SfStatus Write(USHORT field) { return this->stream_->WriteUShort(field); };

    Common::SfStatus Write(LONG field) { return this->stream_->WriteInt32(field); };

    Common::SfStatus Write(ULONG field) { return this->stream_->WriteUInt32(field); };

    Common::SfStatus Write(LONG64 field) { return this->stream_->WriteInt64(field); };

    Common::SfStatus Write(ULONG64 field) { return this->stream_->WriteUInt64(field); };

    Common::SfStatus Write(GUID field) { return this->stream_->WriteGuid(field); };

    Common::SfStatus Write(DOUBLE field) { return this->stream_->WriteDouble(field); };

    Common::SfStatus ReadStartType() { return this->stream_->ReadStartType(); };

    Common::SfStatus ReadEndType() { return this->stream_->ReadEndType(); };

    Common::SfStatus Read(bool & field) { return this->stream_->ReadBool(field); };

    Common::SfStatus Read(CHAR & field) { return this->stream_->ReadChar(field); };

    Common::SfStatus Read(UCHAR & field) { return this->stream_->ReadUChar(field); };

    Common::SfStatus Read(SHORT & field) { return this->stream_->ReadShort(field); };

    Common::SfStatus Read(USHORT & field) { return this->stream_->ReadUShort(field); };

    Common::SfStatus Read(LONG & field) { return this->stream_->ReadInt32(field); };

    Common::SfStatus Read(ULONG & field) { return this->stream_->ReadUInt32(field); };

    Common::SfStatus Read(LONG64 & field) { return this->stream_->ReadInt64(field); };

    Common::SfStatus Read(ULONG64 & field) { return this->stream_->ReadUInt64(field); };

    Common::SfStatus Read(GUID & field) { return this->stream_->ReadGuid(field); };

    Common::SfStatus Read(DOUBLE & field) { return this->stream_->ReadDouble(field); };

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

template <class T>
Common::SfStatus EnumSerializer<true, T>::Serialize(FabricSerializationHelper * helper, T & t)
{
    return helper->Write(static_cast<LONG64>(t));
}

template <class T>
Common::SfStatus EnumSerializer<true, T>::Deserialize(FabricSerializationHelper * helper, T & t)
{
    LONG64 temp;
    Common::SfStatus status = helper->Read(temp);
    CheckReadFieldSuccess(status);
    t = static_cast<T>(temp);
    return status;
}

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

DEFINE_USER_MAP_UTILITY(std::wstring, std::wstring);

