// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstdint>
#include "Common/FormatHandler.h"
#include "Common/Global.h"
#include "Common/ScopedHeap.h"
#include "ServiceModel/Query/QueryResourceProperties.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.fabrictypes;
import opensf.servicemodel.query;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace ::Query;
using namespace ServiceModel;

class TestQueryRequestParameterParserUtility
{
protected:
    void Insert(
        std::wstring key,
        std::wstring value)
    {
        queryArgumentMap_.Insert(key, value);
    }

    void Insert(
        std::wstring fieldName,
        std::int64_t value)
    {
        auto stringValue = wformatString(value);
        queryArgumentMap_.Insert(fieldName, stringValue);
    }

    void Insert(
        std::wstring fieldName,
        Guid value)
    {
        auto stringValue = wformatString(value);
        queryArgumentMap_.Insert(fieldName, stringValue);
    }

    bool TryGetValue(std::wstring key, std::wstring & outVal) const
    {
        return queryArgumentMap_.TryGetValue(key, outVal);
    }

    bool TryGetValue(std::wstring key, std::int64_t & outVal) const
    {
        return queryArgumentMap_.TryGetValue(key, outVal);
    }

    bool TryGetValue(std::wstring key, Guid & outVal) const
    {
        return queryArgumentMap_.TryGetValue(key, outVal);
    }

    bool TryGetPartitionId(Guid & outVal) const
    {
        return queryArgumentMap_.TryGetPartitionId(outVal);
    }

    bool TryGetReplicaId(std::int64_t & outVal) const
    {
        return queryArgumentMap_.TryGetReplicaId(outVal);
    }

protected:
    QueryArgumentMap queryArgumentMap_;
};

namespace Unit
{

namespace TestQueryRequestParameterParserUtilitySuite
{
struct Cases : TestQueryRequestParameterParserUtility
{
    void WithStringValue();
    void WithMissingStringValue();
    void WithInt64Value();
    void WithMissingInt64Value();
    void WithInvalidInt64FormatValue();
    void WithGuidValue();
    void WithMissingGuidValue();
    void WithEmptyStringGuidValue();
    void WithInvalidGuidStringValue();
    void WithPartitionId();
    void WithReplicaId();
};

void Cases::WithStringValue()
{
    auto key = L"key";
    auto inputVal = L"applicationName";
    Insert(key, inputVal);

    std::wstring outVal;
    expect(TryGetValue(key, outVal)) << fatal;
    expect(inputVal == outVal) << fatal;
}

void Cases::WithMissingStringValue()
{
    auto key = L"key";
    std::wstring outVal;

    expect(!(TryGetValue(key, outVal))) << fatal;
    expect(outVal.empty()) << fatal;
}

void Cases::WithInt64Value()
{
    auto key = L"key";
    std::int64_t inputVal = 123456789;
    Insert(key, inputVal);
    std::int64_t outVal;

    expect(TryGetValue(key, outVal)) << fatal;
    expect(inputVal == outVal) << fatal;
}

void Cases::WithMissingInt64Value()
{
    auto key = L"key";
    std::int64_t outVal;

    expect(!TryGetValue(key, outVal)) << fatal;
}

void Cases::WithInvalidInt64FormatValue()
{
    auto key = L"key";
    std::wstring inputVal = L"invalidFormatValue";
    Insert(key, inputVal);
    std::int64_t outVal;
     
    expect(!TryGetValue(key, outVal)) << fatal;
}

void Cases::WithGuidValue()
{
    auto key = L"key";
    auto inputVal = Guid::NewGuid();
    Insert(key, inputVal);
    Guid outVal;

    expect(TryGetValue(key, outVal)) << fatal;
    expect(inputVal == outVal) << fatal;
}

void Cases::WithMissingGuidValue()
{
    auto key = L"key";
    Guid outVal;

    expect(!(TryGetValue(key, outVal))) << fatal;
}

void Cases::WithEmptyStringGuidValue()
{
    auto key = L"key";
    std::wstring inputVal = L"";
    Insert(key, inputVal);
    Guid outVal;

    expect(!(TryGetValue(key, outVal))) << fatal;
}

void Cases::WithInvalidGuidStringValue()
{
    auto key = L"key";
    auto inputVal = L"invalidFormatValue";
    Insert(key, inputVal);
    Guid outVal;

    expect(!(TryGetValue(key, outVal))) << fatal;
}

void Cases::WithPartitionId()
{
    auto inputVal = Guid::NewGuid();
    Insert(QueryResourceProperties::Partition::PartitionId, inputVal);
    Guid outVal;

    expect(TryGetPartitionId(outVal)) << fatal;
    expect(inputVal == outVal) << fatal;
}

void Cases::WithReplicaId()
{
    std::int64_t inputVal = 123456789;
    Insert(QueryResourceProperties::Replica::ReplicaId, inputVal);
    std::int64_t outVal;

    expect(TryGetReplicaId(outVal)) << fatal;
    expect(inputVal == outVal) << fatal;
}

static const boost::ut::suite<"Unit/TestQueryRequestParameterParserUtilitySuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestQueryRequestParameterParserUtilitySuite/NetworkResultUsesHeapOwnedStrings"_test = []
    {
        ScopedHeap heap;
        FABRIC_DEPLOYED_NETWORK_CODE_PACKAGE_QUERY_RESULT_ITEM item{};
        {
            DeployedNetworkCodePackageQueryResult source(
                L"fabric:/app", L"net", L"code", L"1.0", L"manifest", L"activation", L"container", L"10.0.0.1");
            source.ToPublicApi(heap, item);
        }
        DeployedNetworkCodePackageQueryResult restored;
        expect(restored.FromPublicApi(item).IsSuccess()) << fatal;
        expect(restored.get_ApplicationName() == L"fabric:/app");
        expect(restored.get_ContainerId() == L"container");
        expect(restored.get_ContainerAddress() == L"10.0.0.1");
        item.ContainerId = nullptr;
        expect(restored.FromPublicApi(item).IsError(ErrorCodeValue::ArgumentNull));
    };

