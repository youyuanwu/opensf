// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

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
        void JsonProperties(Common::JsonFields & fields) override \
        { \
            fields.Reflect(*this, json_base_fields); \
        } \
        __declspec (property(get=get_Kind)) KIND_ENUM_NAME::Enum Kind; \
        KIND_ENUM_NAME::Enum get_Kind() const { return kind_; } \
        JSON_TYPE_ACTIVATOR_METHOD(BASE_CLASS_NAME, KIND_ENUM_NAME::Enum, kind_, CreateSPtr) \
        static std::shared_ptr<BASE_CLASS_NAME> CreateSPtr(KIND_ENUM_NAME::Enum); \
    protected: \
        KIND_ENUM_NAME::Enum kind_; \
        static constexpr auto json_base_fields = std::tuple{ \
            "Kind", Common::JsonNumberMember<&BASE_CLASS_NAME::kind_>{}};
