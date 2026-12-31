// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>

namespace Hosting2
{
    namespace ContainerEventType
    {
        enum Enum : Common::Win32ULong
        {
            None = 0,
            Stop = 1,
            Die = 2,
            Health = 3,
            FirstValidEnum = None,
            LastValidEnum = Health
        };

        void WriteToTextWriter(/* [in] */ Common::TextWriter & w, Enum const & e);

        Common::ErrorCode FromPublicApi(/* [in] */ ::FABRIC_CONTAINER_EVENT_TYPE, /* [out] */ Enum &);

        DECLARE_ENUM_STRUCTURED_TRACE(ServicePackageActivationMode)
    }

    class ContainerEventDescription : public Serialization::FabricSerializable
    {
    public:
        ContainerEventDescription();

        __declspec(property(get = get_EventType)) ContainerEventType::Enum EventType;
        ContainerEventType::Enum get_EventType() const { return eventType_; }

        __declspec(property(get = get_ContainerId)) std::wstring const & ContainerId;
        std::wstring const & get_ContainerId() const { return containerId_; }

        __declspec(property(get = get_ContainerName)) std::wstring const & ContainerName;
        std::wstring const & get_ContainerName() const { return containerName_; }

        __declspec(property(get = get_TimeStampInSeconds)) std::int64_t TimeStampInSeconds;
        std::int64_t get_TimeStampInSeconds() const { return timeStampInSeconds_; }

        __declspec(property(get = get_IsHealthy)) bool IsHealthy;
        bool get_IsHealthy() const { return isHealthy_; }

        __declspec(property(get = get_IsHealthEvent)) bool IsHealthEvent;
        bool get_IsHealthEvent() const { return (eventType_ == ContainerEventType::Health); }

        __declspec(property(get = get_ExitCode)) Common::Win32ULong ExitCode;
        Common::Win32ULong get_ExitCode() const { return exitCode_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        Common::ErrorCode FromPublicApi(FABRIC_CONTAINER_EVENT_DESCRIPTION const & eventDescription);

        FABRIC_FIELDS_06(eventType_, containerId_, containerName_, timeStampInSeconds_, isHealthy_, exitCode_);

    private:
        ContainerEventType::Enum eventType_;
        std::wstring containerId_;
        std::wstring containerName_;
        std::int64_t timeStampInSeconds_;
        
        bool isHealthy_; // Applies to health event.
        Common::Win32ULong exitCode_; // Applies for die event.
    };
}

DEFINE_USER_ARRAY_UTILITY(Hosting2::ContainerEventDescription);
