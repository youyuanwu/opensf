// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AsyncFabricComponent.h"
#include "Common/AsyncOperation.h"
#include "Common/AsyncOperationFwd.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/macro.h"
#include "Common/Threadpool.h"
#include "Common/TimeoutHelper.h"
#include "Common/TimeSpan.h"
#include "Common/WaitHandle.h"
#include "CompletedAsyncOperation.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    using namespace std;

    class FabricComponentTestAsyncOperation : public AsyncOperation
    {
        DENY_COPY(FabricComponentTestAsyncOperation)

    public:
        FabricComponentTestAsyncOperation(
            ErrorCode error,
            TimeSpan timeout, 
            AsyncCallback const & callback, 
            AsyncOperationSPtr const & asyncOperationParent)
            : error_(error),
            timeoutHelper_(timeout),
            AsyncOperation(callback, asyncOperationParent)
        {
        }

        static ErrorCode End(AsyncOperationSPtr const& operation)
        {
            auto thisPtr = AsyncOperation::End<FabricComponentTestAsyncOperation>(operation);
            return thisPtr->Error;
        }

    protected:
        virtual void OnStart(AsyncOperationSPtr const & thisSPtr)
        {
            Threadpool::Post([this, thisSPtr]()
            {
                OnTimeout(thisSPtr);
            }, timeoutHelper_.GetRemainingTime());
        }

        virtual void OnTimeout(AsyncOperationSPtr const & operation)
        {
            TryComplete(operation, error_);
        }

    private:

        ErrorCode error_;
        TimeoutHelper timeoutHelper_;
    };

    class FauxAsyncFabricComponent : public AsyncFabricComponent
    {
    public:
        FauxAsyncFabricComponent()
            : error_(ErrorCodeValue::Success)
        {
            error_.ReadValue();
        }

        __declspec(property(put=set_Error)) ErrorCode Error;
        void set_Error(ErrorCode error)
        {
            error_ = error;
        }

    protected:
        Common::AsyncOperationSPtr OnBeginOpen(
            TimeSpan timeout,
            Common::AsyncCallback const & callback, 
            Common::AsyncOperationSPtr const & parent)
        {
            return AsyncOperation::CreateAndStart<FabricComponentTestAsyncOperation>(error_, timeout, callback, parent);
        }

        Common::ErrorCode OnEndOpen(Common::AsyncOperationSPtr const & asyncOperation)
        {
            return FabricComponentTestAsyncOperation::End(asyncOperation);
        }

        Common::AsyncOperationSPtr OnBeginClose(
            TimeSpan timeout,
            Common::AsyncCallback const & callback, 
            Common::AsyncOperationSPtr const & parent)
        {
            return AsyncOperation::CreateAndStart<FabricComponentTestAsyncOperation>(error_, timeout, callback, parent);
        }

        Common::ErrorCode OnEndClose(Common::AsyncOperationSPtr const & asyncOperation)
        {
            auto errorCode = FabricComponentTestAsyncOperation::End(asyncOperation);
            return errorCode;
        }

        void OnAbort()
        {
            error_.ReadValue();
        }

        ErrorCode error_;
    };

    class AsyncFabricComponentTest
    {
    };


    namespace AsyncFabricComponentTestSuite
    {
    struct Cases : AsyncFabricComponentTest
    {
        void AsyncFabricComponentMemoryTest();
        void FabricComponentStateTest();
        void FabricComponentTransitionToAbortedTest();
        void FabricComponentFailOpenCloseTest();
        void FabricComponentInvalidTransitionTest();
    };

    void Cases::AsyncFabricComponentMemoryTest()
    {
        ManualResetEvent stopper(false);
        FauxAsyncFabricComponent component;
        component.BeginOpen(
            TimeSpan::Zero,
            [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
        { 
            expect(component.EndOpen(operation).IsSuccess()) << fatal;
            stopper.Set();
        });
        stopper.WaitOne();
        stopper.Reset();
        component.BeginClose(
            TimeSpan::Zero,
            [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
        {
            expect(component.EndClose(operation).IsSuccess()) << fatal;
            stopper.Set();
        });
        stopper.WaitOne();
    }

    void Cases::FabricComponentStateTest()
    {
        ManualResetEvent stopper(false);
        FauxAsyncFabricComponent component;
        TimeSpan openCloseTimeout = TimeSpan::FromSeconds(5);

        //Assert constructed component is in Created state
        expect(component.State.Value == FabricComponentState::Created) << fatal;

        component.BeginOpen(
            openCloseTimeout,
            [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
        { 
            expect(component.EndOpen(operation).IsSuccess()) << fatal;
            expect(component.State.Value == FabricComponentState::Opened) << fatal;
            stopper.Set();
        });

        expect(component.State.Value == FabricComponentState::Opening) << fatal;
        stopper.WaitOne();

        stopper.Reset();
        component.BeginClose(
            openCloseTimeout,
            [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
        {
            expect(component.EndClose(operation).IsSuccess()) << fatal;
            expect(component.State.Value == FabricComponentState::Closed) << fatal;
            stopper.Set();
        });

        expect(component.State.Value == FabricComponentState::Closing) << fatal;
        stopper.WaitOne();

        component.Abort();
        expect(component.State.Value == FabricComponentState::Aborted) << fatal;
    }

    void Cases::FabricComponentTransitionToAbortedTest()
    {
        ManualResetEvent stopper(false);
        //Assert Created->Aborted is valid
        FauxAsyncFabricComponent component1;
        expect(component1.State.Value == FabricComponentState::Created) << fatal;
        component1.Abort();
        expect(component1.State.Value == FabricComponentState::Aborted) << fatal;

        //Assert Opened->Aborted is valid
        FauxAsyncFabricComponent component2;
        TimeSpan openCloseTimeout = TimeSpan::Zero;
        component2.BeginOpen(
            openCloseTimeout,
            [&component2, &stopper] (AsyncOperationSPtr const& operation) -> void 
        { 
            expect(component2.EndOpen(operation).IsSuccess()) << fatal;
            expect(component2.State.Value == FabricComponentState::Opened) << fatal;
            stopper.Set();
        });

        stopper.WaitOne();
        component2.Abort();
        expect(component2.State.Value == FabricComponentState::Aborted) << fatal;
        stopper.Reset();

        //Assert Opening->Aborted is valid and component stays in Opening state at 
        //end of Abort and moves into Aborted once open completes
        FauxAsyncFabricComponent component3;
        openCloseTimeout = TimeSpan::FromSeconds(5);
        component3.BeginOpen(
            openCloseTimeout,
            [&component3, &stopper] (AsyncOperationSPtr const& operation) -> void 
        { 
            expect(component3.EndOpen(operation).ReadValue() == ErrorCodeValue::FabricComponentAborted) << fatal;
            expect(component3.State.Value == FabricComponentState::Aborted) << fatal;
            stopper.Set();
        });

        expect(component3.State.Value == FabricComponentState::Opening) << fatal;
        component3.Abort();
        expect(component3.State.Value == FabricComponentState::Opening) << fatal;
        stopper.WaitOne();

        stopper.Reset();

        //Assert Closed->Aborted is valid. Already verified in FabricComponentStateTest

        //Assert Closing->Aborted is valid and component stays in Closing state at 
        //end of Abort and moves into Aborted once close completes
        FauxAsyncFabricComponent component4;
        openCloseTimeout = TimeSpan::Zero;
        component4.BeginOpen(
            openCloseTimeout,
            [&component4, &stopper] (AsyncOperationSPtr const& operation) -> void 
        { 
            expect(component4.EndOpen(operation).IsSuccess()) << fatal;
            expect(component4.State.Value == FabricComponentState::Opened) << fatal;
            stopper.Set();
        });

        stopper.WaitOne();
        stopper.Reset();

        openCloseTimeout = TimeSpan::FromSeconds(5);
        component4.BeginClose(
            openCloseTimeout,
            [&component4, &stopper] (AsyncOperationSPtr const& operation) -> void 
        {
            expect(component4.EndClose(operation).ReadValue() == ErrorCodeValue::FabricComponentAborted) << fatal;
            expect(component4.State.Value == FabricComponentState::Aborted) << fatal;
            stopper.Set();
        });

        expect(component4.State.Value == FabricComponentState::Closing) << fatal;
        component4.Abort();
        expect(component4.State.Value == FabricComponentState::Closing) << fatal;
        stopper.WaitOne();

        //Assert Aborted->Aborted is valid
        component4.Abort();
        expect(component4.State.Value == FabricComponentState::Aborted) << fatal;
    }

    
    void Cases::FabricComponentFailOpenCloseTest()
    {
        ManualResetEvent stopper(false);
        FauxAsyncFabricComponent component1;
        ErrorCode error = ErrorCode(ErrorCodeValue::UnspecifiedError);
        component1.Error = error;

        TimeSpan openCloseTimeout = TimeSpan::Zero;
        component1.BeginOpen(
            openCloseTimeout,
            [&component1, &stopper, &error] (AsyncOperationSPtr const& operation) -> void 
        { 
            expect(component1.EndOpen(operation).ReadValue() == error.ReadValue()) << fatal;
            expect(component1.State.Value == FabricComponentState::Aborted) << fatal;
            stopper.Set();
        });

        stopper.WaitOne();
        stopper.Reset();

        FauxAsyncFabricComponent component2;
        component2.BeginOpen(
            openCloseTimeout,
            [&component2, &stopper] (AsyncOperationSPtr const& operation) -> void 
        { 
            expect(component2.EndOpen(operation).IsSuccess()) << fatal;
            expect(component2.State.Value == FabricComponentState::Opened) << fatal;
            stopper.Set();
        });

        stopper.WaitOne();
        stopper.Reset();

        component2.Error = error;
        component2.BeginClose(
            openCloseTimeout,
            [&component2, &stopper, &error] (AsyncOperationSPtr const& operation) -> void 
        { 
            expect(component2.EndClose(operation).ReadValue() == error.ReadValue()) << fatal;
            expect(component2.State.Value == FabricComponentState::Aborted) << fatal;
            stopper.Set();
        });

        stopper.WaitOne();
    }

    void Cases::FabricComponentInvalidTransitionTest()
    {
        ManualResetEvent stopper(false);
        TimeSpan openCloseTimeout = TimeSpan::Zero;
        {
            //Assert Created->Closing is invalid
            FauxAsyncFabricComponent component;
            expect(component.State.Value == FabricComponentState::Created) << fatal;
            component.BeginClose(
                openCloseTimeout,
                [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
            { 
                expect(component.EndClose(operation).ReadValue() == ErrorCodeValue::InvalidState) << fatal;
                expect(component.State.Value == FabricComponentState::Created) << fatal;
                stopper.Set();
            });

            stopper.WaitOne();
            stopper.Reset();

            //Assert Opening->Closing, Opening->Opening is invalid & at end of Opening->Closing the component is aborted
            openCloseTimeout = TimeSpan::FromSeconds(5);
            component.BeginOpen(
                openCloseTimeout,
                [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
            { 
                expect(component.EndOpen(operation).ReadValue() == ErrorCodeValue::FabricComponentAborted) << fatal;
                expect(component.State.Value == FabricComponentState::Aborted) << fatal;
                stopper.Set();
            });

            expect(component.State.Value == FabricComponentState::Opening) << fatal;
            component.BeginClose(
                openCloseTimeout,
                [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
            { 
                expect(component.EndClose(operation).ReadValue() == ErrorCodeValue::FabricComponentAborted) << fatal;
                expect(component.State.Value == FabricComponentState::Opening) << fatal;
                stopper.Set();
            });

            stopper.WaitOne();
            stopper.Reset();

            component.BeginOpen(
                openCloseTimeout,
                [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
            { 
                expect(component.EndOpen(operation).ReadValue() == ErrorCodeValue::FabricComponentAborted) << fatal;
                expect(component.State.Value == FabricComponentState::Opening) << fatal;
                stopper.Set();
            });

            stopper.WaitOne();
            stopper.Reset();

            stopper.WaitOne();
            expect(component.State.Value == FabricComponentState::Aborted) << fatal;
        }

        {
            stopper.Reset();
            FauxAsyncFabricComponent component;
            openCloseTimeout = TimeSpan::Zero;
            component.BeginOpen(
                openCloseTimeout,
                [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
            { 
                expect(component.EndOpen(operation).IsSuccess()) << fatal;
                expect(component.State.Value == FabricComponentState::Opened) << fatal;
                stopper.Set();
            });

            stopper.WaitOne();
            stopper.Reset();

            //Assert Opened->Opening is invalid
            component.BeginOpen(
                openCloseTimeout,
                [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
            { 
                expect(component.EndOpen(operation).ReadValue() == ErrorCodeValue::InvalidState) << fatal;
                expect(component.State.Value == FabricComponentState::Opened) << fatal;
                stopper.Set();
            });

            stopper.WaitOne();
            stopper.Reset();

            //Assert Closing->Closing, Closing->Opening is invalid
            openCloseTimeout = TimeSpan::FromSeconds(5);
            component.BeginClose(
                openCloseTimeout,
                [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
            { 
                expect(component.EndClose(operation).IsSuccess()) << fatal;
                expect(component.State.Value == FabricComponentState::Closed) << fatal;
                stopper.Set();
            });

            expect(component.State.Value == FabricComponentState::Closing) << fatal;
            component.BeginOpen(
                openCloseTimeout,
                [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
            { 
                expect(component.EndOpen(operation).ReadValue() == ErrorCodeValue::FabricComponentAborted) << fatal;
                expect(component.State.Value == FabricComponentState::Closing) << fatal;
                stopper.Set();
            });

            stopper.WaitOne();
            stopper.Reset();

            component.BeginClose(
                openCloseTimeout,
                [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
            { 
                expect(component.EndClose(operation).ReadValue() == ErrorCodeValue::FabricComponentAborted) << fatal;
                expect(component.State.Value == FabricComponentState::Closing) << fatal;
                stopper.Set();
            });

            stopper.WaitOne();
            stopper.Reset();

            stopper.WaitOne();

            //Assert Closed->Closing, Closed->Opening is invalid
            component.BeginOpen(
                openCloseTimeout,
                [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
            { 
                expect(component.EndOpen(operation).ReadValue() == ErrorCodeValue::FabricComponentAborted) << fatal;
                expect(component.State.Value == FabricComponentState::Closed) << fatal;
                stopper.Set();
            });

            stopper.WaitOne();
            stopper.Reset();

            component.BeginClose(
                openCloseTimeout,
                [&component, &stopper] (AsyncOperationSPtr const& operation) -> void 
            { 
                expect(component.EndClose(operation).ReadValue() == ErrorCodeValue::FabricComponentAborted) << fatal;
                expect(component.State.Value == FabricComponentState::Closed) << fatal;
                stopper.Set();
            });

            stopper.WaitOne();
            stopper.Reset();
        }
    }

    static const boost::ut::suite<"AsyncFabricComponentTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "AsyncFabricComponentTestSuite/AsyncFabricComponentMemoryTest"_test = [] { Cases().AsyncFabricComponentMemoryTest(); };
        "AsyncFabricComponentTestSuite/FabricComponentStateTest"_test = [] { Cases().FabricComponentStateTest(); };
        "AsyncFabricComponentTestSuite/FabricComponentTransitionToAbortedTest"_test = [] { Cases().FabricComponentTransitionToAbortedTest(); };
        "AsyncFabricComponentTestSuite/FabricComponentFailOpenCloseTest"_test = [] { Cases().FabricComponentFailOpenCloseTest(); };
        "AsyncFabricComponentTestSuite/FabricComponentInvalidTransitionTest"_test = [] { Cases().FabricComponentInvalidTransitionTest(); };
    };
    }
}
