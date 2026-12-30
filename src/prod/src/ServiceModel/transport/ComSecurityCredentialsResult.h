// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Transport 
{
    class ComSecurityCredentialsResult
        : public Common::TextTraceComponent<Common::TraceTaskCodes::Transport>,
        public IFabricSecurityCredentialsResult,
        protected Common::ComUnknownBase
    {
        DENY_COPY(ComSecurityCredentialsResult)

        COM_INTERFACE_LIST1(
        ComSecurityCredentialsResult,
        IID_IFabricSecurityCredentialsResult,
        IFabricSecurityCredentialsResult)

    public:
        static HRESULT FromConfig(
            Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
            std::wstring const & configurationPackageName,
            std::wstring const & sectionName,
            IFabricSecurityCredentialsResult ** securityCredentialsResult);

        static HRESULT ClusterSecuritySettingsFromConfig(
            IFabricSecurityCredentialsResult ** securityCredentialsResult);
        
        ComSecurityCredentialsResult(SecuritySettings const & value);
        virtual ~ComSecurityCredentialsResult();
        const FABRIC_SECURITY_CREDENTIALS * STDMETHODCALLTYPE get_SecurityCredentials();

        static HRESULT STDMETHODCALLTYPE ReturnSecurityCredentialsResult(
            SecuritySettings && settings,
            IFabricSecurityCredentialsResult ** value);

    private:
        Common::ScopedHeap heap_;
        Common::ReferencePointer<FABRIC_SECURITY_CREDENTIALS> credentials_;
    };
}
