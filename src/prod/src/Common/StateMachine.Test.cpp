// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/StateMachine.h"
#include <cstdint>
#include "Common/AsyncOperation.h"
#include "Common/AsyncOperationFwd.h"
#include "Common/AsyncOperationWaiter.h"
#include "Common/Atomics.h"
#include "Common/ComponentRoot.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/macro.h"
#include "Common/Random.h"
#include "Common/StringLiteral.h"
#include "Common/Timer.h"
#include "Common/TimeSpan.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

Common::StringLiteral const TraceType("StateMachineTest");

namespace Common
{
    class MyStateMachine : public StateMachine, public ComponentRoot
    {
        DENY_COPY(MyStateMachine)

        STATEMACHINE_STATES_07(Created, Opening, Opened, Modifying, Closing, Closed, Failed)
        STATEMACHINE_REF_COUNTED_STATES(Modifying)

        STATEMACHINE_TRANSITION(Opening, Created);
        STATEMACHINE_TRANSITION(Opened, Opening|Modifying);
        STATEMACHINE_TRANSITION(Modifying, Opened|Modifying);
        STATEMACHINE_TRANSITION(Failed, Opening|Closing);
        STATEMACHINE_TRANSITION(Closing, Opened);
        STATEMACHINE_TRANSITION(Closed, Closing);
        STATEMACHINE_ABORTED_TRANSITION(Created|Opened|Failed);
        STATEMACHINE_TERMINAL_STATES(Aborted|Closed);
        
    public:
        MyStateMachine();
        virtual ~MyStateMachine();

        AsyncOperationSPtr BeginOpen(
            TimeSpan const completeAfter, 
            bool failOperation,
            AsyncCallback const & callback,
            AsyncOperationSPtr const & parent);
        ErrorCode EndOpen(AsyncOperationSPtr const & operation);

        AsyncOperationSPtr BeginModify(
            TimeSpan const completeAfter, 
            bool failOperation,
            AsyncCallback const & callback,
            AsyncOperationSPtr const & parent);
        ErrorCode EndModify(AsyncOperationSPtr const & operation);

        AsyncOperationSPtr BeginClose(
            TimeSpan const completeAfter, 
            bool failOperation,
            AsyncCallback const & callback,
            AsyncOperationSPtr const & parent);
        void EndClose(AsyncOperationSPtr const & operation);

        // Test helper methods ref counting test.
        void TransitionIntoModifying(int iterCount);
        void TransitionOutOfModifying(int iterCount);

    protected:
        void OnAbort();

    private:
        class OpenAsyncOperation;
        class CloseAsyncOperation;
        class ModifyAsyncOperation;
    };
    
    
    MyStateMachine::MyStateMachine()
        : StateMachine(Created), 
        ComponentRoot()
    {
    }

    MyStateMachine::~MyStateMachine()
    {
    }

    class MyStateMachine::OpenAsyncOperation : public AsyncOperation
    {
        DENY_COPY(OpenAsyncOperation)
    public:
        OpenAsyncOperation(
            /* [in] */ MyStateMachine & owner,
            TimeSpan const completeAfter,
            bool failOperation,
            AsyncCallback const &callback,
            AsyncOperationSPtr const & parent)
            : AsyncOperation(callback, parent),
            owner_(owner),
            completeAfter_(completeAfter),
            failOperation_(failOperation),
            completionTimer_()
        {
        }

        virtual ~OpenAsyncOperation()
        {
        }

        static ErrorCode End(AsyncOperationSPtr const & operation)
        {
            auto thisPtr = AsyncOperation::End<OpenAsyncOperation>(operation);
            return thisPtr->Error;
        }

