// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/XmlLiteReader.Linux.h"
#include <opensf/utf16.h>
#include <algorithm>
#include <cassert>
#include <cstring>
#include <new>
#include <string>
#include <utility>
#include <libxml/xmlreader.h>
#include <libxml/xmlstring.h>

using namespace Common;

static HRESULT GetString(
    xmlChar const * text,
    std::optional<std::wstring> & cached,
    LPCWSTR * result,
    UINT * length)
{
    if (!result) { return E_POINTER; }
    *result = nullptr;
    if (length) { *length = 0; }
    if (!cached)
    {
        try
        {
            auto decoded = opensf::utf16::from_utf8(text ? reinterpret_cast<char const *>(text) : "");
            if (!decoded) { return E_FAIL; }
            if (!std::in_range<UINT>(decoded->size()))
            {
                return opensf::win32::FromWin32(opensf::win32::ArithmeticOverflow);
            }
            cached = std::move(*decoded);
        }
        catch (std::bad_alloc const &)
        {
            return E_OUTOFMEMORY;
        }
    }
    *result = cached->c_str();
    if (length) { *length = static_cast<UINT>(cached->size()); }
    return S_OK;
}

static HRESULT GetCount(int value, UINT * result)
{
    if (!result) { return E_POINTER; }
    if (value < 0) { return E_FAIL; }
    *result = static_cast<UINT>(value);
    return S_OK;
}

HRESULT XmlLiteReader::MoveResult(int result)
{
    if (result != 1) { return result == 0 ? S_FALSE : E_FAIL; }
    node_ = {};
    return S_OK;
}

static HRESULT AdoptReader(xmlTextReaderPtr reader, void ** result)
{
    if (!reader) { return E_FAIL; }
    auto wrapper = new (std::nothrow) XmlLiteReader(reader);
    if (!wrapper)
    {
        xmlFreeTextReader(reader);
        return E_OUTOFMEMORY;
    }
    wrapper->AddRef();
    *result = static_cast<IXmlReader *>(wrapper);
    return S_OK;
}

