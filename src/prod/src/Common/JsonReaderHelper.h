// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>
#include <limits.h>
#include "Common/AssertWF.h"
#include "Common/DateTime.h"
#include "Common/ErrorCode.h"
#include "Common/FabricConfigVersion.h"
#include "Common/Guid.h"
#include "Common/JsonReaderWriter.h"
#include "Common/LargeInteger.h"
#include "Common/NamingUri.h"
#include "Common/Serializable.h"
#include "Common/SizeEstimatorHelper.h"
#include "Common/StringLiteral.h"
#include "Common/StringUtility.h"
#include "Common/TimeSpan.h"
#include "Common/Uri.h"
#include "Common/Utility.h"
#include "Common/Win32Types.h"
#include "ServiceModel/federation/NodeId.h"
#include <utility>

namespace Common
{
    class JsonReaderVisitor
    {
        template<typename TKey, typename TValue>
        class MapItem : public IFabricJsonSerializable
        {
        public:

            BEGIN_JSON_SERIALIZABLE_PROPERTIES()
                SERIALIZABLE_PROPERTY(L"Key", key_)
                SERIALIZABLE_PROPERTY(L"Value", value_)
            END_JSON_SERIALIZABLE_PROPERTIES()

            TKey key_;
            TValue value_;
        };

    public:
        JsonReaderVisitor(
            IJsonReader* pReader,
            JsonSerializerFlags serializerFlags = JsonSerializerFlags::Default)
            : m_pReader(pReader)
            , m_pSerializerFlags(serializerFlags)
        {
        }

        __declspec(property(get = get_Flags)) JsonSerializerFlags Flags;
        JsonSerializerFlags get_Flags() const { return m_pSerializerFlags; }

        template<class T>
        static SfResult Set(JsonReaderVisitor* pVisitor, void* pData)
        {
            static_assert(false, "Unknown object format");
        }
        template<class T>
        static SfResult SetInt64AsNumber(JsonReaderVisitor* pVisitor, void* pData)
        {
            static_assert(false, "Unknown object format");
        }
        template<>
        static SfResult Set<bool>(JsonReaderVisitor* pVisitor, void* pData)
        {
            JsonTokenType tokenType = JsonTokenType_NotStarted;
            SfResult hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            bool *pbData = (bool*)(pData);
            switch(tokenType)
            {
            case JsonTokenType_True: *pbData = true; return HResultValues::Success;
            case JsonTokenType_False: *pbData = false; return HResultValues::Success;
            default: 
                return HResultValues::OperationFailed; // expected bool value
            }
        }

        template<>
        static SfResult Set<std::uint8_t>(JsonReaderVisitor* pVisitor, void* pData)
        {
            double dblValue = 0.0;
            SfResult hr = pVisitor->m_pReader->GetNumberValue(&dblValue);
            if (hr < 0) { return hr; }

            if (dblValue < 0) { return HResultValues::OperationFailed; }
            if (dblValue > UCHAR_MAX) { return HResultValues::OperationFailed; }

            std::uint8_t* pnData = (std::uint8_t*)pData;
            *pnData = (std::uint8_t)dblValue;
            return hr;
        }
                
        template<>
        static SfResult Set<double>(JsonReaderVisitor* pVisitor, void* pData)
        {
            double dblValue = 0.0;
            SfResult hr = pVisitor->m_pReader->GetNumberValue(&dblValue);
            if (hr < 0) { return hr; }

            double* pnData = (double*)pData;
            *pnData = (double)dblValue;
            return hr;
        }

#if !defined(PLATFORM_UNIX)
        template<>
        static SfResult Set<Win32Long>(JsonReaderVisitor* pVisitor, void* pData)
        {
            double dblValue = 0.0;
            SfResult hr = pVisitor->m_pReader->GetNumberValue(&dblValue);
            if (hr < 0) { return hr; }

            if (dblValue < LONG_MIN) { return HResultValues::OperationFailed; }
            if (dblValue > LONG_MAX) { return HResultValues::OperationFailed; }

            Win32Long* pnData = (Win32Long*)pData;
            *pnData = (Win32Long)dblValue;
            return hr;
        }

        template<>
        static SfResult Set<Win32ULong>(JsonReaderVisitor* pVisitor, void* pData)
        {
            double dblValue = 0.0;
            SfResult hr = pVisitor->m_pReader->GetNumberValue(&dblValue);
            if (hr < 0) { return hr; }

            if (dblValue < 0) { return HResultValues::OperationFailed; }
            if (dblValue > ULONG_MAX) { return HResultValues::OperationFailed; }

            Win32ULong* pnData = (Win32ULong*)pData;
            *pnData = (Win32ULong)dblValue;
            return hr;
        }
#endif

        template<>
        static SfResult Set<int>(JsonReaderVisitor* pVisitor, void* pData)
        {
            double dblValue = 0.0;
            SfResult hr = pVisitor->m_pReader->GetNumberValue(&dblValue);
            if (hr < 0) { return hr; }

            if (dblValue < INT_MIN) { return HResultValues::OperationFailed; }
            if (dblValue > INT_MAX) { return HResultValues::OperationFailed; }

            int* pnData = (int*)pData;
            *pnData = (int)dblValue;
            return hr;
        }

        template<>
        static SfResult Set<unsigned int>(JsonReaderVisitor* pVisitor, void* pData)
        {
            double dblValue = 0.0;
            SfResult hr = pVisitor->m_pReader->GetNumberValue(&dblValue);
            if (hr < 0) { return hr; }

            if (dblValue < 0) { return HResultValues::OperationFailed; }
            if (dblValue > UINT_MAX) { return HResultValues::OperationFailed; }

            unsigned int* pnData = (unsigned int*)pData;
            *pnData = (unsigned int)dblValue;
            return hr;
        }