    protected:
        void OnStart(AsyncOperationSPtr const & thisSPtr)
        {
            auto error = owner_.TransitionToOpening();
            if (!error.IsSuccess())
            {
                if (owner_.GetState() == MyStateMachine::Opened)
                {
                    TryComplete(thisSPtr, ErrorCode(ErrorCodeValue::Success));
                    return;
                }
                else
                {
                    TryComplete(thisSPtr, error);
                    return;
                }
            }

            if (completeAfter_ == TimeSpan::Zero)
            {
                CompleteOperation(thisSPtr);
                return;
            }
            else
            {
                completionTimer_ = Timer::Create(TimerTagDefault, [this, thisSPtr](TimerSPtr const & timer) { this->OnCompletionTimerCallback(timer, thisSPtr); });
                completionTimer_->Change(completeAfter_);
            }
        }

    private:
        void OnCompletionTimerCallback(TimerSPtr const & timer, AsyncOperationSPtr const & thisSPtr)
        {
            timer->Cancel();
            CompleteOperation(thisSPtr);
        }

        void CompleteOperation(AsyncOperationSPtr const & thisSPtr)
        {
            if (failOperation_)
            {
                owner_.TransitionToFailed().ReadValue();
                TryComplete(thisSPtr, ErrorCode(ErrorCodeValue::OperationFailed));
                return;
            }
            else
            {
                auto error = owner_.TransitionToOpened();
                if (!error.IsSuccess())
                {
                    owner_.TransitionToFailed().ReadValue();
                    TryComplete(thisSPtr, error);
                    return;
                }
                else
                {
                    TryComplete(thisSPtr, ErrorCode(ErrorCodeValue::Success));
                    return;
                }
            }
        }

    private:
        MyStateMachine & owner_;
        bool const failOperation_;
        TimeSpan const completeAfter_;
        TimerSPtr completionTimer_;
    };

    class MyStateMachine::ModifyAsyncOperation : public AsyncOperation
    {
        DENY_COPY(ModifyAsyncOperation)
    public:
        ModifyAsyncOperation(
            /* [in] */ MyStateMachine & owner,
            TimeSpan const completeAfter,
            bool failOperation,
            AsyncCallback const &callback,
            AsyncOperationSPtr const & parent)
            : AsyncOperation(callback, parent),
            owner_(owner),
            completeAfter_(completeAfter),
            failOperation_(failOperation),
            completionTimer_()
        {
        }

        virtual ~ModifyAsyncOperation()
        {
        }

        static ErrorCode End(AsyncOperationSPtr const & operation)
        {
            auto thisPtr = AsyncOperation::End<ModifyAsyncOperation>(operation);
            return thisPtr->Error;
        }

    protected:
        void OnStart(AsyncOperationSPtr const & thisSPtr)
        {
            auto error = owner_.TransitionToModifying();
            if (!error.IsSuccess())
            {
                TryComplete(thisSPtr, error);
                return;
            }

            if (completeAfter_ == TimeSpan::Zero)
            {
                CompleteOperation(thisSPtr);
                return;
            }
            else
            {
                completionTimer_ = Timer::Create(TimerTagDefault, [this, thisSPtr](TimerSPtr const & timer) { this->OnCompletionTimerCallback(timer, thisSPtr); });
                completionTimer_->Change(completeAfter_);
            }
        }

    private:
        void OnCompletionTimerCallback(TimerSPtr const & timer, AsyncOperationSPtr const & thisSPtr)
        {
            timer->Cancel();
            CompleteOperation(thisSPtr);
        }

        void CompleteOperation(AsyncOperationSPtr const & thisSPtr)
        {
            if (failOperation_)
            {
                owner_.TransitionToFailed().ReadValue();
                TryComplete(thisSPtr, ErrorCode(ErrorCodeValue::OperationFailed));
                return;
            }
            else
            {
                auto error = owner_.TransitionToOpened();
                if (!error.IsSuccess() && !error.IsError(ErrorCodeValue::OperationsPending))
                {
                    owner_.TransitionToFailed().ReadValue();
                    TryComplete(thisSPtr, error);
                    return;
                }
                else
                {
                    TryComplete(thisSPtr, ErrorCode(ErrorCodeValue::Success));
                    return;
                }
            }
        }

