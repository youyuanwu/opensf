// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <utility>
#include <stddef.h>
#include <Unknwn.h>
#include <winerror.h>
#include "Common/macro.h"
#include <atomic>
#include "Common/ComUtility.h"
#include "Common/ComPointer.h"

namespace Common
{
    class ComUnknownBase
    {
        DENY_COPY(ComUnknownBase);

    protected:
        ComUnknownBase();
        virtual ~ComUnknownBase();

        ULONG STDMETHODCALLTYPE BaseAddRef(void);
        ULONG STDMETHODCALLTYPE BaseRelease(void);

        // Adds a reference if the current ref-count is >0 and is no-op if the ref-count is 0.
        // This can be safely called concurrently with the COM object destructor.
        //
        // Returns the current ref-count, which will be 0 iff the ref-count was already 0.
        // If this returns 0 the caller MUST NOT call Release, and if this returns non-zero
        // the caller MUST call Release.
        //
        // This enables a COM object to fire events safely where the event state includes a reference
        // to the COM object.  The COM object needs to be allowed to go to 0 ref count, but at the
        // same time when a new event is getting ready to fire, it needs to add a ref count.  To do
        // this safely, two guarantees must be met:
        // 1) The destructor of the COM object must coordinate to ensure that no more events attempt
        //    to use the COM object after the destructor has run.
        // 2) Events must avoid adding a reference if the ref count is already 0.
        // This method helps guarantee #2.  It is up to the COM object implementation to guarantee #1.
        ULONG STDMETHODCALLTYPE BaseTryAddRef(void);

    private:
        std::atomic<ULONG> refCount_{1};
    };

    //
    // Overloads of make_com to create a ComPointer to a new COM object.
    //
    template <class TComImplementation>
    ComPointer<TComImplementation> make_com()
    {
        ComPointer<TComImplementation> p;
        p.SetNoAddRef(new TComImplementation());
        return p;
    }

    template <class TComImplementation,class T0>
    ComPointer<TComImplementation> make_com(T0 && a0)
    {
        ComPointer<TComImplementation> p;
        p.SetNoAddRef(new TComImplementation(std::forward<T0>(a0)));
        return p;
    }

    template <class TComImplementation,class T0,class T1>
    ComPointer<TComImplementation> make_com(T0 && a0, T1 && a1)
    {
        ComPointer<TComImplementation> p;
        p.SetNoAddRef(new TComImplementation(
            std::forward<T0>(a0), std::forward<T1>(a1)));
        return p;
    }

    template <class TComImplementation,class T0,class T1,class T2>
    ComPointer<TComImplementation> make_com(T0 && a0, T1 && a1, T2 && a2)
    {
        ComPointer<TComImplementation> p;
        p.SetNoAddRef(new TComImplementation(
            std::forward<T0>(a0), std::forward<T1>(a1), std::forward<T2>(a2)));
        return p;
    }

    template <class TComImplementation,class T0,class T1,class T2,class T3>
    ComPointer<TComImplementation> make_com(T0 && a0, T1 && a1, T2 && a2, T3 && a3)
    {
        ComPointer<TComImplementation> p;
        p.SetNoAddRef(new TComImplementation(
            std::forward<T0>(a0), std::forward<T1>(a1), std::forward<T2>(a2), std::forward<T3>(a3)));
        return p;
    }

    template <class TComImplementation,class T0,class T1,class T2,class T3,class T4>
    ComPointer<TComImplementation> make_com(T0 && a0, T1 && a1, T2 && a2, T3 && a3, T4 && a4)
    {
        ComPointer<TComImplementation> p;
        p.SetNoAddRef(new TComImplementation(
            std::forward<T0>(a0), std::forward<T1>(a1), std::forward<T2>(a2), std::forward<T3>(a3),
            std::forward<T4>(a4)));
        return p;
    }

    template <class TComImplementation,class T0,class T1,class T2,class T3,class T4,class T5>
    ComPointer<TComImplementation> make_com(T0 && a0, T1 && a1, T2 && a2, T3 && a3, T4 && a4, T5 && a5)
    {
        ComPointer<TComImplementation> p;
        p.SetNoAddRef(new TComImplementation(
            std::forward<T0>(a0), std::forward<T1>(a1), std::forward<T2>(a2), std::forward<T3>(a3),
            std::forward<T4>(a4), std::forward<T5>(a5)));
        return p;
    }

