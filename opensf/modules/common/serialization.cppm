module;

#include "Common/FabricSerializer.h"
#include "Common/EnvironmentMap.h"

export module opensf.common.serialization;

// Parse delayed template bodies here, while the KTL stream types are visible.
template Common::ErrorCode Common::FabricSerializer::EstimateSize(
    Serialization::IFabricSerializable const &, size_t &);
template NTSTATUS FabricSerializationHelper::Write<Serialization::FabricSerializable>(
    Serialization::FabricSerializable &);
template NTSTATUS FabricSerializationHelper::Read<Serialization::FabricSerializable>(
    Serialization::FabricSerializable &);
template NTSTATUS FabricSerializationHelper::Write<std::wstring, std::wstring>(
    std::map<std::wstring, std::wstring> &);
template NTSTATUS FabricSerializationHelper::Read<std::wstring, std::wstring>(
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

// The field and primitive serialization macros name these original SDK types.
export using ::NTSTATUS;
export using ::CHAR;
export using ::UCHAR;
export using ::SHORT;
export using ::USHORT;
export using ::LONG;
export using ::ULONG;
export using ::LONG64;
export using ::ULONG64;

export namespace Serialization
{
    using ::Serialization::FabricSerializable;
    using ::Serialization::IFabricSerializable;
    using ::Serialization::IFabricSerializableStream;
    using ::Serialization::FabricTypeInformation;
}

export namespace Common
{
    using ::Common::FabricSerializer;
}
