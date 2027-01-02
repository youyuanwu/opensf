// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace HttpGateway
{
    //
    // Application names are in URI format themselves. So this class changes the name to an ID
    // which can be used to identify this application instance in the REST URI.
    //
    class DeployedApplicationQueryResultWrapper : public ServiceModel::DeployedApplicationQueryResult
    {
    public:
        DeployedApplicationQueryResultWrapper() = default;

        DeployedApplicationQueryResultWrapper(ServiceModel::DeployedApplicationQueryResult & applicationQueryResult)
            : DeployedApplicationQueryResult(std::move(applicationQueryResult))
        {
            Common::NamingUri::FabricNameToId(ApplicationName, applicationId_);
        }

        DeployedApplicationQueryResultWrapper(DeployedApplicationQueryResultWrapper && other) = default;

        DeployedApplicationQueryResultWrapper(ServiceModel::DeployedApplicationQueryResult & applicationQueryResult, bool useDelimiter)
            : DeployedApplicationQueryResult(std::move(applicationQueryResult))
        {
            Common::NamingUri::FabricNameToId(ApplicationName, useDelimiter, applicationId_);
        }

    private:
        std::wstring applicationId_;

    public:
        static constexpr auto json_fields = std::tuple_cat(
            std::tuple{"Id", &DeployedApplicationQueryResultWrapper::applicationId_},
            ServiceModel::DeployedApplicationQueryResult::json_fields);
    };

    // Used to serialize results in REST
    // This is a macro that defines type DeployedApplicationPagedListWrapper
    QUERY_JSON_LIST(DeployedApplicationPagedListWrapper, DeployedApplicationQueryResultWrapper)
}
