// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/AsyncOperationFwd.h"
#include "Common/ComponentRoot.h"
#include "Common/StringLiteral.h"
#include "Common/TimeSpan.h"
#include "Hosting2/Hosting.Protocol.h"

module opensf.hosting.activators;

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.hosting.hosts;

using namespace std;
using namespace Common;
using namespace Hosting2;
using namespace ServiceModel;
using namespace Transport;

static StringLiteral const TraceType("SingleCodePackageApplicationHostCodePackageActivator");

namespace Hosting2
{
    class SingleCodePackageApplicationHostCodePackageActivator :
        public ApplicationHostCodePackageActivator
    {
    public:
        SingleCodePackageApplicationHostCodePackageActivator(
            Common::ComponentRoot const & root,
            SingleCodePackageApplicationHost & appHost);

    protected:
        Common::AsyncOperationSPtr BeginSendRequest(
            ApplicationHostCodePackageOperationRequest && message,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) override;

        Common::ErrorCode EndSendRequest(
            Common::AsyncOperationSPtr const & operation,
            /* [out] */ ApplicationHostCodePackageOperationReply & reply) override;

        CodePackageContext GetCodePackageContext() override;
        ApplicationHostContext GetHostContext() override;

    private:
        SingleCodePackageApplicationHost & appHost_;
    };
}

ApplicationHostCodePackageActivatorSPtr Hosting2::CreateCodePackageActivator(SingleCodePackageApplicationHost & host)
{
    return make_shared<SingleCodePackageApplicationHostCodePackageActivator>(host, host);
}

SingleCodePackageApplicationHostCodePackageActivator::SingleCodePackageApplicationHostCodePackageActivator(
    ComponentRoot const & root,
    SingleCodePackageApplicationHost & appHost)
    : ApplicationHostCodePackageActivator(root)
    , appHost_(appHost)
{
}

AsyncOperationSPtr SingleCodePackageApplicationHostCodePackageActivator::BeginSendRequest(
    ApplicationHostCodePackageOperationRequest && requestBody,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    auto request = make_unique<Message>(requestBody);
    request->Headers.Add(Transport::ActorHeader(Actor::ApplicationHostManager));
    request->Headers.Add(Transport::ActionHeader(Hosting2::Protocol::Actions::ApplicationHostCodePackageOperationRequest));

    return appHost_.Client.BeginRequest(
        move(request),
        timeout,
        callback,
        parent);
}

ErrorCode SingleCodePackageApplicationHostCodePackageActivator::EndSendRequest(
    AsyncOperationSPtr const & operation,
    /* [out] */ ApplicationHostCodePackageOperationReply & responseBody)
{
    MessageUPtr reply;
    auto error = appHost_.Client.EndRequest(operation, reply);
    if (error.IsSuccess())
    {
        if (!reply->GetBody<ApplicationHostCodePackageOperationReply>(responseBody))
        {
            error = reply->GetStatusError();
            
            WriteWarning(
                TraceType,
                Root.TraceId,
                "EndSendRequest: GetBody<ApplicationHostCodePackageOperationReply> failed: Message={0}",
                *reply);
        }
    }

    return error;
}

CodePackageContext SingleCodePackageApplicationHostCodePackageActivator::GetCodePackageContext()
{
    CodePackageContext codeContext;
    appHost_.GetCodePackageContext(codeContext);

    return codeContext;
}

ApplicationHostContext SingleCodePackageApplicationHostCodePackageActivator::GetHostContext()
{
    return appHost_.HostContext;
}



