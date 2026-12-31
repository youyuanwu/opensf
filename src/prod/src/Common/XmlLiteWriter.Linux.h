// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/XmlImports.h"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>
#include <libxml/tree.h>

#define U_HAVE_INT64_T  1
#define U_HAVE_UINT64_T 1
#include <libxml/xmlwriter.h>

namespace Common
{

    class XmlLiteWriterOutputStream : public IStream, public IUnknown
    {
    public: 
        explicit XmlLiteWriterOutputStream(xmlBufferPtr buf) : buf_(buf) { }
        virtual ~XmlLiteWriterOutputStream() { xmlBufferFree(buf_); }

    public:
        virtual HRESULT STDMETHODCALLTYPE QueryInterface( 
                REFIID riid,
                /* [out] */ void **ppvObject);
        virtual ULONG STDMETHODCALLTYPE AddRef( void);
        virtual ULONG STDMETHODCALLTYPE Release( void);

    public: 
        virtual HRESULT STDMETHODCALLTYPE Read( 
            /* [out][byte_count(cb)][bytes_written(*pcbRead)] */ void *pv,
            ULONG cb,
            /* [out][optional] */ ULONG *pcbRead);
        
        virtual HRESULT STDMETHODCALLTYPE Write( 
            /* [in][byte_count(cb)] */ const void *pv,
            ULONG cb,
            /* [out][optional] */ ULONG *pcbWritten);

    public:
        virtual HRESULT STDMETHODCALLTYPE Seek( 
            LARGE_INTEGER dlibMove,
            DWORD dwOrigin,
            /* [out][optional] */ ULARGE_INTEGER *plibNewPosition);
        
        virtual HRESULT STDMETHODCALLTYPE SetSize( 
            ULARGE_INTEGER libNewSize);
        
        virtual HRESULT STDMETHODCALLTYPE CopyTo( 
            IStream *pstm,
            ULARGE_INTEGER cb,
            /* [out][optional] */ ULARGE_INTEGER *pcbRead,
            /* [out][optional] */ ULARGE_INTEGER *pcbWritten);
        
        virtual HRESULT STDMETHODCALLTYPE Commit( 
            DWORD grfCommitFlags);
        
        virtual HRESULT STDMETHODCALLTYPE Revert(void);
        
        virtual HRESULT STDMETHODCALLTYPE LockRegion( 
            ULARGE_INTEGER libOffset,
            ULARGE_INTEGER cb,
            DWORD dwLockType);
        
        virtual HRESULT STDMETHODCALLTYPE UnlockRegion( 
            ULARGE_INTEGER libOffset,
            ULARGE_INTEGER cb,
            DWORD dwLockType);
        
        virtual HRESULT STDMETHODCALLTYPE Stat( 
            /* [out] */ STATSTG *pstatstg,
            DWORD grfStatFlag);
        
        virtual HRESULT STDMETHODCALLTYPE Clone( 
            /* [out][nullable_result] */ IStream **ppstm);

    public:
        xmlBufferPtr GetXmlBuffer() { return buf_; }

    private:
        HRESULT RefreshContent();
        std::size_t ByteSize() const { return content_.size() * sizeof(wchar_t); }

        xmlBufferPtr buf_;
        std::wstring content_;
        std::size_t utf8Size_ = 0;
        std::size_t pos_ = 0;
        std::atomic<std::int32_t> refCount_{1};
    };

    class XmlLiteWriter : public IXmlWriter, public IUnknown
    {
    public: 
        explicit XmlLiteWriter(xmlTextWriterPtr wr, IUnknown * output = nullptr) : writer_(wr)
        {
            output_.SetAndAddRef(output);
        }

    public:
        virtual HRESULT STDMETHODCALLTYPE QueryInterface( 
                REFIID riid,
                /* [out] */ void **ppvObject);
        virtual ULONG STDMETHODCALLTYPE AddRef( void);
        virtual ULONG STDMETHODCALLTYPE Release( void);

    public:
        virtual HRESULT STDMETHODCALLTYPE SetOutput( 
            /* [in][optional] */ IUnknown *pOutput);
        
        virtual HRESULT STDMETHODCALLTYPE GetProperty( 
            /* [in] */ UINT nProperty,
            /* [out] */ LONG_PTR *ppValue);
        
        virtual HRESULT STDMETHODCALLTYPE SetProperty( 
            /* [in] */ UINT nProperty,
            /* [in][optional] */ LONG_PTR pValue);
        
        virtual HRESULT STDMETHODCALLTYPE WriteAttributes( 
            /* [in] */ IXmlReader *pReader,
            /* [in] */ BOOL fWriteDefaultAttributes);
        
