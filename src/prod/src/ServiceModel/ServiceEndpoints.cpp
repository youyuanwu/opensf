#include "ServiceModel/ServiceEndpoints.h"

import std;
import opensf.common.error;
import opensf.json;

using namespace Common;
using namespace ServiceModel;

ErrorCode ServiceEndpoints::ToJsonString(std::wstring & output) const
{
    auto text = opensf::json::write_wire(*this);
    if (!text) { return ErrorCodeValue::SerializationError; }
    output = std::move(*text);
    return ErrorCode::Success();
}

ErrorCode ServiceEndpoints::FromJsonString(std::wstring const & input)
{
    auto endpoints = opensf::json::read_wire_string_map<"Endpoints">(input);
    if (!endpoints) { return ErrorCodeValue::SerializationError; }
    Endpoints.merge(*endpoints);
    return ErrorCode::Success();
}
