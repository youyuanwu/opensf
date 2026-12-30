module;

#include "Common/FabricSerializerImpl.h"
#include "Common/FabricSerializationHelper.h"

export module opensf.common.serialization;

export using ::ArrayPair;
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
    using ::Serialization::FabricActivatorFunction;
    using ::Serialization::FabricTypeInformation;
}

export namespace Common
{
    using ::Common::FabricSerializer;
    using ::Common::SfStatus;
}