        virtual HRESULT STDMETHODCALLTYPE WriteAttributeString( 
            /* [in][optional] */ LPCWSTR pwszPrefix,
            /* [in][optional] */ LPCWSTR pwszLocalName,
            /* [in][optional] */ LPCWSTR pwszNamespaceUri,
            /* [in][optional] */ LPCWSTR pwszValue);
        
        virtual HRESULT STDMETHODCALLTYPE WriteCData( 
            /* [in][optional] */ LPCWSTR pwszText);
        
        virtual HRESULT STDMETHODCALLTYPE WriteCharEntity( 
            /* [in] */ WCHAR wch);
        
        virtual HRESULT STDMETHODCALLTYPE WriteChars( 
            /* [in][optional][size_is(cwch)] */ const WCHAR *pwch,
            /* [in] */ UINT cwch);
        
        virtual HRESULT STDMETHODCALLTYPE WriteComment( 
            /* [in][optional] */ LPCWSTR pwszComment);
        
        virtual HRESULT STDMETHODCALLTYPE WriteDocType( 
            /* [in][optional] */ LPCWSTR pwszName,
            /* [in][optional] */ LPCWSTR pwszPublicId,
            /* [in][optional] */ LPCWSTR pwszSystemId,
            /* [in][optional] */ LPCWSTR pwszSubset);
        
        virtual HRESULT STDMETHODCALLTYPE WriteElementString( 
            /* [in][optional] */ LPCWSTR pwszPrefix,
            /* [in] */ LPCWSTR pwszLocalName,
            /* [in][optional] */ LPCWSTR pwszNamespaceUri,
            /* [in][optional] */ LPCWSTR pwszValue);
        
        virtual HRESULT STDMETHODCALLTYPE WriteEndDocument( void);
        
        virtual HRESULT STDMETHODCALLTYPE WriteEndElement( void);
        
        virtual HRESULT STDMETHODCALLTYPE WriteEntityRef( 
            /* [in] */ LPCWSTR pwszName);
        
        virtual HRESULT STDMETHODCALLTYPE WriteFullEndElement( void);
        
        virtual HRESULT STDMETHODCALLTYPE WriteName( 
            /* [in] */ LPCWSTR pwszName);
        
        virtual HRESULT STDMETHODCALLTYPE WriteNmToken( 
            /* [in] */ LPCWSTR pwszNmToken);
        
        virtual HRESULT STDMETHODCALLTYPE WriteNode( 
            /* [in] */ IXmlReader *pReader,
            /* [in] */ BOOL fWriteDefaultAttributes);
        
        virtual HRESULT STDMETHODCALLTYPE WriteNodeShallow( 
            /* [in] */ IXmlReader *pReader,
            /* [in] */ BOOL fWriteDefaultAttributes);
        
        virtual HRESULT STDMETHODCALLTYPE WriteProcessingInstruction( 
            /* [in] */ LPCWSTR pwszName,
            /* [in][optional] */ LPCWSTR pwszText);
        
        virtual HRESULT STDMETHODCALLTYPE WriteQualifiedName( 
            /* [in] */ LPCWSTR pwszLocalName,
            /* [in][optional] */ LPCWSTR pwszNamespaceUri);
        
        virtual HRESULT STDMETHODCALLTYPE WriteRaw( 
            /* [in][optional] */ LPCWSTR pwszData);
        
        virtual HRESULT STDMETHODCALLTYPE WriteRawChars( 
            /* [in][optional][size_is(cwch)] */ const WCHAR *pwch,
            /* [in] */ UINT cwch);
        
        virtual HRESULT STDMETHODCALLTYPE WriteStartDocument( 
            /* [in] */ XmlStandalone standalone);
        
        virtual HRESULT STDMETHODCALLTYPE WriteStartElement( 
            /* [in][optional] */ LPCWSTR pwszPrefix,
            /* [in] */ LPCWSTR pwszLocalName,
            /* [in][optional] */ LPCWSTR pwszNamespaceUri);
        
        virtual HRESULT STDMETHODCALLTYPE WriteString( 
            /* [in][optional] */ LPCWSTR pwszText);
        
        virtual HRESULT STDMETHODCALLTYPE WriteSurrogateCharEntity( 
            /* [in] */ WCHAR wchLow,
            /* [in] */ WCHAR wchHigh);
        
        virtual HRESULT STDMETHODCALLTYPE WriteWhitespace( 
            /* [in][optional] */ LPCWSTR pwszWhitespace);
        
        virtual HRESULT STDMETHODCALLTYPE Flush( void);

    private:
        xmlTextWriterPtr writer_;
        ComPointer<IUnknown> output_;
        std::atomic<std::int32_t> refCount_{0};
    };
}

