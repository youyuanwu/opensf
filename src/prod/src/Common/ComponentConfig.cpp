// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentConfig.h"
#include "Common/ConfigEntryBase.h"
#include "Common/ConfigStore.h"
#include "Common/RwLock.h"
#include "Common/StringLiteral.h"
#include "Common/Utility.h"

import std;

using namespace Common;

ComponentConfig::ComponentConfig(StringLiteral name)
    : configLock_(),
    config_(),
    traceId_(),
    name_(name),
    sections_()
{
}

ComponentConfig::ComponentConfig(ConfigStoreSPtr const & store, StringLiteral name)
    : configLock_(),
    config_(store),
    traceId_(),
    name_(name),
    sections_()
{
}


ComponentConfig::~ComponentConfig()
{
}

void ComponentConfig::AddEntry(std::wstring const & section, ConfigEntryBase & entry)
{
    std::vector<ComponentConfigSectionUPtr>::iterator it;
    for (it = sections_.begin(); it != sections_.end() && (*it)->Name != section; ++it);
            
    if (it == sections_.end())
    {
        ComponentConfigSectionUPtr sectionUPtr = std::make_unique<ComponentConfigSection>(section);
        sectionUPtr->AddEntry(&entry);
        sections_.push_back(std::move(sectionUPtr));
        config_.RegisterForUpdate(section, this);
    }
    else
    {
        (*it)->AddEntry(&entry);
    }
}

bool ComponentConfig::OnUpdate(std::wstring const & section, std::wstring const & key)
{
    AcquireReadLock grab(configLock_);
    for (auto it = sections_.begin(); it != sections_.end(); ++it)
    {
        (*it)->ClearCachedValue();
    }

    for (auto it = sections_.begin(); it != sections_.end(); ++it)
    {
        if ((*it)->Name == section)
        {
            return (*it)->OnUpdate(key);
        }
    }

    return true;
}

bool ComponentConfig::CheckUpdate(std::wstring const & section, std::wstring const & key, std::wstring const & value, bool isEncrypted)
{
    AcquireReadLock grab(configLock_);

    for (auto it = sections_.begin(); it != sections_.end(); ++it)
    {
        if ((*it)->Name == section)
        {
            return (*it)->CheckUpdate(key, value, isEncrypted);
        }
    }
    
    return true;
}

void ComponentConfig::ComponentConfigSection::AddEntry(ConfigEntryBase* entry)
{
    for (auto it = entries_.begin(); it != entries_.end(); ++it)
    {
        if ((*it)->Key == entry->Key)
        {
            throw std::runtime_error("Duplicate configuration entries");
        }
    }

    entries_.push_back(entry);
}

void ComponentConfig::ComponentConfigSection::ClearCachedValue()
{
    for (auto it = entries_.begin(); it != entries_.end(); ++it)
    {
        (*it)->HasValue = false;
    }
}

bool ComponentConfig::ComponentConfigSection::OnUpdate(std::wstring const & key)
{
    for (auto it = entries_.begin(); it != entries_.end(); ++it)
    {
        if ((*it)->Matches(key))
        {
            return (*it)->OnUpdate();
        }
    }

    return true;
}

bool ComponentConfig::ComponentConfigSection::CheckUpdate(std::wstring const & key, std::wstring const & value, bool isEncrypted)
{
    for (auto it = entries_.begin(); it != entries_.end(); ++it)
    {
        if ((*it)->Matches(key))
        {
            return (*it)->CheckUpdate(value, isEncrypted);
        }
    }
    
    return true;
}
