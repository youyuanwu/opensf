// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>
#include <stddef.h>
#include "Common/BoundedString.h"
#include "Common/ByteBuffer.h"
#include "Common/DateTime.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/FabricConfigVersion.h"
#include "Common/Guid.h"
#include "Common/JsonBackend.h"
#include "Common/LargeInteger.h"
#include "Common/ParameterValidator.h"
#include "Common/Serializable.h"
#include "Common/SizeEstimatorHelper.h"
#include "Common/StringLiteral.h"
#include "Common/StringUtility.h"
#include "Common/TimeSpan.h"
#include "Common/Uri.h"
#include "Common/Win32Types.h"
#include <utility>

//
// Specialcasing NodeId since vftable cannot be added to nodeid without breaking compat.
// TODO move nodeid to common.
//
#include "ServiceModel/federation/NodeId.h"

namespace Common
{
    //
    // This is the mapping between the primitive types of the REST gateway and the Json serialized type.
    // bool  - true/false
    // short - Json Number
    // std::int32_t - Json Number
    // byte[] - Array of Json Number
    // all other types - Json string.
    //
    class JsonWriterVisitor
    {
    public:
        JsonWriterVisitor(
            IJsonWriter* pWriter, 
            JsonSerializerFlags serializerFlags = JsonSerializerFlags::Default) 
            : m_pWriter(pWriter)
            , m_pSerializerFlags(serializerFlags)
        {}

        __declspec(property(get = get_Flags)) JsonSerializerFlags Flags;
        JsonSerializerFlags get_Flags() const { return m_pSerializerFlags; }

#define EVALUATE_CONDITION() if (condition == false) { return HResultValues::Success; }

#define WRITE_PROPERTY_NAME()                           \
    if (pszName != nullptr)                             \
        {                                               \
        SfResult hr = m_pWriter->PropertyName(pszName);  \
        if (hr < 0) { return hr; }                   \
        }                                               

#define WRITE_PROPERTY_VALUE(ValueType, Data)           \
    return m_pWriter->ValueType(Data)                   \

        SfResult Visit(wchar_t const * pszName, bool bValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(BoolValue, bValue);
        }

        SfResult Visit(wchar_t const * pszName, std::int64_t nValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()

            std::wstring strValue = StringUtility::ToWString<std::int64_t>(nValue);

            WRITE_PROPERTY_VALUE(StringValue, strValue.data());
        }

        SfResult Visit(wchar_t const * pszName, std::uint64_t nValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()

            std::wstring strValue = StringUtility::ToWString<std::uint64_t>(nValue);

            WRITE_PROPERTY_VALUE(StringValue, strValue.data());
        }

        SfResult Visit_Int64AsNum(wchar_t const * pszName, std::uint64_t nValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(UIntValue, nValue);
        }

        SfResult Visit_Int64AsNum(wchar_t const * pszName, std::int64_t nValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(IntValue, nValue);
        }

#if !defined(PLATFORM_UNIX)
        SfResult Visit(wchar_t const * pszName, Win32ULong nValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(IntValue, nValue);
        }

        SfResult Visit(wchar_t const * pszName, Win32Long nValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(IntValue, nValue);
        }
#endif

        SfResult Visit(wchar_t const * pszName, unsigned int nValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(IntValue, nValue);
        }

        SfResult Visit(wchar_t const * pszName, int nValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(IntValue, nValue);
        }

        SfResult Visit(wchar_t const * pszName, std::uint8_t value, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(IntValue, value);
        }
                
        SfResult Visit(wchar_t const * pszName, double value, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(NumberValue, value);
        }

        SfResult Visit(wchar_t const * pszName, wchar_t const *& strValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(StringValue, strValue);
        }

        SfResult Visit(wchar_t const * pszName, std::wstring& strValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(StringValue, strValue.data());
        }

        SfResult Visit(wchar_t const * pszName, wchar_t const * strValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(StringValue, strValue);
        }

        SfResult Visit(wchar_t const * pszName, Uri& uriValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(StringValue, uriValue.ToString().data());
        }

        SfResult Visit(wchar_t const * pszName, LargeInteger& value, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(StringValue, value.ToString().data());
        }

        SfResult Visit(wchar_t const * pszName, Guid& guidValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()
            WRITE_PROPERTY_VALUE(StringValue, guidValue.ToString().data());
        }
        
        SfResult Visit(wchar_t const * pszName, DateTime& dateTimeValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()

            std::wstring strValue;
            if (m_pSerializerFlags & JsonSerializerFlags::DateTimeInIsoFormat)
            {
                strValue = dateTimeValue.ToIsoString();
            }
            else
            {
                strValue = StringUtility::ToWString<std::int64_t>(dateTimeValue.get_Ticks());
            }

            WRITE_PROPERTY_VALUE(StringValue, strValue.data());
        }

