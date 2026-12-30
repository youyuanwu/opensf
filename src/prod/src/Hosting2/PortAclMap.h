// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/IntegerTypes.h"

namespace Hosting2
{
    class PortAclMap :
        public Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
         DENY_COPY(PortAclMap)

    public:
        PortAclMap();
        ~PortAclMap();

        Common::ErrorCode GetOrAdd(
            std::wstring const & principalSid,
            uint port,
            bool isHttps,
            std::vector<std::wstring> const & prefixes,
            /* [out] */ PortAclRefSPtr & portAclRef);

        Common::ErrorCode Find(
            std::wstring const & principalSid,
            uint port,
            /* [out] */ PortAclRefSPtr & portAclRef) const;
        Common::ErrorCode Remove(uint port);

        Common::ErrorCode GetOrAddCertRef(
            uint port,
            std::wstring const & principalSid,
            std::wstring const & x509FindValue,
            std::wstring const & x509StoreName,
            Common::X509FindType::Enum x509FindType,
            /* [out] */ PortCertRefSPtr & portCertRef);

        Common::ErrorCode GetCertRef(
            uint port,
            std::wstring const & principalSid,
            std::wstring const & x509FindValue,
            std::wstring const & x509StoreName,
            Common::X509FindType::Enum x509FindType,
            /* [out] */ PortCertRefSPtr & portCertRef);

        Common::ErrorCode FindCertRef(
            uint port,
            /* [out] */ PortCertRefSPtr & portCertRef) const;

        Common::ErrorCode RemoveCertRef(uint port);

        std::vector<PortAclRefSPtr> Close();
        
        void GetAllPortRefs(
            std::vector<PortAclRefSPtr> & portAcls,
            std::vector<PortCertRefSPtr> & portCertRefs);


    private:
        mutable Common::RwLock lock_;
        mutable Common::RwLock certLock_;

        bool closed_;

        std::map<uint, PortAclRefSPtr> map_;
        std::map < uint, PortCertRefSPtr> certRefMap_;
    };
}
