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
        class FileStoreClient :
            public IFileStoreClient,
            public Common::ComponentRoot,
            protected Common::TextTraceComponent<Common::TraceTaskCodes::FileStoreService>
        {
            DENY_COPY(FileStoreClient)
        public:
            FileStoreClient(
                std::wstring const & serviceName,
                Api::IClientFactoryPtr const & clientFactory);
            virtual ~FileStoreClient();

            Common::ErrorCode SetSecurity(
                Transport::SecuritySettings && securitySettings);

            virtual Common::AsyncOperationSPtr BeginUpload(
                std::wstring const & sourceFullPath,
                std::wstring const & storeRelativePath,
                bool shouldOverwrite,
                Api::IFileStoreServiceClientProgressEventHandlerPtr &&,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const &callback,
                Common::AsyncOperationSPtr const &parent);
            virtual Common::ErrorCode EndUpload(
                Common::AsyncOperationSPtr const &operation);

            virtual Common::AsyncOperationSPtr BeginCopy(
                std::wstring const & sourceStoreRelativePath,
                StoreFileVersion const sourceVersion,
                std::wstring const & destinationStoreRelativePath,
                bool shouldOverwrite,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const &callback,
                Common::AsyncOperationSPtr const &parent);
            virtual Common::ErrorCode EndCopy(
                Common::AsyncOperationSPtr const &operation);

            virtual Common::AsyncOperationSPtr BeginDownload(
                std::wstring const & storeRelativePath,
                std::wstring const & destinationFullPath,
                StoreFileVersion const version,
                std::vector<std::wstring> const & availableShares,
                Api::IFileStoreServiceClientProgressEventHandlerPtr &&,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const &callback,
                Common::AsyncOperationSPtr const &parent);
            virtual Common::ErrorCode EndDownload(
                Common::AsyncOperationSPtr const &operation);

            virtual Common::AsyncOperationSPtr BeginCheckExistence(
                std::wstring const & storeRelativePath,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const &callback,
                Common::AsyncOperationSPtr const &parent);
            virtual Common::ErrorCode EndCheckExistence(
                Common::AsyncOperationSPtr const &operation,
                /* [out] */ bool & result);

            virtual Common::AsyncOperationSPtr BeginList(
                std::wstring const & storeRelativePath,
                std::wstring const & continuationToken,
                bool shouldIncludeDetails,
                bool isRecursive,
                bool isPaging,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const &callback,
                Common::AsyncOperationSPtr const &parent) override;
            virtual Common::ErrorCode EndList(
                Common::AsyncOperationSPtr const &operation,
                /* [out] */ StoreFileInfoMap & availableFiles,
                /* [out] */ std::vector<StoreFolderInfo> & availableFolders,
                /* [out] */ std::vector<std::wstring> & availableShares,
                /* [out] */ std::wstring & continuationToken) override;

            virtual Common::AsyncOperationSPtr BeginDelete(
                std::wstring const & storeRelativePath,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const &callback,
                Common::AsyncOperationSPtr const &parent);
            virtual Common::ErrorCode EndDelete(
                Common::AsyncOperationSPtr const &operation);

            virtual Common::AsyncOperationSPtr BeginListUploadSession(
                std::wstring const & storeRelativePath,
                Common::Guid const & sessionId,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent);
            virtual Common::ErrorCode EndListUploadSession(
                Common::AsyncOperationSPtr const & operation,
                /* [out] */ UploadSession & uploadSession);

            virtual Common::AsyncOperationSPtr BeginCreateUploadSession(
                std::wstring const & storeRelativePath,
                Common::Guid const & sessionId,
                std::uint64_t fileSize,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent) override;
            virtual Common::ErrorCode EndCreateUploadSession(
                Common::AsyncOperationSPtr const & operation) override;

            virtual Common::AsyncOperationSPtr BeginUploadChunk(
                std::wstring const & localSource,
                Common::Guid const & sessionId,
                std::uint64_t startPosition,
                std::uint64_t endPosition,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent) override;
            virtual Common::ErrorCode EndUploadChunk(
                Common::AsyncOperationSPtr const & operation) override;

            virtual Common::AsyncOperationSPtr BeginUploadChunkContent(
                /* [in][out] */ Transport::MessageUPtr &chunkContentMessage,
                /* [in][out] */ Management::FileStoreService::UploadChunkContentDescription & uploadChunkContentDescription,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent) override;
            virtual Common::ErrorCode EndUploadChunkContent(
                Common::AsyncOperationSPtr const & operation) override;

            virtual Common::AsyncOperationSPtr BeginDeleteUploadSession(
                Common::Guid const & sessionId,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent) override;
            virtual Common::ErrorCode EndDeleteUploadSession(
                Common::AsyncOperationSPtr const & operation) override;

            virtual Common::AsyncOperationSPtr BeginCommitUploadSession(
                std::wstring const & storeRelativePath,
                Common::Guid const & sessionId,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent) override;
            virtual Common::ErrorCode EndCommitUploadSession(
                Common::AsyncOperationSPtr const & operation) override;

        private:
            class ClientBaseAsyncOperation;
            friend class ClientBaseAsyncOperation;

            class UploadAsyncOperation;
            friend class UploadAsyncOperation;

            class DownloadAsyncOperation;
            friend class DownloadAsyncOperation;

        private:
            std::wstring const serviceName_;
            Api::IClientFactoryPtr clientFactory_;

            Api::IFileStoreServiceClientPtr fileStoreServiceClient_;

            InternalFileStoreClientSPtr internalFileStoreClient_;

            Common::RwLock lock_;
            bool opened_;
        };
    }
}
