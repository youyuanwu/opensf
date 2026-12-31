// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Query.Types.h"
#include "Query.ReplyTypes.h"
#include "ServiceModel/QueryResultMacroDefinitions.h"
#include "ServiceModel/DeployedReplicaQueryResultHelpers.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Federation;
using namespace Query;
using namespace Reliability;
using namespace ReconfigurationAgentComponent;
using namespace ReconfigurationAgentComponent::Query;
using namespace Infrastructure;
using namespace ServiceModel;

QueryUtility::QueryUtility()
{
}

std::vector<EntityEntryBaseSPtr> QueryUtility::GetAllEntityEntries(
    ReconfigurationAgent & ra) const
{
    return ra.LocalFailoverUnitMapObj.GetAllFailoverUnitEntries(false);
}

std::vector<EntityEntryBaseSPtr> QueryUtility::GetEntityEntriesByFailoverUnitId(
    ReconfigurationAgent & ra,
    FailoverUnitId const & ftId) const
{
    std::vector<EntityEntryBaseSPtr> entities;
    auto entry = ra.LocalFailoverUnitMapObj.GetEntry(ftId);

    if (entry != nullptr)
    {
        entities.push_back(std::move(entry));
    }

    return entities;
}

void QueryUtility::SendErrorResponseForQuery(
    ReconfigurationAgent & ra,
    std::wstring const & activityId,
    Common::ErrorCode const & error,
    Federation::RequestReceiverContext & context)
{
    QueryResult result(error);
    auto msg = RSMessage::GetQueryReply().CreateMessage(result);
    ra.Federation.CompleteRequestReceiverContext(context, (std::move(msg)));

    RAEventSource::Events->QueryResponse(ra.NodeInstanceIdStr, activityId, error, 0);
}

void QueryUtility::SendResponseForGetServiceReplicaListDeployedOnNodeQuery(
    ReconfigurationAgent & ra,
    std::wstring const & activityId,
    std::vector<DeployedServiceReplicaQueryResult> && items,
    RequestReceiverContext & context)
{
    auto count = items.size();
    QueryResult result(std::move(items));
    auto message = RSMessage::GetQueryReply().CreateMessage(result);
    ra.Federation.CompleteRequestReceiverContext(context, (std::move(message)));

    RAEventSource::Events->QueryResponse(ra.NodeInstanceIdStr, activityId, ErrorCodeValue::Success, static_cast<std::uint64_t>(count));
}

void QueryUtility::SendResponseForGetDeployedServiceReplicaDetailQuery(
    ReconfigurationAgent & ra,
    DeployedServiceReplicaDetailQueryResult & deployedServiceReplicaDetailQueryResult,
    RequestReceiverContext & context)
{
    auto queryResult = ServiceModel::QueryResult(std::make_unique<DeployedServiceReplicaDetailQueryResult>(deployedServiceReplicaDetailQueryResult));
    auto message = RSMessage::GetQueryReply().CreateMessage(queryResult);
    ra.Federation.CompleteRequestReceiverContext(context, (std::move(message)));
}