    private:
        MyStateMachine & owner_;
        bool const failOperation_;
        TimeSpan const completeAfter_;
        TimerSPtr completionTimer_;
    };
        
    class MyStateMachine::CloseAsyncOperation : public AsyncOperation
    {
        DENY_COPY(CloseAsyncOperation)
    public:
        CloseAsyncOperation(
            /* [in] */ MyStateMachine & owner,
            TimeSpan const completeAfter,
            bool failOperation,
            AsyncCallback const &callback,
            AsyncOperationSPtr const & parent)
            : AsyncOperation(callback, parent),
            owner_(owner),
            completeAfter_(completeAfter),
            failOperation_(failOperation),
            completionTimer_()
        {
        }

        virtual ~CloseAsyncOperation()
        {
        }

        static void End(AsyncOperationSPtr const & operation)
        {
            auto thisPtr = AsyncOperation::End<CloseAsyncOperation>(operation);
            thisPtr->Error.ReadValue();
        }

    protected:
        void OnStart(AsyncOperationSPtr const & thisSPtr)
        {
            if (owner_.GetState() == MyStateMachine::Closed)
            {
                TryComplete(thisSPtr, ErrorCode(ErrorCodeValue::Success));
                return;
            }

            auto error = owner_.TransitionToClosing();
            if (!error.IsSuccess())
            {
                TransitionToAborted(thisSPtr);
                return;
            }

            if (completeAfter_ == TimeSpan::Zero)
            {
                CompleteOperation(thisSPtr);
                return;
            }
            else
            {
                completionTimer_ = Timer::Create(__FUNCTION__, [this, thisSPtr](TimerSPtr const & timer) { this->OnCompletionTimerCallback(timer, thisSPtr); });
                completionTimer_->Change(completeAfter_);
            }
        }

    private:
        void OnCompletionTimerCallback(TimerSPtr const & timer, AsyncOperationSPtr const & thisSPtr)
        {
            timer->Cancel();
            CompleteOperation(thisSPtr);
        }

        void CompleteOperation(AsyncOperationSPtr const & thisSPtr)
        {
            if (failOperation_)
            {
                TransitionToFailed(thisSPtr);
            }
            else
            {
                TransitionToClosed(thisSPtr);
            }
        }

        void TransitionToClosed(AsyncOperationSPtr const & thisSPtr)
        {
            auto error = owner_.TransitionToClosed();
            if (!error.IsSuccess())
            {
                TransitionToFailed(thisSPtr);
                return;
            }
            else
            {
                TryComplete(thisSPtr, ErrorCode(ErrorCodeValue::Success));
                return;
            }
        }

        void TransitionToFailed(AsyncOperationSPtr const & thisSPtr)
        {
            owner_.TransitionToFailed().ReadValue();
            TransitionToAborted(thisSPtr);
        }

        void TransitionToAborted(AsyncOperationSPtr const & thisSPtr)
        {
            owner_.AbortAndWaitForTerminationAsync(
                [this](AsyncOperationSPtr const & operation)
                {
                    this->TryComplete(operation->Parent, ErrorCode(ErrorCodeValue::Success));
                },
            thisSPtr);
        }

    private:
        MyStateMachine & owner_;
        bool const failOperation_;
        TimeSpan const completeAfter_;
        TimerSPtr completionTimer_;
    };

