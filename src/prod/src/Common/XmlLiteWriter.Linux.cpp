// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/XmlLiteWriter.Linux.h"
#include "Common/ComProxyXmlLiteWriter.h"
#include <opensf/utf16.h>
#include <cassert>
#include <cstring>
#include <locale>
#include <libxml/tree.h>
#include <libxml/xmlstring.h>
#include <libxml/xmlwriter.h>
#include <stddef.h>
#include <codecvt>

import std;

using namespace Common;

static std::string utf16to8(const wchar_t *wstr)
{
    std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t> conv;
    return conv.to_bytes((const char16_t *) wstr);
}

static HRESULT xmlResultConv(int xmlResult)
{
    return (xmlResult == 1 ? S_OK : (xmlResult == 0 ? S_FALSE : E_FAIL));
}

static HRESULT xmlBytesResultConv(int xmlResult)
{
    return xmlResult == -1 ? E_FAIL : S_OK;
}

extern "C" HRESULT STDMETHODCALLTYPE CreateXmlWriter(
    /* [in] */ REFIID riid, /* [in] */ LPCWSTR ppwszFileName, /* [out] */ void **ppvObject, /* [in][optional] */ IMalloc *pMalloc)
{
    std::string filename = utf16to8(ppwszFileName);
    xmlTextWriterPtr xmlWriter = xmlNewTextWriterFilename(filename.c_str(), 0);
    if (xmlWriter != NULL)
    {
        *ppvObject = new XmlLiteWriter(xmlWriter);
        ((XmlLiteWriter*) (*ppvObject))->AddRef();
        xmlTextWriterStartDocument(xmlWriter, NULL, "utf-8", NULL);
    }
    return (xmlWriter != NULL ? S_OK : E_FAIL);
}

extern "C" HRESULT STDMETHODCALLTYPE CreateMemoryXmlWriter(
    /* [in] */ REFIID riid, /* [in] */ IUnknown* output, /* [out] */ void **ppvObject, /* [in][optional] */ IMalloc *pMalloc)
{
    auto stream = dynamic_cast<XmlLiteWriterOutputStream *>(output);
    if (!stream) { return E_INVALIDARG; }
    xmlTextWriterPtr xmlWriter = xmlNewTextWriterMemory(stream->GetXmlBuffer(), 0);
    if (xmlWriter != NULL)
    {
        *ppvObject = new XmlLiteWriter(xmlWriter, output);
        ((XmlLiteWriter*) (*ppvObject))->AddRef();
        xmlTextWriterStartDocument(xmlWriter, NULL, "utf-8", NULL);
    }
    return (xmlWriter != NULL ? S_OK : E_FAIL);
}

IStream * ComProxyXmlLiteWriter::CreateMemoryStream()
{
    auto buffer = xmlBufferCreate();
    return buffer ? new XmlLiteWriterOutputStream(buffer) : nullptr;
}

