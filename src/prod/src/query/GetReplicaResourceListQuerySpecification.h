//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

namespace Query
{
    class GetReplicaResourceListQuerySpecification
        : public SequentialQuerySpecification
        , public Common::TextTraceComponent<Common::TraceTaskCodes::Query>
    {
        DENY_COPY(GetReplicaResourceListQuerySpecification)
    public:
        GetReplicaResourceListQuerySpecification();

        Common::ErrorCode GetNext(
            QuerySpecificationSPtr const & previousQuerySpecification,
            /* [in] */ std::unordered_map<Query::QueryNames::Enum, ServiceModel::QueryResult> & queryResults,
            /* [in][out] */ ServiceModel::QueryArgumentMap & queryArgs,
            /* [out] */ Query::QuerySpecificationSPtr & nextQuery,
            /* [out] */ Transport::MessageUPtr & replyMessage) override;

        bool ShouldContinueSequentialQuery(
            Query::QuerySpecificationSPtr const & lastExecutedQuerySpecification,
            Common::ErrorCode const & error) override;
    };
}
