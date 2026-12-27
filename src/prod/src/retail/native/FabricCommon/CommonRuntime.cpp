// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/InternalFabricTypes.h"
#include <FabricCommon_.h>
#include <rpcsal.h>
#include "Common/CommonConfig.h"
#include "Common/ComStringResult.h"
#include "Common/CryptoUtility.h"
#include "Common/DllConfig.h"
#include "Common/ParameterValidator.h"
#include "Common/StringUtility.h"
#include "Common/ThreadErrorMessages.h"

import std;
import opensf.common.tracing;

using namespace Common;

extern ThreadErrorMessages GlobalThreadErrorMessages;

std::atomic<LONG> threadTestLimit{0};

void FabricSetThreadTestLimit(LONG limit)
{
    threadTestLimit = limit;
}

HRESULT FabricSetLastErrorMessage(LPCWSTR message, DWORD * threadId)
{
    if (threadId == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    Common::DllConfig::GetConfig();
    TRY_COM_PARSE_PUBLIC_STRING(message)
    *threadId = GlobalThreadErrorMessages.SetMessage(parsed_message);
    return S_OK;
}

HRESULT FabricGetLastErrorMessage(IFabricStringResult **result)
{
    if (result == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    Common::DllConfig::GetConfig();
    auto msg = GlobalThreadErrorMessages.GetMessage();
    auto comPtr = Common::make_com<Common::ComStringResult>(msg);
    *result = comPtr.DetachNoRelease();
    return S_OK;
}

HRESULT FabricClearLastErrorMessage(DWORD threadId)
{
    Common::DllConfig::GetConfig();
    GlobalThreadErrorMessages.ClearMessage(threadId);
    return S_OK;
}

namespace
{
    void(*CrashLeasingApplicationCallback) (void) = nullptr;
}

void FabricSetCrashLeasingApplicationCallback(void (*callback))
{
    CrashLeasingApplicationCallback = (void (*) (void)) callback;
}

void FabricGetCrashLeasingApplicationCallback(void *(*callback))
{
    *callback = (void *(*)) InterlockedExchangePointer(((void *(*))&CrashLeasingApplicationCallback), nullptr);
}

/* [entry] */ HRESULT FabricEncryptText(
    /* [in] */ __RPC__in_string LPCWSTR text,
    /* [in] */ __RPC__in_string LPCWSTR certThumbPrint,
    /* [in] */ __RPC__in_string LPCWSTR certStoreName,
    /* [in] */ __RPC__in FABRIC_X509_STORE_LOCATION certStoreLocation,
    /* [in] */ __RPC__in_opt_string LPCSTR algorithmOid,
    /* [out] */ __RPC__deref_out_opt IFabricStringResult **encryptedValue)
{
    Common::DllConfig::GetConfig();

    if (certThumbPrint == NULL || certStoreLocation == FABRIC_X509_STORE_LOCATION_INVALID || text == NULL)
    {
        return ComUtility::OnPublicApiReturn(E_POINTER);
    }

    X509StoreLocation::Enum storeLocationNative;
    ErrorCode error = X509StoreLocation::FromPublic(certStoreLocation, storeLocationNative);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    TRY_COM_PARSE_PUBLIC_LONG_STRING(text)
    TRY_COM_PARSE_PUBLIC_STRING(certThumbPrint)
    TRY_COM_PARSE_PUBLIC_STRING_ALLOW_NULL(certStoreName)

    std::wstring result;
    error = CryptoUtility::EncryptText(
        parsed_text,
        parsed_certThumbPrint,
        parsed_certStoreName,
        storeLocationNative,
        algorithmOid,
        result);

    if (error.IsSuccess())
    {
        return ComStringResult::ReturnStringResult(result, encryptedValue);
    }
    else
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }
}

/* [entry] */ HRESULT FabricDecryptText(
    /* [in] */ __RPC__in_string LPCWSTR encryptedText,
    /* [in] */ FABRIC_X509_STORE_LOCATION certStoreLocation,
    /* [out] */ __RPC__deref_out_opt IFabricStringResult **decryptedText)
{
    Common::DllConfig::GetConfig();

    if (encryptedText == NULL)
    {
        return ComUtility::OnPublicApiReturn(E_POINTER);
    }

    X509StoreLocation::Enum storeLocationNative;
    ErrorCode error = X509StoreLocation::FromPublic(certStoreLocation, storeLocationNative);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    TRY_COM_PARSE_PUBLIC_LONG_STRING(encryptedText)

    Common::SecureString result;
    error = CryptoUtility::DecryptText(parsed_encryptedText, storeLocationNative, result);
    if (error.IsSuccess())
    {
        return ComSecureStringResult::ReturnStringResult(result, decryptedText);
    }
    else
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }
}
