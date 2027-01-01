// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Types.h"
#include "Common/CryptoUtility.Linux.h"
#include <cassert>
#include <ctime>
#include <ktl.h>
#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/types.h>
#include <openssl/x509.h>
#include <stddef.h>
#include "Common/AssertWF.h"
#include "Common/Atomics.h"
#include "Common/ByteBuffer.h"
#include "Common/IoBuffers.h"
#include "Common/TracePointer.h"

import std;
import opensf.common.tracing;

namespace Common
{
    template <typename TBuf>
    bool TBufEqual(TBuf const & b1, TBuf const & b2)
    {
        return
            (b1.size() == b2.size()) &&
            !memcmp(b1.data(), b2.data(), b1.size());
    }

    template <typename TBuf>
    bool TBufLessThan(TBuf const & b1, TBuf const & b2)
    {
        if (b1.size() < b2.size()) return true;
        if (b1.size() > b2.size()) return false;

        // b1.size() == b2.size()

        return memcmp(b1.data(), b2.data(), b1.size()) < 0;
    }

    template <typename TBuf>
    TBuf StringToTBuf(std::wstring const& str)
    {
        TBuf buf(str.size() * sizeof(wchar_t));
        KMemCpySafe(buf.data(), buf.size(), str.data(), str.size() * sizeof(wchar_t));
        return buf;
    }

    bool operator == (ByteBuffer const & b1, ByteBuffer const & b2)
    {
        return TBufEqual<ByteBuffer>(b1, b2);
    }

    bool operator != (ByteBuffer const & b1, ByteBuffer const & b2)
    {
        return !(b1 == b2);
    }

    bool operator < (ByteBuffer const & b1, ByteBuffer const & b2)
    {
        return TBufLessThan<ByteBuffer>(b1, b2);
    }

    ByteBuffer StringToByteBuffer(std::wstring const& str)
    {
        return StringToTBuf<ByteBuffer>(str);
    }

    static const FormatOptions hexByteFormat(2, true, "x");

    std::wstring ByteBufferToString(ByteBuffer const & buf)
    {
        std::wstring str;
        StringWriter w(str);
        for (auto b : buf)
        {
            w.WriteNumber(std::to_integer<unsigned int>(b), hexByteFormat, false);
        }

        return str;
    }

    bool operator == (ByteBuffer2 const & b1, ByteBuffer2 const & b2)
    {
        return TBufEqual<ByteBuffer2>(b1, b2);
    }

    bool operator < (ByteBuffer2 const & b1, ByteBuffer2 const & b2)
    {
        return TBufLessThan<ByteBuffer2>(b1, b2);
    }

    ByteBuffer2 StringToByteBuffer2(std::wstring const& str)
    {
        return StringToTBuf<ByteBuffer2>(str);
    }

    void ByteBuffer2::WriteTo(Common::TextWriter & w, Common::FormatOptions const & option) const
    {
        w.Write("ptr=0x{0:x}, size={1}", TextTracePtr(data_), size_);

        if (option.formatString != "l") return;

        w.Write(", bytes=");
        for (auto ptr = data_; ptr < end(); ++ptr)
        {
            w.WriteNumber(std::to_integer<unsigned int>(*ptr), hexByteFormat, false);
        }
    }

    void const_buffer::WriteTo(Common::TextWriter & w, Common::FormatOptions const & option) const
    {
        w.Write("ptr=0x{0:x}, size={1}", TextTracePtr(data()), size());

        if (option.formatString != "l") return;

        w.Write(", bytes=");
        for (auto ptr = cbegin(); ptr != cend(); ++ptr)
        {
            w.WriteNumber(std::to_integer<unsigned int>(*ptr), hexByteFormat, false);
        }
    }

#ifdef PLATFORM_UNIX

    bool TryReadBioMem(BIO* bio, std::span<std::byte> output)
    {
        while (!output.empty())
        {
            std::size_t read = 0;
            if (BIO_read_ex(bio, output.data(), output.size(), &read) != 1 || read == 0) return false;
            output = output.subspan(read);
        }
        return true;
    }

    bool TryWriteBioMem(BIO* bio, std::span<std::byte const> input)
    {
        while (!input.empty())
        {
            std::size_t written = 0;
            if (BIO_write_ex(bio, input.data(), input.size(), &written) != 1 || written == 0) return false;
            input = input.subspan(written);
        }
        return true;
    }

    template <typename TBuf>
    TBuf BioMemToTBuf(BIO* bio)
    {
        TBuf buf(BIO_ctrl_pending(bio));
        Invariant(TryReadBioMem(bio, {buf.data(), buf.size()}));
        return buf;
    }

    BioUPtr CreateBioMemFromBufferAndSize(std::byte const* buffer, std::size_t size)
    {
        BioUPtr bio(BIO_new(BIO_s_mem()));
        if (!bio)
        {
            auto error = LinuxCryptUtil().GetOpensslErr();
            Assert::CodingError(
                "ByteBufferToBioMem: BIO_new failed: {0}:{1}",
                error,
                error.Message);
        }

        Invariant(TryWriteBioMem(bio.get(), {buffer, size}));
        Invariant(BIO_flush(bio.get()) == 1);
        return bio; 
    }

    ByteBuffer BioMemToByteBuffer(BIO* bio)
    {
        return BioMemToTBuf<ByteBuffer>(bio);
    }

    BioUPtr ByteBufferToBioMem(ByteBuffer const & buffer)
    {
        return CreateBioMemFromBufferAndSize(buffer.data(), buffer.size());
    }

    ByteBuffer2 BioMemToByteBuffer2(BIO* bio)
    {
        return BioMemToTBuf<ByteBuffer2>(bio);
    }