        SfResult Visit(wchar_t const * pszName, TimeSpan& timeSpanValue, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()

            std::wstring strValue;
            if (m_pSerializerFlags & JsonSerializerFlags::DateTimeInIsoFormat)
            {
                strValue = timeSpanValue.ToIsoString();
            }
            else
            {
                strValue = StringUtility::ToWString<std::int64_t>(timeSpanValue.TotalMilliseconds());
            }

            WRITE_PROPERTY_VALUE(StringValue, strValue.data());
        }

        SfResult Visit(wchar_t const * pszName, Federation::NodeId &nodeId, bool condition = true)
        {           
            SfResult hr = StartObject(pszName, condition);
            if (hr < 0) return hr;

            hr = Visit(L"Id", const_cast<LargeInteger&>(nodeId.IdValue), condition);
            if (hr < 0) return hr;

            return EndObject(condition);
        }

        SfResult Visit(wchar_t const * pszName, Common::FabricConfigVersion &configVersion, bool condition = true)
        {           
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()

            std::wstring strValue = configVersion.ToString();

            WRITE_PROPERTY_VALUE(StringValue, strValue.data());
        }

        template<typename T>
        SfResult Visit(wchar_t const * pszName, std::vector<T> &objectArray, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()

            SfResult hr = m_pWriter->ArrayStart();
            if (hr < 0) { return hr; }

            for (size_t i = 0; i < objectArray.size(); i++)
            {
                __if_exists(IMPLEMENTS(T, IsSerializable))
                {
                    hr = objectArray[i].ToJson(*this, condition);
                    if (hr < 0) { return hr; }
                }
                __if_not_exists(IMPLEMENTS(T, IsSerializable))
                {
                    hr = Visit(nullptr, objectArray[i], condition);
                    if (hr < 0) { return hr; }
                }
            }

            return m_pWriter->ArrayEnd();
        }

        template<typename TKey, typename TValue>
        SfResult Visit(wchar_t const * pszName, std::map<TKey, TValue> &map, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()

            SfResult hr = m_pWriter->ArrayStart();
            if (hr < 0) { return hr; }

            for (typename std::map<TKey, TValue>::iterator item = map.begin(); item != map.end(); ++item)
            {
                hr = StartObject(nullptr, condition);
                if (hr < 0) { return hr; }

                TKey key = item->first;
                hr = Dispatch(*this, L"Key", key, condition);
                if (hr < 0) { return hr; }

                TValue value = item->second;
                hr = Dispatch(*this, L"Value", value, condition);
                if (hr < 0) { return hr; }

                hr = EndObject(condition);
                if (hr < 0) { return hr; }
            }

            return m_pWriter->ArrayEnd();
        }

        // Output SimpleMapType
        //
        // Some older classes are already writing map<wstring, V> members as non-simple maps, so do not
        // override Visit<wstring, TValue>. Make this opt-in via SERIALIZABLE_PROPERTY_SIMPLE_MAP for
        // new objects only.
        //
        template<typename TValue>
        SfResult VisitSimpleMap(wchar_t const * pszName, std::map<std::wstring, TValue> &map, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()

            auto hr = StartObject(nullptr, condition);
            if (hr < 0) { return hr; }

            for (auto & item : map)
            {
                auto const & key = item.first;
                hr = Dispatch(*this, WStringLiteral(key.c_str(), key.c_str()+key.size()), item.second, condition);
                if (hr < 0) { return hr; }
            }

            return EndObject(condition);
        }

        //
        // Byte array is serialized as array of Json numbers.
        //
        SfResult Visit(wchar_t const * pszName, std::vector<std::byte> &byteArray, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME()

            SfResult hr = m_pWriter->ArrayStart();
            if (hr < 0) { return hr; }

            for (size_t i = 0; i < byteArray.size(); i++)
            {
                std::int32_t value = std::to_integer<std::int32_t>(byteArray[i]);
                hr = Visit(nullptr, value, condition);
                if (hr < 0) { return hr; }
            }

            return m_pWriter->ArrayEnd();
        }

        template<typename T>
        SfResult Visit(wchar_t const * pszName, std::shared_ptr<T> &objectSPtr, bool condition = true)
        {
            EVALUATE_CONDITION()

            if (objectSPtr)
            {
                __if_exists(IMPLEMENTS(T, IsSerializable))
                {
                    return DispatchNamedObject(pszName, *objectSPtr);
                }
                __if_not_exists(IMPLEMENTS(T, IsSerializable))
                {
                    return Visit(pszName, *objectSPtr);
                }
            }

            return HResultValues::Success;
        }

#if defined(PLATFORM_UNIX)
#define EXPLICIT_INTRINSIC_VISIT(T) \
        template<>\
        SfResult Visit<T>(wchar_t const * pszName, std::shared_ptr<T> &objectSPtr, bool condition)\
        {\
            EVALUATE_CONDITION()\
            if (objectSPtr)\
            {\
                return Visit(pszName, *objectSPtr);\
            }\
            return HResultValues::Success;\
        }

