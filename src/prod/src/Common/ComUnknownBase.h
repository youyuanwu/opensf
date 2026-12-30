// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/ComUnknownBaseDeclaration.h"

namespace Common
{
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
