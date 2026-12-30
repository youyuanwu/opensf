// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/ComBaseImports.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/AsyncOperation.h"
#include "Common/ComponentRoot.h"
#include "Common/Guid.h"
#include "Common/TimeSpan.h"
#include "Common/AsyncOperationFwd.h"
#include "api/definitions/ITransactionBase.h"
#include "api/definitions/ITransaction.h"

module opensf.api.transactions;

import std;
import opensf.fabrictypes;

namespace Api
{
    // {4CC6E05E-E48F-4C28-B136-CB8C27A4B4BB}
    static const GUID CLSID_ComTransaction =
        { 0x4cc6e05e, 0xe48f, 0x4c28, { 0xb1, 0x36, 0xcb, 0x8c, 0x27, 0xa4, 0xb4, 0xbb } };

    class ComTransaction :
        public IFabricTransaction,
        private ComTransactionBase
    {
        DENY_COPY(ComTransaction)

        BEGIN_COM_INTERFACE_LIST(ComTransaction)
            COM_INTERFACE_ITEM(IID_IFabricTransaction, IFabricTransaction)
            COM_INTERFACE_ITEM(CLSID_ComTransaction, ComTransaction)
            COM_DELEGATE_TO_BASE_ITEM(ComTransactionBase)
        END_COM_INTERFACE_LIST()

    public:
        ComTransaction(ITransactionPtr const & impl);
        virtual ~ComTransaction();

        ITransactionPtr const & get_Impl() const { return impl_; }

        //
        // IFabricTransactionBase methods
        //
        const FABRIC_TRANSACTION_ID *STDMETHODCALLTYPE get_Id( void);

        FABRIC_TRANSACTION_ISOLATION_LEVEL STDMETHODCALLTYPE get_IsolationLevel( void);

        //
        // IFabricTransaction methods
        //
        HRESULT STDMETHODCALLTYPE BeginCommit(
            /* [in] */ DWORD timeoutMilliseconds,
            /* [in] */ IFabricAsyncOperationCallback *callback,
            /* [retval][out] */ IFabricAsyncOperationContext **context);

        HRESULT STDMETHODCALLTYPE EndCommit(
            /* [in] */ IFabricAsyncOperationContext *context,
            /* [retval][out] */ FABRIC_SEQUENCE_NUMBER *commitSequenceNumber);

        void STDMETHODCALLTYPE Rollback( void);

    private:
        class CommitOperationContext;

    private:
        ITransactionPtr impl_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;

// ********************************************************************************************************************
// ComTransaction::CommitOperationContext Implementation
//

// {08DC65A4-0454-4797-88DC-CDF0BE12D895}
static const GUID CLSID_ComTransaction_CommitOperationContext = 
{ 0x8dc65a4, 0x454, 0x4797, { 0x88, 0xdc, 0xcd, 0xf0, 0xbe, 0x12, 0xd8, 0x95 } };


class ComTransaction::CommitOperationContext :
    public ComAsyncOperationContext
{
    DENY_COPY(CommitOperationContext);

    COM_INTERFACE_AND_DELEGATE_LIST(
        CommitOperationContext, 
        CLSID_ComTransaction_CommitOperationContext,
        CommitOperationContext,
        ComAsyncOperationContext)

    public:
        CommitOperationContext(/* [in] */ ComTransaction & owner)
            : ComAsyncOperationContext(),
            owner_(owner),
            commitSequenceNumber_(),
            timeoutMilliseconds_()
        {
        }

        virtual ~CommitOperationContext()
        {
        }

        HRESULT Initialize(
            /* [in] */ ComponentRootSPtr const & rootSPtr,
            /* [in] */ DWORD timeoutMilliseconds,
            /* [in] */ IFabricAsyncOperationCallback * callback)
        {
            HRESULT hr = this->ComAsyncOperationContext::Initialize(rootSPtr, callback);
            if (FAILED(hr)) { return hr; }

            timeoutMilliseconds_ = timeoutMilliseconds;

            return S_OK;
        }

        static HRESULT End(
            /* [in] */ IFabricAsyncOperationContext * context,
            /* [out] */ FABRIC_SEQUENCE_NUMBER *commitSequenceNumber)
        {
            if (context == NULL || commitSequenceNumber == NULL) { return E_POINTER; }

            ComPointer<CommitOperationContext> thisOperation(context, CLSID_ComTransaction_CommitOperationContext);
            auto hr = thisOperation->get_Result();
            if (SUCCEEDED(hr))
            {
                *commitSequenceNumber = thisOperation->commitSequenceNumber_;
            }

            return hr;
        }

        virtual HRESULT STDMETHODCALLTYPE Cancel() override
        {
            // Intentional no-op. 
            // We do not support cancelling a commit operation as it can can cause the underlying
            // ESE transaction to rollback after replication has already started. In some cases it 
            // can stuck GetNextCopyState (#6383384) resulting in stuck replica build and re-configuration.
            return ComUtility::OnPublicApiReturn(S_OK);
        }

    protected:
        virtual void OnStart(AsyncOperationSPtr const & proxySPtr)
        {
            auto operation = owner_.impl_->BeginCommit(
                TimeSpan::FromMilliseconds(timeoutMilliseconds_),
                [this](AsyncOperationSPtr const & operation){ this->FinishCommit(operation, false); },
                proxySPtr);

            this->FinishCommit(operation, true);
        }

    private:
        void FinishCommit(AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously)
        {
            if (operation->get_CompletedSynchronously() != expectedCompletedSynchronously)
            {
                return;
            }

            auto error = owner_.impl_->EndCommit(operation, commitSequenceNumber_);
            TryComplete(operation->get_State(), error.ToHResult());
        }

    private:
        ComTransaction & owner_;
        FABRIC_SEQUENCE_NUMBER commitSequenceNumber_;
        DWORD timeoutMilliseconds_;
};

// ********************************************************************************************************************
// ComTransaction::ComTransaction Implementation
//

ComTransaction::ComTransaction(ITransactionPtr const & impl)
    : IFabricTransaction(),
    ComTransactionBase(ITransactionBasePtr((ITransactionBase*)impl.get(), impl.get_Root())),
    impl_(impl)
{
}

ComTransaction::~ComTransaction()
{
}

const FABRIC_TRANSACTION_ID * ComTransaction::get_Id( void)
{
    return ComTransactionBase::get_Id();
}
        
FABRIC_TRANSACTION_ISOLATION_LEVEL ComTransaction::get_IsolationLevel( void)
{
    return ComTransactionBase::get_IsolationLevel();
}

HRESULT ComTransaction::BeginCommit( 
    /* [in] */ DWORD timeoutMilliseconds,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    ComPointer<IUnknown> rootCPtr;
    HRESULT hr = this->QueryInterface(IID_IUnknown, (void**)rootCPtr.InitializationAddress());
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    auto root = make_shared<ComComponentRoot<IUnknown>>(move(rootCPtr));

    ComPointer<CommitOperationContext> operation 
        = make_com<CommitOperationContext>(*this);
    hr = operation->Initialize(
        root,
        timeoutMilliseconds,
        callback);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    return ComUtility::OnPublicApiReturn(ComAsyncOperationContext::StartAndDetach(move(operation), context));
}

HRESULT ComTransaction::EndCommit( 
    /* [in] */ IFabricAsyncOperationContext *context,
    /* [retval][out] */ FABRIC_SEQUENCE_NUMBER *commitSequenceNumber)
{
    return ComUtility::OnPublicApiReturn(CommitOperationContext::End(context, commitSequenceNumber));
}

void ComTransaction::Rollback(void)
{
    impl_->Rollback();
}

ComPointer<IFabricTransaction> Api::CreateTransaction(ITransactionPtr const & transaction)
{
    return make_com<ComTransaction, IFabricTransaction>(transaction);
}
