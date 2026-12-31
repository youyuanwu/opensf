// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <memory>

namespace Hosting2
{
    class OverlayNetworkResource;
    using OverlayNetworkResourceSPtr = std::shared_ptr<OverlayNetworkResource>;

    // This class supports the following features -
    // 1) An instance of this class represents a single network resource in a pool,
    // including its current reservation state.
    // 2) Built in comparator and hasher functions, to allow the set container to figure out if the network resource is unique.
    class OverlayNetworkResource
    {
        DENY_COPY(OverlayNetworkResource);

    public:
        OverlayNetworkResource(
            unsigned int ipAddress,
            std::uint64_t macAddress);

        OverlayNetworkResource(
            unsigned int ipAddress,
            std::uint64_t macAddress,
            std::wstring reservationId);

        OverlayNetworkResource(
            std::wstring ipAddress,
            std::wstring macAddress);

        virtual ~OverlayNetworkResource() {};

        __declspec(property(get = get_IPV4Address)) unsigned int IPV4Address;
        unsigned int get_IPV4Address() const { return this->IPV4Address_; }

        __declspec(property(get = get_MacAddress)) std::uint64_t MacAddress;
        std::uint64_t get_MacAddress() const { return this->macAddress_; }

        __declspec(property(get = get_ReservationId, put = set_ReservationId)) const std::wstring &ReservationId;
        const std::wstring &get_ReservationId() const { return this->reservationId_; }
        void set_ReservationId(const std::wstring &reservation) { this->reservationId_ = reservation; }

        // OverlayNetworkResourceSetHasher: Function object that provides hash function
        struct OverlayNetworkResourceSetHasher
        {
            std::size_t operator()(const OverlayNetworkResourceSPtr & k) const
            {
                return Common::StringUtility::GetHash(Common::wformatString("{0}:{1}", k->get_IPV4Address(), k->get_MacAddress()));
            }
        };

        // OverlayNetworkResourceSetComparator: Function object that provides comparison function
        struct OverlayNetworkResourceSetComparator
        {
            bool operator() (const OverlayNetworkResourceSPtr & left, const OverlayNetworkResourceSPtr & right) const
            {
                // need unique pair of ip and mac address
                if ((left->get_IPV4Address() == right->get_IPV4Address()) && (left->get_MacAddress() == right->get_MacAddress()))
                {
                    return true;
                }

                return false;
            }
        };

        // FormatAsString: Converts the network resource into a readable string
        std::wstring FormatAsString();

    private:
        unsigned int IPV4Address_;
        std::uint64_t macAddress_;
        std::wstring reservationId_;
    };
}