        template<>
        static SfResult SetInt64AsNumber<std::int64_t>(JsonReaderVisitor* pVisitor, void* pData)
        {
            double dblValue = 0.0;
            SfResult hr = pVisitor->m_pReader->GetNumberValue(&dblValue);
            if (hr < 0) { return hr; }

            if (dblValue < LLONG_MIN) { return HResultValues::OperationFailed; }
            if (dblValue > LLONG_MAX) { return HResultValues::OperationFailed; }

            std::int64_t* pnData = (std::int64_t*)pData;
            *pnData = (std::int64_t)dblValue;
            return hr;
        }

        template<>
        static SfResult SetInt64AsNumber<std::uint64_t>(JsonReaderVisitor* pVisitor, void* pData)
        {
            double dblValue = 0.0;
            SfResult hr = pVisitor->m_pReader->GetNumberValue(&dblValue);
            if (hr < 0) { return hr; }

            if (dblValue < 0) { return HResultValues::OperationFailed; }
            if (dblValue > ULLONG_MAX) { return HResultValues::OperationFailed; }

            std::uint64_t* pnData = (std::uint64_t*)pData;
            *pnData = (std::uint64_t)dblValue;
            return hr;
        }

        template<>
        static SfResult Set<Guid>(JsonReaderVisitor* pVisitor, void* pData)
        {
            std::wstring buffer;
            auto hr = ReadJsonString(*pVisitor->m_pReader, buffer);
            if (hr < 0) return hr;

            Guid* pGuid = (Guid*)pData;
            *pGuid = Guid(buffer);

            return HResultValues::Success;
        }

        template<>
        static SfResult Set<DateTime>(JsonReaderVisitor* pVisitor, void* pData)
        {
            std::wstring strValue;
            SfResult hr = Set<std::wstring>(pVisitor, &strValue);
            if (hr < 0) { return hr; }

            DateTime *pDateTime = (DateTime *)pData;
            if (strValue.empty()) 
            {
                *pDateTime = DateTime(0); 
                return HResultValues::Success;
            }

            if (!DateTime::TryParse(strValue, *pDateTime))
            {
                std::int64_t ticks = 0;
                if (!StringUtility::TryFromWString<std::int64_t>(strValue, ticks)) return HResultValues::OperationFailed;
                *pDateTime = DateTime(ticks);
            }

            return HResultValues::Success;
        }
        
        template<>
        static SfResult Set<TimeSpan>(JsonReaderVisitor* pVisitor, void* pData)
        {
            std::wstring strValue;
            SfResult hr = Set<std::wstring>(pVisitor, &strValue);
            if (hr < 0) { return hr; }

            TimeSpan* pTimeSpan = (TimeSpan *)pData;
            if (strValue.empty()) { return HResultValues::Success; }
            if (!TimeSpan::TryFromIsoString(strValue, *pTimeSpan))
            {
                std::int64_t millis = 0;
                if (!StringUtility::TryFromWString<std::int64_t>(strValue, millis)) return HResultValues::OperationFailed;

                *pTimeSpan = TimeSpan::FromMilliseconds(static_cast<double>(millis));
            }

            return HResultValues::Success;
        }

        template<>
        static SfResult Set<std::wstring>(JsonReaderVisitor* pVisitor, void* pData)
        {
            //
            // This code to read numbers as wstring exists only to support deserializing enum's given as
            // string. This can be improved.
            //
            JsonTokenType tokenType;
            SfResult hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            std::wstring* pstrData = (std::wstring *)pData;
            if (tokenType == JsonTokenType_String)
            {
                return ReadJsonString(*pVisitor->m_pReader, *pstrData);
            }
            else if (tokenType == JsonTokenType_Number)
            {
                double number;
                hr = pVisitor->m_pReader->GetNumberValue(&number);
                if (hr < 0) { return hr; }
                *pstrData = StringUtility::ToWString<double>(number);

                return HResultValues::Success;
            }

            return HResultValues::OperationFailed;
        }

        template<>
        static SfResult Set<LargeInteger>(JsonReaderVisitor* pVisitor, void *pData)
        {
            std::wstring buffer;
            auto hr = ReadJsonString(*pVisitor->m_pReader, buffer);
            if (hr < 0) return hr;

            LargeInteger* plargeInt = (LargeInteger *)pData;
            if (!LargeInteger::TryParse(buffer, *plargeInt)) return HResultValues::OperationFailed;

            return HResultValues::Success;
        }

        template<>
        static SfResult Set<Uri>(JsonReaderVisitor *pVisitor, void *pData)
        {
            std::wstring buffer;
            auto hr = ReadJsonString(*pVisitor->m_pReader, buffer);
            if (hr < 0) return hr;

            Uri *uri = (Uri *)pData;
            if (!Uri::TryParse(buffer, *uri)) return HResultValues::OperationFailed;

            return HResultValues::Success;
        }

        template<>
        static SfResult Set<NamingUri>(JsonReaderVisitor *pVisitor, void *pData)
        {
            std::wstring buffer;
            auto hr = ReadJsonString(*pVisitor->m_pReader, buffer);
            if (hr < 0) return hr;

            NamingUri *nuri = (NamingUri *)pData;
            if (!NamingUri::TryParse(buffer, *nuri)) return HResultValues::OperationFailed;

            return HResultValues::Success;
        }

        template<>
        static SfResult Set<FabricConfigVersion>(JsonReaderVisitor *pVisitor, void *pData)
        {
            std::wstring buffer;
            auto hr = ReadJsonString(*pVisitor->m_pReader, buffer);
            if (hr < 0) return hr;

            FabricConfigVersion *pVersion = (FabricConfigVersion *)pData;
            auto error = FabricConfigVersion::FromString(buffer, *pVersion);

            return error.ToHResult();
        }

        template<>
        static SfResult Set<std::int64_t>(JsonReaderVisitor *pVisitor, void *pData)
        {
            std::wstring strValue;
            SfResult hr = Set<std::wstring>(pVisitor, &strValue);
            if (hr < 0) { return hr; }

            std::int64_t *nValue = (std::int64_t*) pData;
            *nValue = 0;
            if (strValue.empty()) { return HResultValues::Success; }
            if (!StringUtility::TryFromWString<std::int64_t>(strValue, *nValue)) return HResultValues::OperationFailed;

            return HResultValues::Success;
        }

