// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricSerialization.h"
#include "Common/AsyncOperation.h"
#include "Common/StringUtility.h"
#include "ServiceModel/Claim.h"
#include "api/definitions/IClaimsAuthenticator.h"
#include "TestTokenAuthenticator.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Naming;
using namespace ServiceModel;

class TestTokenAuthenticator::AuthenticateAsyncOperation : public AsyncOperation
{
    DENY_COPY(AuthenticateAsyncOperation);
public:

    AuthenticateAsyncOperation(
        std::wstring const& inputToken,
        TimeSpan timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : AsyncOperation(callback, parent)
        , inputToken_(inputToken)
        , timeout_(timeout)
        , expirationTime_(TimeSpan::MaxValue)
    {
    }

    static ErrorCode End(
        Common::AsyncOperationSPtr const & operationSPtr,
        /* [out] */ Common::TimeSpan &expirationTime,
        /* [out] */ std::vector<Claim> &claimsList)
    {
        AuthenticateAsyncOperation* thisPtr = AsyncOperation::End<AuthenticateAsyncOperation>(operationSPtr);
        if (thisPtr->Error.IsSuccess())
        {
            expirationTime = std::move(thisPtr->expirationTime_);
            claimsList = std::move(thisPtr->claimsList_);
        }
        return thisPtr->Error;
    }

protected:
    void OnStart(AsyncOperationSPtr const& thisSPtr)
    {
        // split "Claim && Claim && Claim ..."
        std::vector<std::wstring> claimVector;
        StringUtility::Split<std::wstring>(inputToken_, claimVector, L"&&", true);
        if (!claimVector.empty())
        {
            for (std::wstring const& claim : claimVector)
            {
                Claim c;
                // split "ClaimType=ClaimValue"
                std::vector<std::wstring> claimParts;
                StringUtility::Split<std::wstring>(claim, claimParts, L"=", true);
                if (claimParts.size() != 2)
                {
                    TryComplete(thisSPtr, ErrorCodeValue::InvalidArgument);
                    return;
                }
                c.ClaimType = claimParts[0];
                c.Value = claimParts[1];
                claimsList_.push_back(std::move(c));
            }
        }

        TryComplete(thisSPtr, ErrorCode::Success());
    }

private:
    std::wstring inputToken_;
    TimeSpan timeout_;
    std::vector<Claim> claimsList_;
    TimeSpan expirationTime_;
};

AsyncOperationSPtr TestTokenAuthenticator::BeginAuthenticate(
    std::wstring const& inputToken,
    TimeSpan const timeout,
    AsyncCallback const& callback,
    AsyncOperationSPtr const& parent)
{
    return AsyncOperation::CreateAndStart<AuthenticateAsyncOperation>(
        inputToken,
        timeout,
        callback,
        parent);
}

ErrorCode TestTokenAuthenticator::EndAuthenticate(
    Common::AsyncOperationSPtr const& operation,
    /* [out] */ Common::TimeSpan &expirationTime,
    /* [out] */ std::vector<Claim> &claimsList)
{
    return AuthenticateAsyncOperation::End(operation, expirationTime, claimsList);
}
