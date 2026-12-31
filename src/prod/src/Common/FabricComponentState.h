// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>
#include "Common/ErrorCode.h"
#include "Common/macro.h"
#include "Common/RwLock.h"

namespace Common
{
    class FormatOptions;
    class TextWriter;

    class AsyncFabricComponent;
    class FabricComponent;

    struct FabricComponentState
    {
        DENY_COPY(FabricComponentState)

    public:
        FabricComponentState();
        ~FabricComponentState();

        __declspec(property(get=get_Value)) std::int32_t Value;

        inline std::int32_t get_Value() const
        {
            AcquireReadLock grab(stateLock_);
            return state_;   
        }

        inline std::int32_t get_Value_CallerHoldsLock() const
        {
            return state_;   
        }

        void WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const;
        static std::wstring ToString(std::int32_t state);
    
        static const std::int32_t Created  = 1;
        static const std::int32_t Opening  = 2;
        static const std::int32_t Opened   = 4;
        static const std::int32_t Closing  = 8;
        static const std::int32_t Closed   = 16;
        static const std::int32_t Failed   = 32;
        static const std::int32_t Aborted  = 64;

    private:
        Common::ErrorCode TransitionToOpening();
        Common::ErrorCode TransitionToOpened();
        Common::ErrorCode TransitionToClosing();
        Common::ErrorCode TransitionToClosed();
        void TransitionToFailed();
        void TransitionToAborted(bool & shouldCallOnAbort);
        void SetStateToAborted();

        mutable Common::RwLock stateLock_;
        std::int32_t state_;
        bool abortCalled_;
        bool closeCalled_;

        static const std::int32_t DestructEntryMask = Created | Closed | Aborted;
        static const std::int32_t FailedEntryMask = Opening | Closing;
        static const std::int32_t AbortedEntryMask = Opened | Failed;

        friend AsyncFabricComponent;
        friend FabricComponent;
    };
}
