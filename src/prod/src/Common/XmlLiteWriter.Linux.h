// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/XmlImports.h"
#include <atomic>
#include <libxml/tree.h>

#define U_HAVE_INT64_T  1
#define U_HAVE_UINT64_T 1
#include <libxml/xmlwriter.h>

namespace Common
{

    class XmlLiteWriterOutputStream : public IStream, public IUnknown
    {
    public: 
        XmlLiteWriterOutputStream(xmlBufferPtr buf) : buf_(buf), pos_(0),refCount_(0) { };
        virtual ~XmlLiteWriterOutputStream() { };

    public:
        virtual HRESULT STDMETHODCALLTYPE QueryInterface( 
                REFIID riid,
                void **ppvObject);
        virtual ULONG STDMETHODCALLTYPE AddRef( void);
        virtual ULONG STDMETHODCALLTYPE Release( void);

    public: 
        virtual HRESULT STDMETHODCALLTYPE Read( 
            void *pv,
            ULONG cb,
            ULONG *pcbRead);
        
        virtual HRESULT STDMETHODCALLTYPE Write( 
            const void *pv,
            ULONG cb,
            ULONG *pcbWritten);

    public:
        virtual HRESULT STDMETHODCALLTYPE Seek( 
            LARGE_INTEGER dlibMove,
            DWORD dwOrigin,
            ULARGE_INTEGER *plibNewPosition);
        
        virtual HRESULT STDMETHODCALLTYPE SetSize( 
            ULARGE_INTEGER libNewSize);
        
        virtual HRESULT STDMETHODCALLTYPE CopyTo( 
            IStream *pstm,
            ULARGE_INTEGER cb,
            ULARGE_INTEGER *pcbRead,
            ULARGE_INTEGER *pcbWritten);
        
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
            STATSTG *pstatstg,
            DWORD grfStatFlag);
        
        virtual HRESULT STDMETHODCALLTYPE Clone( 
            IStream **ppstm);

    public:
        xmlBufferPtr GetXmlBuffer() { return buf_; }

    private:
        xmlBufferPtr buf_;
        int pos_;
        std::atomic<LONG> refCount_;
    };

    class XmlLiteWriter : public IXmlWriter, public IUnknown
    {
    public: 
        XmlLiteWriter(xmlTextWriterPtr wr) : writer_(wr),refCount_(0) { };

    public:
        virtual HRESULT STDMETHODCALLTYPE QueryInterface( 
                REFIID riid,
                void **ppvObject);
        virtual ULONG STDMETHODCALLTYPE AddRef( void);
        virtual ULONG STDMETHODCALLTYPE Release( void);

    public:
        virtual HRESULT STDMETHODCALLTYPE SetOutput( 
            IUnknown *pOutput);
        
        virtual HRESULT STDMETHODCALLTYPE GetProperty( 
            UINT nProperty,
            LONG_PTR *ppValue);
        
        virtual HRESULT STDMETHODCALLTYPE SetProperty( 
            UINT nProperty,
            LONG_PTR pValue);
        
        virtual HRESULT STDMETHODCALLTYPE WriteAttributes( 
            IXmlReader *pReader,
            BOOL fWriteDefaultAttributes);
        
        virtual HRESULT STDMETHODCALLTYPE WriteAttributeString( 
            LPCWSTR pwszPrefix,
            LPCWSTR pwszLocalName,
            LPCWSTR pwszNamespaceUri,
            LPCWSTR pwszValue);
        
        virtual HRESULT STDMETHODCALLTYPE WriteCData( 
            LPCWSTR pwszText);
        
        virtual HRESULT STDMETHODCALLTYPE WriteCharEntity( 
            WCHAR wch);
        
        virtual HRESULT STDMETHODCALLTYPE WriteChars( 
            const WCHAR *pwch,
            UINT cwch);
        
        virtual HRESULT STDMETHODCALLTYPE WriteComment( 
            LPCWSTR pwszComment);
        
        virtual HRESULT STDMETHODCALLTYPE WriteDocType( 
            LPCWSTR pwszName,
            LPCWSTR pwszPublicId,
            LPCWSTR pwszSystemId,
            LPCWSTR pwszSubset);
        
        virtual HRESULT STDMETHODCALLTYPE WriteElementString( 
            LPCWSTR pwszPrefix,
            LPCWSTR pwszLocalName,
            LPCWSTR pwszNamespaceUri,
            LPCWSTR pwszValue);
        
        virtual HRESULT STDMETHODCALLTYPE WriteEndDocument( void);
        
        virtual HRESULT STDMETHODCALLTYPE WriteEndElement( void);
        
        virtual HRESULT STDMETHODCALLTYPE WriteEntityRef( 
            LPCWSTR pwszName);
        
        virtual HRESULT STDMETHODCALLTYPE WriteFullEndElement( void);
        
        virtual HRESULT STDMETHODCALLTYPE WriteName( 
            LPCWSTR pwszName);
        
        virtual HRESULT STDMETHODCALLTYPE WriteNmToken( 
            LPCWSTR pwszNmToken);
        
        virtual HRESULT STDMETHODCALLTYPE WriteNode( 
            IXmlReader *pReader,
            BOOL fWriteDefaultAttributes);
        
        virtual HRESULT STDMETHODCALLTYPE WriteNodeShallow( 
            IXmlReader *pReader,
            BOOL fWriteDefaultAttributes);
        
        virtual HRESULT STDMETHODCALLTYPE WriteProcessingInstruction( 
            LPCWSTR pwszName,
            LPCWSTR pwszText);
        
        virtual HRESULT STDMETHODCALLTYPE WriteQualifiedName( 
            LPCWSTR pwszLocalName,
            LPCWSTR pwszNamespaceUri);
        
        virtual HRESULT STDMETHODCALLTYPE WriteRaw( 
            LPCWSTR pwszData);
        
        virtual HRESULT STDMETHODCALLTYPE WriteRawChars( 
            const WCHAR *pwch,
            UINT cwch);
        
        virtual HRESULT STDMETHODCALLTYPE WriteStartDocument( 
            XmlStandalone standalone);
        
        virtual HRESULT STDMETHODCALLTYPE WriteStartElement( 
            LPCWSTR pwszPrefix,
            LPCWSTR pwszLocalName,
            LPCWSTR pwszNamespaceUri);
        
        virtual HRESULT STDMETHODCALLTYPE WriteString( 
            LPCWSTR pwszText);
        
        virtual HRESULT STDMETHODCALLTYPE WriteSurrogateCharEntity( 
            WCHAR wchLow,
            WCHAR wchHigh);
        
        virtual HRESULT STDMETHODCALLTYPE WriteWhitespace( 
            LPCWSTR pwszWhitespace);
        
        virtual HRESULT STDMETHODCALLTYPE Flush( void);

    private:
        xmlTextWriterPtr writer_;
        std::atomic<LONG> refCount_;
    };
}

