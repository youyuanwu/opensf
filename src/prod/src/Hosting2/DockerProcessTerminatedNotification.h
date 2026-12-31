// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Hosting2
{
    class DockerProcessTerminatedNotification : public Serialization::FabricSerializable
    {
    public:
        DockerProcessTerminatedNotification();
        DockerProcessTerminatedNotification(
            std::uint32_t exitCode,
            std::uint32_t continuousFailureCount,
            Common::TimeSpan nextStartTime);

        __declspec(property(get=get_ExitCode)) std::uint32_t ExitCode;
        std::uint32_t get_ExitCode() const { return exitCode_; }

        __declspec(property(get = get_ContinuousFailureCount)) std::uint32_t ContinuousFailureCount;
        std::uint32_t get_ContinuousFailureCount() const { return continuousFailureCount_; }

        __declspec(property(get = get_NextStartTime)) Common::TimeSpan const& NextStartTime;
        Common::TimeSpan get_NextStartTime() const { return nextStartTime_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_03(exitCode_, continuousFailureCount_, nextStartTime_);

    private:
        std::uint32_t exitCode_;
        std::uint32_t continuousFailureCount_;
        Common::TimeSpan nextStartTime_;
    };
}
