// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <map>

namespace Common
{
    class TraceEvent;
    class TraceEventContext;
}

namespace Hosting2
{
    class OperationStatusMap
    {
        DENY_COPY(OperationStatusMap)

    public:
        OperationStatusMap();

        void Initialize(std::wstring const & id);
        bool TryInitialize(std::wstring const & id, /* [out] */ OperationStatus & initializedStatus);

        OperationStatus Get(std::wstring const & id) const;
        bool TryGet(std::wstring const & id, /* [out] */ OperationStatus & status) const;

        void SetState(std::wstring const & id, OperationState::Enum const & state);
        void SetFailureCount(std::wstring const & id, std::uint32_t failureCount);
        void SetError(std::wstring const & id, Common::ErrorCode const & error);
        void Set( std::wstring const & id, 
            Common::ErrorCode const & error, 
            OperationState::Enum const & state = OperationState::Completed, 
            std::uint32_t failureCount = 0,
            std::uint32_t internalFailureCount = 0);
        void Set( std::wstring const & id, OperationStatus const status);

        bool TryRemove(std::wstring const & id, /* [out] */ OperationStatus & status);

        void WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const;

        static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name);
        void FillEventData(Common::TraceEventContext & context) const;

    private:
        mutable Common::RwLock lock_;
        std::map<std::wstring, OperationStatus, Common::IsLessCaseInsensitiveComparer<std::wstring>> map_;
    };
}
