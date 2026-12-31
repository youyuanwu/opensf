// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
import opensf.servicemodel.naming;
import opensf.servicemodel.management;
#include "SystemMessageDeclarations.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Transport;
using namespace Client;
using namespace ClientServerTransport;
using namespace ServiceModel;
using namespace SystemServices;

using namespace Management::ResourceManager;

/* Resource Registration */

std::unordered_map<std::wstring, ResourceManagerMessage::ResourceRegistration const> const ResourceManagerMessage::resourceRegistrationMap_{
    // Secret from Central Secret Store
    { *ResourceTypes::Secret, ResourceRegistration(Actor::CSS, CreateSecretRequestMessage) }
};

GlobalWString ResourceManagerMessage::ClaimResourceAction = make_global<std::wstring>(L"ClaimResourceAction");
GlobalWString ResourceManagerMessage::ReleaseResourceAction = make_global<std::wstring>(L"ReleaseResourceAction");

ResourceManagerMessage::ResourceManagerMessage(
    std::wstring const & action,
    Actor::Enum const & actor,
    std::unique_ptr<ClientServerMessageBody> && body,
    Common::ActivityId const & activityId)
    : ClientServerRequestMessage(action, actor, std::move(body), activityId)
{
}

ResourceManagerMessage::ResourceManagerMessage(
    std::wstring const & action,
    Actor::Enum const & actor,
    Common::ActivityId const & activityId)
    : ClientServerRequestMessage(action, actor, activityId)
{
}

ClientServerRequestMessageUPtr ResourceManagerMessage::CreateRequestMessage(
    std::wstring const & action,
    ResourceIdentifier const & resourceId,
    std::unique_ptr<ClientServerMessageBody> && body,
    Common::ActivityId const & activityId)
{
    auto element = resourceRegistrationMap_.find(resourceId.ResourceType);

    if (element == resourceRegistrationMap_.end())
    {
        Assert::CodingError("Unknown resource type: {0}, ResourceIdentifier = {1}.", resourceId.ResourceType, resourceId);
    }

    return element->second.MessageConstructor(action, element->second.Actor, resourceId, std::move(body), activityId);
}

ResourceManagerMessage::ResourceRegistration::ResourceRegistration(
    Actor::Enum const & actor,
    ResourceManagerRequestMessageConstructor const & messageConstructor)
    : Actor(actor)
    , MessageConstructor(messageConstructor)
{
}

/**
 * Resource Message Constructors
 */

 /* Default Resource Manager Request Message Constructor */
ClientServerRequestMessageUPtr ResourceManagerMessage::CreateDefaultRequestMessage(
    std::wstring const & action,
    Actor::Enum const & actor,
    ResourceIdentifier const & resourceId,
    std::unique_ptr<ClientServerMessageBody> && body,
    Common::ActivityId const & activityId)
{
    static_cast<void>(resourceId);

    return std::make_unique<ResourceManagerMessage>(action, actor, std::move(body), activityId);
}

/* Secret Store Service Request Message Constructor */
ClientServerRequestMessageUPtr ResourceManagerMessage::CreateSecretRequestMessage(
    std::wstring const & action,
    Actor::Enum const & actor,
    ResourceIdentifier const & resourceId,
    std::unique_ptr<ClientServerMessageBody> && body,
    Common::ActivityId const & activityId)
{
    static_cast<void>(actor);
    static_cast<void>(resourceId);

    return CentralSecretServiceMessage::CreateRequestMessage(action, std::move(body), activityId);
}