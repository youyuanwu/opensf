// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace ServiceModel
{
    struct ApplicationServiceDescription;
    struct ServiceGroupTypeMemberDescription;
    struct ServiceGroupTypeDescription;
    struct ServiceGroupMemberDescription;
    struct ServiceTypeDescription;
	struct ApplicationServiceTemplateDescription;
    struct ServiceLoadMetricDescription 
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
    public:
        ServiceLoadMetricDescription();
        ServiceLoadMetricDescription(std::wstring name, 
            WeightType::Enum weight,
            unsigned int primaryDefaultLoad,
            unsigned int secondaryDefaultLoad);
        ServiceLoadMetricDescription(ServiceLoadMetricDescription const & other);
        ServiceLoadMetricDescription(ServiceLoadMetricDescription && other);

        ServiceLoadMetricDescription const & operator = (ServiceLoadMetricDescription const & other);
        ServiceLoadMetricDescription const & operator = (ServiceLoadMetricDescription && other);

        bool operator == (ServiceLoadMetricDescription const & other) const;
        bool operator != (ServiceLoadMetricDescription const & other) const;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        void ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION & publicDescription) const;
        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION const & publicDescription);

        void clear();

        std::wstring ToString() const;

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Constants::Name, Name);
            fields.Enum(Constants::Weight, Weight);
            fields.Field(Constants::PrimaryDefaultLoad, PrimaryDefaultLoad);
            fields.Field(Constants::SecondaryDefaultLoad, SecondaryDefaultLoad);
            fields.Field(Constants::DefaultLoad, PrimaryDefaultLoad);
        }

        FABRIC_FIELDS_04(PrimaryDefaultLoad, SecondaryDefaultLoad, Name, Weight);

    public:
        unsigned int PrimaryDefaultLoad;
        unsigned int SecondaryDefaultLoad;
        std::wstring Name;
        WeightType::Enum Weight;

    private:
        friend struct ApplicationServiceDescription;
        friend struct ServiceGroupTypeMemberDescription;
        friend struct ServiceGroupTypeDescription;
        friend struct ServiceGroupMemberDescription;
        friend struct ServiceTypeDescription;
		friend struct ApplicationServiceTemplateDescription;
        void ReadFromXml(Common::XmlReaderUPtr const &);
		Common::ErrorCode WriteToXml(Common::XmlWriterUPtr const &);
    };
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ServiceLoadMetricDescription);
