// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <string>
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Win32Types.h"

namespace Common
{
    template<typename T> struct EnumJsonSerializer;
    class JsonReaderVisitor;
    class JsonWriterVisitor;

    enum JsonSerializerFlags
    {
        Default = 0,
        DateTimeInIsoFormat = 1 << 1,
        EnumInStringFormat = 1 << 2
    };

    class IFabricJsonSerializable
    {
    public:
        virtual ~IFabricJsonSerializable() {};
        virtual Common::SfResult FromJson(JsonReaderVisitor &reader, bool newObject = true, bool conditional = true) = 0;
        virtual Common::SfResult ToJson(JsonWriterVisitor &writer, bool newObject = true, bool conditional = true) = 0;
    };

    // A const array of these is created for each enum. A sentinel value is used for the end.
    // The old way used two maps, which is really way overkill for a small number of items.
    // Instead, we just build an array of these and search. Looking up a value is ~ an order of
    // magnitude faster than a map. Looking up by string is ~20% faster than using a map.
    // A large number of entries is needed before an associative lookup is worthwhile.
    template <typename Enum>
    struct StringEnumPair
    {
        wchar_t const* string;
        Enum value;
    };

    template <typename Enum>
    inline Common::ErrorCode EnumToWStringHelper(Enum val, /* [out] */ std::wstring &strVal, const StringEnumPair<Enum>* pairs)
    {
        for ( ;pairs->string != nullptr; ++pairs)
        {
            if (pairs->value == val)
            {
                strVal = pairs->string;
                return Common::ErrorCodeValue::Success;
            }
        }
        return Common::ErrorCodeValue::InvalidArgument;
    }

    template <typename Enum>
    inline Common::ErrorCode WStringToEnumHelper(std::wstring const &strVal, /* [out] */ Enum &val, const StringEnumPair<Enum>* pairs)
    {
        for ( ;pairs->string != nullptr; ++pairs)
        {
            if (wcscmp(pairs->string, strVal.c_str()) == 0)
            {
                val = pairs->value;
                return Common::ErrorCodeValue::Success;
            }
        }
        return Common::ErrorCodeValue::InvalidArgument;
    }

    //
    // We have 2 types of enums definitions in our native product code.
    // 1. Defined in our IDL files
    // 2. Defined in our header files corresponding to our cpp files - typically inside a separate namespace.
    // Both of them are handled separately and the type inference logic below is for distinguishing that.
    //
    template <bool B, class T>
    struct IdlOrServiceModelEnum
    {   
        // Implementation is not needed since a bool is specialized for true and false
    };

    template <class T>
    struct IdlOrServiceModelEnum<true, T>
    {
        static ErrorCode WStringToEnum(std::wstring const &enumString, /* [out] */ T &enumVal)
        {
            return WStringToEnumHelper(enumString, enumVal, Common::EnumJsonSerializer<T>::Get());
        }

        static ErrorCode EnumToWString(T &enumVal, /* [out] */ std::wstring &enumString)
        {
            return EnumToWStringHelper(enumVal, enumString, Common::EnumJsonSerializer<T>::Get());
        }
    };

    // This specialization is for non-enums and the type must have a setter
    template <class T>
    struct IdlOrServiceModelEnum<false, T>
    {
        static ErrorCode WStringToEnum(std::wstring const &enumString, /* [out] */ T &enumVal)
        {
            return EnumFromString(enumString, enumVal);
        }

        static ErrorCode EnumToWString(T &enumVal, /* [out] */ std::wstring &enumString)
        {
            return EnumToString(enumVal, enumString);
        }
    };

    // Enum Helpers
    template<typename T>
    inline ErrorCode EnumToWString(T &enumVal, /* [out] */ std::wstring &enumString)
    {
        const bool isIdlEnum = EnumJsonSerializer<T>::Marker;

        return IdlOrServiceModelEnum<isIdlEnum, T>::EnumToWString(enumVal, enumString);
    }

    template<typename T>
    inline ErrorCode WStringToEnum(std::wstring const &enumString, /* [out] */ T &enumVal)
    {
        const bool isIdlEnum = EnumJsonSerializer<T>::Marker;

        return IdlOrServiceModelEnum<isIdlEnum, T>::WStringToEnum(enumString, enumVal);
    }
}

#include "Common/SerializableMacros.h"