        template<>
        static SfResult Set<std::uint64_t>(JsonReaderVisitor *pVisitor, void *pData)
        {
            std::wstring strValue;
            SfResult hr = Set<std::wstring>(pVisitor, &strValue);
            if (hr < 0) { return hr; }

            std::uint64_t *nValue = (std::uint64_t*) pData;
            *nValue = 0;
            if (strValue.empty()) { return HResultValues::Success; }
            if (!StringUtility::TryFromWString<std::uint64_t>(strValue, *nValue)) return HResultValues::OperationFailed;

            return HResultValues::Success;
        }

        // Specialcasing NodeId since vftable cannot be added to nodeid without breaking compat.
        template<>
        static SfResult Set<Federation::NodeId>(JsonReaderVisitor *pVisitor, void *pData)
        {
            InternalNodeId nodeIdInternal;
            
            // The current token should already be begin object.
            JsonTokenType tokenType;
            SfResult hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            if(tokenType != JsonTokenType_BeginObject) { return HResultValues::OperationFailed; }

            hr = nodeIdInternal.FromJson(*pVisitor);
            if (hr < 0) { return hr; }

            hr = pVisitor->ParseJsonObject();

            Federation::NodeId *nodeId = (Federation::NodeId*)pData;
            *nodeId = Federation::NodeId(nodeIdInternal.id_);

            return HResultValues::Success;
        }

        template<class T>
        static SfResult SetEnum(JsonReaderVisitor *pVisitor, void *pData)
        {
            T * enumVal = (T*)pData;

            JsonTokenType tokenType;
            SfResult hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            if (tokenType == JsonTokenType_Number)
            {
                hr = Set<int>(pVisitor, pData);
                if (hr < 0) { return hr; }
            }
            else
            {
                std::wstring strValue;
                hr = Set<std::wstring>(pVisitor, &strValue);
                if (hr < 0) { return hr; }

                Common::ErrorCode error = Common::WStringToEnum(strValue, *enumVal);
                if (error.IsSuccess()) { return HResultValues::Success; }

                if (!StringUtility::TryFromWString<int>(strValue, (int &)*enumVal)) { return HResultValues::OperationFailed; }
            }

            return HResultValues::Success;
        }

        //
        // When the key is wstring, Map<wstring, value> can be serialized as
        //
        // [{ "Key" : "<wstring_key>", "Value" : "<Actual value> }, { "Key" : "<wstring_key1>", "Value" : "<Actual value>"}]
        //
        // or
        //
        // { "<wstring_key>" : "Actual value", "<wstring_key1>" : "Actual value" } -- indicated by SimpleMapType in this code.
        //
        //
        template<typename TKey, typename TValue>
        static SfResult SetMap(JsonReaderVisitor *pVisitor, void *pData)
        {
            JsonTokenType tokenType;

            //
            // Read start token
            //
            SfResult hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            if (tokenType == JsonTokenType_BeginArray) 
            { 
                std::map<TKey, TValue> *map = static_cast<std::map<TKey, TValue> *>(pData);

                for ( ; ; )
                {
                    MapItem<TKey, TValue> item;
                    hr = pVisitor->Deserialize(item);

                    if (hr < 0)
                    {
                        hr = pVisitor->m_pReader->GetTokenType(&tokenType);
                        if (hr < 0) { return hr; }

                        if (tokenType != JsonTokenType_EndArray)
                        {
                            return HResultValues::OperationFailed;
                        }

                        //
                        // Remove the empty object the failing Dispatch 
                        // created.
                        //
                        pVisitor->objectStack_.pop_back();
                        pVisitor->currentObject_ = pVisitor->objectStack_.back();
                        break;
                    }

                    map->insert(std::make_pair(std::move(item.key_), std::move(item.value_)));
                }

                return HResultValues::Success;
            }
            else if (tokenType == JsonTokenType_BeginObject)
            {
                return SetSimpleMap<TValue>(pVisitor, pData);
            }
            else
            {
                return HResultValues::OperationFailed;
            }
        }

        template<typename TValue>
        static SfResult SetSimpleMap(JsonReaderVisitor *pVisitor, void *pData)
        {
            JsonTokenType tokenType;

            SfResult hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            ASSERT_IF(tokenType != JsonTokenType_BeginObject, "Object not in valid SimpleMap format");

            pVisitor->m_pReader->SaveContext();

            hr = pVisitor->m_pReader->Read();
            if (hr < 0) { return hr; }
            hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            std::map<std::wstring, TValue> *map = static_cast<std::map<std::wstring, TValue> *>(pData);

            //
            // Simple Map type
            //
            while (tokenType != JsonTokenType_EndObject)
            {
                MapItem<std::wstring, TValue> item;

                if (tokenType != JsonTokenType_FieldName) { return HResultValues::OperationFailed; }

                //
                // For Simple Map Items the key is the fieldName
                //
                hr = pVisitor->GetFieldName(item.key_);
                if (hr < 0) { return hr; }

                hr = pVisitor->m_pReader->Read();
                if (hr < 0) { return hr; }

                //
                // Deserialize the value item
                //
                __if_exists(IMPLEMENTS(TValue, VisitSerializable))
                {
                    hr = item.value_.FromJson(*pVisitor);
                    if (hr < 0) { return hr; }

                    hr = pVisitor->ParseJsonObject();
                    if (hr < 0) { return hr; }
                }

                __if_not_exists(IMPLEMENTS(TValue, VisitSerializable))
                {
                    hr = pVisitor->m_pReader->GetTokenType(&tokenType);
                    if (hr < 0){ return hr; }

                    if (tokenType == JsonTokenType_BeginArray)
                    {
                        hr = HResultValues::NotImplemented;
                    }
                    else
                    {
                        hr = Set<TValue>(pVisitor, &(item.value_));
                    }
                    if (hr < 0) { return hr; }
                }

                hr = pVisitor->m_pReader->Read();
                if (hr < 0) { return hr; }

                hr = pVisitor->m_pReader->GetTokenType(&tokenType);
                if (hr < 0) { return hr; }

                map->insert(std::make_pair(std::move(item.key_), std::move(item.value_)));
            }

            pVisitor->m_pReader->RestoreContext();
            return pVisitor->m_pReader->SkipObject();
        }

