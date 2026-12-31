// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/ScopedHeap.h"
#include "Common/SizeEstimationMacros.h"
#include "Common/StringResource.h"
#include "ServiceModel/SchemaNames.h"
#include "ServiceModel/ServiceModelMacros.h"
#include "inc/resourceids.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.common.serialization;
import opensf.common.strings;
import opensf.common.xml;
import opensf.fabrictypes.internal;
import opensf.servicemodel.failover;

using namespace Common;
using namespace Reliability;
using namespace ServiceModel;

INITIALIZE_SIZE_ESTIMATION(AveragePartitionLoadScalingTrigger)

AveragePartitionLoadScalingTrigger::AveragePartitionLoadScalingTrigger()
    : ScalingTrigger(ScalingTriggerKind::AveragePartitionLoad)
{
}

AveragePartitionLoadScalingTrigger::AveragePartitionLoadScalingTrigger(
    std::wstring const& metricName,
    double lowerLoadThreshold,
    double upperLoadThreshold,
    unsigned int scaleIntervalInSeconds)
    : ScalingTrigger(ScalingTriggerKind::AveragePartitionLoad),
      metricName_(metricName),
      lowerLoadThreshold_(lowerLoadThreshold),
      upperLoadThreshold_(upperLoadThreshold),
      scaleIntervalInSeconds_(scaleIntervalInSeconds)
{
}

bool AveragePartitionLoadScalingTrigger::Equals(ScalingTriggerSPtr const & other, bool ignoreDynamicContent) const
{
    if (other == nullptr)
    {
        return false;
    }

    if (kind_ != other->Kind)
    {
        return false;
    }

    auto castedOther = std::static_pointer_cast<AveragePartitionLoadScalingTrigger> (other);

    if (!ignoreDynamicContent)
    {
        if (metricName_ != castedOther->metricName_ ||
            upperLoadThreshold_ != castedOther->upperLoadThreshold_ ||
            lowerLoadThreshold_ != castedOther->lowerLoadThreshold_ ||
            scaleIntervalInSeconds_ != castedOther->scaleIntervalInSeconds_)
        {
            return false;
        }
    }

    return true;
}

void AveragePartitionLoadScalingTrigger::WriteTo(TextWriter& writer, FormatOptions const&) const
{
    writer.Write("{0} {1} {2} {3} {4}", kind_, metricName_, lowerLoadThreshold_, upperLoadThreshold_, scaleIntervalInSeconds_);
}

void AveragePartitionLoadScalingTrigger::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_SCALING_TRIGGER & scalingPolicy) const
{
    auto averagePartLoad = heap.AddItem<FABRIC_SCALING_TRIGGER_AVERAGE_PARTITION_LOAD>();
    averagePartLoad->Reserved = nullptr;
    averagePartLoad->MetricName = heap.AddString(metricName_);
    averagePartLoad->LowerLoadThreshold = lowerLoadThreshold_;
    averagePartLoad->UpperLoadThreshold = upperLoadThreshold_;
    averagePartLoad->ScaleIntervalInSeconds = scaleIntervalInSeconds_;

    scalingPolicy.ScalingTriggerKind = FABRIC_SCALING_TRIGGER_KIND_AVERAGE_PARTITION_LOAD;
    scalingPolicy.ScalingTriggerDescription = averagePartLoad.GetRawPointer();
}

Common::ErrorCode AveragePartitionLoadScalingTrigger::FromPublicApi(
    FABRIC_SCALING_TRIGGER const & scalingTrigger)
{
    kind_ = ScalingTriggerKind::AveragePartitionLoad;
    if (scalingTrigger.ScalingTriggerDescription != nullptr)
    {
        auto averagePartLoad = reinterpret_cast<FABRIC_SCALING_TRIGGER_AVERAGE_PARTITION_LOAD*> (scalingTrigger.ScalingTriggerDescription);
        upperLoadThreshold_ = averagePartLoad->UpperLoadThreshold;
        lowerLoadThreshold_ = averagePartLoad->LowerLoadThreshold;
        scaleIntervalInSeconds_ = averagePartLoad->ScaleIntervalInSeconds;
        auto hr = StringUtility::LpcwstrToWstring(averagePartLoad->MetricName, false /*acceptNull*/, metricName_);
        if (hr < 0) { return ErrorCode::FromHResult(hr); }
    }
    return ErrorCodeValue::Success;
}

