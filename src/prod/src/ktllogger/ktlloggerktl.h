// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <ktl.h>
#include "./sys/inc/ktllogger.h"

namespace KtlLogger
{
    class KtlLoggerNode;

    class KtlLoggerInitializationContext : public KAsyncContextBase

    {
        K_FORCE_SHARED_WITH_INHERITANCE(KtlLoggerInitializationContext);

        public:
            static constexpr std::uint32_t WorkDirectoryCapacity = 1024;

            static ktl::StatusCode Create(
                KAllocator& Allocator,
                std::uint32_t AllocationTag,
                KtlLoggerNode* KtlLoggerNode,
                KtlLoggerInitializationContext::SPtr& Context
            );

            void
            StartInitializeKtlLogger(
                bool UseInprocLogger,
                KtlLogManager::MemoryThrottleLimits& MemoryLimits,
                KtlLogManager::AcceleratedFlushLimits& AccelerateFlushLimits,
                KtlLogManager::SharedLogContainerSettings& SharedLogSettings,
                wchar_t const * NodeWorkDirectory,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr);

        protected:
            void OperationCompletion(
                KAsyncContextBase* const ParentAsync,
                KAsyncContextBase& Async
                );

            void OpenCloseCompletion(
                KAsyncContextBase* const ParentAsync,
                KAsyncServiceBase& Async,
                ktl::StatusCode Status);

            void CloseContainerCompletion(
                KAsyncContextBase* const Parent,
                KtlLogContainer& LogContainer,
                ktl::StatusCode Status
            );
                    
            void
            OnStart(
                ) override ;

            void
            OnReuse(
                ) override ;

            void
            OnCompleted(
                ) override ;

            void
            OnCancel(
                ) override ;

        private:
            enum { Initial,
                   OpenLogManagerX,
                   ConfigureThrottleSettings3, ConfigureThrottleSettings2, ConfigureThrottleSettings, ConfigureSharedLog,
                   ConfigureAccelerateFlushSettings,
                   OpenSharedLog, CloseSharedLog,
                   CloseLogManagerX,
                   Completed } _State = Initial;

            void
            FSMContinue(
                ktl::StatusCode Status
                );


        private:
            void TraceError(std::uint32_t line, ktl::StatusCode status) const;
            void TraceDirectoryError(std::uint32_t line, bool missing) const;

            //
            // General members
            //
            KtlLoggerNode* _KtlLoggerNode;

            //
            // Parameters to api
            //
            bool _UseInprocLogger;
            KtlLogManager::MemoryThrottleLimits _MemoryLimits;
            KtlLogManager::SharedLogContainerSettings _SharedLogSettings;
            KtlLogManager::AcceleratedFlushLimits _AccelerateFlushLimits;
            wchar_t _NodeWorkDirectory[WorkDirectoryCapacity];

            //
            // Members needed for functionality
            //
            ktl::StatusCode _FinalStatus;
            KtlLogManager::AsyncConfigureContext::SPtr _ConfigureAsync;
            KtlLogManager::SPtr _LogManager;
            KtlLogContainer::SPtr _LogContainer;
            KBuffer::SPtr _InBuffer;
            KBuffer::SPtr _OutBuffer;
            std::uint32_t _Result;
    };
}

