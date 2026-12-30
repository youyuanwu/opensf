// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Api
{
    class ComTokenValidationServiceAgentFactory
    {
    public:
        ComTokenValidationServiceAgentFactory(ITokenValidationServiceAgentFactoryPtr const & impl);
        virtual ~ComTokenValidationServiceAgentFactory();

        /* [entry] */ HRESULT CreateFabricTokenValidationServiceAgent(
            /* [in] */ REFIID riid,
            /* [out, retval][nullable_result] */ void ** fabricTokenValidationServiceAgent);

    private:
        ITokenValidationServiceAgentFactoryPtr impl_;
    };
}

