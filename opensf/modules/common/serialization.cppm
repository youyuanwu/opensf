module;

#include "Common/FabricSerializer.h"

export module opensf.common.serialization;

// Parse the template body here, while the KTL stream types are visible.
template Common::ErrorCode Common::FabricSerializer::EstimateSize(
    Serialization::IFabricSerializable const &, size_t &);

export namespace Serialization
{
    using ::Serialization::FabricSerializable;
    using ::Serialization::IFabricSerializable;
    using ::Serialization::FabricTypeInformation;
}

export namespace Common
{
    using ::Common::FabricSerializer;
}
