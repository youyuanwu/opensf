// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include "Common/Config.h"
#include "Common/ComponentConfigMacros.h"
#include "Common/ConfigEntryBase.h"
#include "Common/ConfigEntryUpgradePolicy.h"
#include "Common/ConfigStore.h"
#include "Common/Global.h"
#include "Common/IConfigUpdateSink.h"
#include "Common/macro.h"
#include "Common/RwLock.h"
#include "Common/StringCollection.h"
#include "Common/StringLiteral.h"
#include "Common/TextTraceComponent.h"
#include "Common/TraceTaskCodes.h"
#include "Common/TypeTraits.h"
#include "Common/Validator.h"

namespace Common
{
    class ComponentConfig
        : public TextTraceComponent<TraceTaskCodes::Config>
        , public IConfigUpdateSink
    {
        DENY_COPY(ComponentConfig);

    public:
        virtual ~ComponentConfig();

        __declspec(property(get=get_Name)) StringLiteral Name;
        StringLiteral get_Name() const { return name_; }

        virtual void Initialize() {}

        void AddEntry(std::wstring const & section, ConfigEntryBase & entry);

        void GetKeyValues(std::wstring const & section, StringMap & entries) const
        {
            config_.GetKeyValues(section, entries);
        }

        Config & FabricGetConfigStore()
        {
            return config_;
        }

        const Config & FabricGetConfigStore() const
        {
            return config_;
        }

        virtual bool OnUpdate(std::wstring const & section, std::wstring const & key);
        virtual bool CheckUpdate(std::wstring const & section, std::wstring const & key, std::wstring const & value, bool isEncrypted);

        std::wstring const & GetTraceId() const override
        {
            return traceId_;
        }

    protected:
        ComponentConfig(StringLiteral name);
        ComponentConfig(ConfigStoreSPtr const & store, StringLiteral name);

    private:
        class ComponentConfigSection
        {
        public:
            ComponentConfigSection(std::wstring const & name)
                : name_(name)
            {
            }

            __declspec(property(get=get_Name)) std::wstring const & Name;
            std::wstring const & get_Name() const { return name_; }

            void AddEntry(ConfigEntryBase* entry);

            void ClearCachedValue();

            bool OnUpdate(std::wstring const & key);
            bool CheckUpdate(std::wstring const & key, std::wstring const & value, bool isEncrypted);

        private:
            std::wstring name_;
            std::vector<ConfigEntryBase*> entries_;
        };

        typedef std::unique_ptr<ComponentConfigSection> ComponentConfigSectionUPtr;

    protected:
        mutable RwLock configLock_;
        Config config_;
        std::wstring traceId_;

    private:
        StringLiteral name_;
        mutable std::vector<ComponentConfigSectionUPtr> sections_;
    };
}

// The entry templates call ComponentConfig methods and are used by the macros below.
#include "Common/ConfigEntry.h"
#include "Common/ConfigGroup.h"

#include "Common/ConfigEntryMacros.h"