        EXPLICIT_INTRINSIC_VISIT(std::int32_t)
        EXPLICIT_INTRINSIC_VISIT(bool)
#undef EXPLICIT_INTRINSIC_VISIT
#endif

        template<typename T>
        SfResult Visit(wchar_t const * pszName, std::unique_ptr<T> &objectSPtr, bool condition = true)
        {
            EVALUATE_CONDITION()

            if (objectSPtr)
            {
                __if_exists(IMPLEMENTS(T, IsSerializable))
                {
                    return DispatchNamedObject(pszName, *objectSPtr);
                }
                __if_not_exists(IMPLEMENTS(T, IsSerializable))
                {
                    return Visit(pszName, *objectSPtr);
                }
            }

            return HResultValues::Success;
        }

#if defined(PLATFORM_UNIX)
#define EXPLICIT_INTRINSIC_VISIT(T) \
    template<>\
    SfResult Visit<T>(wchar_t const * pszName, std::unique_ptr<T> &objectSPtr, bool condition)\
        {\
        EVALUATE_CONDITION()\
        if (objectSPtr)\
        {\
        return Visit(pszName, *objectSPtr); \
        }\
        return HResultValues::Success; \
        }

        EXPLICIT_INTRINSIC_VISIT(std::int32_t)
            EXPLICIT_INTRINSIC_VISIT(bool)
#undef EXPLICIT_INTRINSIC_VISIT
#endif

        SfResult StartObject(wchar_t const * pszName, bool condition = true)
        {
            EVALUATE_CONDITION()
            WRITE_PROPERTY_NAME();

            return m_pWriter->ObjectStart();
        }

        SfResult EndObject(bool condition = true)
        {
            EVALUATE_CONDITION()

            return m_pWriter->ObjectEnd();
        }

        template<typename T>
        SfResult DispatchNamedObject(wchar_t const * name, T const & value)
        {
            if (!name) return Dispatch(*this, WStringLiteral(), value);
            auto text = BoundedString(name, ParameterValidator::MaxStringSize);
            if (!text) return HResultValues::InvalidArgument;
            return Dispatch(*this, WStringLiteral(name, name + text->size()), value);
        }

        template<typename T>
        static SfResult Dispatch(JsonWriterVisitor& writer, Common::WStringLiteral pszName, T const &value, bool conditional = true)
        {
            __if_exists(IMPLEMENTS(T, IsSerializable))
            {
                return Dispatch(writer, pszName, (Common::IFabricJsonSerializable&)value, conditional);
            }

            __if_not_exists(IMPLEMENTS(T, IsSerializable))
            {
                return writer.Visit(pszName.begin(), value, conditional);
            }
        }

        template<typename T>
        static SfResult Dispatch(JsonWriterVisitor& writer, Common::WStringLiteral pszName, T &value, bool conditional = true)
        {
            __if_exists(IMPLEMENTS(T, IsSerializable))
            {
                return Dispatch(writer, pszName, (Common::IFabricJsonSerializable&)value, conditional);
            }

            __if_not_exists(IMPLEMENTS(T, IsSerializable))
            {
                return writer.Visit(pszName.begin(), value, conditional);
            }
        }

        template<typename T>
        static SfResult Dispatch_Int64AsNum(JsonWriterVisitor& writer, Common::WStringLiteral pszName, T &value, bool conditional = true)
        {
            __if_not_exists(IMPLEMENTS(T, IsSerializable))
            {
                return writer.Visit_Int64AsNum(pszName.begin(), value, conditional);
            }
        }

#if defined(PLATFORM_UNIX)
#define INTRINSIC_SPECIALIZATION(type) \
        template<> \
        static SfResult Dispatch<type>(JsonWriterVisitor& writer, Common::WStringLiteral pszName, type &value, bool conditional) \
        { \
            return writer.Visit(pszName.begin(), value, conditional); \
        }

        INTRINSIC_SPECIALIZATION(unsigned char)
        INTRINSIC_SPECIALIZATION(std::int64_t)
        INTRINSIC_SPECIALIZATION(unsigned int)
        INTRINSIC_SPECIALIZATION(bool)
        INTRINSIC_SPECIALIZATION(std::uint64_t)
        INTRINSIC_SPECIALIZATION(double)
        INTRINSIC_SPECIALIZATION(int)
#undef INTRINSIC_SPECIALIZATION
#endif

