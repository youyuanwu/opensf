#pragma once

#include <cstddef>

#define DEFINE_IDENTIFIER_TYPE(TypeName, Kind) \
    Kind::Enum TypeName::Type() const { return type_; } \
    Common::SfStatus TypeName::GetTypeInformation( \
        Serialization::FabricTypeInformation & typeInformation) const \
    { \
        typeInformation.buffer = reinterpret_cast<std::byte const *>(&type_); \
        typeInformation.length = sizeof(type_); \
        return FabricSerializationStatus::Success; \
    }
