/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    ktl.h

    Description:
      Kernel Tempate Library (KTL): Primary header file

      Generic definitions and all other includes

    History:
      raymcc          16-Aug-2010         Initial version.

--*/


#pragma once

#pragma warning(push)

//
// Disable harmless /W4 warnings
//
#pragma warning(disable:4481)   // C4481: nonstandard extension used: override specifier 'override'
#pragma warning(disable:4239)   // C4239: nonstandard extension used : 'token' : conversion from 'type' to 'type'

#include <cstddef>
#include <string>
#include <type_traits>
#include <utility>
#include <KtlUtf.h>
#include <KtlAbi.h>
#include <wchar.h>
#include <new>

template <typename T, size_t N> char(*RtlpNumberOf(T(&)[N]))[N];

#define RTL_NUMBER_OF_V2(A)  (sizeof(*RtlpNumberOf(A)))

#define ARRAYSIZE(A)  RTL_NUMBER_OF_V2(A)

#define FIELD_OFFSET(type, field)  offsetof(type, field)

namespace KtlIfExistsUtil
{
    namespace detail
    {
        struct NilType
        {
        };

        template <typename T>
        struct IsNilType
        {
            static const bool value = false;
        };

        template <>
        struct IsNilType<NilType>
        {
            static const bool value = true;
            typedef void True;
        };
    }

    template <typename T, class Enable = void>
    struct TestExists
    {
        typedef T Type;
    };

    template <typename T>
    struct TestExists<T, typename std::enable_if<!std::is_class<T>::value >::type>
    {
        typedef detail::NilType Type;
    };
};

#define IMPLEMENTS(T, func)   KtlIfExistsUtil::TestExists<T>::Type::func

#define abstract
#define sealed

#include <ktlcommon.h>
#include <kstatus.h>

import opensf.ktl.buffers;

#include <kpointer.h>
#include <krtt.h>

//
// Use this macro to create an ULONGLONG tag from two 4-char parts.
//
// Example to create a tag of "MyType":
// const ULONGLONG MyTag = K_MAKE_TYPE_TAG('  ep', 'yTyM');
//
// MyTag can be used as the template parameter for KTagBase<>.
//

#define K_MAKE_TYPE_TAG(Tag1, Tag2)    ((std::uint64_t)Tag2 | ((std::uint64_t)Tag1) << 32)

#include <kfinally.h>
#include <kthreadpool.h>
#include <KAsyncContext.h>
#include <kdeferredcall.h>
#include <KAsyncLock.h>
#include <KAsyncEvent.h>

#include <kstringview.h>
#include <kuri.h>
#include <kdatetime.h>

#include <kwstring.h>
#include <KStreams.h>

#include <khashtable.h>
#include <ksynchronizer.h>
#include <kblockfile.h>
#include <KTimer.h>
#include <kvolumenamespace.h>
#include <KBlockDevice.h>
#include <KAsyncQueue.h>
#include <kvariant.h>

#include <KQuotaGate.h>
#include <ktrace.h>
#include <KtlSystem.h>

#include <KXmlParser.h>
#include <kdompath.h>
#include <KDom.h>

#include <KAsyncService.h>

#include <kstream.h>
#include <kfilestream.h>

#pragma warning(pop)

