// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/XmlImports.h"
#include <atomic>
#include <string>
#include <vector>
#include <memory>

#define U_HAVE_INT64_T  1
#define U_HAVE_UINT64_T 1
#include <libxml/xmlreader.h>

namespace Common
{
    class XmlLiteReader;
    typedef std::unique_ptr<XmlLiteReader> XmlLiteReaderUPtr;

    class XmlLiteReader : public IXmlReader, public IUnknown
    {
    public: 
        XmlLiteReader(xmlTextReaderPtr rd) : reader_(rd), refCount_(0) { };

    public:
        virtual HRESULT STDMETHODCALLTYPE QueryInterface( 
                /* [in] */ REFIID riid,
                /* [iid_is][out] */ void **ppvObject);

        virtual ULONG STDMETHODCALLTYPE AddRef( void);

        virtual ULONG STDMETHODCALLTYPE Release( void);

    public:
        virtual HRESULT STDMETHODCALLTYPE SetInput( 
            IUnknown *pInput);
        
        virtual HRESULT STDMETHODCALLTYPE GetProperty( 
            UINT nProperty,
            LONG_PTR *ppValue);
        
        virtual HRESULT STDMETHODCALLTYPE SetProperty( 
            UINT nProperty,
            LONG_PTR pValue);
        
        virtual HRESULT STDMETHODCALLTYPE Read( 
            XmlNodeType *pNodeType);
        
        virtual HRESULT STDMETHODCALLTYPE GetNodeType( 
            XmlNodeType *pNodeType);
        
        virtual HRESULT STDMETHODCALLTYPE MoveToFirstAttribute( void);
        
        virtual HRESULT STDMETHODCALLTYPE MoveToNextAttribute( void);
        
        virtual HRESULT STDMETHODCALLTYPE MoveToAttributeByName( 
            LPCWSTR pwszLocalName,
            LPCWSTR pwszNamespaceUri);
        
        virtual HRESULT STDMETHODCALLTYPE MoveToElement( void);
        
        virtual HRESULT STDMETHODCALLTYPE GetQualifiedName( 
            LPCWSTR *ppwszQualifiedName,
            UINT *pcwchQualifiedName);
        
        virtual HRESULT STDMETHODCALLTYPE GetNamespaceUri( 
            LPCWSTR *ppwszNamespaceUri,
            UINT *pcwchNamespaceUri);
        
        virtual HRESULT STDMETHODCALLTYPE GetLocalName( 
            LPCWSTR *ppwszLocalName,
            UINT *pcwchLocalName);
        
        virtual HRESULT STDMETHODCALLTYPE GetPrefix( 
            LPCWSTR *ppwszPrefix,
            UINT *pcwchPrefix);
        
        virtual HRESULT STDMETHODCALLTYPE GetValue( 
            LPCWSTR *ppwszValue,
            UINT *pcwchValue);
        
        virtual HRESULT STDMETHODCALLTYPE ReadValueChunk( 
            WCHAR *pwchBuffer,
            UINT cwchChunkSize,
            UINT *pcwchRead);
        
        virtual HRESULT STDMETHODCALLTYPE GetBaseUri( 
            LPCWSTR *ppwszBaseUri,
            UINT *pcwchBaseUri);
        
        virtual BOOL STDMETHODCALLTYPE IsDefault( void);
        
        virtual BOOL STDMETHODCALLTYPE IsEmptyElement( void);
        
        virtual HRESULT STDMETHODCALLTYPE GetLineNumber( 
            UINT *pnLineNumber);
        
        virtual HRESULT STDMETHODCALLTYPE GetLinePosition( 
            UINT *pnLinePosition);
        
        virtual HRESULT STDMETHODCALLTYPE GetAttributeCount( 
            UINT *pnAttributeCount);
        
        virtual HRESULT STDMETHODCALLTYPE GetDepth( 
            UINT *pnDepth);
        
        virtual BOOL STDMETHODCALLTYPE IsEOF( void);

        static HRESULT CreateXmlReader(
            const char *xmlString, 
            void ** ppvObject);

    private:
        xmlTextReaderPtr reader_;
        std::vector<std::wstring> wstrbuf_;
        std::atomic<LONG> refCount_;
    };
}

