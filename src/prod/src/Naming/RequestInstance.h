// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Naming
{
    class RequestInstance : public Common::TextTraceComponent<Common::TraceTaskCodes::NamingStoreService>
    {
        DENY_COPY(RequestInstance);

    public:
        RequestInstance();

        explicit RequestInstance(std::wstring const & traceId);

        __declspec(property(get=get_TraceId)) std::wstring const & TraceId;
        std::wstring const & get_TraceId() const { return traceId_; }

        void SetTraceId(std::wstring const &);

        std::int64_t GetNextInstance();

        void UpdateToHigherInstance(std::int64_t higherInstance);

    private:
        std::wstring traceId_;
        std::int64_t instance_;
        Common::RwLock lock_;
    };

    typedef std::unique_ptr<RequestInstance> RequestInstanceUPtr;
}
