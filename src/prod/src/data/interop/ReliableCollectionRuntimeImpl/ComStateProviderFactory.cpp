// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ComRuntimeTypes.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Data::Utilities;
using namespace Data::Interop;

HRESULT ComStateProviderFactory::Create(
    /* [in] */ KAllocator & allocator,
    /* [out] */ ComPointer<IFabricStateProvider2Factory>& result)
{
    NTSTATUS status;
    StateProviderFactory::SPtr factory;
    status = StateProviderFactory::Create(allocator, factory);
    if (!ktl::status::succeeded(status))
        return StatusConverter::ToHResult(status);

    ComStateProviderFactory * pointer = _new(RELIABLECOLLECTIONRUNTIME_TAG, allocator) ComStateProviderFactory(*factory);
    if (!pointer)
        return Common::HResultValues::OutOfMemory;

    result.SetAndAddRef(pointer);
    return S_OK;
}

HRESULT ComStateProviderFactory::Create(
    /* [in] */ FABRIC_STATE_PROVIDER_FACTORY_ARGUMENTS const * factoryArguments,
    /* [out] */ HANDLE * stateProvider) // IStateProvider2* *
{
    KString::SPtr typeString = KString::Create(factoryArguments->typeName, GetThisAllocator());
    if (!typeString)
        return Common::HResultValues::OutOfMemory;

    KUriView nameUri(factoryArguments->name);
    KUri::CSPtr nameCSPtr;
    NTSTATUS status = KUri::Create(const_cast<KUriView &>(nameUri), GetThisAllocator(), (KUri::SPtr&)nameCSPtr);
    if (!ktl::status::succeeded(status))
        return StatusConverter::ToHResult(status);

    KGuid partitionGuid(factoryArguments->partitionId);
    FABRIC_OPERATION_DATA_BUFFER_LIST * bufferList = factoryArguments->initializationParameters;

    // Read the buffers in FABRIC_OPERATION_DATA_BUFFER_LIST and create the OperationData
    Data::Utilities::OperationData::SPtr initializationParameters = nullptr;
    if (bufferList->Count != 0)
    {
        initializationParameters = Data::Utilities::OperationData::Create(GetThisAllocator());
        if (!initializationParameters)
            return Common::HResultValues::OutOfMemory;

        for (ULONG32 i = 0; i < bufferList->Count; i++)
        {
            ULONG bufferSize = bufferList->Buffers[i].BufferSize;
            BYTE * bufferContext = bufferList->Buffers[i].Buffer;

            KBuffer::SPtr buffer;
            status = KBuffer::Create(bufferSize, buffer, GetThisAllocator());
            if (!ktl::status::succeeded(status))
                return StatusConverter::ToHResult(status);

            BYTE * pointer = static_cast<BYTE *>(buffer->GetBuffer());
            KMemCpySafe(pointer, bufferSize, bufferContext, bufferSize);

            initializationParameters->Append(*buffer);
        }
    }

    TxnReplicator::IStateProvider2::SPtr outStateProvider;
    Data::StateManager::FactoryArguments factoryArg(*nameCSPtr, factoryArguments->stateProviderId, *typeString, partitionGuid, factoryArguments->replicaId, initializationParameters.RawPtr());

    status = innerFactory_->Create(factoryArg, outStateProvider);
    if (!ktl::status::succeeded(status))
        return StatusConverter::ToHResult(status);

    *stateProvider = outStateProvider.Detach();
    return S_OK;
}

ComStateProviderFactory::ComStateProviderFactory(/* [in] */ Data::StateManager::IStateProvider2Factory & factory)
    : KObject()
    , KShared()
    , innerFactory_(&factory)
{
}

ComStateProviderFactory::~ComStateProviderFactory()
{
}
