// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Hosting2
{
    class ServiceTypeRegistrationEventArgs
    {
    public:
        ServiceTypeRegistrationEventArgs(std::uint64_t const sequenceNumber, ServiceTypeRegistrationSPtr const & registration);
        ServiceTypeRegistrationEventArgs(ServiceTypeRegistrationEventArgs const & other);
        ServiceTypeRegistrationEventArgs(ServiceTypeRegistrationEventArgs && other);

        __declspec(property(get=get_SequenceNumber)) std::uint64_t const SequenceNumber;
        inline std::uint64_t const get_SequenceNumber() const { return sequenceNumber_; };

        __declspec(property(get=get_Registration)) ServiceTypeRegistrationSPtr const & Registration;
        ServiceTypeRegistrationSPtr const & get_Registration() const { return registration_; }

        ServiceTypeRegistrationEventArgs const & operator = (ServiceTypeRegistrationEventArgs const & other);
        ServiceTypeRegistrationEventArgs const & operator = (ServiceTypeRegistrationEventArgs && other);

        void WriteTo(Common::TextWriter& w, Common::FormatOptions const&) const;

    private:
        ServiceTypeRegistrationSPtr registration_;
        std::uint64_t sequenceNumber_;
    };
}
