// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class QueryPagingDescription;
    typedef std::unique_ptr<QueryPagingDescription> QueryPagingDescriptionUPtr;

    class QueryPagingDescription
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
        DENY_COPY(QueryPagingDescription)

    public:
        QueryPagingDescription();

        QueryPagingDescription(QueryPagingDescription && other) = default;
        QueryPagingDescription & operator = (QueryPagingDescription && other) = default;

        ~QueryPagingDescription() = default;

        __declspec(property(get = get_ContinuationToken, put = set_ContinuationToken)) std::wstring const & ContinuationToken;
        std::wstring const & get_ContinuationToken() const { return continuationToken_; }
        void set_ContinuationToken(std::wstring && continuationToken) { continuationToken_ = std::move(continuationToken); }
        void set_ContinuationToken(std::wstring const & continuationToken) { continuationToken_ = continuationToken; }

        __declspec(property(get = get_MaxResults, put = set_MaxResults)) std::int64_t MaxResults;
        std::int64_t get_MaxResults() const { return maxResults_; }
        void set_MaxResults(std::int64_t maxResults) { if (maxResults > 0) { maxResults_ = maxResults; } } // Do not allow setting of negative numbers

        Common::ErrorCode FromPublicApi(FABRIC_QUERY_PAGING_DESCRIPTION const & pagingDescription);
        void ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_QUERY_PAGING_DESCRIPTION &) const;

        void SetQueryArguments(/* [in][out] */ QueryArgumentMap & argMap) const;

        // Fills out this object with values from argMap
        Common::ErrorCode GetFromArgumentMap(QueryArgumentMap const & argMap);

        // Return success if maxResults not found, or found and successfully parsed (is a positive number)
        // Otherwise, return ErrorCodeValue::InvalidArgument
        // If a maxResults has been found and successfully parsed, then add an entry into argMap.
        static Common::ErrorCode TryGetMaxResultsFromArgumentMap(
            QueryArgumentMap const & argMap,
            /* [out] */ std::int64_t & maxResultsOut,
            std::wstring const & activityId = std::wstring(),
            std::wstring const & operationName = std::wstring());

        static const std::int64_t MaxResultsDefaultValue = std::numeric_limits<std::int64_t>::max();

        FABRIC_FIELDS_02(
            continuationToken_,
            maxResults_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    private:
        std::wstring continuationToken_;
        std::int64_t maxResults_;

    public:
        static constexpr auto json_fields = std::tuple{
            "ContinuationToken", &QueryPagingDescription::continuationToken_,
            "MaxResults", Common::JsonWireMember<&QueryPagingDescription::maxResults_>{}};
    };
}
