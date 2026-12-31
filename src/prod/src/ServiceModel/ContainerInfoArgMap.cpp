// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.servicemodel.query;

using namespace Common;
using namespace ServiceModel;

ContainerInfoArgMap::ContainerInfoArgMap(){ }

ContainerInfoArgMap::~ContainerInfoArgMap(){ }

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
