// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/ComBaseImports.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/AsyncOperation.h"
#include "api/definitions/IStorePostBackupHandler.h"

module opensf.api.store;

import std;
import opensf.fabrictypes;
import opensf.api.proxies;

namespace Api
{
    class ComProxyStorePostBackupHandler
        : public Common::ComponentRoot
        , public IStorePostBackupHandler
    {
        DENY_COPY(ComProxyStorePostBackupHandler);

    public:
        ComProxyStorePostBackupHandler(Common::ComPointer<IFabricStorePostBackupHandler> const & comImpl);
        virtual ~ComProxyStorePostBackupHandler();

        virtual Common::AsyncOperationSPtr BeginPostBackup(
            /* [in] */ FABRIC_STORE_BACKUP_INFO const & info,
            /* [in] */ Common::AsyncCallback const & callback,
            /* [in] */ Common::AsyncOperationSPtr const & parent);

        virtual Common::ErrorCode EndPostBackup(
            /* [in] */ Common::AsyncOperationSPtr const & operation,
            /* [out] */ bool & status);

    private:
        class PostBackupAsyncOperation;

        Common::ComPointer<IFabricStorePostBackupHandler> const comImpl_;
    };
}

namespace Api
{
    class ComProxyStorePostBackupHandler::PostBackupAsyncOperation
        : public Common::ComProxyAsyncOperation
    {
        DENY_COPY(PostBackupAsyncOperation);

    public:
        PostBackupAsyncOperation(
            /* [in] */ IFabricStorePostBackupHandler & comImpl,
            /* [in] */ FABRIC_STORE_BACKUP_INFO const & info,
            /* [in] */ Common::AsyncCallback const & callback,
            /* [in] */ Common::AsyncOperationSPtr const & parent)
            : Common::ComProxyAsyncOperation(callback, parent)
            , comImpl_(comImpl)
            , info_(info)
            , status_(false)
        {
        }

        static Common::ErrorCode End(Common::AsyncOperationSPtr const & operation, bool & status)
        {
            PostBackupAsyncOperation * casted = AsyncOperation::End<PostBackupAsyncOperation>(operation);

            if (casted->get_Error().IsSuccess())
            {
                status = std::move(casted->status_);
            }

            return casted->get_Error();
        }

        virtual ~PostBackupAsyncOperation()
        {
        }

    protected:

        HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
        {
            HRESULT hr = comImpl_.BeginPostBackup(&info_, callback, context);
            return hr;
        }

        HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context)
        {						
            BOOLEAN userStatus = false;
            HRESULT hr = comImpl_.EndPostBackup(context, &userStatus);

            status_ = SUCCEEDED(hr)
                ? userStatus ? true : false
                : false;
            
            return hr;
        }

    private:
        IFabricStorePostBackupHandler & comImpl_;
        FABRIC_STORE_BACKUP_INFO info_;
        bool status_;
    };


    ComProxyStorePostBackupHandler::ComProxyStorePostBackupHandler(Common::ComPointer<IFabricStorePostBackupHandler > const & comImpl)
        : ComponentRoot()
        , IStorePostBackupHandler()
        , comImpl_(comImpl)
    {
    }

    ComProxyStorePostBackupHandler::~ComProxyStorePostBackupHandler()
    {
    }

    Common::AsyncOperationSPtr ComProxyStorePostBackupHandler::BeginPostBackup(
        /* [in] */ FABRIC_STORE_BACKUP_INFO const & info,
        /* [in] */ Common::AsyncCallback const & callback,
        /* [in] */ Common::AsyncOperationSPtr const & parent)
    {
        // this should invoke the customer's COM method BeginPostBackup
        // But how do we wrap the AsyncCallback and AsyncOperationSPtr into IFabricAsyncOperationCallback * and
        // IFabricAsyncOperationContext **
        // For this, we invoke a class derived from ComProxyAsyncOperation. This class contains two pure virtual
        // methods BeginComAsyncOperation and EndComAsyncOperation which do the actual conversion.

        auto operation = Common::AsyncOperation::CreateAndStart<PostBackupAsyncOperation>(			
            *comImpl_.GetRawPointer(),
            info,
            callback,
            parent);

        return operation;
    }

    Common::ErrorCode ComProxyStorePostBackupHandler::EndPostBackup(
        /* [in] */ Common::AsyncOperationSPtr const & operation,
        /* [out] */ bool & status)
    {
        auto error = PostBackupAsyncOperation::End(operation, status);
        return error;
    }
}

Api::IStorePostBackupHandlerPtr Api::CreatePostBackupHandler(IFabricStorePostBackupHandler * handler)
{
    return CreateRootedProxy<IStorePostBackupHandler, ComProxyStorePostBackupHandler>(handler);
}
