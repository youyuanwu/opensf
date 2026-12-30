// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include "Common/Win32Types.h"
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

        __declspec(property(get=get_Value)) Win32Long Value;

        inline Win32Long get_Value() const
        {
            AcquireReadLock grab(stateLock_);
            return state_;   
        }

        inline Win32Long get_Value_CallerHoldsLock() const
        {
            return state_;   
        }

        void WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const;
        static std::wstring ToString(Win32Long state);
    
        static const Win32Long Created  = 1;
        static const Win32Long Opening  = 2;
        static const Win32Long Opened   = 4;
        static const Win32Long Closing  = 8;
        static const Win32Long Closed   = 16;
        static const Win32Long Failed   = 32;
        static const Win32Long Aborted  = 64;

    private:
        Common::ErrorCode TransitionToOpening();
        Common::ErrorCode TransitionToOpened();
        Common::ErrorCode TransitionToClosing();
        Common::ErrorCode TransitionToClosed();
        void TransitionToFailed();
        void TransitionToAborted(bool & shouldCallOnAbort);
        void SetStateToAborted();

        mutable Common::RwLock stateLock_;
        Win32Long state_;
        bool abortCalled_;
        bool closeCalled_;

        static const Win32Long DestructEntryMask = Created | Closed | Aborted;
        static const Win32Long FailedEntryMask = Opening | Closing;
        static const Win32Long AbortedEntryMask = Opened | Failed;

        friend AsyncFabricComponent;
        friend FabricComponent;
    };
}
