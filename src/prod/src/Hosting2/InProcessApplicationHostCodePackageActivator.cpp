// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Hosting2/InProcessHostTypes.h"
#include "Hosting2/ApplicationHostManagerTypes.h"
#include "Hosting2/ApplicationHostCodePackageOperationReply.h"

module opensf.hosting.activators;

import std;

using namespace Common;
using namespace Hosting2;

namespace Hosting2
{
    class InProcessApplicationHostCodePackageActivator :
        public ApplicationHostCodePackageActivator
    {
    public:
        InProcessApplicationHostCodePackageActivator(
            Common::ComponentRoot const & root,
            InProcessApplicationHost & appHost);

    protected:
        Common::AsyncOperationSPtr BeginSendRequest(
            ApplicationHostCodePackageOperationRequest && message,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) override;

        Common::ErrorCode EndSendRequest(
            Common::AsyncOperationSPtr const & operation,
            __out ApplicationHostCodePackageOperationReply & reply) override;

        CodePackageContext GetCodePackageContext() override;
        ApplicationHostContext GetHostContext() override;

    private:
        __declspec(property(get = get_AppHostMgr)) ApplicationHostManagerUPtr const & AppHostMgr;
        inline ApplicationHostManagerUPtr const & get_AppHostMgr() const
        {
            return appHost_.Hosting.ApplicationHostManagerObj;
        }

    private:
        InProcessApplicationHost & appHost_;
    };
}

ApplicationHostCodePackageActivatorSPtr Hosting2::CreateCodePackageActivator(InProcessApplicationHost & host)
{
    return std::make_shared<InProcessApplicationHostCodePackageActivator>(host, host);
}

InProcessApplicationHostCodePackageActivator::InProcessApplicationHostCodePackageActivator(
    ComponentRoot const & root,
    InProcessApplicationHost & appHost)
    : ApplicationHostCodePackageActivator(root)
    , appHost_(appHost)
{
}

AsyncOperationSPtr InProcessApplicationHostCodePackageActivator::BeginSendRequest(
    ApplicationHostCodePackageOperationRequest && requestBody,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    UNREFERENCED_PARAMETER(timeout);

    return this->AppHostMgr->BeginApplicationHostCodePackageOperation(
        requestBody,
        callback,
        parent);
}

ErrorCode InProcessApplicationHostCodePackageActivator::EndSendRequest(
    AsyncOperationSPtr const & operation,
    __out ApplicationHostCodePackageOperationReply & responseBody)
{
    auto error = this->AppHostMgr->EndApplicationHostCodePackageOperation(operation);

    responseBody = ApplicationHostCodePackageOperationReply(error);

    return ErrorCode::Success();
}

CodePackageContext InProcessApplicationHostCodePackageActivator::GetCodePackageContext()
{
    CodePackageContext codeContext;
    appHost_.GetCodePackageContext(codeContext);

    return codeContext;
}

ApplicationHostContext InProcessApplicationHostCodePackageActivator::GetHostContext()
{
    return appHost_.HostContext;
}

