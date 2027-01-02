// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.error;
import opensf.json;
import opensf.servicemodel.query;

using namespace Common;
using namespace ServiceModel;

ErrorCode ContainerInfoArgMap::ToJsonString(std::wstring & json) const
{
    auto text = opensf::json::write_legacy_string_map<"ContainerInfoArgMap">(containerInfoArgMap_);
    if (!text) { return ErrorCodeValue::SerializationError; }
    json = std::move(*text);
    return ErrorCode::Success();
}

ErrorCode ContainerInfoArgMap::FromJsonString(std::wstring const & json)
{
    auto values = opensf::json::read_legacy_string_map<"ContainerInfoArgMap">(json);
    if (!values) { return ErrorCodeValue::SerializationError; }
    containerInfoArgMap_ = std::move(*values);
    return ErrorCode::Success();
}

void ContainerInfoArgMap::Insert(std::wstring const & key, std::wstring const & value)
{
    containerInfoArgMap_.insert(std::make_pair(key, value));
}

std::wstring ContainerInfoArgMap::GetValue(std::wstring const & key)
{
    std::wstring value;
    auto entry = containerInfoArgMap_.find(key);
    if (entry != containerInfoArgMap_.end())
    {
        value = entry->second;
    }

    return value;
}

bool ContainerInfoArgMap::ContainsKey(std::wstring const & key)
{
    return containerInfoArgMap_.find(key) != containerInfoArgMap_.end();
}

void ContainerInfoArgMap::Erase(std::wstring const & key)
{
    containerInfoArgMap_.erase(key);
}
