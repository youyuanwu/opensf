// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "ServiceModel/PublicApiHelper.h"

import std;
import opensf.common.error;
import opensf.fabrictypes.internal;
import opensf.servicemodel.management;

using namespace Common;
using namespace ServiceModel;
using namespace std;

using namespace Management::CentralSecretService;

SecretReferencesDescription::SecretReferencesDescription()
    : ClientServerMessageBody()
    , secretReferences_()
{
}

SecretReferencesDescription::SecretReferencesDescription(std::vector<SecretReference> const & references)
    : ClientServerMessageBody()
    , secretReferences_(references)
{
}

ErrorCode SecretReferencesDescription::FromPublicApi(/* [in] */ FABRIC_SECRET_REFERENCE_LIST const * referenceList)
{
    return ServiceModel::PublicApiHelper::FromPublicApiList(referenceList, this->secretReferences_);
}

ErrorCode SecretReferencesDescription::ToPublicApi(/* [in] */ ScopedHeap & heap, /* [out] */ FABRIC_SECRET_REFERENCE_LIST & referenceList) const
{
    return ServiceModel::PublicApiHelper::ToPublicApiList<SecretReference, FABRIC_SECRET_REFERENCE, FABRIC_SECRET_REFERENCE_LIST>(heap, this->secretReferences_, referenceList);
}

ErrorCode SecretReferencesDescription::Validate() const
{
    ErrorCode error = ErrorCode::Success();

    for (SecretReference secretRef : this->secretReferences_)
    {
        error = secretRef.Validate();

        if (!error.IsSuccess()) 
        {
            break;
        }
    }

    return error;
}