        template <class T>
        struct is_std_vector { static const bool value = false; };

        template <class T>
        struct is_std_vector<std::vector<T> > { static const bool value = true; };

        //only support vector as value in the map
        template<typename TCollection, typename = std::enable_if<is_std_vector<TCollection>::value, int>>
        static SfResult SetSimpleMap1(JsonReaderVisitor *pVisitor, void *pData)
        {
            JsonTokenType tokenType;

            SfResult hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            ASSERT_IF(tokenType != JsonTokenType_BeginObject, "Object not in valid SimpleMap format");

            pVisitor->m_pReader->SaveContext();

            hr = pVisitor->m_pReader->Read();
            if (hr < 0) { return hr; }
            hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            std::map<std::wstring, TCollection> *map = static_cast<std::map<std::wstring, TCollection> *>(pData);

            //
            // Simple Map type
            //
            while (tokenType != JsonTokenType_EndObject)
            {
                MapItem<std::wstring, TCollection> item;

                if (tokenType != JsonTokenType_FieldName) { return HResultValues::OperationFailed; }

                //
                // For Simple Map Items the key is the fieldName
                //
                hr = pVisitor->GetFieldName(item.key_);
                if (hr < 0) { return hr; }

                hr = pVisitor->m_pReader->Read();
                if (hr < 0) { return hr; }

                hr = pVisitor->m_pReader->GetTokenType(&tokenType);
                if (hr < 0) { return hr; }

                //this is only for maps of vectors
                if (tokenType != JsonTokenType_BeginArray)
                {
                    hr = HResultValues::NotImplemented;
                }
                else
                {
                    hr = SetArray<typename TCollection::value_type>(pVisitor, &(item.value_));
                }
                if (hr < 0) { return hr; }


                hr = pVisitor->m_pReader->Read();
                if (hr < 0) { return hr; }

                hr = pVisitor->m_pReader->GetTokenType(&tokenType);
                if (hr < 0) { return hr; }

                map->insert(std::make_pair(std::move(item.key_), std::move(item.value_)));
            }

            pVisitor->m_pReader->RestoreContext();
            return pVisitor->m_pReader->SkipObject();
        }

        template<typename TKey, typename TValue>
        static SfResult SetSimpleMap(JsonReaderVisitor *pVisitor, void *pData)
        {
            static_assert(false, "Only 'wstring' keys are supported for SimpleMap types");
            return HResultValues::OperationFailed;
        }

        template<typename T>
        static SfResult SetSharedPointerArray(JsonReaderVisitor *pVisitor, void *pData)
        {
            JsonTokenType tokenType;

            //
            // Read array start token
            //       
            SfResult hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            if(tokenType != JsonTokenType_BeginArray) { return HResultValues::OperationFailed; }

            std::vector<std::shared_ptr<T>> *objectArray = static_cast<std::vector<std::shared_ptr<T>> *>(pData);
            pVisitor->m_pReader->Read();
            hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            while (tokenType != JsonTokenType_EndArray)
            {
                std::shared_ptr<T> item;
                hr = SetSharedPointer<T>(pVisitor, (void*)&item);
                if (hr < 0) { return hr; }

                objectArray->push_back(std::move(item));
                pVisitor->m_pReader->Read();
                hr = pVisitor->m_pReader->GetTokenType(&tokenType);
                if (hr < 0) { return hr; }
            }           

            return HResultValues::Success;
        }

        template<typename T>
        static SfResult SetArray(JsonReaderVisitor *pVisitor, void *pData)
        {
            JsonTokenType tokenType;

            //
            // Read array start token
            //       
            SfResult hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            if(tokenType != JsonTokenType_BeginArray) { return HResultValues::OperationFailed; }

            std::vector<T> *objectArray = static_cast<std::vector<T> *>(pData);

            //
            // Read the values.
            //
            __if_not_exists(IMPLEMENTS(T, VisitSerializable))
            {
                pVisitor->m_pReader->Read();
                hr = pVisitor->m_pReader->GetTokenType(&tokenType);
                if (hr < 0) { return hr; }

                while (tokenType != JsonTokenType_EndArray)
                {
                    T item;
                    // Read the primitive type
                    hr = Set<T>(pVisitor, (void*)&item);
                    if (hr < 0) { return hr; }

                    objectArray->push_back(std::move(item));
                    pVisitor->m_pReader->Read();
                    hr = pVisitor->m_pReader->GetTokenType(&tokenType);
                    if (hr < 0) { return hr; }
                }           
            }

            __if_exists(IMPLEMENTS(T, VisitSerializable))
            {
                for ( ; ; )
                {
                    T item;

                    hr = pVisitor->Deserialize(item);
                    if (hr < 0)
                    {
                        hr = pVisitor->m_pReader->GetTokenType(&tokenType);
                        if (hr < 0) { return hr; }

                        if (tokenType != JsonTokenType_EndArray)
                        {
                            return HResultValues::OperationFailed;
                        }

                        //
                        // Remove the empty object the failing Dispatch 
                        // created.
                        //
                        pVisitor->objectStack_.pop_back();
                        pVisitor->currentObject_ = pVisitor->objectStack_.back();
                        break;
                    }
                    objectArray->push_back(std::move(item));
                }
            }

            return HResultValues::Success;
        }

