// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Hosting2
{
    class DeactivateContainerRequest : public Serialization::FabricSerializable
    {
    public:
        DeactivateContainerRequest();
        DeactivateContainerRequest(
            ContainerDeactivationArgs && deactivationArgs,
            std::int64_t timeoutTicks);

        __declspec(property(get = get_DeactivationArgs)) ContainerDeactivationArgs const & DeactivationArgs;
        ContainerDeactivationArgs const & get_DeactivationArgs() const { return deactivationArgs_; }

        __declspec(property(get = get_TimeoutTicks)) std::int64_t TimeoutInTicks;
        std::int64_t get_TimeoutTicks() const { return timeoutTicks_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_02(deactivationArgs_, timeoutTicks_);

    private:
        ContainerDeactivationArgs deactivationArgs_;
        std::int64_t timeoutTicks_;
    };
}
