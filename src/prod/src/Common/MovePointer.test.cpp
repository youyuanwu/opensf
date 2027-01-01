// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComBaseImports.h"
#include "Common/CompletedAsyncOperation.h"
#include "Common/macro.h"
#include <opensf/once_callback.h>
#include "Common/Threadpool.h"
#include "Common/TimeSpan.h"

import std;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{

    class TestMovePointer
    {
    };

    namespace TestMovePointerSuite
    {
    struct Cases : TestMovePointer
    {
        void UPtr();
        void CPtr();
    };

    void Cases::UPtr()
    {
        std::promise<std::unique_ptr<int>> result;
        auto future = result.get_future();
        Threadpool::Post(opensf::once_callback(
            [ptr = std::make_unique<int>(5), result = std::move(result)]() mutable
            {
                result.set_value(std::move(ptr));
            }), TimeSpan::FromMilliseconds(1));
        expect(future.wait_for(std::chrono::seconds(5)) == std::future_status::ready) << fatal;
        expect(*future.get() == 5) << fatal;
    }

    namespace 
    {
        class ComComponent : public IUnknown
        {
            DENY_COPY(ComComponent);
        public:
            explicit ComComponent(int count) : refCount_(1), count_(count) { }
            ~ComComponent() { CODING_ERROR_ASSERT(refCount_ == 0); }

            __declspec(property(get=get_Count)) int Count;
            int get_Count() const { return count_; }

            STDMETHOD_(ULONG, AddRef)() { return ++refCount_; }
            STDMETHOD_(ULONG, Release)()
            {
                auto remaining = --refCount_;
                if (!remaining) { delete this; }
                return remaining;
            }
            STDMETHOD(QueryInterface)(/* [in] */ REFIID, /* [out] */ void ** p)
            {
                AddRef();
                *p = static_cast<void*>(this);
                return S_OK; 
            }

        private:
            std::atomic<ULONG> refCount_;
            int count_;
        };
    }

    void Cases::CPtr()
    {
        auto ptr = make_com<ComComponent>(23);

        auto result = std::make_shared<std::promise<int>>();
        auto future = result->get_future();
        Threadpool::Post([ptr = std::move(ptr), result] { result->set_value(ptr->Count); });
        expect(!ptr) << fatal;
        expect(future.wait_for(std::chrono::seconds(5)) == std::future_status::ready) << fatal;
        expect(future.get() == 23) << fatal;
    }

    static const boost::ut::suite<"TestMovePointerSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestMovePointerSuite/UPtr"_test = [] { Cases().UPtr(); };
        "TestMovePointerSuite/CPtr"_test = [] { Cases().CPtr(); };
        "TestMovePointerSuite/CopiesShareOneInvocation"_test = []
        {
            int calls = 0;
            auto owner = std::make_shared<int>(42);
            std::weak_ptr<int> weak = owner;
            std::function<void(int)> callback = opensf::once_callback(
                [owner = std::move(owner), &calls](int value) { calls += *owner + value; });
            auto copy = callback;
            callback(1);
            expect(weak.expired()) << fatal;
            copy(2);
            expect(calls == 43) << fatal;
        };
        "TestMovePointerSuite/UncalledCopiesReleaseCaptures"_test = []
        {
            auto owner = std::make_shared<int>(42);
            std::weak_ptr<int> weak = owner;
            std::function<void()> callback = opensf::once_callback([owner = std::move(owner)] {});
            auto copy = callback;
            callback = {};
            expect(!weak.expired()) << fatal;
            copy = {};
            expect(weak.expired()) << fatal;
        };
        "TestMovePointerSuite/OperationContextSurvivesCallbackCopies"_test = []
        {
            int value = 0;
            auto callback = OperationContextCallback<std::unique_ptr<int>>(
                [&value](AsyncOperationSPtr const & operation)
                {
                    auto context = operation->PopOperationContext<std::unique_ptr<int>>();
                    value = *context->Context;
                }, std::make_unique<int>(42));
            auto copy = callback;
            auto operation = AsyncOperation::CreateAndStart<CompletedAsyncOperation>(callback, nullptr);
            expect(CompletedAsyncOperation::End(operation).IsSuccess()) << fatal;
            expect(value == 42) << fatal;
            value = 0;
            copy(operation);
            expect(value == 0) << fatal;
        };
    };
    }
}
