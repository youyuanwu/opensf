// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include "Common/Atomics.h"
#include "Common/macro.h"
#include "Common/IntegerTypes.h"

namespace Common { class TextWriter; }

namespace Store
{
    namespace StoreBackupRequester
    {
        enum Enum : uint32
        {
            User = 0,
            LogTruncation = 1,
            System = 2
        };

        void WriteToTextWriter(/* [in] */ Common::TextWriter & w, Enum const & e);
        bool IsValid(Enum const & e);
    }

    class StoreBackupState
    {
    public:
        using State = Common::atomic_long::value_type;

        StoreBackupState() : backupState_(Inactive)
        {
        }

        bool TryAcquire(State desiredBackupState, State & backupStateIfNotAcquired)
        {
            backupStateIfNotAcquired = Inactive;
            return backupState_.compare_exchange_weak(backupStateIfNotAcquired, desiredBackupState);
        }

        void Release()
        {
            backupState_.store(Inactive);
        }

        __declspec(property(get = get_Value)) State Value;
        State get_Value() { return backupState_.load(); }

        static constexpr State Inactive = 0x01;
        static constexpr State ActiveByUser = 0x02;
        static constexpr State ActiveByLogTruncation = 0x04;
        static constexpr State ActiveBySystem = 0x08;

    private:
        Common::atomic_long backupState_;
    };

    class ScopedActiveBackupState;
    typedef std::shared_ptr<ScopedActiveBackupState> ScopedActiveBackupStateSPtr;

    class ScopedActiveBackupState
    {
        DENY_COPY(ScopedActiveBackupState);

    private:
        ScopedActiveBackupState(/* [in] */ StoreBackupState & activeBackupState, StoreBackupState::State desiredBackupState);

    public:
        virtual ~ScopedActiveBackupState();

        static bool TryAcquire(
            /* [in] */ StoreBackupState & activeBackupState,
            /* [in] */ StoreBackupRequester::Enum const & backupRequester,
            /* [out] */ ScopedActiveBackupStateSPtr & scopedBackupState);

        __declspec(property(get = get_IsOwnedByUser)) bool IsOwnedByUser;
        bool get_IsOwnedByUser() const { return (this->State == StoreBackupState::ActiveByUser); }

        __declspec(property(get = get_IsOwnedBySystem)) bool IsOwnedBySystem;
        bool get_IsOwnedBySystem() const { return (this->State == StoreBackupState::ActiveBySystem); }

        __declspec(property(get = get_IsOwnedByLogTruncation)) bool IsOwnedByLogTruncation;
        bool get_IsOwnedByLogTruncation() const { return (this->State == StoreBackupState::ActiveByLogTruncation); }

    private:
        __declspec(property(get = get_State)) StoreBackupState::State State;
        StoreBackupState::State get_State() const { return hasAcquired_ ? activeBackupState_.Value : backupStateIfNotAcquired_; }

        StoreBackupState & activeBackupState_;
        bool hasAcquired_;
        StoreBackupState::State backupStateIfNotAcquired_;
    };
}