extern "C" HRESULT STDMETHODCALLTYPE CreateXmlWriterOutputWithEncodingName (
    /* [in] */ IUnknown *pOutputStream,
    /* [in][optional] */ IMalloc *pMalloc,
    /* [in] */ LPCWSTR pwszEncodingName,
    /* [out] */ IXmlWriterOutput **ppOutput)
{
    if (!ppOutput || !pOutputStream) { return E_POINTER; }
    pOutputStream->AddRef();
    *ppOutput = pOutputStream;
    return S_OK;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriterOutputStream::QueryInterface(REFIID riid, /* [out] */ void **ppvObject)
{
    if (!ppvObject) { return E_POINTER; }
    *ppvObject = static_cast<IStream *>(this);
    AddRef();
    return S_OK;
}

ULONG STDMETHODCALLTYPE XmlLiteWriterOutputStream::AddRef(void)
{
    return ++refCount_;
}

ULONG STDMETHODCALLTYPE XmlLiteWriterOutputStream::Release(void)
{
    auto const result = --refCount_;
    assert(result >= 0);
    if (result == 0) { delete this; }
    return result;
}

HRESULT XmlLiteWriterOutputStream::RefreshContent()
{
    // libxml appends UTF-8 on flush. IStream positions refer to the decoded UTF-16 bytes.
    auto const length = xmlBufferLength(buf_);
    if (length < 0) { return E_FAIL; }
    auto const size = static_cast<std::size_t>(length);
    if (size == utf8Size_) { return S_OK; }
    try
    {
        auto decoded = opensf::utf16::from_utf8({reinterpret_cast<char const *>(xmlBufferContent(buf_)), size});
        if (!decoded) { return E_FAIL; }
        content_ = std::move(*decoded);
        utf8Size_ = size;
        return S_OK;
    }
    catch (std::bad_alloc const &)
    {
        return E_OUTOFMEMORY;
    }
}

HRESULT STDMETHODCALLTYPE XmlLiteWriterOutputStream::Read(
    /* [out][byte_count(cb)][bytes_written(*pcbRead)] */ void *pv,
    ULONG cb,
    /* [out][optional] */ ULONG *pcbRead)
{
    if (pcbRead) { *pcbRead = 0; }
    if (cb == 0) { return S_OK; }
    if (!pv) { return E_POINTER; }
    auto const hr = RefreshContent();
    if (hr != S_OK) { return hr; }
    if (pos_ >= ByteSize()) { return S_FALSE; }

    auto const bytes = std::min<std::size_t>(cb, ByteSize() - pos_);
    std::memcpy(pv, reinterpret_cast<std::byte const *>(content_.data()) + pos_, bytes);
    pos_ += bytes;
    if (pcbRead) { *pcbRead = static_cast<ULONG>(bytes); }
    return bytes == cb ? S_OK : S_FALSE;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriterOutputStream::Write(
    /* [in][byte_count(cb)] */ const void *pv,
    ULONG cb,
    /* [out][optional] */ ULONG *pcbWritten)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriterOutputStream::Seek(
    LARGE_INTEGER dlibMove,
    DWORD dwOrigin,
    /* [out][optional] */ ULARGE_INTEGER *plibNewPosition)
{
    if (dwOrigin != STREAM_SEEK_SET) { return E_NOTIMPL; }
    auto const hr = RefreshContent();
    if (hr != S_OK) { return hr; }
    if (dlibMove.QuadPart < 0 || std::cmp_greater(dlibMove.QuadPart, ByteSize())) { return E_INVALIDARG; }

    pos_ = static_cast<std::size_t>(dlibMove.QuadPart);
    if (plibNewPosition) { plibNewPosition->QuadPart = pos_; }
    return S_OK;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriterOutputStream::Stat(
    /* [out] */ STATSTG *pstatstg,
    DWORD grfStatFlag)
{
    if (!pstatstg) { return E_POINTER; }
    auto const hr = RefreshContent();
    if (hr != S_OK) { return hr; }
    *pstatstg = {};
    pstatstg->cbSize.QuadPart = ByteSize();
    return S_OK;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriterOutputStream::SetSize(
    ULARGE_INTEGER libNewSize)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriterOutputStream::CopyTo(
    IStream *pstm,
    ULARGE_INTEGER cb,
    /* [out][optional] */ ULARGE_INTEGER *pcbRead,
    /* [out][optional] */ ULARGE_INTEGER *pcbWritten)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriterOutputStream::Commit(
    DWORD grfCommitFlags)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriterOutputStream::Revert(void)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriterOutputStream::LockRegion(
    ULARGE_INTEGER libOffset,
    ULARGE_INTEGER cb,
    DWORD dwLockType)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriterOutputStream::UnlockRegion(
    ULARGE_INTEGER libOffset,
    ULARGE_INTEGER cb,
    DWORD dwLockType)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriterOutputStream::Clone(
    /* [out][nullable_result] */ IStream **ppstm)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::QueryInterface(REFIID riid, /* [out] */ void **ppvObject)
{
    *ppvObject = nullptr;
    return E_NOINTERFACE;
}

ULONG STDMETHODCALLTYPE XmlLiteWriter::AddRef(void)
{
    return ++refCount_;
}

ULONG STDMETHODCALLTYPE XmlLiteWriter::Release(void)
{
    auto const result = --refCount_;
    assert(result >= 0);

    if (result == 0)
    {
        if (writer_ != NULL)
        {
            xmlTextWriterEndDocument(writer_);
            xmlFreeTextWriter(writer_);
            writer_ = NULL;
        }
        delete this;
    }
    return result;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::SetOutput( 
    /* [in][optional] */ IUnknown *pOutput)
{
    // libxml2 does not use IStream - just return success.
    return 0;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::GetProperty( 
    /* [in] */ UINT nProperty,
    /* [out] */ LONG_PTR *ppValue)
{
    // property of XmlWriter - not implemented. 
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::SetProperty( 
    /* [in] */ UINT nProperty,
    /* [in][optional] */ LONG_PTR pValue)
{
    HRESULT result = S_OK;

    switch (nProperty)
    {
        case XmlWriterProperty_ByteOrderMark:
            break;
        case XmlWriterProperty_Indent:
            xmlTextWriterSetIndent(writer_, pValue);
            break;
        default:
            result = E_NOTIMPL;
            break;
    }
    return result;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteAttributes( 
    /* [in] */ IXmlReader *pReader,
    /* [in] */ BOOL fWriteDefaultAttributes)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteAttributeString( 
    /* [in][optional] */ LPCWSTR pwszPrefix,
    /* [in][optional] */ LPCWSTR pwszLocalName,
    /* [in][optional] */ LPCWSTR pwszNamespaceUri,
    /* [in][optional] */ LPCWSTR pwszValue)
{
    std::string pszPrefix = utf16to8(pwszPrefix);
    std::string pszLocalName = utf16to8(pwszLocalName);
    std::string pszNamespaceUri = utf16to8(pwszNamespaceUri);
    std::string pszValue = utf16to8(pwszValue);

    int result;
    result = xmlTextWriterWriteAttributeNS(
                writer_, 
                (const xmlChar *) (pszPrefix.c_str()[0] ? pszPrefix.c_str() : NULL), 
                (const xmlChar *) pszLocalName.c_str(), 
                (const xmlChar *) (pszNamespaceUri.c_str()[0] ? pszNamespaceUri.c_str() : NULL), 
                (const xmlChar *) pszValue.c_str());

    return xmlBytesResultConv(result);
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteCData( 
    /* [in][optional] */ LPCWSTR pwszText)
{
    std::string pszText = utf16to8(pwszText);
    int result = xmlTextWriterWriteCDATA(writer_, (const xmlChar *) pszText.c_str());
    return xmlBytesResultConv(result);
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteCharEntity( 
    /* [in] */ WCHAR wch)
{
    int result = xmlTextWriterWriteBinHex(writer_, (const char*)&wch, 0, sizeof(WCHAR));
    return xmlBytesResultConv(result);
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteChars( 
    /* [in][optional][size_is(cwch)] */ const WCHAR *pwch,
    /* [in] */ UINT cwch)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteComment( 
    /* [in][optional] */ LPCWSTR pwszComment)
{
    std::string pszComment = utf16to8(pwszComment);
    int result = xmlTextWriterWriteComment(writer_, (const xmlChar *) pszComment.c_str()); 
    return xmlBytesResultConv(result);
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteDocType( 
    /* [in][optional] */ LPCWSTR pwszName,
    /* [in][optional] */ LPCWSTR pwszPublicId,
    /* [in][optional] */ LPCWSTR pwszSystemId,
    /* [in][optional] */ LPCWSTR pwszSubset)
{
    std::string pszName = utf16to8(pwszName);
    std::string pszPublicId = utf16to8(pwszPublicId);
    std::string pszSystemId = utf16to8(pwszSystemId);
    std::string pszSubset = utf16to8(pwszSubset);

    int result = xmlTextWriterWriteDTD(
            writer_, 
            (const xmlChar *) pszName.c_str(), 
            (const xmlChar *) pszPublicId.c_str(), 
            (const xmlChar *) pszSystemId.c_str(), 
            (const xmlChar *) pszSubset.c_str());

    return xmlBytesResultConv(result);
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteElementString( 
    /* [in][optional] */ LPCWSTR pwszPrefix,
    /* [in] */ LPCWSTR pwszLocalName,
    /* [in][optional] */ LPCWSTR pwszNamespaceUri,
    /* [in][optional] */ LPCWSTR pwszValue)
{
    std::string pszPrefix = utf16to8(pwszPrefix);
    std::string pszLocalName = utf16to8(pwszLocalName);
    std::string pszNamespaceUri = utf16to8(pwszNamespaceUri);
    std::string pszValue  = utf16to8(pwszValue);

    int result = xmlTextWriterWriteElementNS(
            writer_, 
            (const xmlChar *) (pszPrefix.c_str()[0] ? pszPrefix.c_str() : NULL), 
            (const xmlChar *) pszLocalName.c_str(), 
            (const xmlChar *) (pszNamespaceUri.c_str()[0] ? pszNamespaceUri.c_str() : NULL),
            (const xmlChar *) pszValue.c_str());

    return xmlBytesResultConv(result);
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteEndDocument(void)
{
    int result = xmlTextWriterEndDocument(writer_);
    return xmlBytesResultConv(result);
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteEndElement(void)
{
    int result = xmlTextWriterEndElement(writer_);
    return xmlBytesResultConv(result);
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteEntityRef( 
    /* [in] */ LPCWSTR pwszName)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteFullEndElement( void)
{
    int result = xmlTextWriterFullEndElement(writer_);
    return xmlBytesResultConv(result);
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteName( 
    /* [in] */ LPCWSTR pwszName)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteNmToken( 
    /* [in] */ LPCWSTR pwszNmToken)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteNode( 
    /* [in] */ IXmlReader *pReader,
    /* [in] */ BOOL fWriteDefaultAttributes)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteNodeShallow( 
    /* [in] */ IXmlReader *pReader,
    /* [in] */ BOOL fWriteDefaultAttributes)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteProcessingInstruction( 
    /* [in] */ LPCWSTR pwszName,
    /* [in][optional] */ LPCWSTR pwszText)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteQualifiedName( 
    /* [in] */ LPCWSTR pwszLocalName,
    /* [in][optional] */ LPCWSTR pwszNamespaceUri)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteRaw( 
    /* [in][optional] */ LPCWSTR pwszData)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteRawChars( 
    /* [in][optional][size_is(cwch)] */ const WCHAR *pwch,
    /* [in] */ UINT cwch)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteStartDocument( 
    /* [in] */ XmlStandalone standalone)
{
    int result = xmlTextWriterStartDocument(writer_, NULL, NULL, NULL);
    return xmlBytesResultConv(result);
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteStartElement( 
    /* [in][optional] */ LPCWSTR pwszPrefix,
    /* [in] */ LPCWSTR pwszLocalName,
    /* [in][optional] */ LPCWSTR pwszNamespaceUri)
{
    std::string pszPrefix = utf16to8(pwszPrefix);
    std::string pszLocalName = utf16to8(pwszLocalName);
    std::string pszNamespaceUri = utf16to8(pwszNamespaceUri);
    int result = xmlTextWriterStartElementNS(writer_, 
            (const xmlChar *) (pszPrefix.c_str()[0] ? pszPrefix.c_str() : NULL),
            (const xmlChar *) pszLocalName.c_str(),
            (const xmlChar *) (pszNamespaceUri.c_str()[0] ? pszNamespaceUri.c_str() : NULL));
    return xmlBytesResultConv(result);
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteString( 
    /* [in][optional] */ LPCWSTR pwszText)
{
    std::string pszText = utf16to8(pwszText);
    int result = xmlTextWriterWriteString(writer_, (const xmlChar *) pszText.c_str());
    return xmlBytesResultConv(result);
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteSurrogateCharEntity( 
    /* [in] */ WCHAR wchLow,
    /* [in] */ WCHAR wchHigh)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::WriteWhitespace( 
    /* [in][optional] */ LPCWSTR pwszWhitespace)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE XmlLiteWriter::Flush(void)
{
    int result = xmlTextWriterFlush(writer_);
    return (result != -1 ? S_OK : E_FAIL);
}
