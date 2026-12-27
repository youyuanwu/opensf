// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <utility>
#include <Unknwn.h>
#include <windows.h>
#include "Common/ComUnknownBase.h"
#include "Common/macro.h"
#include "Common/MoveCPtr.h"
#include "Common/MoveUPtr.h"
#include "Common/Threadpool.h"
#include "Common/Utility.h"
#include "Common/WaitHandle.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    using namespace std;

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
        auto ptr = make_unique<int>(5);

        expect(static_cast<bool>(ptr)) << fatal;
        MoveUPtr<int> mover(std::move(ptr));
        expect(!(ptr)) << fatal;
        expect(mover.HasPtr()) << fatal;

        ManualResetEvent waitHandle(false);

        Threadpool::Post(
            [mover, &waitHandle]() mutable
            {
                expect(mover.HasPtr()) << fatal;
                auto movedPtr = mover.TakeUPtr();
                expect(!(mover.HasPtr())) << fatal;

                expect(*movedPtr == 5) << fatal;

                waitHandle.Set();
            });

        expect(!(mover.HasPtr())) << fatal;
        waitHandle.WaitOne();
    }

    namespace 
    {
        class ComComponent : public IUnknown
        {
            DENY_COPY(ComComponent);
        public:
            explicit ComComponent(int count) : refCount_(0), count_(count) { }
            ~ComComponent() { CODING_ERROR_ASSERT(refCount_ == 0); }

            __declspec(property(get=get_Count)) int Count;
            int get_Count() const { return count_; }

            STDMETHOD_(ULONG, AddRef)() { return ++refCount_; }
            STDMETHOD_(ULONG, Release)() { return --refCount_; }
            STDMETHOD(QueryInterface)(__in REFIID, __out void ** p) 
            {
                AddRef();
                *p = static_cast<void*>(this);
                return S_OK; 
            }

        private:
            ULONG refCount_;
            int count_;
        };
    }

    void Cases::CPtr()
    {
        auto ptr = make_com<ComComponent>(23);

        expect(static_cast<bool>(ptr)) << fatal;
        MoveCPtr<ComComponent> mover(std::move(ptr));
        expect(!(ptr)) << fatal;
        expect(mover.HasPtr()) << fatal;

        ManualResetEvent waitHandle(false);

        Threadpool::Post(
            [mover, &waitHandle]() mutable
            {
                expect(mover.HasPtr()) << fatal;
                auto movedPtr = mover.TakeSPtr();
                expect(!(mover.HasPtr())) << fatal;

                expect(movedPtr->Count == 23) << fatal;

                waitHandle.Set();
            });

        expect(!(mover.HasPtr())) << fatal;
        waitHandle.WaitOne();
    }

    static const boost::ut::suite<"TestMovePointerSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestMovePointerSuite/UPtr"_test = [] { Cases().UPtr(); };
        "TestMovePointerSuite/CPtr"_test = [] { Cases().CPtr(); };
    };
    }
}
