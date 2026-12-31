// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FormatHandler.h"
#include "Common/Global.h"
#include "Common/ScopedHeap.h"
#include "Common/StringUtility.h"
#include "ServiceModel/PublicApiList.h"
#include "ServiceModel/Query/QueryResourceProperties.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.fabrictypes.internal;
import opensf.servicemodel.query;

using namespace Common;
using namespace ::Query;
using namespace ServiceModel;

QueryArgumentMap::QueryArgumentMap()
    : queryArgumentMap_()
{}

void QueryArgumentMap::Insert(std::wstring const & key, std::wstring const & value)
{
    queryArgumentMap_.insert(std::make_pair(QueryArgumentMapKey(key), value));
}

std::wstring QueryArgumentMap::operator[](std::wstring const & key) const
{
    std::wstring value;
    TryGetValue(key, value);
    return value;
}

bool QueryArgumentMap::ContainsKey(std::wstring const & key) const
{
    return queryArgumentMap_.find(QueryArgumentMapKey(key)) != queryArgumentMap_.end();
}

void QueryArgumentMap::Erase(std::wstring const & key)
{
    queryArgumentMap_.erase(QueryArgumentMapKey(key));
}

std::wstring QueryArgumentMap::FirstKey()
{
    return queryArgumentMap_.begin()->first.Key;
}

bool QueryArgumentMap::TryGetValue(std::wstring const & key, /* [out] */ std::wstring & value) const
{
    auto entry = queryArgumentMap_.find(QueryArgumentMapKey(key));
    if (entry == queryArgumentMap_.end()) { return false; }
    value = entry->second;
    return true;
}


bool QueryArgumentMap::TryGetInt64(std::wstring const & key, /* [out] */ std::int64_t & value) const
{
    std::wstring foundValueString;

    if (TryGetValue(key, foundValueString))
    {
        // Convert to int64
        auto int64Parser = StringUtility::ParseIntegralString<std::int64_t, true>();

        // Return true if it was able to be parsed.
        return int64Parser.Try(foundValueString, value, 0);
    }

    return false;
}

bool QueryArgumentMap::TryGetValue(std::wstring const & key, /* [out] */ std::int64_t & value) const
{
    std::wstring stringVal;
    if (TryGetValue(key, stringVal))
    {
        if (Common::TryParseInt64(stringVal, value))
        {
            return true;
        }
    }

    return false;
}

Common::ErrorCode QueryArgumentMap::GetInt64(std::wstring const & key, /* [out] */ std::int64_t & value) const
{
    std::wstring foundValueString;
    bool valueIsFound = TryGetValue(key, foundValueString);

    if (!valueIsFound)
    {
        return ErrorCodeValue::NotFound;
    }

    // Convert to int64
    auto int64Parser = StringUtility::ParseIntegralString<std::int64_t, true>();

    if (int64Parser.Try(foundValueString, value, 0))
    {
        return ErrorCodeValue::Success;
    }
    else
    {
        return ErrorCodeValue::InvalidArgument;
    }
}

Common::ErrorCode QueryArgumentMap::GetBool(std::wstring const & key, /* [out] */ bool & value) const
{
    std::wstring foundValueString;
    bool valueIsFound = TryGetValue(key, foundValueString);

    if (!valueIsFound)
    {
        return ErrorCodeValue::NotFound;
    }

    // TryFromWString returns true if it was able to be parsed.
    if (StringUtility::TryFromWString<bool>(foundValueString, value))
    {
        return ErrorCodeValue::Success;
    }
    else
    {
        return ErrorCodeValue::InvalidArgument;
    }
}

bool QueryArgumentMap::TryGetBool(std::wstring const & key, /* [out] */ bool & value) const
{
    std::wstring foundValueString;
    bool valueIsFound = TryGetValue(key, foundValueString);

    if (valueIsFound)
    {
        // Return true if it was able to be parsed.
        return StringUtility::TryFromWString<bool>(foundValueString, value);
    }

    return false;
}

bool QueryArgumentMap::TryGetValue(std::wstring const & key, /* [out] */ Guid & value) const
{
    std::wstring stringVal;
    if (!TryGetValue(key, stringVal))
    {
        return false;
    }

    if (stringVal.empty())
    {
        return false;
    }

    if (!Guid::TryParse(stringVal, value))
    {
        return false;
    }

    return true;
}

bool QueryArgumentMap::TryGetPartitionId(/* [out] */ Guid & value) const
{
    return TryGetValue(QueryResourceProperties::Partition::PartitionId, value);
}

bool QueryArgumentMap::TryGetReplicaId(/* [out] */ std::int64_t & value) const
{
    return TryGetValue(QueryResourceProperties::Replica::ReplicaId, value);
}

void QueryArgumentMap::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ FABRIC_STRING_PAIR_LIST & publicNodeQueryArgs) const
{
    auto const count = CheckedPublicApiCount(queryArgumentMap_.size());
    if (count == 0)
    {
        publicNodeQueryArgs = {};
        return;
    }

    auto argsArray = heap.AddArray<FABRIC_STRING_PAIR>(count);
    std::size_t i = 0;
    for (auto const & [key, value] : queryArgumentMap_)
    {
        argsArray[i].Name = heap.AddString(key.Key);
        argsArray[i].Value = heap.AddString(value);
        ++i;
    }
    publicNodeQueryArgs.Count = count;
    publicNodeQueryArgs.Items = argsArray.GetRawArray();
}

void QueryArgumentMap::WriteTo(TextWriter & w, FormatOptions const &) const
{
    for (auto itr = queryArgumentMap_.begin(); itr != queryArgumentMap_.end(); ++itr)
    {
        w.Write("{0}:{1} ", itr->first.Key, itr->second);
    }
}

std::string QueryArgumentMap::AddField(Common::TraceEvent &traceEvent, std::string const& name)
{
    traceEvent.AddField<std::wstring>(name);
    return std::string();
}

void QueryArgumentMap::FillEventData(TraceEventContext &context) const
{
    std::wstring string;
    StringWriter writer(string);

    for (auto itr = queryArgumentMap_.begin(); itr != queryArgumentMap_.end(); ++itr)
    {
        writer.Write("{0}:{1} ", itr->first.Key, itr->second);
    }

    context.WriteCopy(string);
}
