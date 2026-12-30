// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/CommonConfig.h"
#include "Common/CryptoUtility.h"
#include "Common/DllConfig.h"
#include "Common/ParameterValidator.h"
#include "Common/StringUtility.h"
#include "Common/ThreadErrorMessages.h"
#include "Common/ComBaseImports.h"

import std;
import opensf.win32.scalars;
import opensf.fabriccommon.internal;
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
    std::atomic<void *> CrashLeasingApplicationCallback{nullptr};
}

void FabricSetCrashLeasingApplicationCallback(void (*callback))
{
    CrashLeasingApplicationCallback.store(callback);
}

void FabricGetCrashLeasingApplicationCallback(void *(*callback))
{
    *callback = CrashLeasingApplicationCallback.exchange(nullptr);
}

/* [entry] */ HRESULT FabricEncryptText(
    /* [in][string] */ LPCWSTR text,
    /* [in][string] */ LPCWSTR certThumbPrint,
    /* [in][string] */ LPCWSTR certStoreName,
    /* [in] */ FABRIC_X509_STORE_LOCATION certStoreLocation,
    /* [in][optional][string] */ LPCSTR algorithmOid,
    /* [out][nullable_result] */ IFabricStringResult **encryptedValue)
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
    /* [in][string] */ LPCWSTR encryptedText,
    /* [in] */ FABRIC_X509_STORE_LOCATION certStoreLocation,
    /* [out][nullable_result] */ IFabricStringResult **decryptedText)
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
