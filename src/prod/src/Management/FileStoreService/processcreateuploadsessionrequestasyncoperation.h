// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Management
{
    namespace FileStoreService
    {
        class RequestManager;
        class ProcessCreateUploadSessionRequestAsyncOperation 
            : public ProcessRequestAsyncOperation
        {
            DENY_COPY(ProcessCreateUploadSessionRequestAsyncOperation)

        public:
            ProcessCreateUploadSessionRequestAsyncOperation(
                /* [in] */ RequestManager & requestManager,
                CreateUploadSessionRequest && createMessage,
                Transport::IpcReceiverContextUPtr && receiverContext,
                Common::ActivityId const & activityId,
                Common::TimeSpan const & timeout,
                Common::AsyncCallback const &,
                Common::AsyncOperationSPtr const &);

            virtual ~ProcessCreateUploadSessionRequestAsyncOperation();

            virtual void WriteTrace(/* [in] */ Common::ErrorCode const &error) override;

            __declspec(property(get = get_StoreRelativePath)) std::wstring const & StoreRelativePath;
            std::wstring const & get_StoreRelativePath() const { return storeRelativePath_; }

            __declspec(property(get = get_FileSize)) std::uint64_t FileSize;
            std::uint64_t const get_FileSize() const { return fileSize_; }

            __declspec(property(get = get_SessionId)) Common::Guid const & SessionId;
            Common::Guid const & get_SessionId() const { return sessionId_; }

        protected:

            Common::AsyncOperationSPtr BeginOperation(
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent);

            Common::ErrorCode EndOperation(
                /* [out] */ Transport::MessageUPtr & reply,
                Common::AsyncOperationSPtr const & asyncOperation);

            Common::ErrorCode ValidateRequest();

        private:

            class CreateUploadSessionAsyncOperation;
            std::wstring storeRelativePath_;
            Common::Guid sessionId_;
            std::uint64_t fileSize_;
        };
    }
}
