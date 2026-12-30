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
                /* [in] */ KAllocator& Allocator,
                /* [in] */ std::uint32_t AllocationTag,
                /* [in] */ KtlLoggerNode* KtlLoggerNode,
                /* [out] */ KtlLoggerInitializationContext::SPtr& Context
            );

            void
            StartInitializeKtlLogger(
                /* [in] */ bool UseInprocLogger,
                /* [in] */ KtlLogManager::MemoryThrottleLimits& MemoryLimits,
                /* [in] */ KtlLogManager::AcceleratedFlushLimits& AccelerateFlushLimits,
                /* [in] */ KtlLogManager::SharedLogContainerSettings& SharedLogSettings,
                /* [in] */ wchar_t const * NodeWorkDirectory,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

        protected:
            void OperationCompletion(
                /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                /* [in] */ KAsyncContextBase& Async
                );

            void OpenCloseCompletion(
                /* [in] */ KAsyncContextBase* const ParentAsync,
                /* [in] */ KAsyncServiceBase& Async,
                /* [in] */ ktl::StatusCode Status);

            void CloseContainerCompletion(
                /* [in][optional] */ KAsyncContextBase* const Parent,
                /* [in] */ KtlLogContainer& LogContainer,
                /* [in] */ ktl::StatusCode Status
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
                /* [in] */ ktl::StatusCode Status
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

