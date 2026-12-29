// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/SecurityConfig.h"
#include "Common/CryptoUtility.h"
#include "Common/Types.h"
#include "Common/X509FindType.h"
#include "Common/X509FindValue.h"
#include "Common/X509StoreLocation.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Common;

static const StringLiteral TraceX509NameMap("X509NameMap");

ErrorCode SecurityConfig::IssuerStoreKeyValueMap::GetPublicKeys(X509IdentitySet & publicKeys) const
{
    for (auto const & entry : *this)
    {
        X509FindValue::SPtr findValue;
        if (!entry.first.empty())
        {
            std::wstring commonName(entry.first);
            StringUtility::TrimWhitespaces(commonName);
            X509FindValue::Create(X509FindType::FindBySubjectName, commonName, findValue);
        }

        for (std::wstring storeName : entry.second)
        {
            StringUtility::TrimWhitespaces(storeName);
            CertContexts certs;
            auto error = CryptoUtility::GetCertificate(
                X509StoreLocation::LocalMachine, storeName, findValue, certs);
            if (error.IsSuccess())
            {
                for (auto const & cert : certs)
                {
                    publicKeys.AddPublicKey(cert.get());
                }
            }
            else if (error.ReadValue() == ErrorCodeValue::CertificateNotFound)
            {
                Trace.WriteInfo(
                    TraceX509NameMap,
                    "GetPublicKeys for CN {0} was not found in store {1}. Error {2}. Continuing..",
                    entry.first,
                    storeName,
                    error);
            }
            else
            {
                Trace.WriteError(
                    TraceX509NameMap,
                    "GetPublicKeys for CN {0} returned error {1}",
                    entry.first,
                    error);
                return error;
            }
        }
    }

    return ErrorCodeValue::Success;
}