Common::ErrorCode AveragePartitionLoadScalingTrigger::Validate(bool isStateful) const
{
    static_cast<void>(isStateful);
    if (lowerLoadThreshold_ < 0.0)
    {
        return ErrorCode(
            ErrorCodeValue::InvalidServiceScalingPolicy,
            wformatString(GET_NS_RC(ScalingPolicy_LowerLoadThreshold), lowerLoadThreshold_));
    }
    if (upperLoadThreshold_ <= 0.0)
    {
        return ErrorCode(
            ErrorCodeValue::InvalidServiceScalingPolicy,
            wformatString(GET_NS_RC(ScalingPolicy_UpperLoadThreshold), upperLoadThreshold_));
    }
    if (lowerLoadThreshold_ > upperLoadThreshold_)
    {
        return ErrorCode(
            ErrorCodeValue::InvalidServiceScalingPolicy,
            wformatString(GET_NS_RC(ScalingPolicy_MinMaxInstances), lowerLoadThreshold_, upperLoadThreshold_));
    }
    return ErrorCodeValue::Success;
}

void AveragePartitionLoadScalingTrigger::ReadFromXml(XmlReaderUPtr const & xmlReader)
{
    if (xmlReader->IsStartElement(
        *SchemaNames::Element_ScalingTriggerAveragePartitionLoad,
        *SchemaNames::Namespace,
        false))
    {
        xmlReader->StartElement(
            *SchemaNames::Element_ScalingTriggerAveragePartitionLoad,
            *SchemaNames::Namespace,
            true);

        std::wstring attrValueName = xmlReader->ReadAttributeValue(*SchemaNames::Attribute_ScalingPolicyMetricName);
        this->metricName_ = std::move(attrValueName);

        double metricLimitLow;
        std::wstring attrValueLimitLow = xmlReader->ReadAttributeValue(*SchemaNames::Attribute_ScalingPolicyLowerLoadThreshold);
        if (StringUtility::TryFromWString<double>(attrValueLimitLow, metricLimitLow))
        {
            this->lowerLoadThreshold_ = metricLimitLow;
        }

        double metricLimitHigh;
        std::wstring attrValueLimitHigh = xmlReader->ReadAttributeValue(*SchemaNames::Attribute_ScalingPolicyUpperLoadThreshold);
        if (StringUtility::TryFromWString<double>(attrValueLimitHigh, metricLimitHigh))
        {
            this->upperLoadThreshold_ = metricLimitHigh;
        }

        std::uint64_t scaleIntervalSeconds;
        std::wstring attrValueScaleInterval = xmlReader->ReadAttributeValue(*SchemaNames::Attribute_ScalingPolicyScaleInterval);
        if (StringUtility::TryFromWString<std::uint64_t>(attrValueScaleInterval, scaleIntervalSeconds))
        {
            this->scaleIntervalInSeconds_ = (std::uint32_t)scaleIntervalSeconds;
        }

        xmlReader->ReadElement();
    }
}

ErrorCode AveragePartitionLoadScalingTrigger::WriteToXml(XmlWriterUPtr const & xmlWriter)
{
    auto er = xmlWriter->WriteStartElement(*SchemaNames::Element_ScalingTriggerAveragePartitionLoad, L"", *SchemaNames::Namespace);
    if (!er.IsSuccess())
    {
        return er;
    }

    er = xmlWriter->WriteAttribute(*SchemaNames::Attribute_ScalingPolicyMetricName, this->metricName_);
    if (!er.IsSuccess())
    {
        return er;
    }
    er = xmlWriter->WriteNumericAttribute(*SchemaNames::Attribute_ScalingPolicyLowerLoadThreshold, this->lowerLoadThreshold_);
    if (!er.IsSuccess())
    {
        return er;
    }
    er = xmlWriter->WriteNumericAttribute(*SchemaNames::Attribute_ScalingPolicyUpperLoadThreshold, this->upperLoadThreshold_);
    if (!er.IsSuccess())
    {
        return er;
    }
    er = xmlWriter->WriteNumericAttribute(*SchemaNames::Attribute_ScalingPolicyScaleInterval, this->scaleIntervalInSeconds_);
    if (!er.IsSuccess())
    {
        return er;
    }

    return xmlWriter->WriteEndElement();
}
