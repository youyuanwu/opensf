module;

#include "../AsyncCallback.h"
#include "Common/EnumJsonSerializer.h"
#include "Common/JsonWire.h"

// SF wire codecs for fixed schemas, independent of the legacy interface.
export module opensf.common.json.wire;

export namespace Common
{
    using ::Common::EnumJsonSerializer;
    using ::Common::JsonSerializerFlags;
    using ::Common::JsonAliasInput;
    using ::Common::JsonConditionalMember;
    using ::Common::JsonFlagsMember;
    using ::Common::JsonNumberCodec;
    using ::Common::JsonNumberMember;
    using ::Common::JsonOutputMember;
    using ::Common::JsonSimpleMapMember;
    using ::Common::JsonWireCodec;
    using ::Common::JsonWireMember;
}
