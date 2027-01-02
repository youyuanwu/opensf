// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Reliability
{
    struct AverageServiceLoadScalingTrigger;
    using AverageServiceLoadScalingTriggerSPtr = std::shared_ptr<AverageServiceLoadScalingTrigger>;

    struct AverageServiceLoadScalingTrigger : public ScalingTrigger
    {
    public:
        AverageServiceLoadScalingTrigger();

        AverageServiceLoadScalingTrigger(
            std::wstring const& metricName,
            double lowerLoadThreshold,
            double upperLoadThreshold,
            unsigned int scaleIntervalInSeconds,
            bool useOnlyPrimaryLoad);

        AverageServiceLoadScalingTrigger(AverageServiceLoadScalingTrigger const & other) = default;
        AverageServiceLoadScalingTrigger & operator=(AverageServiceLoadScalingTrigger const & other) = default;
        AverageServiceLoadScalingTrigger(AverageServiceLoadScalingTrigger && other) = default;
        AverageServiceLoadScalingTrigger & operator=(AverageServiceLoadScalingTrigger && other) = default;

        virtual ~AverageServiceLoadScalingTrigger() = default;

        virtual bool Equals(ScalingTriggerSPtr const & other, bool ignoreDynamicContent) const;

        __declspec(property(get = get_MetricName)) std::wstring const& MetricName;
        std::wstring const& get_MetricName() const { return metricName_; }

        __declspec(property(get = get_LowerLoadThreshold)) double LowerLoadThreshold;
        double get_LowerLoadThreshold() const { return lowerLoadThreshold_; }

        __declspec(property(get = get_UpperLoadThreshold)) double UpperLoadThreshold;
        double get_UpperLoadThreshold() const { return upperLoadThreshold_; }

        __declspec(property(get = get_ScaleIntervalInSeconds)) unsigned int ScaleIntervalInSeconds;
        unsigned int get_ScaleIntervalInSeconds() const { return scaleIntervalInSeconds_; }

        virtual std::wstring GetMetricName() const { return metricName_; }

        __declspec (property(get = get_UseOnlyPrimaryLoad)) bool UseOnlyPrimaryLoad;
        bool get_UseOnlyPrimaryLoad() const { return useOnlyPrimaryLoad_; }

        virtual void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(metricName_)
        END_DYNAMIC_SIZE_ESTIMATION()

        virtual void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_SCALING_TRIGGER & scalingPolicy) const;
        virtual Common::ErrorCode FromPublicApi(
            FABRIC_SCALING_TRIGGER const &);

        virtual Common::ErrorCode Validate(bool isStateful) const;

        virtual void ReadFromXml(Common::XmlReaderUPtr const & xmlReader);
        virtual Common::ErrorCode WriteToXml(Common::XmlWriterUPtr const & xmlWriter);

        FABRIC_FIELDS_05(metricName_, lowerLoadThreshold_, upperLoadThreshold_, scaleIntervalInSeconds_, useOnlyPrimaryLoad_);
    private:
        std::wstring metricName_;
        double lowerLoadThreshold_;
        double upperLoadThreshold_;
        unsigned int scaleIntervalInSeconds_;
        bool useOnlyPrimaryLoad_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "MetricName", &AverageServiceLoadScalingTrigger::metricName_,
            "LowerLoadThreshold", Common::JsonWireMember<&AverageServiceLoadScalingTrigger::lowerLoadThreshold_>{},
            "UpperLoadThreshold", Common::JsonWireMember<&AverageServiceLoadScalingTrigger::upperLoadThreshold_>{},
            "ScaleIntervalInSeconds", Common::JsonWireMember<&AverageServiceLoadScalingTrigger::scaleIntervalInSeconds_>{},
            "UseOnlyPrimaryLoad", &AverageServiceLoadScalingTrigger::useOnlyPrimaryLoad_});
    };
}