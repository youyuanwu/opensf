module;

#include "Common/JsonInterface.h"

export module opensf.common.json.interfaces;

export namespace Common
{
    using ::Common::IJsonReader;
    using ::Common::IJsonWriter;
    using ::Common::JsonTokenType;
    using enum ::Common::JsonTokenType;
}