        //
        // Byte array is serialized as an array of JSON Numbers, so we need to specialize the 
        // array deserialization for it.
        //
        template<>
        static SfResult SetArray<std::byte>(JsonReaderVisitor *pVisitor, void *pData)
        {
            JsonTokenType tokenType;

            //
            // Read array start token
            //       
            SfResult hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            if(tokenType != JsonTokenType_BeginArray) { return HResultValues::OperationFailed; }

            std::vector<std::byte> *objectArray = static_cast<std::vector<std::byte> *>(pData);

            pVisitor->m_pReader->Read();
            hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            while (tokenType != JsonTokenType_EndArray)
            {
                std::int32_t value;

                hr = Set<std::int32_t>(pVisitor, (void*)&value);
                if (hr < 0) { return hr; }

                objectArray->push_back(static_cast<std::byte>(value));
                pVisitor->m_pReader->Read();
                hr = pVisitor->m_pReader->GetTokenType(&tokenType);
                if (hr < 0) { return hr; }
            }  

            return HResultValues::Success;
        }

        template<typename T>
        static SfResult ActivateSharedPointer(JsonReaderVisitor & pVisitor, std::shared_ptr<T> & sharedPtr)
        {
            //
            // Call the type activation method if the object contains a KIND field
            //
            __if_exists(IMPLEMENTS(T, JsonTypeActivator))
            {
                T baseObject;
                if (GetBaseTypeIfDynamicType(pVisitor, baseObject))
                {
                    sharedPtr = std::dynamic_pointer_cast<T>(T::JsonTypeActivator(baseObject.GetActivatorDiscriminatorValue()));
                    if (!sharedPtr) { return HResultValues::OperationFailed; }
                }
                else
                {
                    sharedPtr = std::make_shared<T>();
                }
            }

            __if_not_exists(IMPLEMENTS(T, JsonTypeActivator))
            {
                static_cast<void>(pVisitor);
                sharedPtr = std::make_shared<T>();
            }

            return HResultValues::Success;
        }

        template<typename T>
        static SfResult SetSharedPointer(JsonReaderVisitor *pVisitor, void *pData)
        {
            std::shared_ptr<T> *sharedPtr = static_cast<std::shared_ptr<T>*>(pData);

            __if_exists(IMPLEMENTS(T, VisitSerializable))
            {
                SfResult hr = ActivateSharedPointer(*pVisitor, *sharedPtr);
                if (hr < 0) { return hr; }

                //
                // Set* is called after reading the initial token,
                // Gather the object information, and start parsing the object
                //
                hr = (*sharedPtr)->FromJson(*pVisitor);
                if (hr < 0) { return hr; }

                //
                // Deserialize the object.
                //
                return pVisitor->ParseJsonObject();
            }

            __if_not_exists(IMPLEMENTS(T, VisitSerializable))
            {
                *sharedPtr = std::make_shared<T>();
                return Set<T>(pVisitor, (*sharedPtr).get());
            }
        }

#if defined(PLATFORM_UNIX)
#define EXPLICIT_INTRINSIC_SETSHAREDPOINTER(T) \
        template<>\
        static SfResult SetSharedPointer<T>(JsonReaderVisitor *pVisitor, void *pData)\
        {\
            std::shared_ptr<T> *sharedPtr = static_cast<std::shared_ptr<T>*>(pData);\
            *sharedPtr = std::make_shared<T>();\
            return Set<T>(pVisitor, (*sharedPtr).get());\
        }\

        EXPLICIT_INTRINSIC_SETSHAREDPOINTER(std::int32_t)
        EXPLICIT_INTRINSIC_SETSHAREDPOINTER(bool)
#undef EXPLICIT_INTRINSIC_SETSHAREDPOINTER^M
#endif

        template<typename T>
        static SfResult SetUniquePointer(JsonReaderVisitor *pVisitor, void *pData)
        {
            std::unique_ptr<T> *uniquePtr = static_cast<std::unique_ptr<T>*>(pData);

            __if_exists(IMPLEMENTS(T, VisitSerializable))
            {
                *uniquePtr = std::make_unique_for_overwrite<T>();

                //
                // Set* is called after reading the initial token,
                // Gather the object information, and start parsing the object
                //
                auto hr = (*uniquePtr)->FromJson(*pVisitor);
                if (hr < 0) { return hr; }

                //
                // Deserialize the object.
                //
                return pVisitor->ParseJsonObject();
            }

            __if_not_exists(IMPLEMENTS(T, VisitSerializable))
            {
                *uniquePtr = std::make_unique_for_overwrite<T>();
                return Set<T>(pVisitor, (*uniquePtr).get());
            }
        }

#if defined(PLATFORM_UNIX)
#define EXPLICIT_INTRINSIC_SETUNIQUEPOINTER(T) \
    template<>\
    static SfResult SetUniquePointer<T>(JsonReaderVisitor *pVisitor, void *pData)\
        {\
        std::unique_ptr<T> *uniquePtr = static_cast<std::unique_ptr<T>*>(pData); \
        *uniquePtr = std::make_unique_for_overwrite<T>(); \
        return Set<T>(pVisitor, (*uniquePtr).get()); \
        }\

        EXPLICIT_INTRINSIC_SETUNIQUEPOINTER(std::int32_t)
            EXPLICIT_INTRINSIC_SETUNIQUEPOINTER(bool)
#undef EXPLICIT_INTRINSIC_SETUNIQUEPOINTER^M
#endif
        
        template<typename T>
        SfResult Visit(wchar_t const * pszName, T& value, [[maybe_unused]] bool conditional = true)
        {

            void* pData = &value;
            std::wstring fieldName = pszName;
            Setter setter = nullptr;
            const bool isEnum = std::is_enum<T>::value;

            setter = SetterLookup<isEnum, T>::GetSetter();

            ASSERT_IF(setter == nullptr, "Type doesnt have a setter");

            ValueFiller valueFiller(std::make_pair(setter, pData));

            ASSERT_IF(
                currentObject_->map.count(fieldName) != 0,
                "Object having multiple values with the same fieldname");
            currentObject_->map[fieldName] = valueFiller;
            return HResultValues::Success;
        }

