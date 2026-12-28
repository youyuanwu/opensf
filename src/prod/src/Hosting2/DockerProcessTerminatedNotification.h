// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/IntegerTypes.h"

namespace Hosting2
{
    class DockerProcessTerminatedNotification : public Serialization::FabricSerializable
    {
    public:
        DockerProcessTerminatedNotification();
        DockerProcessTerminatedNotification(
            uint32 exitCode,
            uint32 continuousFailureCount,
            Common::TimeSpan nextStartTime);

        __declspec(property(get=get_ExitCode)) uint32 ExitCode;
        uint32 get_ExitCode() const { return exitCode_; }

        __declspec(property(get = get_ContinuousFailureCount)) uint32 ContinuousFailureCount;
        uint32 get_ContinuousFailureCount() const { return continuousFailureCount_; }

        __declspec(property(get = get_NextStartTime)) Common::TimeSpan const& NextStartTime;
        Common::TimeSpan get_NextStartTime() const { return nextStartTime_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_03(exitCode_, continuousFailureCount_, nextStartTime_);

    private:
        uint32 exitCode_;
        uint32 continuousFailureCount_;
        Common::TimeSpan nextStartTime_;
    };
}
