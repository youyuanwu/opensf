/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.dom

    Description:
      KTL in-memory Document Object Model framework definitions - XML info set based

    History:
      richhas          12-Jan-2012         Initial version.

--*/

export module opensf.ktl.dom;
import std;
export import opensf.ktl.uri;
export import opensf.ktl.xml;
export import :path;
export import :output;
export import :nodes;
export import :variant;

//** Concrete local DOM factories and helper class
//
//   The KI*DomNode implementations created by these KDom methods can produce and consume
//   XML text (unicode) streams. These text streams (must) carry the unicode BOM marker
//   (0xFEFF) - which is automatically produced by the KDom stream production methods.
//
//   This package does not maintain an XML namespace dictionary nor does it validate
//   namespace usage. To keep the implementation simple, there is a set (one for now)
//   reserved namespace prefix values. Currently:
//
//          xsi       - used to describe reserved xml attributes for this package.
//
//   The reserved set of attribute names are:
//
//          xsi:type  - used to describe an element type within the KDom type-system.
//                      The current types supported are:
//
//              xsi:type="ktl:LONG"
//              xsi:type="ktl:ULONG"
//              xsi:type="ktl:LONGLONG"
//              xsi:type="ktl:ULONGLONG"
//              xsi:type="ktl:GUID"
//              xsi:type="ktl:STRING"
//              xsi:type="ktl:DATETIME"     (usage == xsd:dateTime)
//              xsi:type="ktl:DURATION"     (usage == xsd:duration)
//              xsi:type="ktl:URI"          (usage == xsd:anyURI)
//
//              NOTE: any element type not explicitly decorated by one of these reserved
//                    attributes will default to a string type.
//
//   The format and conversion rules for these supported types is defined by the KStringView
//   class's To* and From* convertion methods. When producing or consuming an XML stream using
//   KDom methods, the ktlns:type attributes are automatically added and removed.
//
//   NOTE: Throughout the KI*DomNode object model, all element values are carried within KVariant
//         instances.
//
//   When adding a new type to the ktlns type-system, one must take the following steps to make
//   that type fully supported:
//
//      1) Enhance KVariant to support the new type - see KVariant::ToStream()
//      2) Enhance KStringView to support conversion To*() and From*() the new type
//      3) Enhance the DomNode::ParserHookBase::AddAttribute() method and related defintions to
//         detect the new type attribute in an XML stream
//      4) Enhance the DomNode::AttributuesToStream() method to produce the new type attribute
//         into an XML stream
//      5) Enhance ktl.xsd
//
export class KDom
{
public:
    //* Construct an empty DOM that is modifiable
    ktl::StatusCode
    static CreateEmpty(/* [out] */ KIMutableDomNode::SPtr& Result, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Tag);

    //* Construct an modifiable DOM from the contents of a provided input buffer.
    ktl::StatusCode
    static CreateFromBuffer(
        /* [in] */ KBuffer::SPtr Source,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t Tag,
        /* [out] */ KIMutableDomNode::SPtr& Result);

    //* Construct an read-only DOM from the contents of a provided source buffer.
    ktl::StatusCode
    static CreateReadOnlyFromBuffer(
        /* [in] */ KBuffer::SPtr Source,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t Tag,
        /* [out] */ KIDomNode::SPtr& Result);

    //* Clone a source KIDomNode (graph) as a KIMutableDomNode graph
    //
    //      NOTE: All strings in the original (Source) DOM are reused in
    //            the resulting DOM; making the cloned DOMs light weight in terms
    //            of memory usage.
    //
    ktl::StatusCode
    static CloneAs(/* [in] */ const KIDomNode::SPtr& Source, /* [out] */ KIMutableDomNode::SPtr& Result);

    // Convenience overload
    //
    ktl::StatusCode
    static CloneAs(/* [in] */ KIMutableDomNode::SPtr& Source, /* [out] */ KIMutableDomNode::SPtr& Result);


    //* Clone a source KIDomNode (graph) as a (read-only) KIDomNode graph
    //
    //      NOTE: All strings in the original (Source) DOM are reused in
    //            the resulting DOM; making the cloned DOMs light weight in terms
    //            of memory usage.
    //
    ktl::StatusCode
    static CloneAs(/* [in] */ KIDomNode::SPtr& Source, /* [out] */ KIDomNode::SPtr& Result);

    //* Serialize the contents of a provided DOM into a provided output Stream.
    ktl::StatusCode
    static ToStream(/* [in] */ const KIDomNode::SPtr& Source, /* [out] */ KIOutputStream& Result);

    //* Serialize the contents of a provided DOM into a provided output Stream.
    ktl::StatusCode
    static ToStream(/* [in] */ KIMutableDomNode::SPtr& Source, /* [out] */ KIOutputStream& Result);

    //* XML Stream support
    class UnicodeOutputStream :
        public KObject<UnicodeOutputStream>,
        public KShared<UnicodeOutputStream>,
        public KIOutputStream
    {
        friend class KShared<UnicodeOutputStream>;
        friend void ::_delete<UnicodeOutputStream>(UnicodeOutputStream*);

    protected:
        UnicodeOutputStream();
        UnicodeOutputStream(UnicodeOutputStream const&) = delete;
        UnicodeOutputStream& operator=(UnicodeOutputStream const&) = delete;
        virtual ~UnicodeOutputStream();

    public:
        static constexpr bool KIsSharedClassImp = true;
        using SPtr = KSharedPtr<UnicodeOutputStream>;
        using CSPtr = KSharedPtr<UnicodeOutputStream const>;

        virtual KBuffer::SPtr GetBuffer() = 0;
        virtual std::uint32_t GetStreamSize() = 0;
    };

    ktl::StatusCode
    static CreateOutputStream(
        /* [out] */ KSharedPtr<UnicodeOutputStream>& Result,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t Tag,
        /* [in] */ std::uint32_t InitialStreamSize = 1024);


    // ToString
    //
    // Convenience function
    //
    // Serializes the Dom to a KString (UNICODE) with no BOM marker.
    //
    static ktl::StatusCode
    ToString(
         /* [in] */ KIDomNode::SPtr Source,
         /* [in] */ KAllocator& Allocator,
        /* [out] */ KString::SPtr& String);

    // ToString (overload)
    //
    //
    static ktl::StatusCode
    ToString(
         /* [in] */ KIMutableDomNode::SPtr Source,
         /* [in] */ KAllocator& Allocator,
        /* [out] */ KString::SPtr& String);

    // FromString
    //
    // Converts an XML string to a DOM object.
    // The string should not have a BOM.
    //
    static ktl::StatusCode
    FromString(
         /* [in] */ KStringView& Src,
         /* [in] */ KAllocator& Allocator,
        /* [out] */ KIDomNode::SPtr& Dom);

    // FromString
    // overload
    //
    static ktl::StatusCode
    FromString(
         /* [in] */ KStringView& Src,
         /* [in] */ KAllocator& Allocator,
        /* [out] */ KIMutableDomNode::SPtr& Dom);

private:
    KDom() {}           // Static class
};
