// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

//
// Macros that define the helper method for serializing/deserializing an object
//

#define BEGIN_JSON_SERIALIZABLE_PROPERTIES()                                                                                                        \
    struct IsSerializable { };                                                                                                                      \
    Common::SfResult VisitSerializable(Common::JsonWriterVisitor *writer, Common::JsonReaderVisitor *reader, bool newObject = true, bool conditional = true) \
    {                                                                                                                                               \
        Common::SfResult hr = Common::HResultValues::Success;                                                                                                                          \
        if(newObject) {                                                                                                                             \
            hr = (writer != nullptr) ? writer->StartObject(nullptr, conditional) : reader->StartObject(nullptr, conditional) ;                      \
            if (hr < 0) return hr;                                                                                                               \
        }

#define SERIALIZABLE_PROPERTY_CHAIN()                                                                           \
        hr = __super::VisitSerializable(writer, reader, false, conditional);                                    \
        if (hr < 0) return hr;

#define SERIALIZABLE_PROPERTY_READ(Name, Member)                                                                \
        else                                                                                                    \
        {                                                                                                       \
            hr = Common::JsonReaderVisitor::Dispatch(*reader, Name, (Member), conditional);                     \
        }                                                                                                       \
        if (hr < 0) return hr;

#define SERIALIZABLE_PROPERTY(Name, Member)                                                                     \
        if (writer != nullptr)                                                                                  \
        {                                                                                                       \
            hr = Common::JsonWriterVisitor::Dispatch(*writer, Name, (Member), conditional);                     \
        }                                                                                                       \
        SERIALIZABLE_PROPERTY_READ(Name, Member)                                                                \

#define SERIALIZABLE_PROPERTY_SIMPLE_MAP(Name, Member)                                                          \
        if (writer != nullptr)                                                                                  \
        {                                                                                                       \
            hr = writer->VisitSimpleMap(Common::WStringLiteral(Name).begin(), (Member), conditional);           \
        }                                                                                                       \
        SERIALIZABLE_PROPERTY_READ(Name, Member)                                                                \

#define SERIALIZABLE_PROPERTY_SIMPLE_MAP_IF(Name, Member, Conditional)                                                                  \
    if (writer != nullptr)                                                                                                              \
    {                                                                                                                                   \
        hr = writer->VisitSimpleMap(Common::WStringLiteral(Name).begin(), (Member), conditional ? Conditional : conditional);           \
    }                                                                                                                                   \
    SERIALIZABLE_PROPERTY_READ(Name, Member)                                                                                            \


#define SERIALIZE_CONSTANT_IF(Name, ConstantValue, Conditional)                                                                \
        if (writer != nullptr)                                                                                                 \
        {                                                                                                                      \
            hr = Common::JsonWriterVisitor::Dispatch(*writer, Name, ConstantValue, conditional ? Conditional : conditional);   \
        }                                                                                                                      \
        if (hr < 0) return hr;


#define SERIALIZABLE_PROPERTY_IF(Name, Member, Conditional)                                                             \
        if (writer != nullptr)                                                                                          \
        {                                                                                                               \
            hr = Common::JsonWriterVisitor::Dispatch(*writer, Name, (Member), conditional ? Conditional : conditional); \
        }                                                                                                               \
        else                                                                                                            \
        {                                                                                                               \
            hr = Common::JsonReaderVisitor::Dispatch(*reader, Name, (Member), conditional ? Conditional : conditional); \
        }                                                                                                               \
        if (hr < 0) return hr;

#define SERIALIZABLE_PROPERTY_INT64_AS_NUM_IF(Name, Member, Conditional)                                                               \
        if (writer != nullptr)                                                                                                         \
        {                                                                                                                              \
            hr = Common::JsonWriterVisitor::Dispatch_Int64AsNum(*writer, Name, (Member), conditional ? Conditional : conditional);     \
        }                                                                                                                              \
        else                                                                                                                           \
        {                                                                                                                              \
            hr = Common::JsonReaderVisitor::Dispatch_Int64AsNum(*reader, Name, (Member), conditional ? Conditional : conditional);     \
        }                                                                                                                              \
        if (hr < 0) return hr;

#define SERIALIZABLE_PROPERTY_ENUM(Name, Member)                                                                \
        SERIALIZABLE_PROPERTY_ENUM_IF(Name, Member, true)

#define SERIALIZABLE_PROPERTY_ENUM_IF(Name, Member, Conditional)                                                \
        if (writer != nullptr)                                                                                  \
        {                                                                                                       \
            if (writer->Flags & Common::JsonSerializerFlags::EnumInStringFormat)                                \
            {                                                                                                   \
                std::wstring tmp;                                                                               \
                auto error = Common::EnumToWString(Member, tmp);                                                \
                if (!error.IsSuccess()) { return error.ToHResult(); }                                           \
                hr = Common::JsonWriterVisitor::Dispatch(*writer, Name, tmp, conditional ? Conditional : conditional); \
            }                                                                                                   \
            else                                                                                                \
            {                                                                                                   \
                hr = Common::JsonWriterVisitor::Dispatch(*writer, Name, static_cast<std::int32_t>(Member), conditional ? Conditional : conditional); \
            }                                                                                                   \
        }                                                                                                       \
        else                                                                                                    \
        { /* This can deserialize both enum's sent as number and string */                                      \
            hr = Common::JsonReaderVisitor::Dispatch(*reader, Name, Member, conditional ? Conditional : conditional); \
        }                                                                                                       \
        if (hr < 0) return hr;

#define SERIALIZABLE_PROPERTY_ENUMP(Name, Member)                                                               \
        SERIALIZABLE_PROPERTY(Name, (std::shared_ptr<std::int32_t>&)Member)                                              \

#define END_JSON_SERIALIZABLE_PROPERTIES()                                                                      \
        if (!newObject) { return hr; }                                                                          \
        return (writer != nullptr) ? writer->EndObject(conditional) : reader->EndObject(conditional) ;          \
    }                                                                                                           \
                                                                                                                \
    virtual Common::SfResult FromJson(Common::JsonReaderVisitor &reader, bool newObject = true, bool conditional = true) \
    {                                                                                                           \
        return VisitSerializable(nullptr, &reader, newObject, conditional);                                     \
    }                                                                                                           \
                                                                                                                \
    virtual Common::SfResult ToJson(Common::JsonWriterVisitor &writer, bool newObject = true, bool conditional = true)   \
    {                                                                                                           \
        return VisitSerializable(&writer, nullptr, newObject, conditional);                                     \
    }