    AsyncOperationSPtr MyStateMachine::BeginOpen(
        TimeSpan const completeAfter, 
        bool failOperation,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
    {
        return AsyncOperation::CreateAndStart<OpenAsyncOperation>(
            *this,
            completeAfter,
            failOperation,
            callback,
            parent);
    }

    ErrorCode MyStateMachine::EndOpen(AsyncOperationSPtr const & operation)
    {
        return OpenAsyncOperation::End(operation);
    }

    AsyncOperationSPtr MyStateMachine::BeginModify(
        TimeSpan const completeAfter, 
        bool failOperation,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
    {
        return AsyncOperation::CreateAndStart<ModifyAsyncOperation>(
            *this,
            completeAfter,
            failOperation,
            callback,
            parent);
    }

    ErrorCode MyStateMachine::EndModify(AsyncOperationSPtr const & operation)
    {
        return ModifyAsyncOperation::End(operation);
    }

    AsyncOperationSPtr MyStateMachine::BeginClose(
        TimeSpan const completeAfter, 
        bool failOperation,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
    {
        return AsyncOperation::CreateAndStart<CloseAsyncOperation>(
            *this,
            completeAfter,
            failOperation,
            callback,
            parent);
    }

    void MyStateMachine::EndClose(AsyncOperationSPtr const & operation)
    {
        CloseAsyncOperation::End(operation);
    }

    void MyStateMachine::OnAbort()
    {
    }

    void MyStateMachine::TransitionIntoModifying(int iterCount)
    {
        for (int i = 1; i <= iterCount; i++)
        {
            auto error = this->TransitionToModifying();
            expect(error.IsSuccess()) << fatal;

            std::uint64_t state, refCount;
            this->GetStateAndRefCount(state, refCount);

            expect(state == MyStateMachine::Modifying) << fatal;
            expect(refCount == i) << fatal;
        }
    }

    void MyStateMachine::TransitionOutOfModifying(int iterCount)
    {
        for (int i = (iterCount - 1); i >= 0; i--)
        {
            auto error = this->TransitionToOpened();

            auto expectedError = (i == 0) ? ErrorCodeValue::Success : ErrorCodeValue::OperationsPending;

            expect(error.IsError(expectedError)) << fatal;

            std::uint64_t state, refCount;
            this->GetStateAndRefCount(state, refCount);

            auto expectedState = (i == 0) ? MyStateMachine::Opened : MyStateMachine::Modifying;

            expect(state == expectedState) << fatal;
            expect(refCount == i) << fatal;
        }
    }

    class StateMachineTest
    {
        //TEST_METHOD(BasicTransitionTest)
        //TEST_METHOD(DirectAbortTest)
    };

    namespace StateMachineTestSuite
    {
    struct Cases : StateMachineTest
    {
        void DelayedAbortTest();
        void AbortWaitTest();
        void TransitionWaitTest();
        void TransitionWaitCompletedTest();
        void TransitionWaitCancelledTest();
        void VerifyRefCounting();
        void ParallelModify();
        void ParallelModifyAbortWait();
    };

    void Cases::DelayedAbortTest()
    {
        // create state machine
        auto stateMachine = std::make_shared<MyStateMachine>();
        auto waiter = std::make_shared<AsyncOperationWaiter>();

        stateMachine->BeginOpen(
            TimeSpan::FromSeconds(5), 
            false,
            [stateMachine, waiter](AsyncOperationSPtr const & operation)
            {
                auto error = stateMachine->EndOpen(operation);
                waiter->SetError(error);
                waiter->Set();
            },
            stateMachine->CreateAsyncOperationRoot());
        
        Trace.WriteNoise(TraceType, "stateMachine->GetState() = {0}", stateMachine->GetState());
        expect(stateMachine->GetState() == MyStateMachine::Opening) << fatal;
        
        stateMachine->Abort();
        waiter->WaitOne();
        
        Trace.WriteNoise(TraceType, "waiter->GetError() = {0}", waiter->GetError());
        expect(waiter->GetError().IsError(ErrorCodeValue::ObjectClosed)) << fatal;

        Trace.WriteNoise(TraceType, "stateMachine->GetState() = {0}", stateMachine->GetState());
        expect(stateMachine->GetState() == MyStateMachine::Aborted) << fatal;
    }

    void Cases::AbortWaitTest()
    {
        // create state machine
        auto stateMachine = std::make_shared<MyStateMachine>();

        stateMachine->BeginOpen(
            TimeSpan::FromSeconds(5), 
            false,
            [stateMachine](AsyncOperationSPtr const & operation)
            {
                auto error = stateMachine->EndOpen(operation);
                error.ReadValue();
            },
            stateMachine->CreateAsyncOperationRoot());
        
        Trace.WriteNoise(TraceType, "stateMachine->GetState() = {0}", stateMachine->GetState());
        expect(stateMachine->GetState() == MyStateMachine::Opening) << fatal;
        
        stateMachine->AbortAndWaitForTermination();
        
        Trace.WriteNoise(TraceType, "stateMachine->GetState() = {0}", stateMachine->GetState());
        expect(stateMachine->GetState() == MyStateMachine::Aborted) << fatal;
    }
    
    void Cases::TransitionWaitTest()
    {
        // create state machine
        auto stateMachine = std::make_shared<MyStateMachine>();

        stateMachine->BeginOpen(
            TimeSpan::FromSeconds(5), 
            false,
            [stateMachine](AsyncOperationSPtr const & operation)
            {
                auto error = stateMachine->EndOpen(operation);
                error.ReadValue();
            },
            stateMachine->CreateAsyncOperationRoot());
        
        Trace.WriteNoise(TraceType, "stateMachine->GetState() = {0}", stateMachine->GetState());
        expect(stateMachine->GetState() == MyStateMachine::Opening) << fatal;
        
        auto waiter = std::make_shared<AsyncOperationWaiter>();
        stateMachine->BeginWaitForTransition(
            MyStateMachine::Opened,
            [stateMachine, waiter](AsyncOperationSPtr const & operation)
            {
                auto error = stateMachine->EndWaitForTransition(operation);
                waiter->SetError(error);
                waiter->Set();

            },
            stateMachine->CreateAsyncOperationRoot());
        waiter->WaitOne();

        Trace.WriteNoise(TraceType, "waiter->GetError() = {0}", waiter->GetError());
        expect(waiter->GetError().IsSuccess()) << fatal;

        Trace.WriteNoise(TraceType, "stateMachine->GetState() = {0}", stateMachine->GetState());
        expect(stateMachine->GetState() == MyStateMachine::Opened) << fatal;
    }

    void Cases::TransitionWaitCompletedTest()
    {
        // create state machine
        auto stateMachine = std::make_shared<MyStateMachine>();

        stateMachine->BeginOpen(
            TimeSpan::Zero, 
            false,
            [stateMachine](AsyncOperationSPtr const & operation)
            {
                auto error = stateMachine->EndOpen(operation);
                error.ReadValue();
            },
            stateMachine->CreateAsyncOperationRoot());
        
        Trace.WriteNoise(TraceType, "stateMachine->GetState() = {0}", stateMachine->GetState());
        expect(stateMachine->GetState() == MyStateMachine::Opened) << fatal;
        
        auto waiter = std::make_shared<AsyncOperationWaiter>();
        stateMachine->BeginWaitForTransition(
            MyStateMachine::Opened,
            [stateMachine, waiter](AsyncOperationSPtr const & operation)
            {
                auto error = stateMachine->EndWaitForTransition(operation);
                waiter->SetError(error);
                waiter->Set();

            },
            stateMachine->CreateAsyncOperationRoot());
        waiter->WaitOne();

        Trace.WriteNoise(TraceType, "waiter->GetError() = {0}", waiter->GetError());
        expect(waiter->GetError().IsSuccess()) << fatal;

        Trace.WriteNoise(TraceType, "stateMachine->GetState() = {0}", stateMachine->GetState());
        expect(stateMachine->GetState() == MyStateMachine::Opened) << fatal;
    }

    void Cases::TransitionWaitCancelledTest()
    {
        // create state machine
        auto stateMachine = std::make_shared<MyStateMachine>();

        stateMachine->BeginOpen(
            TimeSpan::Zero, 
            false,
            [stateMachine](AsyncOperationSPtr const & operation)
            {
                auto error = stateMachine->EndOpen(operation);
                error.ReadValue();
            },
            stateMachine->CreateAsyncOperationRoot());
        
        Trace.WriteNoise(TraceType, "stateMachine->GetState() = {0}", stateMachine->GetState());
        expect(stateMachine->GetState() == MyStateMachine::Opened) << fatal;
        
        auto waiter = std::make_shared<AsyncOperationWaiter>();
        stateMachine->BeginWaitForTransition(
            MyStateMachine::Closed,
            [stateMachine, waiter](AsyncOperationSPtr const & operation)
            {
                auto error = stateMachine->EndWaitForTransition(operation);
                waiter->SetError(error);
                waiter->Set();

            },
            stateMachine->CreateAsyncOperationRoot());

        stateMachine->Abort();
        waiter->WaitOne();

        Trace.WriteNoise(TraceType, "waiter->GetError() = {0}", waiter->GetError());
        expect(waiter->GetError().IsError(ErrorCodeValue::ObjectClosed)) << fatal;

        Trace.WriteNoise(TraceType, "stateMachine->GetState() = {0}", stateMachine->GetState());
        expect(stateMachine->GetState() == MyStateMachine::Aborted) << fatal;
    }

    void Cases::VerifyRefCounting()
    {
        // create state machine
        auto stateMachine = std::make_shared<MyStateMachine>();
        auto waiter = std::make_shared<AsyncOperationWaiter>();

        auto error = stateMachine->TransitionToOpening();
        expect(error.IsSuccess()) << fatal;

        error = stateMachine->TransitionToOpened();
        expect(error.IsSuccess()) << fatal;

        stateMachine->TransitionIntoModifying(5);
        stateMachine->TransitionOutOfModifying(5);

        stateMachine->TransitionIntoModifying(3);
        
        stateMachine->Abort();

        for (int i = 2; i >= 0; i--)
        {
            error = stateMachine->TransitionToOpened();
            expect(error.IsError(ErrorCodeValue::ObjectClosed)) << fatal;

            std::uint64_t state, refCount;
            stateMachine->GetStateAndRefCount(state, refCount);

            auto expectedState = (i == 0) ? MyStateMachine::Aborted : MyStateMachine::Modifying;

            expect(state == expectedState) << fatal;
            expect(refCount == i) << fatal;
        }
    }

    void Cases::ParallelModify()
    {
        // create state machine
        auto stateMachine = std::make_shared<MyStateMachine>();
        auto waiter = std::make_shared<AsyncOperationWaiter>();

        stateMachine->BeginOpen(
            TimeSpan::Zero,
            false,
            [stateMachine, waiter](AsyncOperationSPtr const & operation)
            {
                auto error = stateMachine->EndOpen(operation);
                waiter->SetError(error);
                waiter->Set();
            },
            stateMachine->CreateAsyncOperationRoot());

        waiter->WaitOne();

        expect(waiter->GetError().IsSuccess()) << fatal;
        expect(stateMachine->GetState() == MyStateMachine::Opened) << fatal;

        long operationCount = 300;
        Random randomNum;
		atomic_long stateTransitionFailureCount(0);

        for (long i = 1; i <= operationCount; i++)
        {
            stateMachine->BeginModify(
                TimeSpan::FromSeconds(randomNum.Next(5, 15)),
                false,
                [stateMachine, &stateTransitionFailureCount](AsyncOperationSPtr const & operation)
                {
                    auto error = stateMachine->EndModify(operation);
					if (!error.IsSuccess())
					{
						++stateTransitionFailureCount;
					}
                },
                stateMachine->CreateAsyncOperationRoot());
        }

        std::uint64_t state, refCount;
        stateMachine->GetStateAndRefCount(state, refCount);

        expect(state == MyStateMachine::Modifying) << fatal;
        expect(refCount == operationCount) << fatal;

        auto modifyWaiter = std::make_shared<AsyncOperationWaiter>();
        stateMachine->BeginWaitForTransition(
            MyStateMachine::Opened,
            [stateMachine, modifyWaiter](AsyncOperationSPtr const & operation)
            {
                auto error = stateMachine->EndWaitForTransition(operation);
                modifyWaiter->SetError(error);
                modifyWaiter->Set();

            },
            stateMachine->CreateAsyncOperationRoot());
        
        modifyWaiter->WaitOne();

        expect(waiter->GetError().IsSuccess()) << fatal;

		expect(stateTransitionFailureCount.load() == 0) << fatal;

        std::uint64_t state1, refCount1;
        stateMachine->GetStateAndRefCount(state1, refCount1);
        
        expect(refCount1 == 0) << fatal;
        expect(state1 == MyStateMachine::Opened) << fatal;
    }

    void Cases::ParallelModifyAbortWait()
    {
        // create state machine
        auto stateMachine = std::make_shared<MyStateMachine>();
        auto waiter = std::make_shared<AsyncOperationWaiter>();

        stateMachine->BeginOpen(
            TimeSpan::Zero,
            false,
            [stateMachine, waiter](AsyncOperationSPtr const & operation)
            {
                auto error = stateMachine->EndOpen(operation);
                waiter->SetError(error);
                waiter->Set();
            },
            stateMachine->CreateAsyncOperationRoot());

        waiter->WaitOne();

        expect(waiter->GetError().IsSuccess()) << fatal;
        expect(stateMachine->GetState() == MyStateMachine::Opened) << fatal;

        long operationCount = 300;
        Random randomNum;
		atomic_long stateTransitionFailureCount(0);

        for (long i = 1; i <= operationCount; i++)
        {
            stateMachine->BeginModify(
                TimeSpan::FromSeconds(randomNum.Next(5, 15)),
                false,
                [stateMachine, &stateTransitionFailureCount](AsyncOperationSPtr const & operation)
                {
                    auto error = stateMachine->EndModify(operation);

                    if (!error.IsError(ErrorCodeValue::ObjectClosed))
					{
						++stateTransitionFailureCount;
					}

                },
                stateMachine->CreateAsyncOperationRoot());
        }

        std::uint64_t state, refCount;
        stateMachine->GetStateAndRefCount(state, refCount);

        expect(state == MyStateMachine::Modifying) << fatal;
        expect(refCount == operationCount) << fatal;

        stateMachine->AbortAndWaitForTermination();

		expect(stateTransitionFailureCount.load() == 0) << fatal;

        std::uint64_t state1, refCount1;
        stateMachine->GetStateAndRefCount(state1, refCount1);

        expect(refCount1 == 0) << fatal;
        expect(state1 == MyStateMachine::Aborted) << fatal;
    }

    static const boost::ut::suite<"StateMachineTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "StateMachineTestSuite/DelayedAbortTest"_test = [] { Cases().DelayedAbortTest(); };
        "StateMachineTestSuite/AbortWaitTest"_test = [] { Cases().AbortWaitTest(); };
        "StateMachineTestSuite/TransitionWaitTest"_test = [] { Cases().TransitionWaitTest(); };
        "StateMachineTestSuite/TransitionWaitCompletedTest"_test = [] { Cases().TransitionWaitCompletedTest(); };
        "StateMachineTestSuite/TransitionWaitCancelledTest"_test = [] { Cases().TransitionWaitCancelledTest(); };
        "StateMachineTestSuite/VerifyRefCounting"_test = [] { Cases().VerifyRefCounting(); };
        "StateMachineTestSuite/ParallelModify"_test = [] { Cases().ParallelModify(); };
        "StateMachineTestSuite/ParallelModifyAbortWait"_test = [] { Cases().ParallelModifyAbortWait(); };
    };
    }
}
