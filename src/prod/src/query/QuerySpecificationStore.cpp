// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <map>
#include "Common/AssertWF.h"
#include "Common/Global.h"
#include "Common/macro.h"
#include "ServiceModel/Query/QueryNames.h"

import std;
import opensf.common.tracing;
import opensf.query.specifications;

using namespace std;
using namespace Query;
using namespace Common;
using namespace ServiceModel;

QuerySpecificationStore::QuerySpecificationStore()
{
    Initialize();
}

void QuerySpecificationStore::Initialize()
{
    auto specificationsVector = move(QuerySpecification::CreateSpecifications());

    for(auto i = 0; i < specificationsVector.size(); ++i)
    {
        ASSERT_IF(
            specifications_.find(specificationsVector[i]->QuerySpecificationId) != specifications_.end(),
            "QuerySpecificationId {0} is specified for more than one query specification",
            specificationsVector[i]->QuerySpecificationId);

        specifications_[specificationsVector[i]->QuerySpecificationId] = specificationsVector[i];
    }
}

QuerySpecificationStore& QuerySpecificationStore::Get()
{
    static auto store = make_global<QuerySpecificationStore>();
    return *store;
}

QuerySpecificationSPtr QuerySpecificationStore::GetSpecification(
    QueryNames::Enum queryName,
    QueryArgumentMap const & queryArgs)
{
    auto specificationId = QuerySpecification::GetSpecificationId(queryName, queryArgs);

    auto iter = specifications_.find(specificationId);
    if (iter == specifications_.end())
    {
        return nullptr;
    }

    return iter->second;
}
