// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.management;

using namespace Common;
using namespace ServiceModel;

using namespace Management::UpgradeOrchestrationService;

StringLiteral const TraceComponent("UpgradeOrchestrationServiceState");

UpgradeOrchestrationServiceState::UpgradeOrchestrationServiceState()
	: currentCodeVersion_(),
	currentManifestVersion_(),
	targetCodeVersion_(),
	targetManifestVersion_(),
	pendingUpgradeType_()
{ 
}

UpgradeOrchestrationServiceState::UpgradeOrchestrationServiceState(UpgradeOrchestrationServiceState && other)
    : currentCodeVersion_(std::move(other.currentCodeVersion_)),
	currentManifestVersion_(std::move(other.currentManifestVersion_)),
	targetCodeVersion_(std::move(other.targetCodeVersion_)),
	targetManifestVersion_(std::move(other.targetManifestVersion_)),
	pendingUpgradeType_(std::move(other.pendingUpgradeType_))
{ 
}

UpgradeOrchestrationServiceState & UpgradeOrchestrationServiceState::operator=(UpgradeOrchestrationServiceState && other)
{
    if (this != &other)
    {
		currentCodeVersion_ = std::move(other.currentCodeVersion_),
		currentManifestVersion_ = std::move(other.currentManifestVersion_),
		targetCodeVersion_ = std::move(other.targetCodeVersion_),
		targetManifestVersion_ = std::move(other.targetManifestVersion_),
		pendingUpgradeType_ = std::move(other.pendingUpgradeType_);
    }

    return *this;
}

UpgradeOrchestrationServiceState::UpgradeOrchestrationServiceState(
	const std::wstring &currentCodeVersion,
	const std::wstring &currentManifestVersion,
	const std::wstring &targetCodeVersion,
	const std::wstring &targetManifestVersion,
	const std::wstring &pendingUpgradeType)
	: currentCodeVersion_(std::move(currentCodeVersion)),
	currentManifestVersion_(std::move(currentManifestVersion)),
	targetCodeVersion_(std::move(targetCodeVersion)),
	targetManifestVersion_(std::move(targetManifestVersion)),
	pendingUpgradeType_(std::move(pendingUpgradeType))
{ 
}

void UpgradeOrchestrationServiceState::ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_UPGRADE_ORCHESTRATION_SERVICE_STATE & state) const
{
	state.CurrentCodeVersion = heap.AddString(currentCodeVersion_);
	state.CurrentManifestVersion = heap.AddString(currentManifestVersion_);
	state.TargetCodeVersion = heap.AddString(targetCodeVersion_);
	state.TargetManifestVersion = heap.AddString(targetManifestVersion_);
	state.PendingUpgradeType = heap.AddString(pendingUpgradeType_);
}
