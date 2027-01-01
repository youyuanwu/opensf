// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/Win32Types.h"

import opensf.ktl.status;

namespace Data
{
    namespace Utilities
    {
        class StatusConverter
        {
        public:
            // Preserve SF status encodings in native lock and transaction code.
            static const ktl::StatusCode ObjectClosed;
            static const ktl::StatusCode ObjectDisposed;
            static const ktl::StatusCode InvalidOperation;
            static const ktl::StatusCode ServiceMetadataMismatch;
            static const ktl::StatusCode BackupInProgress;
            static const ktl::StatusCode CommunicationError;
            static const ktl::StatusCode MissingFullBackup;
            static const ktl::StatusCode InvalidNameUri;
            static const ktl::StatusCode NameAlreadyExists;
            static const ktl::StatusCode NameDoesNotExist;
            static const ktl::StatusCode NotReadable;
            static const ktl::StatusCode NotReady;
            static const ktl::StatusCode WriteConflict;
            static const ktl::StatusCode Timeout;
            static const ktl::StatusCode NoWriteQuorum;
            static const ktl::StatusCode NotPrimary;
            static const ktl::StatusCode ReplicationOperationTooLarge;
            static const ktl::StatusCode ReconfigurationPending;
            static const ktl::StatusCode ReplicationQueueFull;
            static const ktl::StatusCode ServiceTooBusy;
            static const ktl::StatusCode TransactionNotActive;
            static const ktl::StatusCode TransactionAborted;
            static const ktl::StatusCode MultithreadedTransactionsNotAllowed;

            // Summary:
            // This test whether the input HRESULT is an SF HRESULT (ERROR_CODE_VALUE).
            // 
            // Returned boolean indicates whether the input HRESULT is a SF HRESULT.
            // TODO: ForceInline and Inline cause build warning LNK4221.
            static bool IsSFHResult(/* [in] */ Common::SfResult hResult) noexcept;

            // Summary:
            // This method converts an SF HRESULT (ERROR_CODE_VALUE) into SF STATUS.
            // 
            // Returned boolean indicates whether conversion was successful.
            // TODO: ForceInline and Inline cause build warning LNK4221.
            static bool TryConvertToSFSTATUS(/* [in] */ Common::SfResult hResult, /* [out] */ ktl::StatusCode & status) noexcept;
            
            // Summary:
            // Same as TryConvertToSFSTATUS, expect that the method asserts if the conversion is not successful
            static ktl::StatusCode ConvertToSFSTATUS(/* [in] */ Common::SfResult hResult) noexcept;

            // Summary:
            // This method converts an HRESULT into NTSTATUS.
            // Unlike TryConvertToSFSTATUS which converts SF HRESULT into NTSTATUS without loss,
            // This method falls back to set conversion dictionary for well known error codes.
            // If the HRESULT is not SF HRESULT and not in the well known dictionary, conversion will fail.
            // 
            // Returned boolean indicates whether conversion was successful.
            // TODO: ForceInline and Inline cause build warning LNK4221.
            static bool TryConvert(/* [in] */ Common::SfResult hResult, /* [out] */ ktl::StatusCode & status) noexcept;
 
            // Summary:
            // Same as TryConvert, expect that the method asserts if the conversion is not successful
            static ktl::StatusCode Convert(/* [in] */ Common::SfResult hResult) noexcept;

        public: // NTSTATUS to HRESULT
            // Summary:
            // This test whether the a NTSTATUS is an SF STATUS (ERROR_CODE_VALUE).
            // 
            // Returned boolean indicates whether the input HRESULT is a SF HRESULT.
            // TODO: ForceInline and Inline cause build warning LNK4221.
            static bool IsSFStatus(/* [in] */ ktl::StatusCode status) noexcept;

            // Summary:
            // This method converts a SF STATUS in to SF HRESULT (ERROR_CODE_VALUE).
            // 
            // Returned boolean indicates whether conversion was successful.
            // TODO: ForceInline and Inline cause build warning LNK4221.
            static bool ToSFHResult(/* [in] */ ktl::StatusCode status, /* [out] */ Common::SfResult & hResult) noexcept;

            // Summary:
            // This method converts an NTSTATUS into HRESULT.
            // Unlike ToSFHResult which converts SF STATUS into SF HRESULT without loss,
            // this method falls back to conversion dictionary for well known error codes.
            // If input status is not SF STATUS and not in the well known dictionary, wrapping is used.
            // 
            static Common::SfResult ToHResult(/* [in] */ ktl::StatusCode status) noexcept;

        private:
            static bool MapToNTStatus(/* [in] */ Common::SfResult hResult, /* [out] */ ktl::StatusCode & status) noexcept;
            static bool MapToHResult(/* [in] */ ktl::StatusCode status, /* [out] */ Common::SfResult & hResult) noexcept;

        private:
            // System error code is from 0x0 - 0x3E7F. To build the HRESULT, it masks the error code with 0x8007FFFF.
            // So if it is a Win32 error, the first four bytes should be 0x8007. And to get the win32 error code, we
            // get the last four bytes.
            static bool TryConvertWin32ErrorCode(
                /* [in] */ Common::SfResult hResult,
                /* [out] */ ktl::StatusCode & status) noexcept;

        private:
            static const Common::SfResult HighMask = 0x80071800;
            static const Common::SfResult LowMask = 0x000007FF;

            static const Common::SfResult HighBytesMask = 0xFFFF0000;
            static const Common::SfResult LowBytesMask = 0x0000FFFF;
            static const Common::SfResult Win32HighBytesMask = 0x80070000;

            // Mask used to zero out everything but the severity bit until the highest reserved error code bit.
            static const std::int32_t SFLowMask = 0x8003FFFF;
            static const std::int32_t SFStatusHighMask = 0x60400000;

            static const std::int32_t LowestSFErrorCode = 0x3BC;
            static const std::int32_t HighestSFErrorCode = 0x54B;

        private:
            static const std::int32_t LowestSFStatus = 0xE0431BBC;
            static const std::int32_t HighestSFStatus = 0xE0431D4B;
            static const std::int32_t SFHResultHighMask = 0x80071800;
            
        };
    }
}