        template<typename T>
        SfResult VisitInt64AsNumber(wchar_t const * pszName, T& value, [[maybe_unused]] bool conditional = true)
        {

            void* pData = &value;
            std::wstring fieldName = pszName;
            Setter setter = nullptr;
            const bool isEnum = std::is_enum<T>::value;

            setter = SetterLookup<isEnum, T>::GetInt64AsNumberSetter();

            ASSERT_IF(setter == nullptr, "Type doesnt have a setter");

            ValueFiller valueFiller(std::make_pair(setter, pData));

            ASSERT_IF(
                currentObject_->map.count(fieldName) != 0,
                "Object having multiple values with the same fieldname");
            currentObject_->map[fieldName] = valueFiller;
            return HResultValues::Success;
        }

        template<typename T>
        SfResult Visit(wchar_t const * pszName, std::vector<T> &objectArray, [[maybe_unused]] bool conditional = true)
        {

            Setter setter = &SetArray<T>;
            void* pData = &objectArray;
            ValueFiller valueFiller(std::make_pair(setter, pData));
            std::wstring fieldName = pszName;

            ASSERT_IF(
                currentObject_->map.count(fieldName) != 0,
                "Object having multiple values with the same fieldname");
            currentObject_->map[fieldName] = valueFiller;

            return HResultValues::Success;
        }

        template<typename T>
        SfResult Visit(wchar_t const * pszName, std::vector<std::shared_ptr<T>> &objectArray, [[maybe_unused]] bool conditional = true)
        {

            Setter setter = &SetSharedPointerArray<T>;
            void* pData = &objectArray;
            ValueFiller valueFiller(std::make_pair(setter, pData));
            std::wstring fieldName = pszName;

            ASSERT_IF(
                currentObject_->map.count(fieldName) != 0,
                "Object having multiple values with the same fieldname");
            currentObject_->map[fieldName] = valueFiller;

            return HResultValues::Success;
        }

        template<typename TKey, typename TValue>
        SfResult Visit(wchar_t const * pszName, std::map<TKey, TValue> &map, [[maybe_unused]] bool conditional = true)
        {

            Setter setter = &SetMap<TKey, TValue>;
            void* pData = &map;
            ValueFiller valueFiller(std::make_pair(setter, pData));
            std::wstring fieldName = pszName;

            ASSERT_IF(
                objectStack_.back()->map.count(fieldName) != 0, 
                "Object having multiple values with the same fieldname");
            currentObject_->map[fieldName] = valueFiller;

            return HResultValues::Success;
        }

        template<typename T>
        SfResult Visit(wchar_t const * pszName, std::shared_ptr<T> &sptr, [[maybe_unused]] bool conditional = true)
        {

            Setter setter = &SetSharedPointer<T>;
            void* pData = &sptr;
            ValueFiller valueFiller(std::make_pair(setter, pData));
            std::wstring fieldName = pszName;

            ASSERT_IF(
                objectStack_.back()->map.count(fieldName) != 0, 
                "Object having multiple values with the same fieldname");
            currentObject_->map[fieldName] = valueFiller;

            return HResultValues::Success;
        }

        template<typename TKey, typename TValue>
        SfResult Visit(wchar_t const * pszName, std::map<TKey, std::vector<TValue>> &map, [[maybe_unused]] bool conditional = true)
        {
            Setter setter = &SetSimpleMap1<std::vector<TValue>>;
            void* pData = &map;
            ValueFiller valueFiller(std::make_pair(setter, pData));
            
            std::wstring fieldName = pszName;

            ASSERT_IF(
                objectStack_.back()->map.count(fieldName) != 0,
                "Object having multiple values with the same fieldname");
            currentObject_->map[fieldName] = valueFiller;
            return HResultValues::Success;
        }

        template<typename T>
        SfResult Visit(wchar_t const * pszName, std::unique_ptr<T> &sptr, [[maybe_unused]] bool conditional = true)
        {

            Setter setter = &SetUniquePointer<T>;
            void* pData = &sptr;
            ValueFiller valueFiller(std::make_pair(setter, pData));
            std::wstring fieldName = pszName;

            ASSERT_IF(
                objectStack_.back()->map.count(fieldName) != 0,
                "Object having multiple values with the same fieldname");
            currentObject_->map[fieldName] = valueFiller;

            return HResultValues::Success;
        }

        SfResult StartObject(wchar_t const * pszName, [[maybe_unused]] bool conditional = true)
        {

            if(pszName != nullptr) 
            { 
                ObjectSPtr object = std::make_shared<Object>();
                object->isNested = true;
                ValueFiller valueFiller(object);
                std::wstring fieldName = pszName;

                ASSERT_IF(
                    currentObject_->map.count(fieldName) != 0,
                    "Object having multiple values with the same fieldname");

                currentObject_->map.insert(std::make_pair(fieldName, valueFiller));

                //
                // Update the current object
                //
                if (currentObject_->isNested)
                {
                    objectStack_.push_back(currentObject_);
                }
                currentObject_ = object;
            }
            else
            {
                ObjectSPtr object = std::make_shared<Object>();
                objectStack_.push_back(object);
                currentObject_ = object;
            }

            return HResultValues::Success;
        }

        SfResult EndObject([[maybe_unused]] bool conditional = true)
        {

            //
            // If the current object is a nested object, set the currentObject to the 
            // parent object here.
            //
            if (!objectStack_.empty() && currentObject_->isNested)
            {
                currentObject_ = objectStack_.back();
                if (currentObject_->isNested)
                {
                    //
                    // This object is already a part of another object, so we can remove it from the stack.
                    //
                    objectStack_.pop_back();
                }
            }

            return HResultValues::Success;
        }

        template<typename T>
        SfResult Deserialize(std::shared_ptr<T>& sharedPtr)
        {
            SfResult hr = ActivateSharedPointer(*this, sharedPtr);
            if (hr >= 0)
            {
                hr = Deserialize(*sharedPtr);
            }
            return hr;
        }