extern "C" HRESULT STDMETHODCALLTYPE CreateXmlReader(
    /* [in] */ REFIID riid, /* [in] */ LPCWSTR ppwszFileName, /* [out] */ void **ppvObject, /* [in][optional] */ IMalloc *pMalloc)
{
    if (!ppvObject) { return E_POINTER; }
    *ppvObject = nullptr;
    if (!ppwszFileName) { return E_POINTER; }
    try
    {
        auto filename = opensf::utf16::to_utf8(ppwszFileName);
        if (!filename) { return E_INVALIDARG; }
        auto reader = xmlReaderForFile(filename->c_str(), nullptr, 0);
        if (reader) { xmlTextReaderRead(reader); }
        return AdoptReader(reader, ppvObject);
    }
    catch (std::bad_alloc const &)
    {
        return E_OUTOFMEMORY;
    }
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::QueryInterface(REFIID riid, /* [out] */ void **ppvObject)
{
    *ppvObject = nullptr;
    return E_NOINTERFACE;
}

ULONG STDMETHODCALLTYPE XmlLiteReader::AddRef(void)
{
    return ++refCount_;
}

ULONG STDMETHODCALLTYPE XmlLiteReader::Release(void)
{
    auto const result = --refCount_;
    assert(result >= 0);

    if (result == 0)
    {
        delete this;
    }
    return result;
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::SetInput(/* [in][optional] */ IUnknown *pInput)
{
    // libxml2 does not use IStream - just return success.
    return 0;
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::GetProperty(/* [in] */ UINT nProperty, /* [out] */ LONG_PTR *ppValue)
{
    // property of XmlReader - not implemented. 
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::SetProperty(/* [in] */ UINT nProperty, /* [in][optional] */ LONG_PTR pValue)
{
    // property of XmlReader - not implemented. 
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::Read(/* [out][optional] */ XmlNodeType *pNodeType)
{
    node_ = {};
    auto const result = xmlTextReaderRead(reader_);
    if (result != 1) { return result == 0 ? S_FALSE : E_FAIL; }
    return pNodeType ? GetNodeType(pNodeType) : S_OK;
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::GetNodeType(/* [out] */ XmlNodeType *pNodeType)
{
    if (!pNodeType) { return E_POINTER; }
    auto const type = xmlTextReaderNodeType(reader_);
    if (type < 0) { return E_FAIL; }
    *pNodeType = static_cast<XmlNodeType>(type);
    return S_OK;
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::MoveToFirstAttribute(void)
{
    return MoveResult(xmlTextReaderMoveToFirstAttribute(reader_));
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::MoveToNextAttribute(void)
{
    return MoveResult(xmlTextReaderMoveToNextAttribute(reader_));
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::MoveToAttributeByName(/* [in] */ LPCWSTR pwszLocalName, /* [in][optional] */ LPCWSTR pwszNamespaceUri)
{
    if (!pwszLocalName) { return E_POINTER; }
    try
    {
        auto localName = opensf::utf16::to_utf8(pwszLocalName);
        if (!localName) { return E_INVALIDARG; }
        auto name = reinterpret_cast<xmlChar const *>(localName->c_str());
        if (!pwszNamespaceUri) { return MoveResult(xmlTextReaderMoveToAttribute(reader_, name)); }
        auto ns = opensf::utf16::to_utf8(pwszNamespaceUri);
        if (!ns) { return E_INVALIDARG; }
        return MoveResult(xmlTextReaderMoveToAttributeNs(reader_, name, reinterpret_cast<xmlChar const *>(ns->c_str())));
    }
    catch (std::bad_alloc const &)
    {
        return E_OUTOFMEMORY;
    }
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::MoveToElement(void)
{
    return MoveResult(xmlTextReaderMoveToElement(reader_));
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::GetQualifiedName( 
    /* [out][nullable_result][size_is(*pcwchQualifiedName+1)] */ LPCWSTR *ppwszQualifiedName,
    /* [out][optional] */ UINT *pcwchQualifiedName)
{
    return GetString(xmlTextReaderConstName(reader_), node_.qualifiedName, ppwszQualifiedName, pcwchQualifiedName);
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::GetNamespaceUri( 
    /* [out][nullable_result][size_is(*pcwchNamespaceUri+1)] */ LPCWSTR *ppwszNamespaceUri,
    /* [out][optional] */ UINT *pcwchNamespaceUri)
{
    return GetString(xmlTextReaderConstNamespaceUri(reader_), node_.namespaceUri, ppwszNamespaceUri, pcwchNamespaceUri);
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::GetLocalName( 
    /* [out][nullable_result][size_is(*pcwchLocalName+1)] */ LPCWSTR *ppwszLocalName,
    /* [out][optional] */ UINT *pcwchLocalName)
{
    return GetString(xmlTextReaderConstLocalName(reader_), node_.localName, ppwszLocalName, pcwchLocalName);
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::GetPrefix( 
    /* [out][nullable_result][size_is(*pcwchPrefix+1)] */ LPCWSTR *ppwszPrefix,
    /* [out][optional] */ UINT *pcwchPrefix)
{
    return GetString(xmlTextReaderConstPrefix(reader_), node_.prefix, ppwszPrefix, pcwchPrefix);
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::GetValue( 
    /* [out][nullable_result][size_is(*pcwchValue+1)] */ LPCWSTR *ppwszValue,
    /* [out][optional] */ UINT *pcwchValue)
{
    return GetString(xmlTextReaderConstValue(reader_), node_.value, ppwszValue, pcwchValue);
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::GetBaseUri(
    /* [out][nullable_result][size_is(*pcwchBaseUri + 1)] */ LPCWSTR *ppwszBaseUri,
    /* [out][optional] */ UINT *pcwchBaseUri)
{
    return GetString(xmlTextReaderConstBaseUri(reader_), node_.baseUri, ppwszBaseUri, pcwchBaseUri);
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::ReadValueChunk(
    /* [out][size_is(cwchChunkSize)][length_is(*pcwchRead)] */ WCHAR *pwchBuffer,
    /* [in] */ UINT cwchChunkSize,
    /* [in][out] */ UINT *pcwchRead)
{
    if (!pcwchRead) { return E_POINTER; }
    *pcwchRead = 0;
    if (cwchChunkSize == 0) { return S_OK; }
    if (!pwchBuffer) { return E_POINTER; }

    LPCWSTR value;
    UINT length;
    auto const hr = GetValue(&value, &length);
    if (hr != S_OK) { return hr; }
    auto const count = std::min<std::size_t>(cwchChunkSize, length - node_.valueOffset);
    std::copy_n(value + node_.valueOffset, count, pwchBuffer);
    node_.valueOffset += count;
    *pcwchRead = static_cast<UINT>(count);
    return S_OK;
}

BOOL STDMETHODCALLTYPE XmlLiteReader::IsDefault(void)
{
    return xmlTextReaderIsDefault(reader_);
}

BOOL STDMETHODCALLTYPE XmlLiteReader::IsEmptyElement(void)
{
    return xmlTextReaderIsEmptyElement(reader_);
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::GetLineNumber(/* [out] */ UINT *pnLineNumber)
{
    return GetCount(xmlTextReaderGetParserLineNumber(reader_), pnLineNumber);
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::GetLinePosition(/* [out] */ UINT *pnLinePosition)
{
    return GetCount(xmlTextReaderGetParserColumnNumber(reader_), pnLinePosition);
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::GetAttributeCount(/* [out] */ UINT *pnAttributeCount)
{
    return GetCount(xmlTextReaderAttributeCount(reader_), pnAttributeCount);
}

HRESULT STDMETHODCALLTYPE XmlLiteReader::GetDepth(/* [out] */ UINT *pnDepth)
{
    return GetCount(xmlTextReaderDepth(reader_), pnDepth);
}

BOOL STDMETHODCALLTYPE XmlLiteReader::IsEOF(void)
{
    return xmlTextReaderReadState(reader_) == XML_TEXTREADER_MODE_EOF;
}

HRESULT XmlLiteReader::CreateXmlReader(const char *xmlString, /* [out] */ void ** ppvObject)
{
    if (!ppvObject) { return E_POINTER; }
    *ppvObject = nullptr;
    if (!xmlString) { return E_POINTER; }
    auto const length = std::strlen(xmlString);
    if (!std::in_range<int>(length)) { return opensf::win32::FromWin32(opensf::win32::ArithmeticOverflow); }
    return AdoptReader(xmlReaderForMemory(xmlString, static_cast<int>(length), nullptr, nullptr, 0), ppvObject);
}
