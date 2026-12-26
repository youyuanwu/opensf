// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <map>
#include "Common/EnumJsonSerializer.h"
#include "Common/Global.h"
#include "Common/JsonWriter.h"
#include "Common/ScopedHeap.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "ServiceModel/Constants.h"
#include "ServiceModel/management/CentralSecretService/Secret.h"
#include "ServiceModel/management/ResourceManager/ResourceMetadata.h"
#include "ServiceModel/management/ResourceManager/ResourceTypes.h"
#include "ServiceModel/management/CentralSecretService/SecretResourceMetadata.h"

import std;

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
    : ResourceMetadata(ResourceTypes::Secret)
{
    this->Metadata[MetadataNames::SecretName] = secret.Name;
    this->Metadata[MetadataNames::SecretVersion] = secret.Version;
}