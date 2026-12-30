// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#define FAKEFILE_TAG 'FAKE'

namespace Data
{
    namespace TestCommon
    {
        class FileFormatTestHelper
        {
        public:
            static ktl::Awaitable<ktl::StatusCode> CreateBlockFile(
                /* [in] */ KWString& fileName,
                /* [in] */ KAllocator& allocator,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ KBlockFile::SPtr & fakeFileSPtr,
                /* [out] */ ktl::io::KFileStream::SPtr & fakeStream
            )
            {
                ktl::StatusCode status;

                status = co_await KBlockFile::CreateSparseFileAsync(
                    fileName,
                    true,
                    KBlockFile::eOpenAlways,
                    fakeFileSPtr,
                    nullptr,
                    allocator,
                    FAKEFILE_TAG);

                if (!ktl::status::succeeded(status))
                {
                    co_return status;
                }

                status = ktl::io::KFileStream::Create(fakeStream, allocator, FAKEFILE_TAG);
                if (!ktl::status::succeeded(status))
                {
                    co_return status;
                }

                co_return STATUS_SUCCESS;
            }

            static ktl::Awaitable<ktl::StatusCode> ForceCreateNewBlockFile(
                /* [in] */ KWString&  fileName,
                /* [in] */ KAllocator& allocator,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ KBlockFile::SPtr & fakeFileSPtr,
                /* [out] */ ktl::io::KFileStream::SPtr & fakeStream
            )
            {
                ktl::StatusCode status;

                status = co_await KBlockFile::CreateSparseFileAsync(
                    fileName,
                    true,
                    KBlockFile::eCreateAlways,
                    fakeFileSPtr,
                    nullptr,
                    allocator,
                    FAKEFILE_TAG);


                if (!ktl::status::succeeded(status))
                {
                    co_return status;
                }

                status = ktl::io::KFileStream::Create(fakeStream, allocator, FAKEFILE_TAG);
                if (!ktl::status::succeeded(status))
                {
                    co_return status;
                }

                co_return STATUS_SUCCESS;
            }
        };
    }
}

