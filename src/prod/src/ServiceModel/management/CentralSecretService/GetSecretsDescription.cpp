// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"

import std;
import opensf.common.error;
import opensf.fabrictypes;
import opensf.servicemodel.management;

using namespace Common;
using namespace ServiceModel;
using namespace std;

using namespace Management::CentralSecretService;

GetSecretsDescription::GetSecretsDescription()
    : SecretReferencesDescription(),
    includeValue_() {}

GetSecretsDescription::GetSecretsDescription(std::vector<SecretReference> const & secretReferences, bool includeValue)
    : SecretReferencesDescription(move(secretReferences))
    , includeValue_(includeValue) {}

GetSecretsDescription::~GetSecretsDescription()
{
}

Common::ErrorCode GetSecretsDescription::FromPublicApi(/* [in] */ FABRIC_SECRET_REFERENCE_LIST const * secretReferenceList, /* [in] */ unsigned char includeValue)
{
    this->includeValue_ = includeValue == 0 ? false : true;
    return SecretReferencesDescription::FromPublicApi(secretReferenceList);
}

Common::ErrorCode GetSecretsDescription::ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_SECRET_REFERENCE_LIST & secretReferenceList, /* [out] */ unsigned char & includeValue) const
{
    includeValue = this->includeValue_ ? 1 : 0;
    return SecretReferencesDescription::ToPublicApi(heap, secretReferenceList);
}