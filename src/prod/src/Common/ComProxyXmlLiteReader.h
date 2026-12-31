// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <memory>
#include <string>
#include "Common/XmlImports.h"
#include "Common/ErrorCode.h"
#include "Common/macro.h"
#include "Common/TextTraceComponent.h"
#include "Common/TraceTaskCodes.h"

namespace Common
{
    class ComProxyXmlLiteReader;
    typedef std::unique_ptr<ComProxyXmlLiteReader> ComProxyXmlLiteReaderUPtr;

    // wraps methods of XmlLite IXmlReader
    class ComProxyXmlLiteReader :
        TextTraceComponent<TraceTaskCodes::Common>
    {
        DENY_COPY(ComProxyXmlLiteReader)

    public:
        ComProxyXmlLiteReader(ComPointer<IXmlReader> reader);
        ~ComProxyXmlLiteReader();

        static ErrorCode Create(
            /* [in] */ std::wstring const & inputName,
            /* [out] */ ComProxyXmlLiteReaderUPtr & xmlLiteReader);

        static ErrorCode Create(
            /* [in] */ std::wstring const & inputName,
            /* [in] */ IStream *inputStream,
            /* [out] */ ComProxyXmlLiteReaderUPtr & xmlLiteReader);

#if defined(PLATFORM_UNIX)
        static ErrorCode Create(
            /* [in] */ const char *xmlString,
            /* [out] */ ComProxyXmlLiteReaderUPtr & xmlLiteReader);
#endif

        ErrorCode GetAttributeCount(/* [out] */ UINT & attributeCount);
        ErrorCode GetDepth(/* [out] */ UINT & depth);
        ErrorCode GetLineNumber(/* [out] */ UINT & lineNumber);
        ErrorCode GetLinePosition(/* [out] */ UINT & linePosition);
        ErrorCode GetLocalName(/* [out] */ std::wstring & localName);
        ErrorCode GetNamespaceUri(/* [out] */ std::wstring & namespaceUri);
        ErrorCode GetNodeType(/* [out] */ ::XmlNodeType & nodeType);
        ErrorCode GetPrefix(/* [out] */ std::wstring & prefix);
        ErrorCode GetQualifiedName(/* [out] */ std::wstring & qualifiedName);
        ErrorCode GetValue(/* [out] */ std::wstring & value);
        bool IsEmptyElement();
        bool IsEOF();
        ErrorCode MoveToAttributeByName(std::wstring const & attrName, std::wstring const & namespaceUri, /* [out] */ bool & attrFound);
        ErrorCode MoveToElement();
        ErrorCode MoveToFirstAttribute(/* [out] */ bool & success);
        ErrorCode MoveToNextAttribute(/* [out] */ bool & success);
        ErrorCode Read(/* [out] */ ::XmlNodeType & nodeType, /* [out] */ bool & isEOF);

        __declspec (property(get=get_InputName)) std::wstring const & InputName;
        std::wstring const & get_InputName() const { return this->inputName_; }

        __declspec (property(get=get_XmlLiteReader)) ComPointer<IXmlReader> const & XmlLiteReader;
        ComPointer<IXmlReader> const & get_XmlLiteReader() const { return this->reader_; }

    private:
        ErrorCode SetInput(std::wstring const & inputName, ComPointer<IStream> const & stream);
        bool TryGetLineNumber(/* [out] */ UINT & lineNumber);
        bool TryGetLinePosition(/* [out] */ UINT & linePosition);
        ErrorCode ToErrorCode(HRESULT hr, std::wstring const & operationName);
        ErrorCode OnReaderError(HRESULT hr, std::wstring const & operationName);

    private:
        ComPointer<IXmlReader> reader_;
        std::wstring inputName_;
    };
}