    "Unit/TestQueryRequestParameterParserUtilitySuite/WithStringValue"_test = [] { Cases().WithStringValue(); };
    "Unit/TestQueryRequestParameterParserUtilitySuite/WithMissingStringValue"_test = [] { Cases().WithMissingStringValue(); };
    "Unit/TestQueryRequestParameterParserUtilitySuite/WithInt64Value"_test = [] { Cases().WithInt64Value(); };
    "Unit/TestQueryRequestParameterParserUtilitySuite/WithMissingInt64Value"_test = [] { Cases().WithMissingInt64Value(); };
    "Unit/TestQueryRequestParameterParserUtilitySuite/WithInvalidInt64FormatValue"_test = [] { Cases().WithInvalidInt64FormatValue(); };
    "Unit/TestQueryRequestParameterParserUtilitySuite/WithGuidValue"_test = [] { Cases().WithGuidValue(); };
    "Unit/TestQueryRequestParameterParserUtilitySuite/WithMissingGuidValue"_test = [] { Cases().WithMissingGuidValue(); };
    "Unit/TestQueryRequestParameterParserUtilitySuite/WithEmptyStringGuidValue"_test = [] { Cases().WithEmptyStringGuidValue(); };
    "Unit/TestQueryRequestParameterParserUtilitySuite/WithInvalidGuidStringValue"_test = [] { Cases().WithInvalidGuidStringValue(); };
    "Unit/TestQueryRequestParameterParserUtilitySuite/WithPartitionId"_test = [] { Cases().WithPartitionId(); };
    "Unit/TestQueryRequestParameterParserUtilitySuite/WithReplicaId"_test = [] { Cases().WithReplicaId(); };
};
}

}
