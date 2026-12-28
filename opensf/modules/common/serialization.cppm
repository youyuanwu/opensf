module;

#include "Common/FabricSerializer.h"
#include "Common/EnvironmentMap.h"

export module opensf.common.serialization;

// Parse delayed template bodies here, while the KTL stream types are visible.
template Common::ErrorCode Common::FabricSerializer::EstimateSize(
    Serialization::IFabricSerializable const &, size_t &);
template Common::SfStatus FabricSerializationHelper::Write<Serialization::FabricSerializable>(
    Serialization::FabricSerializable &);
template Common::SfStatus FabricSerializationHelper::Read<Serialization::FabricSerializable>(
    Serialization::FabricSerializable &);
template Serialization::Status FabricSerializationHelper::Write(
    std::unique_ptr<Serialization::FabricSerializable> &);
template Serialization::Status FabricSerializationHelper::Read(
    std::unique_ptr<Serialization::FabricSerializable> &, Serialization::FabricActivatorFunction);
template Common::SfStatus FabricSerializationHelper::Write<std::wstring, std::wstring>(
    std::map<std::wstring, std::wstring> &);
template Common::SfStatus FabricSerializationHelper::Read<std::wstring, std::wstring>(
    std::map<std::wstring, std::wstring> &);
template std::map<std::wstring, std::wstring>::~map();

// Clang can select this fragment's delayed map templates for package versions.
template std::wstring & Common::EnvironmentMap::operator[](std::wstring const &);
template Common::EnvironmentMap::const_iterator Common::EnvironmentMap::find(std::wstring const &) const;

export using ::ArrayUtility;
export using ::FabricSerializableTraits;
export using ::FabricSerializationHelper;
export using ::FabricSerializationStatus;
export using ::FabricSerializationTraits;

export namespace Serialization
{
    using ::Serialization::Status;
    using ::Serialization::Char;
    using ::Serialization::UChar;
    using ::Serialization::Int16;
    using ::Serialization::UInt16;
    using ::Serialization::Int32;
    using ::Serialization::UInt32;
    using ::Serialization::Int64;
    using ::Serialization::UInt64;
    using ::Serialization::FabricSerializable;
    using ::Serialization::IFabricSerializable;
    using ::Serialization::IFabricSerializableStream;
    using ::Serialization::FabricTypeInformation;
}

export namespace Common
{
    using ::Common::FabricSerializer;
    using ::Common::SfStatus;
}