        template<typename T>
        SfResult Deserialize(std::unique_ptr<T>& uniquePtr)
        {
            uniquePtr = std::make_unique_for_overwrite<T>();
            return Deserialize(*uniquePtr);
        }

        SfResult Deserialize(IFabricJsonSerializable &object)
        {
            //
            // Gather the object information.
            //
            SfResult hr = object.FromJson(*this);
            if (hr < 0) { return hr; }

            //
            // Deserialize the bytestream.
            //
            hr = Expect(JsonTokenType_BeginObject);
            if (hr < 0) { return hr; }

            return ParseJsonObject();
        }

        static SfResult Dispatch(JsonReaderVisitor &reader, Common::WStringLiteral pszName, IFabricJsonSerializable &value, bool conditional = true)
        {
            SfResult hr = reader.StartObject(pszName.begin(), conditional);
            if (hr < 0) return hr;

            hr = value.FromJson(reader, false, conditional);
            if (hr < 0) return hr;

            return reader.EndObject(conditional);
        }

        template<typename T>
        static SfResult Dispatch(JsonReaderVisitor& reader, Common::WStringLiteral pszName, T &value, bool conditional = true)
        {
            __if_exists(IMPLEMENTS(T, IsSerializable))
            {
                return Dispatch(reader, pszName, (Common::IFabricJsonSerializable&) value, conditional);
            }

            __if_not_exists(IMPLEMENTS(T, IsSerializable))
            {
                return reader.Visit(pszName.begin(), value, conditional);
            }
        }

        template<typename T>
        static SfResult Dispatch_Int64AsNum(JsonReaderVisitor& reader, Common::WStringLiteral pszName, T &value, bool conditional = true)
        {
            return reader.VisitInt64AsNumber(pszName.begin(), value, conditional);
        }

#if defined(PLATFORM_UNIX)
#define INTRINSIC_SPECIALIZATION(type) \
        template<> \
        static SfResult Dispatch<type>(JsonReaderVisitor& reader, Common::WStringLiteral pszName, type &value, bool conditional) \
        { \
            return reader.Visit(pszName.begin(), value, conditional); \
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

    private:

        //
        // This routine tries to populate the object on the top of the stack using the Json stream 
        //
        SfResult ParseJsonObject()
        {
            if (objectStack_.empty()) 
            { 
                return HResultValues::OperationFailed;
            }

            for ( ; ; )
            {
                SfResult hr = m_pReader->Read();
                if (hr < 0) { return hr; }

                JsonTokenType tokenType = JsonTokenType_NotStarted;
                hr = m_pReader->GetTokenType(&tokenType);
                if (hr < 0) return hr;

                if(tokenType == JsonTokenType_EndObject) 
                {
                    objectStack_.pop_back();
                    break;
                }
                if(tokenType != JsonTokenType_FieldName) { return HResultValues::OperationFailed; }

                std::wstring fieldName;
                hr = GetFieldName(fieldName);
                if (hr < 0) { return hr; }

                hr = m_pReader->Read();
                if (hr < 0) { return hr; }

                if(objectStack_.back()->map.count(fieldName) != 0)
                {
                    hr = m_pReader->GetTokenType(&tokenType);
                    if (hr < 0) { return hr; }
                    //null is fine here - it means the value is undefined
                    if (tokenType == JsonTokenType_Null)
                    {
                        continue;
                    }
                    ValueFiller &filler = objectStack_.back()->map.find(fieldName)->second;

                    //
                    // The value can be a member object - handled by if clause or 
                    // a native type or a special case like SPTR(because we need to allocate memory) - handled by else clause. 
                    //
                    if (filler.object_ != nullptr)
                    {
                        ASSERT_IF(filler.setter_.first != nullptr, "Both object and setter cannot be non null");
                        ASSERT_IF(filler.object_->map.empty(), "Object without members cannot be deserialized");
                        if (tokenType != JsonTokenType_BeginObject) { return HResultValues::OperationFailed; }
                        
                        objectStack_.push_back(filler.object_);
                        hr = ParseJsonObject();
                        if (hr < 0) { return hr; }
                    }
                    else
                    {
                        std::pair<Setter, void*> entry = filler.setter_;
                        hr = entry.first(this, entry.second);
                        if (hr < 0) { return hr; }
                    }
                }
                else
                {
                    // We dont recognize this member, so skip this member.
                    tokenType = JsonTokenType_NotStarted;
                    hr = m_pReader->GetTokenType(&tokenType);
                    if (tokenType == JsonTokenType_BeginArray ||
                        tokenType == JsonTokenType_BeginObject)
                    {
                        hr = m_pReader->SkipObject();
                        if (hr < 0) { return hr; }
                    }
                    else
                    {
                        // The read in the outer loop is sufficient to skip past the primitive type value 
                        // to the next token.
                    }
                }
            }

            return HResultValues::Success;
        }

        SfResult GetFieldName(std::wstring &fieldName)
        {
            JsonTokenType tokenType = JsonTokenType_NotStarted;
            SfResult hr = m_pReader->GetTokenType(&tokenType);
            if (hr < 0) return hr;

            if(tokenType == JsonTokenType_EndObject) { return hr; }

            if(tokenType != JsonTokenType_FieldName) { return HResultValues::OperationFailed; }

            Win32ULong nLength = 0;
            hr = m_pReader->GetFieldNameLength(&nLength);
            if (hr < 0) { return hr; }

            fieldName.resize(nLength);
            hr = m_pReader->GetFieldName(const_cast<wchar_t*>(fieldName.c_str()), nLength+1);
            return hr;
        }

        SfResult Expect(JsonTokenType expected)
        {
            SfResult hr = m_pReader->Read();
            if (hr < 0) { return hr; }

            JsonTokenType tokenType = JsonTokenType_NotStarted;
            hr = m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return hr; }

            if(tokenType != expected) { return HResultValues::OperationFailed; }

            return hr;
        }

