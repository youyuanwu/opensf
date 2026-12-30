// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "TransactionalReplicator.TestCommon.Public.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace TxnReplicator::TestCommon;

ComPointer<IFabricStateProvider2Factory> TestComStateProvider2Factory::Create(
    /* [in] */ Data::StateManager::IStateProvider2Factory & factory,
    /* [in] */ KAllocator & allocator)
{
    TestComStateProvider2Factory * pointer = _new(TEST_COM_STATE_PROVIDER_FACTORY_TAG, allocator) TestComStateProvider2Factory(factory);
    ASSERT_IF(pointer == nullptr, "OOM while allocating TestComStateProvider2Factory");
    ASSERT_IFNOT(ktl::status::succeeded(pointer->Status()), "Unsuccessful initialization while allocating TestComStateProvider2Factory {0}", pointer->Status());

    ComPointer<IFabricStateProvider2Factory> result;
    result.SetAndAddRef(pointer);
    return result;
}

HRESULT TestComStateProvider2Factory::Create(
    /* [in] */ FABRIC_STATE_PROVIDER_FACTORY_ARGUMENTS const * factoryArguments,
    /* [out] */ HANDLE * stateProvider) // IStateProvider2* *
{
    KStringView typeString(factoryArguments->typeName);
    KUriView nameUri(factoryArguments->name);

    KString::SPtr typeStringSPtr = KString::Create(typeString, GetThisAllocator());
    KUri::CSPtr nameUriCSPtr;
    NTSTATUS status = KUri::Create(nameUri, GetThisAllocator(), nameUriCSPtr);
    if (ktl::status::is_error(status)) { return opensf::win32::FromNt(status); }

    KGuid partitionId(factoryArguments->partitionId);
    LONG64 replicaId = factoryArguments->replicaId;
    FABRIC_OPERATION_DATA_BUFFER_LIST * bufferList = factoryArguments->initializationParameters;

    // Read the buffers in FABRIC_OPERATION_DATA_BUFFER_LIST and create the OperationData
    Data::Utilities::OperationData::SPtr initializationParameters = nullptr;
    if (bufferList->Count != 0)
    {
        initializationParameters = Data::Utilities::OperationData::Create(GetThisAllocator());

        for (ULONG32 i = 0; i < bufferList->Count; i++)
        {
            ULONG bufferSize = bufferList->Buffers[i].BufferSize;
            BYTE * bufferContext = bufferList->Buffers[i].Buffer;

            KBuffer::SPtr buffer;
            status = KBuffer::Create(bufferSize, buffer, GetThisAllocator());
            if (ktl::status::is_error(status)) { return opensf::win32::FromNt(status); }

            BYTE * pointer = static_cast<BYTE *>(buffer->GetBuffer());
            KMemCpySafe(pointer, bufferSize, bufferContext, bufferSize);

            initializationParameters->Append(*buffer);
        }
    }

    TxnReplicator::IStateProvider2::SPtr outStateProvider;
    Data::StateManager::FactoryArguments factoryArg(*nameUriCSPtr, factoryArguments->stateProviderId, *typeStringSPtr, partitionId, replicaId, initializationParameters.RawPtr());

    status = innerFactory_->Create(factoryArg, outStateProvider);
    if (ktl::status::is_error(status)) { return opensf::win32::FromNt(status); }

    *stateProvider = outStateProvider.Detach();
    return S_OK;
}

TestComStateProvider2Factory::TestComStateProvider2Factory(/* [in] */ Data::StateManager::IStateProvider2Factory & factory)
    : KObject()
    , KShared()
    , innerFactory_(&factory)
{
}

TestComStateProvider2Factory::~TestComStateProvider2Factory()
{
}
