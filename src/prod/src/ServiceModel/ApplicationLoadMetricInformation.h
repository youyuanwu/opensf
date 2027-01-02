// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

#include <cstdint>

namespace ServiceModel
{
    class ApplicationLoadMetricInformation 
        : public Serialization::FabricSerializable
    {
    public:
        ApplicationLoadMetricInformation();

        ApplicationLoadMetricInformation(ApplicationLoadMetricInformation && other);
        ApplicationLoadMetricInformation(ApplicationLoadMetricInformation const & other);

        ApplicationLoadMetricInformation const & operator = (ApplicationLoadMetricInformation const & other);
        ApplicationLoadMetricInformation const & operator = (ApplicationLoadMetricInformation && other);
        
        __declspec(property(get=get_Name, put=put_Name)) std::wstring const& Name;
        std::wstring const& get_Name() const { return name_; }
        void put_Name(std::wstring && name) { name_ = std::move(name); }

        __declspec(property(get = get_ReservationCapacity, put = put_ReservationCapacity)) std::int64_t ReservationCapacity;
        std::int64_t get_ReservationCapacity() const { return reservationCapacity_; }
        void put_ReservationCapacity(std::int64_t reservationCapacity) { reservationCapacity_ = reservationCapacity; }

        __declspec(property(get = get_ApplicationCapacity, put = put_ApplicationCapacity)) std::int64_t ApplicationCapacity;
        std::int64_t get_ApplicationCapacity() const { return applicationCapacity_; }
        void put_ApplicationCapacity(std::int64_t applicationCapacity) { applicationCapacity_ = applicationCapacity; }

        __declspec(property(get = get_ApplicationLoad, put = put_ApplicationLoad)) std::int64_t ApplicationLoad;
        std::int64_t get_ApplicationLoad() const { return applicationLoad_; }
        void put_ApplicationLoad(std::int64_t applicationLoad) { applicationLoad_ = applicationLoad; }

        void ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_APPLICATION_LOAD_METRIC_INFORMATION  &) const;
        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_APPLICATION_LOAD_METRIC_INFORMATION  const &);
        
        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_04(name_,
            reservationCapacity_,
            applicationCapacity_,
            applicationLoad_);

    private:
        std::wstring name_;
        std::int64_t reservationCapacity_;
        std::int64_t applicationCapacity_;
        std::int64_t applicationLoad_;

    public:
        static constexpr auto json_fields = std::tuple{
            "Name", &ApplicationLoadMetricInformation::name_,
            "ReservationCapacity", Common::JsonWireMember<&ApplicationLoadMetricInformation::reservationCapacity_>{},
            "ApplicationCapacity", Common::JsonWireMember<&ApplicationLoadMetricInformation::applicationCapacity_>{},
            "ApplicationLoad", Common::JsonWireMember<&ApplicationLoadMetricInformation::applicationLoad_>{}};
    };
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ApplicationLoadMetricInformation);

