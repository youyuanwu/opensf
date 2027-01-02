// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "httpgateway/ComposeDeploymentData.h"

namespace HttpGateway
{
    class ComposeDeploymentsHandler
        : public RequestHandlerBase
        , public Common::TextTraceComponent<Common::TraceTaskCodes::HttpGateway>
    {
        DENY_COPY(ComposeDeploymentsHandler)

    public:
        ComposeDeploymentsHandler(HttpGatewayImpl & server);
        virtual ~ComposeDeploymentsHandler() {}

        Common::ErrorCode Initialize();

    private:
        void GetComposeDeploymentApiHandlers(std::vector<HandlerUriTemplate> & handlerUris);

        void GetAllComposeDeployments(Common::AsyncOperationSPtr const & thisSPtr);
        void OnGetAllComposeDeploymentsComplete(Common::AsyncOperationSPtr const &, bool);

        void GetComposeDeploymentById(Common::AsyncOperationSPtr const & thisSPtr);
        void OnGetComposeDeploymentByIdComplete(Common::AsyncOperationSPtr const &, bool);

        void DeleteComposeDeployment(Common::AsyncOperationSPtr const & thisSPtr);
        void OnDeleteComposeDeploymentComplete(Common::AsyncOperationSPtr const &, bool);

        void CreateComposeDeployment(Common::AsyncOperationSPtr const & thisSPtr);
        void OnCreateComposeDeploymentComplete(Common::AsyncOperationSPtr const &, bool);

        void UpgradeComposeDeployment(Common::AsyncOperationSPtr const & thisSPtr);
        void OnUpgradeComposeDeploymentComplete(Common::AsyncOperationSPtr const &, bool);

        void GetUpgradeProgress(Common::AsyncOperationSPtr const & thisSPtr);
        void OnGetUpgradeProgressComplete(Common::AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously);

        void RollbackComposeDeployment(Common::AsyncOperationSPtr const & thisSPtr);
        void OnRollbackComposeDeploymentComplete(Common::AsyncOperationSPtr const &, bool);
    };
}