        static inline SfResult Dispatch(JsonWriterVisitor& writer, Common::WStringLiteral pszName, IFabricJsonSerializable &value, bool conditional)
        {
            SfResult hr = writer.StartObject(pszName.begin(), conditional);
            if (hr < 0) return hr;

            hr = value.ToJson(writer, false, conditional);
            if (hr < 0) return hr;

            return writer.EndObject(conditional);
        }
        
    private:
        IJsonWriter* m_pWriter;
        JsonSerializerFlags m_pSerializerFlags;
    };

    class JsonHelper
    {
    public:
        template<typename T>
        static ErrorCode Serialize(T &object, /* [out][optional] */ ByteBufferUPtr &bytesUPtr, JsonSerializerFlags serializerFlags = JsonSerializerFlags::Default)
        {
            JsonOutput output;
            auto bufferUPtr = std::make_unique<ByteBuffer>();
            JsonWriterVisitor visitor(output.Writer(), serializerFlags);

            SfResult hr = object.ToJson(visitor);
            if (hr < 0)
            {
                return ErrorCodeValue::SerializationError;
            }

            hr = output.GetBytes(*bufferUPtr);
            if (hr < 0)
            {
                return ErrorCodeValue::SerializationError;
            }

            bytesUPtr = std::move(bufferUPtr);
            return ErrorCode::Success();
        }

        template<typename T>
        static ErrorCode Serialize(std::vector<T> &objectArray, /* [out][optional] */ ByteBufferUPtr &bytesUPtr, JsonSerializerFlags serializerFlags = JsonSerializerFlags::Default)
        {
            JsonOutput output;
            auto bufferUPtr = std::make_unique<ByteBuffer>();
            JsonWriterVisitor visitor(output.Writer(), serializerFlags);
            SfResult hr;

            output.Writer()->ArrayStart();
            for (typename std::vector<T>::iterator itr = objectArray.begin(); itr != objectArray.end(); ++itr)
            {
                hr = itr->ToJson(visitor);
                if (hr < 0)
                {
                    return ErrorCodeValue::SerializationError;
                }
            }
            output.Writer()->ArrayEnd();

            hr = output.GetBytes(*bufferUPtr);
            if (hr < 0)
            {
                return ErrorCodeValue::SerializationError;
            }

            bytesUPtr = std::move(bufferUPtr);
            return ErrorCode::Success();
        }

        template<typename T>
        static ErrorCode Serialize(T &object, /* [out][optional] */ std::wstring &jsonString, JsonSerializerFlags serializerFlags = JsonSerializerFlags::Default)
        {
            ByteBufferUPtr bytes;
            auto error = Serialize(object, bytes, serializerFlags);
            if (!error.IsSuccess())
            {
                return error;
            }

            try
            {
                StringUtility::Utf8ToUtf16(std::string(reinterpret_cast<char const *>(bytes->data()), bytes->size()), jsonString);
            }
            catch (std::range_error const &)
            {
                return ErrorCodeValue::SerializationError;
            }
            return ErrorCode::Success();
        }

        //
        // Deserialize UTF-8 encoded character buffer.
        //
        template<typename T>
        static ErrorCode Deserialize(T &object, /* [in] */ ByteBufferUPtr const &bytesUPtr, JsonSerializerFlags serializerFlags = JsonSerializerFlags::Default);

        //
        // Deserialize a UTF-16 string.
        //
        template<typename T>
        static ErrorCode Deserialize(T &object, /* [in] */ std::wstring const &jsonString, JsonSerializerFlags serializerFlags = JsonSerializerFlags::Default)
        {
            if (jsonString.empty() || jsonString.find(L'\0') != std::wstring::npos)
            {
                return ErrorCodeValue::SerializationError;
            }

            std::string utf8;
            try
            {
                StringUtility::Utf16ToUtf8(jsonString, utf8);
            }
            catch (std::range_error const &)
            {
                return ErrorCodeValue::SerializationError;
            }

            auto bytes = std::make_unique<ByteBuffer>(std::from_range, std::as_bytes(std::span(utf8)));
            return Deserialize(object, bytes, serializerFlags);
        }

        template<typename T>
        static ErrorCode Deserialize(
            std::vector<T> &object,
            /* [in] */ ByteBufferUPtr const &bytesUPtr,
            JsonSerializerFlags serializerFlags = JsonSerializerFlags::Default);

        // Deserialize vector of objects from json string
        template<typename T>
        static ErrorCode Deserialize(
            std::vector<T> &object,
            /* [in] */ std::wstring const &jsonString,
            JsonSerializerFlags serializerFlags = JsonSerializerFlags::Default)
        {
            return Deserialize<std::vector<T>>(object, jsonString, serializerFlags);
        }
    };
}