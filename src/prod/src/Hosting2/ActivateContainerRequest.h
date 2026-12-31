// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Hosting2
{
    class ActivateContainerRequest : public Serialization::FabricSerializable
    {
    public:
        ActivateContainerRequest();
        ActivateContainerRequest(
            ContainerActivationArgs && activationArgs,
            std::int64_t timeoutTicks);

        __declspec(property(get=get_ActivationArgs)) ContainerActivationArgs const & ActivationArgs;
        ContainerActivationArgs const & get_ActivationArgs() const { return activationArgs_; }

        __declspec(property(get=get_TimeoutTicks)) std::int64_t TimeoutInTicks;
        std::int64_t get_TimeoutTicks() const { return timeoutTicks_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_02(activationArgs_, timeoutTicks_);

    private:
        ContainerActivationArgs activationArgs_;
        std::int64_t timeoutTicks_;
    };
}