//
// Macro for registering the type activation method. The method should be of the signature below. The type
// information is identified by the enum field given below.
// static std::shared_ptr<BASE_TYPE> ACTIVATOR_METHOD(ENUM_TYPE)
//

#define JSON_TYPE_ACTIVATOR_METHOD(BASE_TYPE, ENUM_TYPE, DESCRIMINATOR_MEMBER_NAME, ACTIVATOR_METHOD)            \
    static std::shared_ptr<BASE_TYPE> JsonTypeActivator(int Kind)                                                \
    {                                                                                                            \
        return ACTIVATOR_METHOD((ENUM_TYPE)Kind);                                                                \
    }                                                                                                            \
    int GetActivatorDiscriminatorValue()                                                                         \
    {                                                                                                            \
        return static_cast<int>(this->DESCRIMINATOR_MEMBER_NAME);                                                \
    }

//
// Macros to define a class that can serialize/deserialize enums to/from string.
//
#define BEGIN_DECLARE_ENUM_JSON_SERIALIZER(EnumName)    \
struct EnumToStringSerializer                           \
{                                                                   \
    static const Common::StringEnumPair<EnumName>* Get()            \
    {                                                               \
        static const Common::StringEnumPair<EnumName> pairs[] = {

#define ADD_ENUM_VALUE(EnumValue)                                   \
            {COMMON_WSTRINGIFY_I(EnumValue), EnumValue},

#define END_DECLARE_ENUM_SERIALIZER()                               \
            {nullptr}                                               \
        };                                                          \
        return pairs;                                               \
    }                                                               \
};                                                                  \
                                                                    \
/* Having these as inline functions helps us define these without explicitly \
 * getting the namespace name as input                              \
 */                                                                 \
inline Common::ErrorCode EnumToString(Enum &enumVal, /* [out] */ std::wstring &enumString)   \
{                                                                       \
    return Common::EnumToWStringHelper(enumVal, enumString, EnumToStringSerializer::Get());       \
}                                                                       \
inline Common::ErrorCode EnumFromString(std::wstring const &enumString, /* [out] */ Enum &enumVal)\
{                                                                                           \
    return Common::WStringToEnumHelper(enumString, enumVal, EnumToStringSerializer::Get());        \
}

#define DEFINE_ENUM_JSON_SERIALIZER(EnumName)

#define BEGIN_DEFINE_IDL_ENUM_JSON_SERIALIZER(EnumName)                 \
    template<>                                                          \
    struct EnumJsonSerializer<EnumName>                                 \
    {                                                                   \
        static const bool Marker = true;                                \
                                                                        \
        static const StringEnumPair<EnumName>* Get()                    \
        {                                                               \
            static const StringEnumPair<EnumName> pairs[] = {

#define ADD_IDL_ENUM_VALUE(EnumValue, EnumString)              \
            {EnumString, EnumValue},

#define END_DEFINE_IDL_ENUM_SERIALIZER()                               \
            {nullptr}                                                  \
            };                                                         \
        return pairs;                                                  \
        }                                                              \
    };

// Mandatory members for a base class that can be both binary
// and JSON deserialized into derived classes
//
#define KIND_ACTIVATOR_BASE_CLASS(BASE_CLASS_NAME, KIND_ENUM_NAME) \
    public: \
        BASE_CLASS_NAME() : kind_(KIND_ENUM_NAME::Invalid) { } \
        BASE_CLASS_NAME(KIND_ENUM_NAME::Enum kind) : kind_(kind) { } \
    public: \
        FABRIC_FIELDS_01(kind_) \
        virtual Common::SfStatus GetTypeInformation(/* [out] */ Serialization::FabricTypeInformation &) const; \
        static Serialization::IFabricSerializable * FabricSerializerActivator(Serialization::FabricTypeInformation); \
    public: \
    BEGIN_JSON_SERIALIZABLE_PROPERTIES() \
        SERIALIZABLE_PROPERTY(ServiceModel::Constants::Kind, kind_) \
    END_JSON_SERIALIZABLE_PROPERTIES() \
    public: \
        __declspec (property(get=get_Kind)) KIND_ENUM_NAME::Enum Kind; \
        KIND_ENUM_NAME::Enum get_Kind() const { return kind_; } \
        JSON_TYPE_ACTIVATOR_METHOD(BASE_CLASS_NAME, KIND_ENUM_NAME::Enum, kind_, CreateSPtr) \
        static std::shared_ptr<BASE_CLASS_NAME> CreateSPtr(KIND_ENUM_NAME::Enum); \
    protected: \
        KIND_ENUM_NAME::Enum kind_; \
