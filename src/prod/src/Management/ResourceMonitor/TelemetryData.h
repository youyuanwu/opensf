// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace ResourceMonitor
{
    class Metric : public Common::IFabricJsonSerializable
    {
    public:
        Metric() {}
        ~Metric() {}
        Metric(std::wstring const & name, double value) 
            :Name(name),
            Value(value)
        {
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Metric::NameParameter, Name);
            fields.Field(Metric::ValueParameter, Value);
        }

        std::wstring Name;
        double Value;

        static Common::WStringLiteral const NameParameter;
        static Common::WStringLiteral const ValueParameter;
    };

    class Properties : public Common::IFabricJsonSerializable
    {
    public:
        Properties() {}
        ~Properties() {}

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Properties::PartitionParameter, PartitionId);
        }

        std::wstring PartitionId;

        static Common::WStringLiteral const PartitionParameter;
    };

    class BaseData : public Common::IFabricJsonSerializable
    {
    public:
        BaseData() {}
        ~BaseData() {}
        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(BaseData::MetricParameter, Metrics);
            fields.Field(BaseData::PropertyParameter, Property);
        }

        std::vector<Metric> Metrics;
        Properties Property;

        static Common::WStringLiteral const MetricParameter;
        static Common::WStringLiteral const PropertyParameter;
    };

    class Data : public Common::IFabricJsonSerializable
    {
    public:
        Data() {}
        ~Data() {}
        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Data::BaseTypeParameter, BaseType);
            fields.Field(Data::BaseDataParameter, BaseDataValue);
        }

        std::wstring BaseType;
        BaseData BaseDataValue;

        static Common::WStringLiteral const BaseTypeParameter;
        static Common::WStringLiteral const BaseDataParameter;
    };

    class TelemetryEvent;

    class Envelope : public Common::IFabricJsonSerializable
    {
    public:
        Envelope() {}
        ~Envelope() {}

        static Envelope CreateTelemetryMessage(TelemetryEvent && event, std::wstring const & instrumentationKey);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Envelope::NameParameter, Name);
            fields.Field(Envelope::TimeParameter, Time);
            fields.Field(Envelope::IKeyParameter, Ikey);
            fields.Field(Envelope::DataParameter, DataValue);
        }

        std::wstring Name;
        std::wstring Time;
        std::wstring Ikey;
        Data DataValue;
        static Common::WStringLiteral const IKeyParameter;
        static Common::WStringLiteral const TimeParameter;
        static Common::WStringLiteral const NameParameter;
        static Common::WStringLiteral const DataParameter;
    };
}
