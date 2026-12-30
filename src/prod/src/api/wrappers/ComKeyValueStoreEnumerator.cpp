// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "ServiceModel/PublicFabricTypes.h"
#include "Common/ComUnknownBase.h"
#include "Common/StringUtility.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IStoreEnumerator.h"

module opensf.api.store;

import std;

namespace Api
{
    // {a7da3b8c-3bd5-429b-a0cc-d38f04429e3e}
    static const GUID CLSID_ComKeyValueStoreEnumerator =
        {0xa7da3b8c,0x3bd5,0x429b,{0xa0,0xcc,0xd3,0x8f,0x04,0x42,0x9e,0x3e}};

    class ComKeyValueStoreEnumerator :
        public IFabricKeyValueStoreEnumerator2,
        private Common::ComUnknownBase
    {
        DENY_COPY(ComKeyValueStoreEnumerator)

        BEGIN_COM_INTERFACE_LIST(ComKeyValueStoreEnumerator)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricKeyValueStoreEnumerator2)
            COM_INTERFACE_ITEM(IID_IFabricKeyValueStoreEnumerator, IFabricKeyValueStoreEnumerator)
            COM_INTERFACE_ITEM(IID_IFabricKeyValueStoreEnumerator2, IFabricKeyValueStoreEnumerator2)
            COM_INTERFACE_ITEM(CLSID_ComKeyValueStoreEnumerator, ComKeyValueStoreEnumerator)
        END_COM_INTERFACE_LIST()

    public:
        ComKeyValueStoreEnumerator(IStoreEnumeratorPtr const & impl);
        virtual ~ComKeyValueStoreEnumerator();

        IStoreEnumeratorPtr const & get_Impl() const { return impl_; }

        //
        // IFabricKeyValueStoreEnumerator methods
        //

        HRESULT STDMETHODCALLTYPE EnumerateByKey(
            /* [in] */ LPCWSTR keyPrefix,
            /* [retval][out] */ IFabricKeyValueStoreItemEnumerator **result);

        HRESULT STDMETHODCALLTYPE EnumerateMetadataByKey(
            /* [in] */ LPCWSTR keyPrefix,
            /* [retval][out] */ IFabricKeyValueStoreItemMetadataEnumerator **result);

        //
        // IFabricKeyValueStoreEnumerator2 methods
        //

        HRESULT STDMETHODCALLTYPE EnumerateByKey2(
            /* [in] */ LPCWSTR keyPrefix,
            /* [in] */ BOOLEAN strictPrefix,
            /* [retval][out] */ IFabricKeyValueStoreItemEnumerator **result);

        HRESULT STDMETHODCALLTYPE EnumerateMetadataByKey2(
            /* [in] */ LPCWSTR keyPrefix,
            /* [in] */ BOOLEAN strictPrefix,
            /* [retval][out] */ IFabricKeyValueStoreItemMetadataEnumerator **result);

    private:
        IStoreEnumeratorPtr impl_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;

ComPointer<IFabricKeyValueStoreEnumerator> Api::CreateCopyEnumerator(
    IStoreEnumeratorPtr const & impl)
{
    return make_com<ComKeyValueStoreEnumerator, IFabricKeyValueStoreEnumerator>(impl);
}


// ********************************************************************************************************************
// ComKeyValueStoreEnumerator::ComKeyValueStoreEnumerator Implementation
//

ComKeyValueStoreEnumerator::ComKeyValueStoreEnumerator(IStoreEnumeratorPtr const & impl)
    : IFabricKeyValueStoreEnumerator2(),
    impl_(impl)
{
}

ComKeyValueStoreEnumerator::~ComKeyValueStoreEnumerator()
{
}

HRESULT ComKeyValueStoreEnumerator::EnumerateByKey( 
    /* [in] */ LPCWSTR keyPrefix,
    /* [retval][out] */ IFabricKeyValueStoreItemEnumerator **result)
{
    if (result == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    wstring keyPrefixStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(keyPrefix, true /* acceptsNull */, keyPrefixStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    IStoreItemEnumeratorPtr resultImpl;
    auto error = impl_->EnumerateKeyValueStore(
        keyPrefixStr,
        true, // strictPrefix
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    auto resultCPtr = CreateItemEnumerator(resultImpl);
    *result = resultCPtr.DetachNoRelease();

    return S_OK;
}
        
HRESULT ComKeyValueStoreEnumerator::EnumerateMetadataByKey( 
    /* [in] */ LPCWSTR keyPrefix,
    /* [retval][out] */ IFabricKeyValueStoreItemMetadataEnumerator **result)
{
    if (result == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    wstring keyPrefixStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(keyPrefix, true /* acceptsNull */, keyPrefixStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    IStoreItemMetadataEnumeratorPtr resultImpl;
    auto error = impl_->EnumerateKeyValueStoreMetadata(
        keyPrefixStr,
        true, // strictPrefix
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    auto resultCPtr = CreateItemEnumerator(resultImpl);
    *result = resultCPtr.DetachNoRelease();

    return S_OK;
}

//
// IFabricKeyValueStoreEnumerator2 methods
// 

HRESULT ComKeyValueStoreEnumerator::EnumerateByKey2( 
    /* [in] */ LPCWSTR keyPrefix,
    /* [in] */ BOOLEAN strictPrefix,
    /* [retval][out] */ IFabricKeyValueStoreItemEnumerator **result)
{
    if (result == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    wstring keyPrefixStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(keyPrefix, true /* acceptsNull */, keyPrefixStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    IStoreItemEnumeratorPtr resultImpl;
    auto error = impl_->EnumerateKeyValueStore(
        keyPrefixStr,
        (strictPrefix != 0),
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    auto resultCPtr = CreateItemEnumerator(resultImpl);
    *result = resultCPtr.DetachNoRelease();

    return S_OK;
}
        
HRESULT ComKeyValueStoreEnumerator::EnumerateMetadataByKey2( 
    /* [in] */ LPCWSTR keyPrefix,
    /* [in] */ BOOLEAN strictPrefix,
    /* [retval][out] */ IFabricKeyValueStoreItemMetadataEnumerator **result)
{
    if (result == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    wstring keyPrefixStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(keyPrefix, true /* acceptsNull */, keyPrefixStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    IStoreItemMetadataEnumeratorPtr resultImpl;
    auto error = impl_->EnumerateKeyValueStoreMetadata(
        keyPrefixStr,
        (strictPrefix != 0),
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    auto resultCPtr = CreateItemEnumerator(resultImpl);
    *result = resultCPtr.DetachNoRelease();

    return S_OK;
}