    template <class TComImplementation,class T0,class T1,class T2,class T3,class T4,class T5,class T6>
    ComPointer<TComImplementation> make_com(T0 && a0, T1 && a1, T2 && a2, T3 && a3, T4 && a4, T5 && a5, T6 && a6)
    {
        ComPointer<TComImplementation> p;
        p.SetNoAddRef(new TComImplementation(
            std::forward<T0>(a0), std::forward<T1>(a1), std::forward<T2>(a2), std::forward<T3>(a3),
            std::forward<T4>(a4), std::forward<T5>(a5), std::forward<T6>(a6)));
        return p;
    }

    //
    // Overloads of make_com to create a ComPointer to a new COM object, but
    // these return a ComPointer of an interface of the object.
    //
    template <class TComImplementation,class ComInterface>
    ComPointer<ComInterface> make_com()
    {
        ComPointer<ComInterface> p;
        p.SetNoAddRef(new TComImplementation());
        return p;
    }

    template <class TComImplementation,class ComInterface,class T0>
    ComPointer<ComInterface> make_com(T0 && a0)
    {
        ComPointer<ComInterface> p;
        p.SetNoAddRef(new TComImplementation(std::forward<T0>(a0)));
        return p;
    }

    template <class TComImplementation,class ComInterface,class T0,class T1>
    ComPointer<ComInterface> make_com(T0 && a0, T1 && a1)
    {
        ComPointer<ComInterface> p;
        p.SetNoAddRef(new TComImplementation(
            std::forward<T0>(a0), std::forward<T1>(a1)));
        return p;
    }

    template <class TComImplementation,class ComInterface,class T0,class T1,class T2>
    ComPointer<ComInterface> make_com(T0 && a0, T1 && a1, T2 && a2)
    {
        ComPointer<ComInterface> p;
        p.SetNoAddRef(new TComImplementation(
            std::forward<T0>(a0), std::forward<T1>(a1), std::forward<T2>(a2)));
        return p;
    }

    template <class TComImplementation,class ComInterface,class T0,class T1,class T2,class T3>
    ComPointer<ComInterface> make_com(T0 && a0, T1 && a1, T2 && a2, T3 && a3)
    {
        ComPointer<ComInterface> p;
        p.SetNoAddRef(new TComImplementation(
            std::forward<T0>(a0), std::forward<T1>(a1), std::forward<T2>(a2), std::forward<T3>(a3)));
        return p;
    }

    template <class TComImplementation,class ComInterface,class T0,class T1,class T2,class T3,class T4>
    ComPointer<ComInterface> make_com(T0 && a0, T1 && a1, T2 && a2, T3 && a3, T4 && a4)
    {
        ComPointer<ComInterface> p;
        p.SetNoAddRef(new TComImplementation(
            std::forward<T0>(a0), std::forward<T1>(a1), std::forward<T2>(a2), std::forward<T3>(a3),
            std::forward<T4>(a4)));
        return p;
    }

    template <class TComImplementation,class ComInterface,class T0,class T1,class T2,class T3,class T4, class T5>
    ComPointer<ComInterface> make_com(T0 && a0, T1 && a1, T2 && a2, T3 && a3, T4 && a4, T5 && a5)
    {
        ComPointer<ComInterface> p;
        p.SetNoAddRef(new TComImplementation(
            std::forward<T0>(a0), std::forward<T1>(a1), std::forward<T2>(a2), std::forward<T3>(a3),
            std::forward<T4>(a4), std::forward<T5>(a5)));
        return p;
    }

    template <class TComImplementation, class ComInterface, class T0, class T1, class T2, class T3, class T4, class T5, class T6>
    ComPointer<ComInterface> make_com(T0 && a0, T1 && a1, T2 && a2, T3 && a3, T4 && a4, T5 && a5, T6 && a6)
    {
        ComPointer<ComInterface> p;
        p.SetNoAddRef(new TComImplementation(
            std::forward<T0>(a0), std::forward<T1>(a1), std::forward<T2>(a2), std::forward<T3>(a3),
            std::forward<T4>(a4), std::forward<T5>(a5), std::forward<T6>(a6)));
        return p;
    }

}

#include "Common/ComInterfaceMacros.h"
