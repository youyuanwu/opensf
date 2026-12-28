// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <map>
#include "Common/Global.h"
#include "Common/ScopedHeap.h"
#include "ServiceModel/management/ResourceManager/ResourceTypes.h"

import std;
import opensf.servicemodel.management;

using namespace std;
using namespace Common;
using namespace Management::ResourceManager;
using namespace Management::CentralSecretService;

SecretResourceMetadata::SecretResourceMetadata(
    wstring const & secretName,
    wstring const & secretVersion)
    : ResourceMetadata(ResourceTypes::Secret)
{
    this->Metadata[MetadataNames::SecretName] = secretName;
    this->Metadata[MetadataNames::SecretVersion] = secretVersion;
}

SecretResourceMetadata::SecretResourceMetadata(
    Secret const & secret)
    : SecretResourceMetadata(secret.get_Name(), secret.get_Version())
{
}