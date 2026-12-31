// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Store
{
    class FileStreamFullCopyContext : public ReplicaActivityTraceComponent<Common::TraceTaskCodes::ReplicatedStore>
    {
    public:
        FileStreamFullCopyContext(
            Store::ReplicaActivityId const &,
            Common::File &&,
            ::FABRIC_SEQUENCE_NUMBER,
            std::int64_t fileSize);

        __declspec(property(get=get_Lsn)) ::FABRIC_SEQUENCE_NUMBER Lsn;
        ::FABRIC_SEQUENCE_NUMBER get_Lsn() const { return lsn_; }

        Common::ErrorCode ReadNextFileStreamChunk(
            bool isFirstChunk, 
            size_t targetCopyOperationSize,
            /* [out] */ std::unique_ptr<FileStreamCopyOperationData> &);

    private:
        std::wstring traceId_;
        Common::File file_;
        ::FABRIC_SEQUENCE_NUMBER lsn_;
        std::int64_t fileSize_;
        std::int64_t totalBytesRead_;
    };

    typedef std::shared_ptr<FileStreamFullCopyContext> FileStreamFullCopyContextSPtr;
}
