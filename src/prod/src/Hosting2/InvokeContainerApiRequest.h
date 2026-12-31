// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Hosting2
{
    class InvokeContainerApiRequest : public Serialization::FabricSerializable
    {
    public:
        InvokeContainerApiRequest();
        InvokeContainerApiRequest(
            ContainerApiExecutionArgs && apiExecArgs,
            std::int64_t timeoutTicks);

        __declspec(property(get = get_ApiExecArgs)) ContainerApiExecutionArgs const & ApiExecArgs;
        ContainerApiExecutionArgs const & get_ApiExecArgs() const { return apiExecArgs_; }

        __declspec(property(get = get_TimeoutTicks)) std::int64_t TimeoutInTicks;
        std::int64_t get_TimeoutTicks() const { return timeoutTicks_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_02(apiExecArgs_, timeoutTicks_);

    private:
        ContainerApiExecutionArgs apiExecArgs_;
        std::int64_t timeoutTicks_;
    };
}