        // 
        // The reader can be in 2 states.
        // 1. The reader hasnt been initialized. This happens when we need to activate an object and then
        // parse the json string as that object.
        // 2. The reader is at the start of the object when this function is invoked. This happens when
        // we encounter a member that needs activation inside an object that is already being parsed.
        //
        template<typename T>
        static bool GetBaseTypeIfDynamicType(JsonReaderVisitor &pVisitor, T &baseobject)
        {
            JsonTokenType tokenType = JsonTokenType_NotStarted;
            SfResult hr = pVisitor.m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return false; }

            // Is Dynamic Type
            {
                pVisitor.m_pReader->SaveContext();
                // case 1. 
                if (tokenType == JsonTokenType_NotStarted)
                {
                    // For case 1, initialize the reader stream
                    hr = pVisitor.Expect(JsonTokenType_BeginObject);
                }

                if (hr < 0 || !IsDynamicType(&pVisitor))
                {
                    pVisitor.m_pReader->RestoreContext();
                    return false;
                }
                pVisitor.m_pReader->RestoreContext();
            }

            // GetBasetype
            {
                pVisitor.m_pReader->SaveContext();
                // case 1. 
                if (tokenType == JsonTokenType_NotStarted)
                {
                    // For case 1, initialize the reader stream
                    hr = pVisitor.Expect(JsonTokenType_BeginObject);
                }

                if (hr >= 0)
                {
                    hr = baseobject.FromJson(pVisitor);
                    if (hr >= 0) { hr = pVisitor.ParseJsonObject(); }
                }
                pVisitor.m_pReader->RestoreContext();
            }

            return hr >= 0;
        }

        //
        // Returns true if the object starts with a field name 'Kind' or 'kind'. 
        //
        static bool IsDynamicType(JsonReaderVisitor* pVisitor)
        {
            // Skip past the begin object token
            JsonTokenType tokenType = JsonTokenType_NotStarted;
            SfResult hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return false; }
        
            if (tokenType != JsonTokenType_BeginObject) { return false; }

            hr = pVisitor->m_pReader->Read();
            if (hr < 0) { return false; }
            hr = pVisitor->m_pReader->GetTokenType(&tokenType);
            if (hr < 0) { return false; }

            if (tokenType != JsonTokenType_FieldName) { return false; }

            std::wstring fieldName;
            hr = pVisitor->GetFieldName(fieldName);
            if (hr < 0) { return false; }

            if ((fieldName == L"Kind") || (fieldName == L"kind"))
            {
                return true;
            }

            return false;
        }

        class ValueFiller;
        class Object;
        typedef SfResult (*Setter)(JsonReaderVisitor* pVisitor, void* pData);
        typedef std::shared_ptr<Object> ObjectSPtr;

        class Object
        {
        public:
            Object()
                :isNested(false) 
            {}

            bool isNested;
            std::map<std::wstring, ValueFiller> map;
        };

        class ValueFiller
        {
        public:

            ValueFiller() {};

            ValueFiller(std::pair<Setter, void*> setter)
                : setter_(setter)
                , object_()
            {}

            ValueFiller(ObjectSPtr &object)
                : object_(object)
                , setter_(std::make_pair(nullptr, nullptr))
            {}

            std::pair<Setter, void*> setter_;
            ObjectSPtr object_;
        };

        //
        // NodeId needs to be special cased since it cannot inherit from
        // IFabricJsonSerializable
        //
        class InternalNodeId : public IFabricJsonSerializable
        {
        public:
            BEGIN_JSON_SERIALIZABLE_PROPERTIES()
                SERIALIZABLE_PROPERTY(L"Id", id_)
            END_JSON_SERIALIZABLE_PROPERTIES()

            LargeInteger id_;
        };

        //
        // This represents the object currently being created.
        //
        ObjectSPtr currentObject_;

        //
        // This stack tracks the objects being deserialized. The top of the stack
        // represents the object being currently deserialized.
        //
        std::vector<ObjectSPtr> objectStack_;
        IJsonReader* m_pReader;
        JsonSerializerFlags m_pSerializerFlags;

        template <bool B, class T>
        struct SetterLookup
        {   
            // Implementation is not needed since a bool is specialized for true and false
        };

        // We will de-serialize enums given as string or unsigned integer
        template <class T>
        struct SetterLookup<true, T>
        {
            static Setter GetSetter()
            {
                return &SetEnum<T>;
            }
        };

        // This specialization is for non-enums and the type must have a setter
        template <class T>
        struct SetterLookup<false, T>
        {
            static Setter GetSetter()
            {
                return &Set<T>;
            }
            static Setter GetInt64AsNumberSetter()
            {
                return &SetInt64AsNumber<T>;
            }
        };

    };

    template<typename T>
    ErrorCode JsonHelper::Deserialize(T &object, /* [in] */ ByteBufferUPtr const &bytesUPtr, JsonSerializerFlags serializerFlags)
    {
        auto jsonReader = CreateJsonReader(*bytesUPtr);
        JsonReaderVisitor readerVisitor(jsonReader.get(), serializerFlags);

        SfResult hr = readerVisitor.Deserialize(object);
        if (hr < 0)
        {
            return ErrorCodeValue::SerializationError;
        }

        return ErrorCode::Success();
    }

    template<typename T>
    ErrorCode JsonHelper::Deserialize(
        std::vector<T> &object,
        /* [in] */ ByteBufferUPtr const &bytesUPtr,
        JsonSerializerFlags serializerFlags)
    {
        auto jsonReader = CreateJsonReader(*bytesUPtr);
        JsonReaderVisitor readerVisitor(jsonReader.get(), serializerFlags);

        SfResult hr = jsonReader->Read();
        if (hr < 0)
        {
            return ErrorCodeValue::SerializationError;
        }

        hr = readerVisitor.StartObject(nullptr);
        if (hr < 0)
        {
            return ErrorCodeValue::SerializationError;
        }

        hr = JsonReaderVisitor::SetArray<T>(&readerVisitor, &object);
        if (hr < 0)
        {
            return ErrorCodeValue::SerializationError;
        }

        return ErrorCodeValue::Success;
    }
}
