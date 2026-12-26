// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <memory>
#include "Common/SizeEstimationMacros.h"

import std;
import opensf.common.serialization;
import opensf.servicemodel.modelv2;

using namespace Common;
using namespace ServiceModel::ModelV2;

INITIALIZE_SIZE_ESTIMATION(DiagnosticsSinkBase)

DiagnosticsSinkBase * DiagnosticsSinkBase::CreateNew(DiagnosticsSinkKind::Enum kind)
{
    switch(kind)
    {
    case DiagnosticsSinkKind::Enum::AzureInternalMonitoringPipeline:
        //return DiagnosticsSinkTypeActivator<DiagnosticsSinkKind::Enum::AzureInternalMonitoringPipeline>::CreateNew();
        return new DiagnosticsSinkBase(L"AzureInternalMonitoringPipeline");
    default:
        //return new DiagnosticsSinkBase(DiagnosticsSinkKind::Enum::Invalid);
        return new DiagnosticsSinkBase(L"Invalid");
    }
}

DiagnosticsSinkBaseSPtr DiagnosticsSinkBase::CreateSPtr(DiagnosticsSinkKind::Enum kind)
{
    switch(kind)
    {
    case DiagnosticsSinkKind::Enum::AzureInternalMonitoringPipeline:
//        return DiagnosticsSinkTypeActivator<DiagnosticsSinkKind::Enum::AzureInternalMonitoringPipeline>::CreateSPtr();
        return std::make_shared<DiagnosticsSinkBase>(L"AzureInternalMonitoringPipeline");
    default:
//        return make_shared<DiagnosticsSinkBase>(DiagnosticsSinkKind::Enum::Invalid);
        return std::make_shared<DiagnosticsSinkBase>(L"Invalid");
    }
}