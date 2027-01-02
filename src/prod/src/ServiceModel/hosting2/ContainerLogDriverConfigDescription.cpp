// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.error;
import opensf.json;
import opensf.servicemodel.hosting;

using namespace Common;
using namespace ServiceModel;

ErrorCode ContainerLogDriverConfigDescription::FromJsonString(std::wstring const & json)
{
    auto values = opensf::json::read_legacy_string_map<"Config">(json);
    if (!values) { return ErrorCodeValue::SerializationError; }
    Config = std::move(*values);
    return ErrorCode::Success();
}
