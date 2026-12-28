#pragma once

#define DEFINE_IDENTIFIER_TYPE(TypeName, Kind) \
    Kind::Enum TypeName::Type() const { return type_; } \
    Serialization::Status TypeName::GetTypeInformation( \
        Serialization::FabricTypeInformation & typeInformation) const \
    { \
        typeInformation.buffer = reinterpret_cast<Serialization::UChar const *>(&type_); \
        typeInformation.length = sizeof(type_); \
        return FabricSerializationStatus::Success; \
    }
