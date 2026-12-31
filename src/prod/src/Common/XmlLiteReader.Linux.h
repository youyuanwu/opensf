// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include "Common/XmlImports.h"

#define U_HAVE_INT64_T  1
#define U_HAVE_UINT64_T 1
#include <libxml/xmlreader.h>

namespace Common
{
    class XmlLiteReader;
    typedef std::unique_ptr<XmlLiteReader> XmlLiteReaderUPtr;

    class XmlLiteReader final : public IXmlReader
    {
    public: 
        explicit XmlLiteReader(xmlTextReaderPtr rd) : reader_(rd) { }
        ~XmlLiteReader() { xmlFreeTextReader(reader_); }

    public:
        virtual HRESULT STDMETHODCALLTYPE QueryInterface( 
                /* [in] */ REFIID riid,
                /* [iid_is][out] */ void **ppvObject);

        virtual ULONG STDMETHODCALLTYPE AddRef( void);

        virtual ULONG STDMETHODCALLTYPE Release( void);

    public:
        virtual HRESULT STDMETHODCALLTYPE SetInput( 
            /* [in][optional] */ IUnknown *pInput);
        
        virtual HRESULT STDMETHODCALLTYPE GetProperty( 
            /* [in] */ UINT nProperty,
            /* [out] */ LONG_PTR *ppValue);
        
        virtual HRESULT STDMETHODCALLTYPE SetProperty( 
            /* [in] */ UINT nProperty,
            /* [in][optional] */ LONG_PTR pValue);
        
        virtual HRESULT STDMETHODCALLTYPE Read( 
            /* [out][optional] */ XmlNodeType *pNodeType);
        
        virtual HRESULT STDMETHODCALLTYPE GetNodeType( 
            /* [out] */ XmlNodeType *pNodeType);
        
        virtual HRESULT STDMETHODCALLTYPE MoveToFirstAttribute( void);
        
        virtual HRESULT STDMETHODCALLTYPE MoveToNextAttribute( void);
        
        virtual HRESULT STDMETHODCALLTYPE MoveToAttributeByName( 
            /* [in] */ LPCWSTR pwszLocalName,
            /* [in][optional] */ LPCWSTR pwszNamespaceUri);
        
        virtual HRESULT STDMETHODCALLTYPE MoveToElement( void);
        
        virtual HRESULT STDMETHODCALLTYPE GetQualifiedName( 
            /* [out][nullable_result][size_is(*pcwchQualifiedName+1)] */ LPCWSTR *ppwszQualifiedName,
            /* [out][optional] */ UINT *pcwchQualifiedName);
        
        virtual HRESULT STDMETHODCALLTYPE GetNamespaceUri( 
            /* [out][nullable_result][size_is(*pcwchNamespaceUri+1)] */ LPCWSTR *ppwszNamespaceUri,
            /* [out][optional] */ UINT *pcwchNamespaceUri);
        
        virtual HRESULT STDMETHODCALLTYPE GetLocalName( 
            /* [out][nullable_result][size_is(*pcwchLocalName+1)] */ LPCWSTR *ppwszLocalName,
            /* [out][optional] */ UINT *pcwchLocalName);
        
        virtual HRESULT STDMETHODCALLTYPE GetPrefix( 
            /* [out][nullable_result][size_is(*pcwchPrefix+1)] */ LPCWSTR *ppwszPrefix,
            /* [out][optional] */ UINT *pcwchPrefix);
        
        virtual HRESULT STDMETHODCALLTYPE GetValue( 
            /* [out][nullable_result][size_is(*pcwchValue+1)] */ LPCWSTR *ppwszValue,
            /* [out][optional] */ UINT *pcwchValue);
        
        virtual HRESULT STDMETHODCALLTYPE ReadValueChunk( 
            /* [out][size_is(cwchChunkSize)][length_is(*pcwchRead)] */ WCHAR *pwchBuffer,
            /* [in] */ UINT cwchChunkSize,
            /* [in][out] */ UINT *pcwchRead);
        
        virtual HRESULT STDMETHODCALLTYPE GetBaseUri( 
            /* [out][nullable_result][size_is(*pcwchBaseUri+1)] */ LPCWSTR *ppwszBaseUri,
            /* [out][optional] */ UINT *pcwchBaseUri);
        
        virtual BOOL STDMETHODCALLTYPE IsDefault( void);
        
        virtual BOOL STDMETHODCALLTYPE IsEmptyElement( void);
        
        virtual HRESULT STDMETHODCALLTYPE GetLineNumber( 
            /* [out] */ UINT *pnLineNumber);
        
        virtual HRESULT STDMETHODCALLTYPE GetLinePosition( 
            /* [out] */ UINT *pnLinePosition);
        
        virtual HRESULT STDMETHODCALLTYPE GetAttributeCount( 
            /* [out] */ UINT *pnAttributeCount);
        
        virtual HRESULT STDMETHODCALLTYPE GetDepth( 
            /* [out] */ UINT *pnDepth);
        
        virtual BOOL STDMETHODCALLTYPE IsEOF( void);

        static HRESULT CreateXmlReader(
            const char *xmlString, 
            /* [out] */ void ** ppvObject);

    private:
        HRESULT MoveResult(int result);

        struct NodeStrings
        {
            std::optional<std::wstring> qualifiedName;
            std::optional<std::wstring> namespaceUri;
            std::optional<std::wstring> localName;
            std::optional<std::wstring> prefix;
            std::optional<std::wstring> value;
            std::optional<std::wstring> baseUri;
            std::size_t valueOffset = 0;
        };

        xmlTextReaderPtr reader_;
        NodeStrings node_;
        std::atomic<std::int32_t> refCount_{0};
    };
}

