// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace ServiceModel
{
    class LoadMetricReport
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
        DEFAULT_COPY_CONSTRUCTOR(LoadMetricReport)
        DEFAULT_COPY_ASSIGNMENT(LoadMetricReport)
        
    public:
        LoadMetricReport(
            std::wstring const & name,
            unsigned int value,
            double currentValue,
            Common::DateTime lastReportedTime);

        LoadMetricReport();

        LoadMetricReport(LoadMetricReport && other);

        LoadMetricReport & operator=(LoadMetricReport && other);
        
        __declspec(property(get = get_Name)) std::wstring const & Name;
        std::wstring const & get_Name() const { return name_; }

        __declspec(property(get = get_Value)) unsigned int Value;
        unsigned int get_Value() const { return value_; }

        __declspec(property(get = get_CurrentValue)) double CurrentValue;
        double get_CurrentValue() const { return currentValue_; }

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_LOAD_METRIC_REPORT & publicResult) const ;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_LOAD_METRIC_REPORT const& publicResult);

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_04(
            name_, 
            value_, 
            lastReportedTime_,
            currentValue_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Constants::Name, name_);
            fields.Field(Constants::Value, value_);
            fields.Field(Constants::LastReportedUtc, lastReportedTime_);
            fields.Field(Constants::CurrentValue, currentValue_);
        }

    private:
        std::wstring name_;
        unsigned int value_;
        double currentValue_;
        Common::DateTime lastReportedTime_;
    };
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::LoadMetricReport);