    BioUPtr ByteBuffer2ToBioMem(ByteBuffer2 const & buffer)
    {
        return CreateBioMemFromBufferAndSize(buffer.data(), buffer.size());
    }

    namespace
    {
        atomic_uint64 cryptObjCount(0); // tracks both x509 and private key objects

        struct CryptObjTracker 
        {
            static void* Track(void* obj);
            static void* Untrack(void* obj);
            static std::uint64_t ObjCount();
        };

        std::uint64_t CryptObjTracker::ObjCount()
        {
            return cryptObjCount.load();
        }

        void* CryptObjTracker::Track(void* obj)
        {
            if (!obj) return obj;

            auto count = ++cryptObjCount;
            Trace.WriteNoise(__FUNCTION__, "track obj {0}, object count = {1}", TextTracePtr(obj), count);
    //        StackTrace st;
    //        st.CaptureCurrentPosition();
    //        Trace.WriteInfo(__FUNCTION__, "track obj {0}, object count = {1}, stack:\r\n{2}", TextTracePtr(obj), count, st.ToString());
            return obj;
        }

        void* CryptObjTracker::Untrack(void* obj)
        {
            if (!obj) return obj;

            auto count = --cryptObjCount;
            Trace.WriteNoise(__FUNCTION__, "untrack obj {0}, object count = {1}", TextTracePtr(obj), count);
    //        StackTrace st;
    //        st.CaptureCurrentPosition();
    //        Trace.WriteInfo(__FUNCTION__, "untrack obj {0}, object count = {1}, stack:\r\n{2}", TextTracePtr(obj), count, st.ToString());
            return obj;
        }

        const StringLiteral CryptObjContextTrace("CryptObjContext");
    }

    template <typename T>
    CryptObjContext<T>::CryptObjContext(T* obj, std::string const & filePath) : obj_(obj), filePath_(std::move(filePath))
    {
        assert(!deleter_);
        Trace.WriteNoise(CryptObjContextTrace, "{0}: ctor: obj_ = {1}, filePath_ = {2}", TextTraceThis, TextTracePtr(obj_), filePath_);
        CryptObjTracker::Track(obj_);
    }

    template <typename T>
    CryptObjContext<T>::CryptObjContext(CryptObjContext && other)
        : obj_(other.obj_), deleter_(other.deleter_), filePath_(std::move(other.filePath_))
    {
        Trace.WriteNoise(CryptObjContextTrace, "{0}: ctor: obj_ = {1}, filePath_ = {2}", TextTraceThis, TextTracePtr(obj_), filePath_);
        other.obj_ = nullptr;
    }

    template <typename T>
    CryptObjContext<T>::~CryptObjContext()
    {
        reset();
        Trace.WriteNoise(CryptObjContextTrace, "{0}: dtor", TextTraceThis);
    }

    template <typename T>
    void CryptObjContext<T>::reset()
    {
        Trace.WriteNoise(CryptObjContextTrace, "{0}: reset: {1}", TextTraceThis, TextTracePtr(obj_));
        if (!obj_) return;

        CryptObjTracker::Untrack(obj_);
        deleter_(obj_);
        obj_ = nullptr;
    }

    template <typename T>
    std::uint64_t CryptObjContext<T>::ObjCount()
    {
        return CryptObjTracker::ObjCount();
    }

    template <typename T>
    CryptObjContext<T> & CryptObjContext<T>::operator=(CryptObjContext && other)
    {
        if (this == &other) return *this;

        reset();

        obj_ = other.obj_;
        other.obj_ = nullptr;

        deleter_ = other.deleter_;
        other.deleter_ = nullptr;

        filePath_ = std::move(other.filePath_);

        return *this;
    }

    template <typename T>
    T* CryptObjContext<T>::release()
    {
        Trace.WriteNoise(CryptObjContextTrace, "{0}: CryptObjContext release: {1}", TextTraceThis, TextTracePtr(obj_));
        filePath_.clear();

        auto obj = (T*)CryptObjTracker::Untrack(obj_);
        obj_ = nullptr;
        return obj;
    }

    X509Context::X509Context(X509* obj, std::string const & filePath) : CryptObjContext(obj, filePath)
    {
        deleter_ = X509_free;
    }

    PrivKeyContext::PrivKeyContext(EVP_PKEY* obj, std::string const & filePath) : CryptObjContext(obj, filePath)
    {
        deleter_ = EVP_PKEY_free;
    }

    bool operator == (timespec const & t1, timespec const & t2)
    {
        return (t1.tv_sec == t2.tv_sec) && (t1.tv_nsec == t2.tv_nsec);
    }

    bool operator != (timespec const & t1, timespec const & t2)
    {
        return !(t1 == t2);
    }

    bool operator < (timespec const & t1, timespec const & t2)
    {
        if (t1.tv_sec < t2.tv_sec) return true;

        if (t1.tv_sec > t2.tv_sec) return false;

        //t1.sec == t2.sec
        return t1.tv_nsec < t2.tv_nsec;
    }

    bool operator > (timespec const & t1, timespec const & t2)
    {
        if (t1.tv_sec > t2.tv_sec) return true;

        if (t1.tv_sec < t2.tv_sec) return false;

        //t1.sec == t2.sec
        return t1.tv_nsec > t2.tv_nsec;
    }

    bool operator <= (timespec const & t1, timespec const & t2)
    {
        return !(t1 > t2);
    }

    bool operator >= (timespec const & t1, timespec const & t2)
    {
        return !(t1 < t2);
    }

    bool timespec_is_zero(timespec const & ts)
    {
        return (ts.tv_sec == 0) && (ts.tv_nsec == 0);
    }

#endif

}

#ifdef PLATFORM_UNIX

template class Common::CryptObjContext<X509>;
template class Common::CryptObjContext<EVP_PKEY>;

#endif

