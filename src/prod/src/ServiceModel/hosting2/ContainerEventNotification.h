// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>

namespace Hosting2
{
    class ContainerEventNotification : public Serialization::FabricSerializable
    {
    public:
        ContainerEventNotification();

        __declspec(property(get = get_SinceTime)) std::int64_t SinceTime;
        std::int64_t get_SinceTime() const { return sinceTime_; }

        __declspec(property(get = get_UntilTime)) std::int64_t UntilTime;
        std::int64_t get_UntilTime() const { return untilTime_; }

        __declspec(property(get = get_EventList)) std::vector<ContainerEventDescription> const & EventList;
        std::vector<ContainerEventDescription> const & get_EventList() const { return eventList_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        Common::ErrorCode FromPublicApi(FABRIC_CONTAINER_EVENT_NOTIFICATION const & notification);

        FABRIC_FIELDS_03(sinceTime_, untilTime_, eventList_);

    private:
        std::int64_t sinceTime_;
        std::int64_t untilTime_;
        std::vector<ContainerEventDescription> eventList_;
    };
}
