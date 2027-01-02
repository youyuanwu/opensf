/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    KDom.cpp

    Description:
      KTL Document Object Model framework implementation for Windows Fabric

    History:
      richhas          12-Jan-2012         Initial version.


    Notes:
    To add new data types, do the following
    [1] Add a new KXmlTypeName* to the "Supported type names" immediately below.
        These will be the xsi:type attributes to be recognized in the XML itself

    [2] Add the required type to KVariant
        -- Ensure there is a "ToString" and "FromString" technique for that type.

    [3] Add the required type to KIOutputStream (opensf.ktl.dom:output)
        -- Add the implemention to the KVariant::ToStream implementation
        -- Add in UnicodeOutputStreamImp for that type

    [4] To support reading back the value, add an addition recognizer
        -- in DomNode::ParserHookBase::AddAttribute (see the other types)
        -- in DomNode::ParserHookBase::AddContent


--*/

module;
#include <cstdint>

module opensf.ktl.dom;
import std;

static constexpr wchar_t UnicodeBom = L'\ufeff';

//** Forward type definitions
class DomNode;
class DomRoot;



//*** Defintions of reserved XML text values
#define KXmlNs L"xsi"
    #define SizeOfKXmlNs 3
#define KXmlTypeName L"type"
    #define SizeOfKXmlTypeName 4

#define KXmlCommonTypeAttr L" " KXmlNs L":" KXmlTypeName L"=\""

#define KtlXmlTypePrefix        L"ktl:"
    #define SizeOfKtlXmlTypePrefix 4

//** Supported type names
#define KXmlTypeNameLONG        L"ktl:LONG"
    #define SizeOfKXmlTypeNameLONG 8

#define KXmlTypeNameULONG       L"ktl:ULONG"
    #define SizeOfKXmlTypeNameULONG 9

#define KXmlTypeNameLONGLONG    L"ktl:LONGLONG"
    #define SizeOfKXmlTypeNameLONGLONG 12

#define KXmlTypeNameULONGLONG   L"ktl:ULONGLONG"
    #define SizeOfKXmlTypeNameULONGLONG 13

#define KXmlTypeNameGUID        L"ktl:GUID"
    #define SizeOfKXmlTypeNameGUID 8

#define KXmlTypeNameSTRING      L"ktl:STRING"
    #define SizeOfKXmlTypeNameSTRING 10

#define KXmlTypeNameURI           L"ktl:URI"
    #define SizeOfKXmlTypeNameURI 7

#define KXmlTypeNameDURATION      L"ktl:DURATION"
    #define SizeOfKXmlTypeNameDURATION 12

#define KXmlTypeNameDATETIME      L"ktl:DATETIME"
    #define SizeOfKXmlTypeNameDATETIME 12

#define KXmlTypeNameBOOLEAN      L"ktl:BOOLEAN"
    #define SizeOfKXmlTypeNameBOOLEAN 11



//** Supported type attribute strings
#define KXmlTypeAttrLONG (KXmlCommonTypeAttr KXmlTypeNameLONG L"\"")
#define KXmlTypeAttrULONG (KXmlCommonTypeAttr KXmlTypeNameULONG L"\"")
#define KXmlTypeAttrLONGLONG (KXmlCommonTypeAttr KXmlTypeNameLONGLONG L"\"")
#define KXmlTypeAttrULONGLONG (KXmlCommonTypeAttr KXmlTypeNameULONGLONG L"\"")
#define KXmlTypeAttrGUID (KXmlCommonTypeAttr KXmlTypeNameGUID L"\"")
#define KXmlTypeAttrSTRING (KXmlCommonTypeAttr KXmlTypeNameSTRING L"\"")

#define KXmlTypeAttrURI      (KXmlCommonTypeAttr KXmlTypeNameURI L"\"")
#define KXmlTypeAttrDURATION (KXmlCommonTypeAttr KXmlTypeNameDURATION L"\"")
#define KXmlTypeAttrDATETIME (KXmlCommonTypeAttr KXmlTypeNameDATETIME L"\"")
#define KXmlTypeAttrBOOLEAN  (KXmlCommonTypeAttr KXmlTypeNameBOOLEAN L"\"")




//*** Unicode in-memory output stream class
class UnicodeOutputStreamImp : public KDom::UnicodeOutputStream
{
    UnicodeOutputStreamImp();
    ~UnicodeOutputStreamImp() override;

public:
    ktl::StatusCode
    static Create(
        /* [out] */ KDom::UnicodeOutputStream::SPtr& Result,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t Tag,
        /* [in] */ std::uint32_t InitialSize);

private:        // KIOutoutStream
    ktl::StatusCode
    Put(/* [in] */ wchar_t Value) override;

    ktl::StatusCode
    Put(/* [in] */ std::int32_t Value) override;

    ktl::StatusCode
    Put(/* [in] */ std::uint32_t Value) override;

    ktl::StatusCode
    Put(/* [in] */ std::int64_t Value) override;

    ktl::StatusCode
    Put(/* [in] */ std::uint64_t Value) override;

    ktl::StatusCode
    Put(/* [in] */ opensf::guid& Value) override;

    ktl::StatusCode
    Put(/* [in][string] */ const wchar_t* Value) override;

    virtual
    ktl::StatusCode
    Put(/* [in] */ KUri::SPtr Value) override;

    ktl::StatusCode
    Put(/* [in] */ KString::SPtr Value) override;

    ktl::StatusCode
    Put(/* [in] */ KDateTime Value) override;

    ktl::StatusCode
    Put(/* [in] */ KDuration Value) override;

    ktl::StatusCode
    Put(/* [in] */ bool Value) override;

    KBuffer::SPtr
    GetBuffer() override;

    std::uint32_t
    GetStreamSize() override;

private:
    UnicodeOutputStreamImp(std::uint32_t InitialSize);

    __inline ktl::StatusCode
    GuaranteeSpace(std::uint32_t WCSizeNeeded);

    __inline void*
    NextBufferAddr();

    __inline ktl::StatusCode
    AppendToBuffer(/* [in][size_is(WCSize)] */ wchar_t const* Source, /* [in] */ std::uint32_t WCSize);

private:
    KBuffer::SPtr       _Buffer;
    std::uint32_t               _NextOffset;
};


//*** DOM API Wrapper class
class DomNodeApi : public KIMutableDomNode, public KWeakRefType<DomNodeApi>
{
    ~DomNodeApi() override;

public:     // KIMutableDomNode and KIDomNode override
    using SPtr = KSharedPtr<DomNodeApi>;

    bool
    IsMutable() override;

    KSharedPtr<KIMutableDomNode>
    ToMutableForm() override;

    QName
    GetName() override;

    KVariant&
    GetValue() override;

    bool
    GetValueKtlType() override;

    ktl::StatusCode
    GetAttribute(/* [in] */ const QName& AttributeName, /* [out] */ KVariant& Value) override;

    ktl::StatusCode
    GetAllAttributeNames(/* [out] */ KArray<QName>& Names) override;

    ktl::StatusCode
    GetChild(/* [in] */ const QName& ChildNodeName, /* [out] */ KIDomNode::SPtr& Child, /* [in] */ std::int32_t Index) override;

    ktl::StatusCode
    GetChildValue(/* [in] */ const QName& ChildNodeName, /* [out] */ KVariant& Value, /* [in] */ std::int32_t Index) override;

    ktl::StatusCode
    GetAllChildren(/* [out] */ KArray<KIDomNode::SPtr>& Children) override;

    ktl::StatusCode
    GetChildren(/* [in] */ const QName& ChildNodeName, /* [out] */ KArray<KIDomNode::SPtr>& Children) override;

    ktl::StatusCode
    Select(
        /* [out] */ KArray<KIDomNode::SPtr>& Results,
        /* [in] */ WherePredicate Where,
        /* [in][optional] */ void* Context ) override;

    ktl::StatusCode
    SetName(/* [in] */ const QName& NodeName) override;

    ktl::StatusCode
    SetValue(/* [in] */ const KVariant& Value) override;

    ktl::StatusCode
    SetValueKtlType(/* [in] */ bool IsKtlType) override;

    ktl::StatusCode
    SetAttribute(/* [in] */ const QName& AttributeName, /* [in] */ const KVariant& Value) override;

    ktl::StatusCode
    DeleteAttribute(/* [in] */ const QName& AttributeName) override;

    ktl::StatusCode
    AddChild(/* [in] */ const QName& ChildNodeName, /* [out] */ KIMutableDomNode::SPtr& UpdatableChildAdded, /* [in] */ std::int32_t Index) override;

    ktl::StatusCode
    DeleteChild(/* [in] */ const QName& ChildNodeName, /* [in] */ std::int32_t Index) override;

    ktl::StatusCode
    DeleteChildren(/* [in] */ QName& ChildNodeName) override;

    ktl::StatusCode
    AppendChild(/* [in] */ const QName& ChildNodeName, /* [out] */ KIMutableDomNode::SPtr& UpdatableChildCreated) override;

    ktl::StatusCode
    SetChildValue(/* [in] */ const QName& ChildNodeName, /* [in] */ KVariant& Value, /* [in] */ std::int32_t Index) override;

    ktl::StatusCode
    AddChildDom(/* [in] */ KIMutableDomNode& DomToAdd, /* [in] */ std::int32_t Index = -1) override;

    ktl::StatusCode
    GetValue(/* [in] */ const KDomPath& Path, /* [out] */ KVariant& Value) override;

    ktl::StatusCode
    GetNode(/* [in] */ const KDomPath& Path, /* [out] */ KIDomNode::SPtr& Value) override;

    ktl::StatusCode
    GetNodes(/* [in] */ const KDomPath& Path, /* [out] */ KArray<KIDomNode::SPtr>& ResultSet) override;

    ktl::StatusCode
    GetCount(/* [in] */ const KDomPath& Path, /* [out] */ std::uint32_t& Count) override;

    ktl::StatusCode
    GetPath(/* [out] */ KString::SPtr& PathToThis) override;

public:
    ktl::StatusCode
    static Create(/* [in] */ DomNode& GraphRoot, /* [in] */ DomNode& BackingNode, /* [out] */ DomNodeApi::SPtr& Result, /* [in] */ KAllocator& Allocator);

    __inline DomNode*
    GetBackingNode()
    {
        return _BackingNode;
    }

    __inline void
    ClearBackingNode()
    {
        _BackingNode = nullptr;
        _Graph = nullptr;
    }

    __inline void
    SetBackingState(DomNode& GraphRoot, DomNode& BackingNode)
    {
        _Graph = &GraphRoot;
        _BackingNode = &BackingNode;
    }

private:
    DomNodeApi(DomNode& GraphRoot, DomNode& BackingNode);

private:
    KSharedPtr<DomNode>     _Graph;              // This is what keeps the underlying DomNode-based graph in memory
    DomNode*                _BackingNode;
    KVariant                _NullValue;
};


//*** DOM graph class definitions

//*** Common NamedDomValue base class for all attribute and graph node types
class NamedDomValue
{
public:
    // Fully Qualaified Name for graph nodes and attributes
    class FQN
    {
    public:
        bool IsEqual(FQN const& To) const
        {
            return *_Namespace == *To._Namespace && *_Name == *To._Name;
        }

        bool IsEqual(KIDomNode::QName const& To) const
        {
            return *_Namespace == (To.Namespace ? To.Namespace : L"") && *_Name == (To.Name ? To.Name : L"");
        }

        ktl::StatusCode
        ToStream(/* [in] */ KIOutputStream& Output);

    public:
        std::shared_ptr<std::wstring const> _Namespace;
        std::shared_ptr<std::wstring const> _Name;
    };

    __inline FQN&
    GetName()
    {
        return _FQN;
    }

    __inline void
    SetName(/* [in] */ FQN& Fqn)
    {
        _FQN = Fqn;
    }

    __inline KVariant&
    GetValue()
    {
        return _Value;
    }

    __inline void
    SetValue(/* [in] */ const KVariant& Value)
    {
        _Value = Value;
    }

    __inline
    NamedDomValue(FQN& Fqn, const KVariant& Value)
        :   _FQN(Fqn),
            _Value(Value)
    {
    }

protected:
    __inline
    NamedDomValue()
    {
    }

private:
    FQN                 _FQN;
    KVariant            _Value;
};


//*** Dom node attribute class
class DomElementAttribute : public KShared<DomElementAttribute>, public NamedDomValue
{
    friend void ::_delete<DomElementAttribute>(DomElementAttribute*);
    DomElementAttribute(DomElementAttribute const&) = delete;
    DomElementAttribute& operator=(DomElementAttribute const&) = delete;
    ~DomElementAttribute();

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<DomElementAttribute>;

    DomElementAttribute(FQN& Fqn, const KVariant& Value);

private:
    friend class DomNode;
    KListEntry      _SiblingListEntry;
};


//*** DOM graph node class
class DomNode : public KObject<DomNode>, public KShared<DomNode>, public NamedDomValue
{
    friend class DomRoot;
    friend class DomNodeApi;
    friend void ::_delete<DomNode>(DomNode*);

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<DomNode>;

protected:
    class ParserHookBase;

    DomNode();
    DomNode(DomNode const&) = delete;
    DomNode& operator=(DomNode const&) = delete;
    virtual ~DomNode();
    DomNode(bool IsMutable);
    DomNode(bool IsMutable, FQN& Fqn, DomNode::SPtr Parent);
    DomNode(DomNode&& From, DomNode& Parent);

    ktl::StatusCode
    static Create(/* [in] */ bool IsMutable, /* [in] */ FQN& Fqn, /* [in] */ DomNode& Parent, /* [out] */ DomNode::SPtr& Result, /* [in] */ KAllocator& Allocator);

    ktl::StatusCode
    CreateFromBuffer(/* [in] */ KBuffer::SPtr& Source, /* [in] */ DomNode::ParserHookBase& ParserHook);

    virtual bool
    IsDomRoot()
    {
        return false;
    }

public:
    ktl::StatusCode
    ToStream(/* [in] */ KIOutputStream& Output);

    ktl::StatusCode
    CloneAs(/* [in] */ bool Mutable, /* [out] */ DomNode::SPtr& Result);

    ktl::StatusCode
    GetApiObject(KIDomNode::SPtr& Result);

    ktl::StatusCode
    GetApiObject(KIMutableDomNode::SPtr& Result);

    typedef KDelegate<ktl::StatusCode(
        bool,        // IsElementOpenNotClose
        DomNode&,       // Subject
        std::uint32_t           // Graph depth
    )> GraphWalker;

    ktl::StatusCode
    WalkGraph(GraphWalker Walker);

public:     // KIDomNode
    __inline bool
    IsMutable()
    {
        return _IsMutable;
    }

    KIDomNode::QName
    GetName();

    KVariant&
    GetValue();

    bool
    GetValueKtlType();

    ktl::StatusCode
    GetAttribute(/* [in] */ const KIDomNode::QName& AttributeName, /* [out] */ KVariant& Value);

    ktl::StatusCode
    GetAllAttributeNames(/* [out] */ KArray<KIDomNode::QName>& Names);

    ktl::StatusCode
    GetChild(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [out] */ KIDomNode::SPtr& Child, /* [in] */ std::int32_t Index);

    ktl::StatusCode
    GetChildValue(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [out] */ KVariant& Value, /* [in] */ std::int32_t Index);

    ktl::StatusCode
    GetAllChildren(/* [out] */ KArray<KIDomNode::SPtr>& Children);

    ktl::StatusCode
    GetChildren(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [out] */ KArray<KIDomNode::SPtr>& Children);

    ktl::StatusCode
    Select(/* [out] */ KArray<KIDomNode::SPtr>& Results, /* [in] */ KIDomNode::WherePredicate Where, /* [in][optional] */ void* Context);

    ktl::StatusCode
    GetValue(/* [in] */ KDomPath& Path, /* [out] */ KVariant& Value);

    ktl::StatusCode
    GetNode(/* [in] */ KDomPath& Path, /* [out] */ KIDomNode::SPtr& Value);

    ktl::StatusCode
    GetNodes(/* [in] */ KDomPath& Path, /* [out] */ KArray<KIDomNode::SPtr>& ResultSet);

    ktl::StatusCode
    GetCount(/* [in] */ KDomPath& Path, /* [out] */ std::uint32_t& Count);

    ktl::StatusCode
    GetPath(/* [out] */ KString::SPtr& PathToThis);

public:
    //      KIMutableDomNode
    ktl::StatusCode
    SetName(/* [in] */ const KIDomNode::QName& NodeName);

    ktl::StatusCode
    SetValue(/* [in] */ const KVariant& Value);

    ktl::StatusCode
    SetValueKtlType(/* [in] */ bool IsKtlType);

    ktl::StatusCode
    SetAttribute(/* [in] */ const KIDomNode::QName& AttributeName, /* [in] */ const KVariant& Value);

    ktl::StatusCode
    DeleteAttribute(/* [in] */ const KIDomNode::QName& AttributeName);

    ktl::StatusCode
    AddChild(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [out] */ KIMutableDomNode::SPtr& UpdatableChildAdded, /* [in] */ std::int32_t Index);

    ktl::StatusCode
    DeleteChild(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [in] */ std::int32_t Index);

    ktl::StatusCode
    DeleteChildren(/* [in] */ KIDomNode::QName& ChildNodeName);

    ktl::StatusCode
    AppendChild(
        /* [in] */ const KIDomNode::QName& ChildNodeName,
        /* [out] */ KIMutableDomNode::SPtr& UpdatableChildCreated);

    ktl::StatusCode
    SetChildValue(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [in] */ KVariant& Value, /* [in] */ std::int32_t Index);

    ktl::StatusCode
    AddChildDom(/* [in] */ DomNode& DomToAdd, /* [in] */ std::int32_t Index);

protected:
    ktl::StatusCode
    FindChild(
        /* [in] */ const KIDomNode::QName& ChildNodeName,
        /* [out] */ DomNode::SPtr& Child,
        /* [in] */ std::int32_t Index);

    ktl::StatusCode
    FindChildCount(
         /* [in] */ KIDomNode::QName& ChildNodeName,
        /* [out] */ std::uint32_t& Count);

    ktl::StatusCode
    FindIndexOfChild(
         /* [in] */ DomNode::SPtr Target,
        /* [out] */ std::uint32_t& Index
        );

    ktl::StatusCode
    AddChild(/* [in] */ DomNode& NewChild, /* [in] */ std::int32_t AtOrBefore);

    ktl::StatusCode
    RemoveChild(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [in] */ std::int32_t At = -1);

    DomElementAttribute::SPtr
    FindAttribute(/* [in] */ const KIDomNode::QName& AttributeName);

    virtual ktl::StatusCode
    GetOrCreateQName(/* [in] */ const KIDomNode::QName& QName, /* [out] */ FQN& Fqn);

    ktl::StatusCode
    AddAttribute(DomElementAttribute::SPtr NewAttr);

    ktl::StatusCode
    InternalSetAttribute(/* [in] */ const KIDomNode::QName& AttributeName, /* [in] */ const KVariant& Value);

    ktl::StatusCode
    RemoveAttribute(/* [in] */ const KIDomNode::QName& QName);

    ktl::StatusCode
    AttributuesToStream(/* [in] */ KIOutputStream& Output);

    ktl::StatusCode
    GetApiObject(DomNodeApi::SPtr& Result);

    ktl::StatusCode
    CommonAddChild(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [out] */ KIMutableDomNode::SPtr& UpdatableChildAdded, /* [in] */ std::int32_t Index = -1);

private:
    bool const                   _IsMutable;
    DomNode*                        _Parent;
    std::vector<DomNode::SPtr>      _Children;
    KNodeList<DomElementAttribute>  _Attributes;
    KWeakRef<DomNodeApi>::SPtr      _ApiObj;
    bool _IsValueDefaulted;

protected:
    __inline DomNode::SPtr
    GetParent()
    {
        return _Parent;
    }

    __inline DomRoot&
    GetRoot()
    {
        DomNode*       currentLevel = this;
        while (currentLevel->_Parent != nullptr)
        {
            currentLevel = currentLevel->_Parent;
        }

        return *((DomRoot*)currentLevel);
    }
};


//*** Graph root node class
class DomRoot : public DomNode
{
    ~DomRoot() override;

public:
    using SPtr = KSharedPtr<DomRoot>;

    ktl::StatusCode
    static Create(/* [in] */ bool IsMutable, /* [out] */ DomRoot::SPtr& Result, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Tag);

    ktl::StatusCode
    CreateFromBuffer(/* [in] */ KBuffer::SPtr& Source);

    ktl::StatusCode
    GetOrCreateQName(
        /* [in] */ wchar_t* Namespace,
        /* [in] */ std::uint32_t NamespaceSize,
        /* [in] */ wchar_t* Name,
        /* [in] */ std::uint32_t NameSize,
        /* [out] */ NamedDomValue::FQN& Fqn);

    ktl::StatusCode
    GetOrCreateQName(/* [in] */ const KIDomNode::QName& QName, /* [out] */ NamedDomValue::FQN& Fqn) override;

    bool
    IsDomRoot() override
    {
        return true;
    }

    __inline std::mutex& GetGraphLock() { return _GraphLock; }

private:
    DomRoot(bool IsMutable);

    ktl::StatusCode
    GetOrCreateQName(
        /* [in] */ std::wstring_view NamespaceKey,
        /* [in] */ std::wstring_view NameKey,
        /* [out] */ NamedDomValue::FQN& Fqn);

private:
    std::shared_ptr<std::wstring const> Intern(std::wstring_view text);
    std::unordered_map<std::wstring_view, std::shared_ptr<std::wstring const>> _DomStrings;
    std::mutex                                           _GraphLock;
};


//*** KXmlParser extension class - generates KDom* components as parsing progresses
class DomNode::ParserHookBase : public KXmlParser::IHook
{
    ParserHookBase(ParserHookBase const&) = delete;
    ParserHookBase& operator=(ParserHookBase const&) = delete;

public:
    typedef KDelegate<DomNode::SPtr(
        DomRoot&,              // Root
        DomNode*,              // Parent
        NamedDomValue::FQN&,    // FQN
        KAllocator&             // Allocator
    )> ElementFactory;

    ParserHookBase(KAllocator& Allocator, DomRoot& Root, ElementFactory Factory);
    ~ParserHookBase();

private:
    KAllocator&             _Allocator;
    DomRoot&                _DomRoot;
    DomNode::SPtr           _CurrentNode;
    KVariant::KVariantType  _CurrentNodeType;
    bool _CurrentNodeTypeDefaulted;
    ElementFactory          _ElementFactory;

private:    // IHook implementation
    ktl::StatusCode
    OpenElement(
        /* [in][size_is(ElementNsLength)] */ wchar_t* ElementNs,
        /* [in] */ std::uint32_t  ElementNsLength,
        /* [in][size_is(ElementNameLength)] */ wchar_t* ElementName,
        /* [in] */ std::uint32_t  ElementNameLength,
        /* [in][string] */ const wchar_t* StartElementSection);

    ktl::StatusCode
    AddAttribute(
        /* [in] */ bool HeaderAttributes,    // Set to true if these are the <?xml header attributes
        /* [in][size_is(AttributeNsLength)] */ wchar_t* AttributeNs,
        /* [in] */ std::uint32_t  AttributeNsLength,
        /* [in][size_is(AttributeNameLength)] */ wchar_t* AttributeName,
        /* [in] */ std::uint32_t  AttributeNameLength,
        /* [in][size_is(ValueLength)] */ wchar_t* Value,
        /* [in] */ std::uint32_t  ValueLength);

    ktl::StatusCode
    CloseAllAttributes();

    ktl::StatusCode AddContent(
        /* [in] */ std::uint32_t  ContentIndex,
        /* [in] */ std::uint32_t  ContentType,
        /* [in][size_is(ContentLength)] */ wchar_t* ContentText,
        /* [in] */ std::uint32_t  ContentLength);

    ktl::StatusCode
    CloseElement(/* [in] */ std::uint32_t ElementSectionLength);

    ktl::StatusCode
    Done(/* [in] */ bool Error);

    bool
    ElementWhitespacePreserved();
};




//*** NamedDomValue::FQN implementation

//* Serialize an FQN instance to an KIOutputStream (as text)
ktl::StatusCode
NamedDomValue::FQN::ToStream(/* [in] */ KIOutputStream& Output)
{
    ktl::StatusCode        status;

    if (_Namespace && !_Namespace->empty())
    {
        status = Output.Put(_Namespace->c_str());
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        status = Output.Put(L':');
        if (!ktl::status::succeeded(status))
        {
            return status;
        }
    }

    return Output.Put(_Name->c_str());
}


//*** DomElementAttribute implementation
DomElementAttribute::DomElementAttribute(FQN& Fqn, const KVariant& Value)
    :   NamedDomValue(Fqn, Value)
{
}

DomElementAttribute::~DomElementAttribute()
{
}


//*** DomRoot implementation
DomRoot::DomRoot(bool IsMutable)
    :   DomNode(IsMutable)
{
}

DomRoot::~DomRoot()
{
}

std::shared_ptr<std::wstring const> DomRoot::Intern(std::wstring_view text)
{
    auto found = _DomStrings.find(text);
    if (found != _DomStrings.end()) { return found->second; }

    // The key borrows from the immutable value, never from the parser's input.
    auto value = std::make_shared<std::wstring const>(text);
    _DomStrings.emplace(*value, value);
    return value;
}

ktl::StatusCode
DomRoot::GetOrCreateQName(
    /* [in] */ std::wstring_view NamespaceKey,
    /* [in] */ std::wstring_view NameKey,
    /* [out] */ NamedDomValue::FQN& Fqn)
{
    if (NamespaceKey.size() > UINT16_MAX || NameKey.size() > UINT16_MAX) { return ktl::status::invalid_parameter; }
    try
    {
        Fqn = {Intern(NamespaceKey), Intern(NameKey)};
        return ktl::status::success;
    }
    catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
}

ktl::StatusCode
DomRoot::GetOrCreateQName(
    /* [in] */ wchar_t* Namespace,
    /* [in] */ std::uint32_t NamespaceSize,
    /* [in] */ wchar_t* Name,
    /* [in] */ std::uint32_t NameSize,
    /* [out] */ NamedDomValue::FQN& Fqn)
{
    return GetOrCreateQName(Namespace ? std::wstring_view(Namespace, NamespaceSize) : std::wstring_view{},
                            std::wstring_view(Name, NameSize), Fqn);
}

ktl::StatusCode
DomRoot::GetOrCreateQName(
    /* [in] */ const KIDomNode::QName& QName,
    /* [out] */ FQN& Fqn)
{
    return GetOrCreateQName(QName.Namespace ? QName.Namespace : L"", QName.Name ? QName.Name : L"", Fqn);
}

ktl::StatusCode
DomRoot::Create(/* [in] */ bool IsMutable, /* [out] */ DomRoot::SPtr& Result, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Tag)
{
    Result = new (Tag, Allocator) DomRoot(IsMutable);
    if (Result == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode        status = Result->Status();
    if (!ktl::status::succeeded(status))
    {
        Result = nullptr;
    }

    return (status);
}

ktl::StatusCode
DomRoot::CreateFromBuffer(/* [in] */ KBuffer::SPtr& Source)
{
    struct Local
    {
        DomNode::SPtr
        static ElementFactory(DomRoot& Root, DomNode* Parent, NamedDomValue::FQN& Fqn, KAllocator& Allocator)
        {
            if (Parent == nullptr)
            {
                // ctoring root node - just re-cast the root
                Root.NamedDomValue::SetName(Fqn);
                return &Root;
            }

            ktl::StatusCode                status = ktl::status::success;
            DomNode::SPtr           result;

            status = DomNode::Create(Root.IsMutable(), Fqn, *Parent, result, Allocator);
            if (!ktl::status::succeeded(status))
            {
                result = nullptr;
            }

            return result.RawPtr();
        }
    };

    ParserHookBase  parserHook(GetThisAllocator(), *this, Local::ElementFactory);

    return DomNode::CreateFromBuffer(Source, parserHook);
}



//*** DomNode class implementation
DomNode::DomNode()
    :    NamedDomValue(),
        _IsMutable(false),
        _Parent(nullptr),
        _IsValueDefaulted(false)
{
    ktl::Invariant(false, "false");      // Never called
}

DomNode::DomNode(bool IsMutable)
    :   NamedDomValue(),
        _IsMutable(IsMutable),
        _Parent(nullptr),
        _IsValueDefaulted(false)
{
}

DomNode::DomNode(bool IsMutable, FQN& Fqn, DomNode::SPtr Parent)
    :   NamedDomValue(Fqn, KVariant()),
        _IsMutable(IsMutable),
        _Parent(Parent.RawPtr()),
        _IsValueDefaulted(false)
{
}

DomNode::DomNode(DomNode&& From, DomNode& Parent)
    :   NamedDomValue(From.NamedDomValue::GetName(), From.NamedDomValue::GetValue()),
        _Children(std::move(From._Children)),
        _Attributes(std::move(From._Attributes)),
        _Parent(&Parent),
        _IsMutable(From._IsMutable),
        _IsValueDefaulted(From._IsValueDefaulted),
        _ApiObj(nullptr)
{
    // If there is an existing API obj for From, steal it and fix up the actual ApiObj to ref
    // "this"
    if (From._ApiObj != nullptr)
    {
        KWeakRef<DomNodeApi>::SPtr  apiObjWRef = std::move(From._ApiObj);
        DomNodeApi::SPtr            api = apiObjWRef->TryGetTarget();
        if (api != nullptr)
        {
            _ApiObj = std::move(apiObjWRef);
            api->SetBackingState(Parent.GetRoot(), *this);
        }
    }

    for (std::uint32_t ix = 0; ix < _Children.size(); ix++)
    {
        // Override const to update existing children's parent
        #pragma warning(disable:4213)   // C4213: nonstandard extension used : cast on l-value
        _Children[ix]->_Parent = this;
    }
}

DomNode::~DomNode()
{
    while (_Attributes.Count() > 0)
    {
        _Attributes.RemoveHead()->Release();    // #1: Reverses #1 in AddAttribute()
    }

    DomNodeApi::SPtr  apiObj;
    if (_ApiObj != nullptr)
    {
        apiObj = _ApiObj->TryGetTarget();
    }

    if (apiObj != nullptr)
    {
        apiObj->ClearBackingNode();
    }
}

ktl::StatusCode
DomNode::Create(/* [in] */ bool IsMutable, /* [in] */ FQN& Fqn, /* [in] */ DomNode& Parent, /* [out] */ DomNode::SPtr& Result, /* [in] */ KAllocator& Allocator)
{
    Result = new (KTL_TAG_DOM, Allocator) DomNode(IsMutable, Fqn, &Parent);
    if (Result == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode        status = Result->Status();
    if (!ktl::status::succeeded(status))
    {
        Result = nullptr;
    }

    return status;
}

//* Deserialize a read-only DOM graph node from the contents of a supplied source KBuffer
ktl::StatusCode
DomNode::CreateFromBuffer(/* [in] */ KBuffer::SPtr& Source, /* [in] */ DomNode::ParserHookBase& ParserHook)
{
     if (Source->QuerySize() < sizeof(wchar_t))
     {
         return ktl::status::buffer_too_small;
     }

     if (*static_cast<const wchar_t*>(Source->GetBuffer()) != UnicodeBom)
     {
         // Not flagged as a UNICODE stream
         return ktl::status::object_type_mismatch;
     }

     KXmlParser::SPtr       parser;
     ktl::StatusCode               status = KXmlParser::Create(parser, GetThisAllocator(), KTL_TAG_DOM);
     if (!ktl::status::succeeded(status))
     {
         return status;
     }

     return parser->Parse(((wchar_t*)(Source->GetBuffer())) + 1, Source->QuerySize() - sizeof(wchar_t), ParserHook);
}

//* Depth first graph enumerator
ktl::StatusCode
DomNode::WalkGraph(GraphWalker Walker)
{
    // Stack imp - avoids recursive call-stack usage
    class StackFrame
    {
    public:
        DomNode&        _Node;
        std::uint32_t           _ChildIx;
        bool _IsDomRootNode;

    public:
        StackFrame(DomNode& Node)
            :   _Node(Node),
                _ChildIx(0),
                _IsDomRootNode(Node.IsDomRoot())
        {
        }

    private:
        StackFrame(StackFrame const&) = delete;
        StackFrame& operator=(StackFrame const&) = delete;
    };

    constexpr auto size = sizeof(StackFrame) * KXmlParser::MaxNestedElements;
    static_assert(size <= UINT32_MAX);
    KUniquePtr<std::byte> storage(new (KTL_TAG_DOM, GetThisAllocator()) std::byte[size]);
    auto* const stack = reinterpret_cast<StackFrame*>(storage.get());

    if (stack == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    StackFrame*         csf = stack + (KXmlParser::MaxNestedElements - 1);  // current stack frame pointer
    std::uint32_t               stackDepth = 0;                                     // Used for indentation generation
    ktl::StatusCode            status;

    new(csf) StackFrame(*this);         // Init TOS with this DomNode

    ProcessCurrentNode:
    {
        status = Walker(true, csf->_Node, stackDepth);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        bool hasChildren = csf->_Node._Children.size() > 0;
        bool hasValue = csf->_Node.NamedDomValue::GetValue().Type() != KVariant::KVariantType::Type_EMPTY;

        if (!hasChildren && hasValue)
        {
            goto NodeComplete;
        }

        StackFrame*       tempCsf;
        if (hasChildren)
        {
            // Walk children - depth-first
            csf->_ChildIx = 0;
            while (csf->_ChildIx < csf->_Node._Children.size())
            {
                // Create new stack frame for next child
                tempCsf = csf;
                csf--;
                stackDepth++;

                ktl::DebugAssert([&] { return csf > stack; });
                if (csf == stack)
                {
                    return K_STATUS_XML_PARSER_LIMIT;           // Stack overflow
                }

                new(csf) StackFrame(*(tempCsf->_Node._Children[tempCsf->_ChildIx].RawPtr()));
                goto ProcessCurrentNode;

    ContinueWithCurrentNode:
                csf->_ChildIx++;
            }
        }

    NodeComplete:
        status = Walker(false, csf->_Node, stackDepth);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        csf++;
        if (csf != (stack + (KXmlParser::MaxNestedElements)))
        {
            ktl::DebugAssert([&] { return stackDepth > 0; });
            stackDepth--;
            goto ContinueWithCurrentNode;
        }
    }

    return ktl::status::success;
}


//* Serialize a DOM graph node into a supplied KIOutputStream - does not recurse on the
//  call stack - kernel friendly
//
ktl::StatusCode
DomNode::ToStream(/* [in] */ KIOutputStream& Output)
{
    // Local helper methods
    struct Local
    {
        KIOutputStream*     _Output;

        ktl::StatusCode
        OutputTabs(std::uint32_t Count)
        {
            ktl::StatusCode        status = ktl::status::success;
            for (std::uint32_t ix = 0; ix < Count; ix++)
            {
                status = _Output->Put(L"   ");
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }
            }

            return ktl::status::success;
        }

        ktl::StatusCode
        OutputElementClosure(NamedDomValue::FQN& Name)
        {
            ktl::StatusCode status = _Output->Put(L"</");
            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            status = Name.ToStream(*_Output);
            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            return _Output->Put(L'>');
        }


        ktl::StatusCode
        Walker(bool IsOpenElement, DomNode& Node, std::uint32_t GraphDepth)
        {
            ktl::StatusCode        status = ktl::status::success;
            bool hasChildren = Node._Children.size() > 0;
            bool hasValue = Node.NamedDomValue::GetValue().Type() != KVariant::KVariantType::Type_EMPTY;

            if (IsOpenElement)
            {
                // Put out element indentation and start-of-element for TOS
                status = OutputTabs(GraphDepth);
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                status = _Output->Put(L'<');
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                status = Node.NamedDomValue::GetName().ToStream(*_Output);
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                status = Node.AttributuesToStream(*_Output);
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                status = _Output->Put(L'>');
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                if (hasValue)
                {
                    status = Node.NamedDomValue::GetValue().ToStream(*_Output);
                    if (!ktl::status::succeeded(status))
                    {
                        return status;
                    }
                }

                if (hasChildren)
                {
                    return _Output->Put(L'\n');
                }
            }
            else
            {
                // Close of element
                if (hasChildren)
                {
                    status = OutputTabs(GraphDepth);
                    if (!ktl::status::succeeded(status))
                    {
                        return status;
                    }
                }

                status = OutputElementClosure(Node.NamedDomValue::GetName());
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                return _Output->Put(L'\n');
            }

            return ktl::status::success;
        }
    }                       local;

    local._Output = &Output;
    return WalkGraph(GraphWalker(&local, &Local::Walker));
}

//* Clone this graph branch as a Mutable or non-Mutable copy
ktl::StatusCode
DomNode::CloneAs(/* [in] */ bool Mutable, /* [out] */ DomNode::SPtr& Result)
{
    // Local helper methods
    class Local
    {
    private:
        Local(Local const&) = delete;
        Local& operator=(Local const&) = delete;

    public:
        KAllocator&         _Allocator;
        bool _IsMutable;
        DomRoot::SPtr       _Root;
        DomNode::SPtr       _Parent;
        DomNode::SPtr       _LastNode;
        std::uint32_t               _GraphDepth;

        Local(bool IsMutable, KAllocator& Allocator)
            :   _Allocator(Allocator),
                _GraphDepth(0),
                _IsMutable(IsMutable)
        {
        }

        ktl::StatusCode
        Walker(bool IsOpenElement, DomNode& Node, std::uint32_t GraphDepth)
        {
            // NOTE: Generally the strings in Node are reused (i.e. no copies) for the clone
            ktl::StatusCode        status = ktl::status::success;

            if (IsOpenElement)
            {
                DomNode::SPtr       newNode;

                if (_Root == nullptr)
                {
                    // creating the root
                    status = DomRoot::Create(_IsMutable, _Root, _Allocator, KTL_TAG_DOM);
                    if (!ktl::status::succeeded(status))
                    {
                        return status;
                    }

                    newNode = _Root.RawPtr();
                    _Parent = newNode;
                    _GraphDepth = GraphDepth;

                    // Copy name
                    newNode->NamedDomValue::SetName(Node.NamedDomValue::GetName());
                }
                else
                {
                    // push/pop parent logic
                    if (GraphDepth > _GraphDepth)
                    {
                        // Going down the graph - save last current as parent
                        ktl::DebugAssert([&] { return (_GraphDepth + 1) == GraphDepth; });
                        _Parent = _LastNode;
                        _GraphDepth = GraphDepth;
                    }
                    else if (GraphDepth < _GraphDepth)
                    {
                        // Going up the graph - compute what the parent was at depth GraphDepth
                        while (GraphDepth < _GraphDepth)
                        {
                            _Parent = _Parent->_Parent;
                            _GraphDepth--;
                        }
                    }

                    newNode = new (KTL_TAG_DOM, _Allocator) DomNode(_IsMutable, Node.NamedDomValue::GetName(), _Parent);
                    if (newNode == nullptr)
                    {
                        return ktl::status::insufficient_resources;
                    }
                }
                ktl::DebugAssert([&] { return _GraphDepth == GraphDepth; });

                // Copy any value
                newNode->_IsValueDefaulted = Node._IsValueDefaulted;
                newNode->NamedDomValue::SetValue(Node.GetValue());
                status = newNode->NamedDomValue::GetValue().Status();
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                // Copy any attributes
                DomElementAttribute*    currAttr = Node._Attributes.PeekHead();
                while (currAttr != nullptr)
                {
                    DomElementAttribute::SPtr   newAttr;

                    newAttr = new (KTL_TAG_DOM, _Allocator) DomElementAttribute(currAttr->GetName(), currAttr->GetValue());
                    if (newAttr == nullptr)
                    {
                        return ktl::status::insufficient_resources;
                    }

                    status = newNode->AddAttribute(newAttr);
                    if (!ktl::status::succeeded(status))
                    {
                        return status;
                    }

                    currAttr = Node._Attributes.Successor(currAttr);
                }

                if (newNode->_Parent != nullptr)
                {
                    status = newNode->_Parent->AddChild(*newNode, -1);
                    if (!ktl::status::succeeded(status))
                    {
                        return status;
                    }
                }

                _LastNode = std::move(newNode);
            }

            return ktl::status::success;
        }
    };

    Local               local(Mutable, GetThisAllocator());
    ktl::StatusCode            status = WalkGraph(GraphWalker(&local, &Local::Walker));

    if (!ktl::status::succeeded(status))
    {
        Result = nullptr;
        return status;
    }

    Result = local._Root.RawPtr();
    return ktl::status::success;
}

//* Serialize a DOM graph node's attributes into a supplied KIOutputStream
ktl::StatusCode
DomNode::AttributuesToStream(/* [in] */ KIOutputStream& Output)
{
    ktl::StatusCode                status = ktl::status::success;
    DomElementAttribute*    currentAttr = _Attributes.PeekHead();
    while (currentAttr != nullptr)
    {
        status = Output.Put(L' ');
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        status = currentAttr->GetName().ToStream(Output);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        status = Output.Put(L"=\"");
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        KVariant&       attr = currentAttr->GetValue();
        ktl::StatusCode        status1 = Output.Put((wchar_t*)attr);
        if (!ktl::status::succeeded(status1))
        {
            return status1;
        }

        status1 = Output.Put(L'"');
        if (!ktl::status::succeeded(status1))
        {
            return status1;
        }

        currentAttr = _Attributes.Successor(currentAttr);
    }

    // Generate a reserved (ktlns) type attributes for any well-known KVariant types
    if (!_IsValueDefaulted)
    {
        switch (NamedDomValue::GetValue().Type())
        {
            case KVariant::Type_LONG:
                return Output.Put(KXmlTypeAttrLONG);

            case KVariant::Type_ULONG:
                return Output.Put(KXmlTypeAttrULONG);

            case KVariant::Type_LONGLONG:
                return Output.Put(KXmlTypeAttrLONGLONG);

            case KVariant::Type_ULONGLONG:
                return Output.Put(KXmlTypeAttrULONGLONG);

            case KVariant::Type_GUID:
                return Output.Put(KXmlTypeAttrGUID);

            case KVariant::Type_KString_SPtr:
                return Output.Put(KXmlTypeAttrSTRING);

            case KVariant::Type_KUri_SPtr:
                return Output.Put(KXmlTypeAttrURI);

            case KVariant::Type_KDateTime:
                return Output.Put(KXmlTypeAttrDATETIME);

            case KVariant::Type_KDuration:
                return Output.Put(KXmlTypeAttrDURATION);

            case KVariant::Type_BOOLEAN:
                return Output.Put(KXmlTypeAttrBOOLEAN);

            default:
                break;
        }
    }

    return ktl::status::success;
}

KIDomNode::QName
DomNode::GetName()
{
    return KIDomNode::QName(NamedDomValue::GetName()._Namespace->c_str(), NamedDomValue::GetName()._Name->c_str());
}

KVariant&
DomNode::GetValue()
{
    return NamedDomValue::GetValue();
}

bool
DomNode::GetValueKtlType()
{
    return !_IsValueDefaulted;
}

ktl::StatusCode
DomNode::GetAttribute(/* [in] */ const KIDomNode::QName& AttributeName, /* [out] */ KVariant& Value)
{
    DomElementAttribute::SPtr    da = FindAttribute(AttributeName);
    if (da != nullptr)
    {
        Value = da->GetValue();
        return ktl::status::success;
    }

    Value = KVariant();
    return ktl::status::object_name_not_found;
}

ktl::StatusCode
DomNode::GetAllAttributeNames(/* [out] */ KArray<KIDomNode::QName>& Names)
{
    Names.Clear();
    DomElementAttribute*    currentAttr = _Attributes.PeekHead();
    while (currentAttr != nullptr)
    {
        FQN                 fqn = currentAttr->GetName();
        KIDomNode::QName    qn;

        qn.Name = fqn._Name->c_str();
        qn.Namespace = fqn._Namespace->c_str();

        ktl::StatusCode status = Names.Append(qn);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        currentAttr = _Attributes.Successor(currentAttr);
    }

    return ktl::status::success;
}

ktl::StatusCode
DomNode::GetChild(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [out] */ KIDomNode::SPtr& Child, /* [in] */ std::int32_t Index)
{
    DomNode::SPtr       child;
    ktl::StatusCode            status = FindChild(ChildNodeName, child, Index);

    if (!ktl::status::succeeded(status))
    {
        Child = nullptr;
        return status;
    }

    return child->GetApiObject(Child);
}

ktl::StatusCode
DomNode::GetChildValue(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [out] */ KVariant& Value, /* [in] */ std::int32_t Index)
{
    DomNode::SPtr   child;
    ktl::StatusCode        status = FindChild(ChildNodeName, child, Index);

    if (!ktl::status::succeeded(status))
    {
        Value = KVariant();
        return status;
    }

    Value = child->NamedDomValue::GetValue();
    status = Value.Status();
    if (!ktl::status::succeeded(status))
    {
        Value = KVariant();
    }

    return status;
}

ktl::StatusCode
DomNode::GetAllChildren(/* [out] */ KArray<KIDomNode::SPtr>& Children)
{
    Children.Clear();

    for (std::uint32_t ix = 0; ix < _Children.size(); ix++)
    {
        KIDomNode::SPtr     childApiObj;
        ktl::StatusCode            status = _Children[ix]->GetApiObject(childApiObj);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        status = Children.Append(std::move(childApiObj));
        if (!ktl::status::succeeded(status))
        {
            return status;
        }
    }

    return ktl::status::success;
}

ktl::StatusCode
DomNode::GetChildren(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [out] */ KArray<KIDomNode::SPtr>& Children)
{
    Children.Clear();

    for (std::uint32_t ix = 0; ix < _Children.size(); ix++)
    {
        if (_Children[ix]->NamedDomValue::GetName().IsEqual(ChildNodeName))
        {
            KIDomNode::SPtr     childApiObj;
            ktl::StatusCode            status = _Children[ix]->GetApiObject(childApiObj);
            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            status = Children.Append(childApiObj);
            if (!ktl::status::succeeded(status))
            {
                return status;
            }
        }
    }

    return ktl::status::success;
}

ktl::StatusCode
DomNode::Select(/* [out] */ KArray<KIDomNode::SPtr>& Results, /* [in] */ KIDomNode::WherePredicate Where, /* [in][optional] */ void* Context)
{
    static_cast<void>(Results);
    static_cast<void>(Where);
    static_cast<void>(Context);
    
    return ktl::status::not_implemented;
}

ktl::StatusCode
DomNode::FindChild(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [out] */ DomNode::SPtr& Child, /* [in] */ std::int32_t Index)
{
    if (Index >= 0)
    {
        std::uint32_t       currentIndex = 0;

        for (std::uint32_t i = 0; i < _Children.size(); i++)
        {
            if (_Children[i]->NamedDomValue::GetName().IsEqual(ChildNodeName))
            {
                if (currentIndex == (std::uint32_t)Index)
                {
                    Child = _Children[i];
                    return ktl::status::success;
                }

                currentIndex++;
            }
        }
    }
    else if (Index == -1)
    {
        // Finding last named Node
        for (std::uint32_t i = _Children.size(); i > 0; i--)
        {
            if (_Children[i-1]->NamedDomValue::GetName().IsEqual(ChildNodeName))
            {
                Child = _Children[i-1];
                return ktl::status::success;
            }
        }
    }

    Child = nullptr;
    return ktl::status::object_name_not_found;
}

ktl::StatusCode
DomNode::FindChildCount(/* [in] */ KIDomNode::QName& ChildNodeName, /* [out] */ std::uint32_t& Count)
{
    Count = 0;

    for (std::uint32_t i = 0; i < _Children.size(); i++)
    {
        if (_Children[i]->NamedDomValue::GetName().IsEqual(ChildNodeName))
        {
            Count++;
        }
    }

    return ktl::status::success;
}


ktl::StatusCode
DomNode::FindIndexOfChild(/* [in] */ DomNode::SPtr Target, /* [out] */ std::uint32_t& Index)
{
    std::int32_t count = -1;

    for (std::uint32_t i = 0; i < _Children.size(); i++)
    {
        if (_Children[i]->NamedDomValue::GetName().IsEqual(Target->NamedDomValue::GetName()))
        {
            count++;
        }

        if (_Children[i] == Target)
        {
            Index = (std::uint32_t)count;
            return ktl::status::success;
        }
    }

    return ktl::status::not_found;
}


ktl::StatusCode
DomNode::AddChild(/* [in] */ DomNode& NewChild, /* [in] */ std::int32_t AtOrBefore)
try
{
    if (AtOrBefore != -1)
    {
        std::uint32_t       currentIndex = 0;

        for (std::uint32_t i = 0; i < _Children.size(); i++)
        {
            if (_Children[i]->NamedDomValue::GetName().IsEqual(NewChild.NamedDomValue::GetName()))
            {
                if (currentIndex == (std::uint32_t)AtOrBefore)
                {
                    _Children.emplace(_Children.begin() + i, &NewChild);
                    return ktl::status::success;
                }

                currentIndex++;
            }
        }
        return ktl::status::object_name_not_found;
    }

    // No existing children w/the same name or indexing is not specifed
    _Children.emplace_back(&NewChild);
    return ktl::status::success;
}
catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }

ktl::StatusCode
DomNode::RemoveChild(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [in] */ std::int32_t At)
{
    if (At >= 0)
    {
        std::uint32_t       currentIndex = 0;

        for (std::uint32_t i = 0; i < _Children.size(); i++)
        {
            if (_Children[i]->NamedDomValue::GetName().IsEqual(ChildNodeName))
            {
                if ((std::uint32_t)At == currentIndex)
                {
                    _Children.erase(_Children.begin() + i);
                    return ktl::status::success;
                }

                currentIndex++;
            }
        }
    }
    else if (At == -1)
    {
        // Remove last named Node
        for (std::uint32_t i = _Children.size(); i > 0; i--)
        {
            if (_Children[i-1]->NamedDomValue::GetName().IsEqual(ChildNodeName))
            {
                _Children.erase(_Children.begin() + i-1);
                return ktl::status::success;
            }
        }
    }

    return ktl::status::object_name_not_found;
}



DomElementAttribute::SPtr
DomNode::FindAttribute(/* [in] */ const KIDomNode::QName& AttributeName)
{
    DomElementAttribute*    currentAttr = _Attributes.PeekHead();
    while (currentAttr != nullptr)
    {
        if (currentAttr->GetName().IsEqual(AttributeName))
        {
            return currentAttr;
        }
        currentAttr = _Attributes.Successor(currentAttr);
    }

    return nullptr;
}

ktl::StatusCode
DomNode::GetOrCreateQName(/* [in] */ const KIDomNode::QName& QName, /* [out] */ FQN& Fqn)
{
    return GetRoot().GetOrCreateQName(QName, Fqn);
}

ktl::StatusCode
DomNode::AddAttribute(DomElementAttribute::SPtr NewAttr)
{
    _Attributes.AppendTail(NewAttr.RawPtr(), &DomElementAttribute::_SiblingListEntry);
    NewAttr->AddRef();                              // #1: Reversed in RemoveAttribute() and ctor()
    return ktl::status::success;
}

ktl::StatusCode
DomNode::InternalSetAttribute(/* [in] */ const KIDomNode::QName& AttributeName, /* [in] */ const KVariant& Value)
{
    FQN         fqn;
    ktl::StatusCode    status = GetOrCreateQName(AttributeName, fqn);

    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    DomElementAttribute::SPtr   da = FindAttribute(AttributeName);
    if (da != nullptr)
    {
        da->SetValue(Value);
        return ktl::status::success;
    }

    // Create new Attribute instance and add to the collection
    da = new (KTL_TAG_DOM, GetThisAllocator()) DomElementAttribute(fqn, Value);
    if (da == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    return AddAttribute(da);
}

ktl::StatusCode
DomNode::RemoveAttribute(/* [in] */ const KIDomNode::QName& QName)
{
    DomElementAttribute*    currentAttr = _Attributes.PeekHead();
    while (currentAttr != nullptr)
    {
        if (currentAttr->GetName().IsEqual(QName))
        {
            ktl::Invariant(_Attributes.Remove(currentAttr) != nullptr, "_Attributes.Remove(currentAttr) != nullptr");
            currentAttr->Release();             // #1: Reverses #1 in AddAttribute()
            return ktl::status::success;
        }
        currentAttr = _Attributes.Successor(currentAttr);
    }

    return ktl::status::object_name_not_found;
}

ktl::StatusCode
DomNode::GetApiObject(DomNodeApi::SPtr& Result)
{
    DomNodeApi::SPtr  apiObj;
    if (_ApiObj != nullptr)
    {
        apiObj = _ApiObj->TryGetTarget();
    }

    if (apiObj == nullptr)
    {
        ktl::StatusCode status = DomNodeApi::Create(GetRoot(), *this, apiObj, GetThisAllocator());
        if (!ktl::status::succeeded(status))
        {
            Result = nullptr;
            return status;
        }

        std::lock_guard guard(GetRoot().GetGraphLock());
        if (_ApiObj == nullptr)
        {
            _ApiObj = apiObj->GetWeakRef();
        }
    }

    Result = std::move(apiObj);
    return ktl::status::success;
}

ktl::StatusCode
DomNode::GetApiObject(KIDomNode::SPtr& Result)
{
    DomNodeApi::SPtr    apiObj;
    ktl::StatusCode            status = GetApiObject(apiObj);
    if (!ktl::status::succeeded(status))
    {
        Result = nullptr;
        return status;
    }

    Result = apiObj.RawPtr();
    return ktl::status::success;
}

ktl::StatusCode
DomNode::GetApiObject(KIMutableDomNode::SPtr& Result)
{
    DomNodeApi::SPtr    apiObj;
    ktl::StatusCode            status = GetApiObject(apiObj);
    if (!ktl::status::succeeded(status))
    {
        Result = nullptr;
        return status;
    }

    Result = apiObj.RawPtr();
    return ktl::status::success;
}

ktl::StatusCode
DomNode::SetName(/* [in] */ const KIDomNode::QName& NodeName)
{
    if (!_IsMutable)
    {
        return ktl::status::not_supported;
    }

    FQN         fqn;
    ktl::StatusCode    status = GetOrCreateQName(NodeName, fqn);

    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    NamedDomValue::SetName(fqn);
    return ktl::status::success;
}

ktl::StatusCode
DomNode::SetValue(/* [in] */ const KVariant& Value)
{
    if (!_IsMutable)
    {
        return ktl::status::not_supported;
    }

    NamedDomValue::SetValue(Value);
    return NamedDomValue::GetValue().Status();
}

ktl::StatusCode
DomNode::SetValueKtlType(/* [in] */ bool IsKtlType)
{
    if (!_IsMutable)
    {
        return ktl::status::not_supported;
    }

    _IsValueDefaulted = !IsKtlType;
    return ktl::status::success;
}

ktl::StatusCode
DomNode::SetAttribute(/* [in] */ const KIDomNode::QName& AttributeName, /* [in] */ const KVariant& Value)
{
    if (!_IsMutable)
    {
        return ktl::status::not_supported;
    }
    return InternalSetAttribute(AttributeName, Value);
}

ktl::StatusCode
DomNode::DeleteAttribute(/* [in] */ const KIDomNode::QName& AttributeName)
{
    if (!_IsMutable)
    {
        return ktl::status::not_supported;
    }
    return RemoveAttribute(AttributeName);
}

ktl::StatusCode
DomNode::AddChild(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [out] */ KIMutableDomNode::SPtr& UpdatableChildAdded, /* [in] */ std::int32_t Index)
{
    if (!_IsMutable)
    {
        return ktl::status::not_supported;
    }
    return CommonAddChild(ChildNodeName, UpdatableChildAdded, Index);
}

ktl::StatusCode
DomNode::DeleteChild(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [in] */ std::int32_t Index)
{
    if (!_IsMutable)
    {
        return ktl::status::not_supported;
    }
    return RemoveChild(ChildNodeName, Index);
}

ktl::StatusCode
DomNode::DeleteChildren(/* [in] */ KIDomNode::QName& ChildNodeName)
{
    if (!_IsMutable)
    {
        return ktl::status::not_supported;
    }

    for (auto ix = std::ssize(_Children) - 1; ix >= 0; ix--)
    {
        if (_Children[ix]->NamedDomValue::GetName().IsEqual(ChildNodeName))
        {
            _Children.erase(_Children.begin() + ix);
        }
    }

    return ktl::status::success;
}

ktl::StatusCode
DomNode::AppendChild(
    /* [in] */ const KIDomNode::QName& ChildNodeName,
    /* [out] */ KIMutableDomNode::SPtr& UpdatableChildCreated)
{
    if (!_IsMutable)
    {
        return ktl::status::not_supported;
    }
    return CommonAddChild(ChildNodeName, UpdatableChildCreated);
}

ktl::StatusCode
DomNode::AddChildDom(/* [in] */ DomNode& DomToAdd, /* [in] */ std::int32_t Index)
{
    if (!_IsMutable)
    {
        return ktl::status::not_supported;
    }

    if (!DomToAdd.IsDomRoot() || !DomToAdd._IsMutable)
    {
        return ktl::status::invalid_parameter_1;
    }

    struct Local
    {
        ktl::StatusCode
        static CreateAndMove(DomNode& From, DomNode& Parent, DomNode::SPtr& Result)
        {
            Result = new (KTL_TAG_DOM, From.GetThisAllocator()) DomNode(std::move(From), Parent);
            if (Result == nullptr)
            {
                return ktl::status::insufficient_resources;
            }

            ktl::StatusCode        status = Result->Status();
            if (!ktl::status::succeeded(status))
            {
                Result = nullptr;
            }

            return status;
        }
    };

    // Allocate before transferring ownership from the source DOM.
    try { _Children.reserve(_Children.size() + 1); }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
    DomNode::SPtr       newChild;
    if (Index != -1)
    {
        std::uint32_t       currentIndex = 0;

        for (std::uint32_t i = 0; i < _Children.size(); i++)
        {
            if (_Children[i]->NamedDomValue::GetName().IsEqual(DomToAdd.NamedDomValue::GetName()))
            {
                if (currentIndex == (std::uint32_t)Index)
                {
                    ktl::StatusCode    status = Local::CreateAndMove(DomToAdd, *this, newChild);
                    if (!ktl::status::succeeded(status))
                    {
                        return status;
                    }

                    _Children.insert(_Children.begin() + i, std::move(newChild));
                    return ktl::status::success;
                }

                currentIndex++;
            }
        }
        return ktl::status::object_name_not_found;
    }

    // No existing children w/the same name or indexing is not specifed
    ktl::StatusCode    status = Local::CreateAndMove(DomToAdd, *this, newChild);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    _Children.push_back(std::move(newChild));
    return ktl::status::success;
}

ktl::StatusCode
DomNode::SetChildValue(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [in] */ KVariant& Value, /* [in] */ std::int32_t Index)
{
    if (!_IsMutable)
    {
        return ktl::status::not_supported;
    }

    DomNode::SPtr   child;
    ktl::StatusCode        status = FindChild(ChildNodeName, child, Index);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    child->NamedDomValue::SetValue(Value);
    return child->NamedDomValue::GetValue().Status();
}

ktl::StatusCode
DomNode::CommonAddChild(/* [in] */ const KIDomNode::QName& ChildNodeName, /* [out] */ KIMutableDomNode::SPtr& UpdatableChildAdded, /* [in] */ std::int32_t Index)
{
    UpdatableChildAdded = nullptr;

    FQN         fqn;
    ktl::StatusCode    status = GetOrCreateQName(ChildNodeName, fqn);

    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    DomNode::SPtr   newChild;

    status = Create(true, fqn, *this, newChild, GetThisAllocator());
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    status = DomNode::AddChild(*newChild, Index);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    return newChild->GetApiObject(UpdatableChildAdded);
}


//*** DomNode::ParserHookBase implementation
DomNode::ParserHookBase::ParserHookBase(KAllocator& Allocator, DomRoot& Root, ElementFactory Factory)
    :   _Allocator(Allocator),
        _DomRoot(Root),
        _CurrentNode(nullptr),
        _CurrentNodeType(KVariant::Type_EMPTY),
        _ElementFactory(Factory)
{
}

DomNode::ParserHookBase::~ParserHookBase()
{
}

ktl::StatusCode
DomNode::ParserHookBase::OpenElement(
    /* [in][size_is(ElementNsLength)] */ wchar_t* ElementNs,
    /* [in] */ std::uint32_t  ElementNsLength,
    /* [in][size_is(ElementNameLength)] */ wchar_t* ElementName,
    /* [in] */ std::uint32_t  ElementNameLength,
    /* [in][string] */ const wchar_t* StartElementSection)
{
    ktl::StatusCode                status = ktl::status::success;
    NamedDomValue::FQN      elementName;

    static_cast<void>(StartElementSection);

    status = _DomRoot.GetOrCreateQName(
        ElementNs,
        ElementNsLength,
        ElementName,
        ElementNameLength,
        elementName);

    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    DomNode::SPtr    newEle = _ElementFactory(_DomRoot, _CurrentNode.RawPtr(), elementName, _Allocator);

    if (newEle == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    if (_CurrentNode != nullptr)
    {
        status = _CurrentNode->AddChild(*newEle, -1);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }
    }

    _CurrentNode = std::move(newEle);
    _CurrentNodeType = KVariant::KVariantType::Type_KString_SPtr;
    _CurrentNodeTypeDefaulted = true;
    return ktl::status::success;
}

ktl::StatusCode
DomNode::ParserHookBase::AddAttribute(
    /* [in] */ bool HeaderAttributes,    // Set to true if these are the <?xml header attributes
    /* [in][size_is(AttributeNsLength)] */ wchar_t* AttributeNs,
    /* [in] */ std::uint32_t  AttributeNsLength,
    /* [in][size_is(AttributeNameLength)] */ wchar_t* AttributeName,
    /* [in] */ std::uint32_t  AttributeNameLength,
    /* [in][size_is(ValueLength)] */ wchar_t* Value,
    /* [in] */ std::uint32_t  ValueLength)
{
    // Drop header attributes
    if (HeaderAttributes)
    {
        // BUG richhas, xxxxxx, consider what special support there should be for header attributes
        return ktl::status::success;
    }

    using std::memcmp;
    // Detect reserved attributes
    if ((AttributeNsLength == SizeOfKXmlNs) &&
        (AttributeNameLength == SizeOfKXmlTypeName) &&
        (memcmp(KXmlNs, AttributeNs, SizeOfKXmlNs * sizeof(wchar_t)) == 0) &&
        (memcmp(KXmlTypeName, AttributeName, SizeOfKXmlTypeName * sizeof(wchar_t)) == 0))
    {
        // NOTE: Imp is aimed at perf
        if ((ValueLength == SizeOfKXmlTypeNameGUID) &&
            (memcmp(KXmlTypeNameGUID, Value, SizeOfKXmlTypeNameGUID * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_GUID;
            _CurrentNodeTypeDefaulted = false;
            return ktl::status::success;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameLONG) &&
                 (memcmp(KXmlTypeNameLONG, Value, SizeOfKXmlTypeNameLONG * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_LONG;
            _CurrentNodeTypeDefaulted = false;
            return ktl::status::success;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameULONG) &&
                 (memcmp(KXmlTypeNameULONG, Value, SizeOfKXmlTypeNameULONG * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_ULONG;
            _CurrentNodeTypeDefaulted = false;
            return ktl::status::success;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameLONGLONG) &&
                 (memcmp(KXmlTypeNameLONGLONG, Value, SizeOfKXmlTypeNameLONGLONG * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_LONGLONG;
            _CurrentNodeTypeDefaulted = false;
            return ktl::status::success;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameULONGLONG) &&
                 (memcmp(KXmlTypeNameULONGLONG, Value, SizeOfKXmlTypeNameULONGLONG * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_ULONGLONG;
            _CurrentNodeTypeDefaulted = false;
            return ktl::status::success;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameBOOLEAN) &&
                 (memcmp(KXmlTypeNameBOOLEAN, Value, SizeOfKXmlTypeNameBOOLEAN * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_BOOLEAN;
            _CurrentNodeTypeDefaulted = false;
            return ktl::status::success;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameDURATION) &&
                 (memcmp(KXmlTypeNameDURATION, Value, SizeOfKXmlTypeNameDURATION * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_KDuration;
            _CurrentNodeTypeDefaulted = false;
            return ktl::status::success;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameDATETIME) &&
                 (memcmp(KXmlTypeNameDATETIME, Value, SizeOfKXmlTypeNameDATETIME * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_KDateTime;
            _CurrentNodeTypeDefaulted = false;
            return ktl::status::success;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameURI) &&
                 (memcmp(KXmlTypeNameURI, Value, SizeOfKXmlTypeNameURI * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_KUri_SPtr;
            _CurrentNodeTypeDefaulted = false;
            return ktl::status::success;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameSTRING) &&
                 (memcmp(KXmlTypeNameSTRING, Value, SizeOfKXmlTypeNameSTRING * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_KString_SPtr;
            _CurrentNodeTypeDefaulted = false;
            return ktl::status::success;
        }

        if ((ValueLength >= SizeOfKXmlTypeNameLONG) &&
            (memcmp(KtlXmlTypePrefix, Value, SizeOfKXmlTypeNameLONG * sizeof(wchar_t)) == 0))
        {
            // invalid reserved ktl:<type>
            return ktl::status::invalid_info_class;
        }

        // let all other types default to string
    }

    NamedDomValue::FQN      attrName;
    ktl::StatusCode                status = ktl::status::success;


    KVariant tmp = KVariant::Create(KStringView(Value, ValueLength, ValueLength), KVariant::Type_KString_SPtr,  _Allocator);
    if (!tmp)
    {
        return tmp.Status();
    }
    status = _DomRoot.GetOrCreateQName(
        AttributeNs,
        AttributeNsLength,
        AttributeName,
        AttributeNameLength,
        attrName);

    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    status = _CurrentNode->InternalSetAttribute(
        KIDomNode::QName(attrName._Namespace->c_str(), attrName._Name->c_str()),
        tmp);

    return status;
}

ktl::StatusCode
DomNode::ParserHookBase::CloseAllAttributes()
{
    return ktl::status::success;
}

ktl::StatusCode
DomNode::ParserHookBase::AddContent(
    /* [in] */ std::uint32_t  ContentIndex,
    /* [in] */ std::uint32_t  ContentType,
    /* [in][size_is(ContentLength)] */ wchar_t* ContentText,
    /* [in] */ std::uint32_t  ContentLength)
{
    ktl::StatusCode        status = ktl::status::success;

    static_cast<void>(ContentIndex);
    static_cast<void>(ContentType);

    _CurrentNode->_IsValueDefaulted = _CurrentNodeTypeDefaulted;

    switch (_CurrentNodeType)
    {
        case KVariant::KVariantType::Type_GUID:
        {
            KStringView     input(ContentText, ContentLength, ContentLength);
            opensf::guid            value;

            if (!input.ToGUID(value))
            {
                status = ktl::status::invalid_parameter_1;
            }
            else
            {
                _CurrentNode->NamedDomValue::SetValue(KVariant(value));
            }
            break;
        }
        case KVariant::KVariantType::Type_LONG:
        {
            KStringView     input(ContentText, ContentLength, ContentLength);
            std::int32_t            value;

            if (!input.ToLONG(value))
            {
                status = ktl::status::invalid_parameter_1;
            }
            else
            {
                _CurrentNode->NamedDomValue::SetValue(KVariant(value));
            }
            break;
        }
        case KVariant::KVariantType::Type_LONGLONG:
        {
            KStringView     input(ContentText, ContentLength, ContentLength);
            std::int64_t        value;

            if (!input.ToLONGLONG(value))
            {
                status = ktl::status::invalid_parameter_1;
            }
            else
            {
                _CurrentNode->NamedDomValue::SetValue(KVariant(value));
            }
            break;
        }
        case KVariant::KVariantType::Type_ULONG:
        {
            KStringView     input(ContentText, ContentLength, ContentLength);
            std::uint32_t           value;

            if (!input.ToULONG(value))
            {
                status = ktl::status::invalid_parameter_1;
            }
            else
            {
                _CurrentNode->NamedDomValue::SetValue(KVariant(value));
            }
            break;
        }
        case KVariant::KVariantType::Type_ULONGLONG:
        {
            KStringView     input(ContentText, ContentLength, ContentLength);
            std::uint64_t       value;

            if (!input.ToULONGLONG(value))
            {
                status = ktl::status::invalid_parameter_1;
            }
            else
            {
                _CurrentNode->NamedDomValue::SetValue(KVariant(value));
            }
            break;
        }
        case KVariant::KVariantType::Type_BOOLEAN:
        {
            KVariant vTmp = KVariant::Create(KStringView(ContentText, ContentLength, ContentLength), KVariant::Type_BOOLEAN, _Allocator);
            if (!vTmp)
            {
                return vTmp.Status();
            }
            else
            {
                _CurrentNode->NamedDomValue::SetValue(vTmp);
            }
            break;
        }
        case KVariant::KVariantType::Type_KDateTime:
        {
            KVariant vTmp = KVariant::Create(KStringView(ContentText, ContentLength, ContentLength), KVariant::Type_KDateTime, _Allocator);
            if (!vTmp)
            {
                return vTmp.Status();
            }
            else
            {
                _CurrentNode->NamedDomValue::SetValue(vTmp);
            }
            break;
        }
        case KVariant::KVariantType::Type_KDuration:
        {
            KVariant vTmp = KVariant::Create(KStringView(ContentText, ContentLength, ContentLength), KVariant::Type_KDuration, _Allocator);
            if (!vTmp)
            {
                return vTmp.Status();
            }
            else
            {
                _CurrentNode->NamedDomValue::SetValue(vTmp);
            }
            break;
        }
        case KVariant::KVariantType::Type_KUri_SPtr:
        {
            KVariant vTmp = KVariant::Create(KStringView(ContentText, ContentLength, ContentLength), KVariant::Type_KUri_SPtr, _Allocator);
            if (!vTmp)
            {
                return vTmp.Status();
            }
            else
            {
                _CurrentNode->NamedDomValue::SetValue(vTmp);
            }
            break;
        }

        case KVariant::KVariantType::Type_KString_SPtr:
        {
            KVariant vTmp = KVariant::Create(KStringView(ContentText, ContentLength, ContentLength), KVariant::Type_KString_SPtr, _Allocator);
            if (!vTmp)
            {
                return vTmp.Status();
            }
            _CurrentNode->NamedDomValue::SetValue(vTmp);
            break;
        }

        default:
            ktl::Invariant(false, "false");
    }

    _CurrentNodeType = KVariant::KVariantType::Type_EMPTY;
    return status;
}

ktl::StatusCode
DomNode::ParserHookBase::CloseElement(/* [in] */ std::uint32_t ElementSectionLength)
{
    static_cast<void>(ElementSectionLength);
    
    // Make allowance for null strings - AddContent() not called for empty elements

    if (_CurrentNodeType == KVariant::KVariantType::Type_KString_SPtr)
    {
        _CurrentNode->_IsValueDefaulted = _CurrentNodeTypeDefaulted;
        _CurrentNode->GetValue() = KVariant::Create(L"", _Allocator);
        ktl::StatusCode  status = _CurrentNode->GetValue().Status();
        if (!ktl::status::succeeded(status))
        {
            return status;
        }
        _CurrentNodeType = KVariant::KVariantType::Type_EMPTY;
    }

    if (_CurrentNodeType != KVariant::KVariantType::Type_EMPTY)
    {
        return ktl::status::invalid_parameter_1;          // Indicate element value error
    }

    _CurrentNode = _CurrentNode->GetParent();
    return ktl::status::success;
}

ktl::StatusCode
DomNode::ParserHookBase::Done(/* [in] */ bool Error)
{
    static_cast<void>(Error);
    return ktl::status::success;
}

bool
DomNode::ParserHookBase::ElementWhitespacePreserved()
{
    return false;
}


//*** DomNodeApi implementation
ktl::StatusCode
DomNodeApi::Create(/* [in] */ DomNode& GraphRoot, /* [in] */ DomNode& BackingNode, /* [out] */ DomNodeApi::SPtr& Result, /* [in] */ KAllocator& Allocator)
{
    // Create a API wrapper object
    Result = new (KTL_TAG_DOM, Allocator) DomNodeApi(GraphRoot, BackingNode);
    if (Result == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    return ktl::status::success;
}

DomNodeApi::DomNodeApi(DomNode& GraphRoot, DomNode& BackingNode)
    :   _Graph(&GraphRoot),
        _BackingNode(&BackingNode),
        _NullValue()
{
}

DomNodeApi::~DomNodeApi()
{
}

bool
DomNodeApi::IsMutable()
{
    if (_BackingNode == nullptr)
    {
        return false;
    }

    return _BackingNode->IsMutable();
}

KSharedPtr<KIMutableDomNode>
DomNodeApi::ToMutableForm()
{
    if (_BackingNode == nullptr)
    {
        return nullptr;
    }

    if (_BackingNode->IsMutable())
    {
        return this;
    }
    return nullptr;
}

DomNodeApi::QName
DomNodeApi::GetName()
{
    if (_BackingNode == nullptr)
    {
        return DomNodeApi::QName();
    }

    return _BackingNode->GetName();
}

KVariant&
DomNodeApi::GetValue()
{
    if (_BackingNode == nullptr)
    {
        return _NullValue;
    }

    return _BackingNode->GetValue();
}

bool
DomNodeApi::GetValueKtlType()
{
    if (_BackingNode == nullptr)
    {
        return false;
    }

    return _BackingNode->GetValueKtlType();
}

ktl::StatusCode
DomNodeApi::GetAttribute(/* [in] */ const QName& AttributeName, /* [out] */ KVariant& Value)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->GetAttribute(AttributeName, Value);
}

ktl::StatusCode
DomNodeApi::GetAllAttributeNames(/* [out] */ KArray<QName>& Names)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->GetAllAttributeNames(Names);
}

ktl::StatusCode
DomNodeApi::GetChild(/* [in] */ const QName& ChildNodeName, /* [out] */ KIDomNode::SPtr& Child, /* [in] */ std::int32_t Index)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->GetChild(ChildNodeName, Child, Index);
}

ktl::StatusCode
DomNodeApi::GetChildValue(/* [in] */ const QName& ChildNodeName, /* [out] */ KVariant& Value, /* [in] */ std::int32_t Index)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->GetChildValue(ChildNodeName, Value, Index);
}

ktl::StatusCode
DomNodeApi::GetAllChildren(/* [out] */ KArray<KIDomNode::SPtr>& Children)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->GetAllChildren(Children);
}

ktl::StatusCode
DomNodeApi::GetChildren(/* [in] */ const QName& ChildNodeName, /* [out] */ KArray<KIDomNode::SPtr>& Children)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->GetChildren(ChildNodeName, Children);
}

ktl::StatusCode
DomNodeApi::Select(
    /* [out] */ KArray<KIDomNode::SPtr>& Results,
    /* [in] */ WherePredicate Where,
    /* [in][optional] */ void* Context )
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->Select(Results, Where, Context);
}

ktl::StatusCode
DomNodeApi::SetName(/* [in] */ const QName& NodeName)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->SetName(NodeName);
}

ktl::StatusCode
DomNodeApi::SetValue(/* [in] */ const KVariant& Value)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->SetValue(Value);
}

ktl::StatusCode
DomNodeApi::SetValueKtlType(/* [in] */ bool IsKtlType)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->SetValueKtlType(IsKtlType);
}

ktl::StatusCode
DomNodeApi::SetAttribute(/* [in] */ const QName& AttributeName, /* [in] */ const KVariant& Value)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->SetAttribute(AttributeName, Value);
}

ktl::StatusCode
DomNodeApi::DeleteAttribute(/* [in] */ const QName& AttributeName)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->DeleteAttribute(AttributeName);
}

ktl::StatusCode
DomNodeApi::AddChild(/* [in] */ const QName& ChildNodeName, /* [out] */ KIMutableDomNode::SPtr& UpdatableChildAdded, /* [in] */ std::int32_t Index)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->AddChild(ChildNodeName, UpdatableChildAdded, Index);
}

ktl::StatusCode
DomNodeApi::DeleteChild(/* [in] */ const QName& ChildNodeName, /* [in] */ std::int32_t Index)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->DeleteChild(ChildNodeName, Index);
}

ktl::StatusCode
DomNodeApi::DeleteChildren(/* [in] */ QName& ChildNodeName)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->DeleteChildren(ChildNodeName);
}

ktl::StatusCode
DomNodeApi::AppendChild(/* [in] */ const QName& ChildNodeName, /* [out] */ KIMutableDomNode::SPtr& UpdatableChildCreated)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->AppendChild(ChildNodeName, UpdatableChildCreated);
}

ktl::StatusCode
DomNodeApi::SetChildValue(/* [in] */ const QName& ChildNodeName, /* [in] */ KVariant& Value, /* [in] */ std::int32_t Index)
{
    if (_BackingNode == nullptr)
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->SetChildValue(ChildNodeName, Value, Index);
}

ktl::StatusCode
DomNodeApi::AddChildDom(/* [in] */ KIMutableDomNode& DomToAdd, /* [in] */ std::int32_t Index)
{
    if ((_BackingNode == nullptr) || (((DomNodeApi*)&DomToAdd)->_BackingNode == nullptr))
    {
        return ktl::status::invalid_handle;
    }

    return _BackingNode->AddChildDom(*((DomNodeApi*)(&DomToAdd))->_BackingNode, Index);
}


ktl::StatusCode
DomNodeApi::GetValue(/* [in] */ const KDomPath& Path, /* [out] */ KVariant& Value)
{
    std::vector<KDomPath::PToken> ParseOutput;
    ktl::StatusCode Res = Path.Parse(ParseOutput);
    std::int32_t CurrentArrayIndex = 0;
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    // Since the current node is part of the path, verify that the current
    // name matches the first token in the path.
    DomNode::SPtr CurrentNode = _BackingNode;
    QName Qn;
    Qn = QName(ParseOutput[0]._NsPrefix.c_str(), ParseOutput[0]._Ident.c_str());
    if (!CurrentNode->NamedDomValue::GetName().IsEqual(Qn))
    {
        return ktl::status::object_path_invalid;
    }

    // Check the remaining tokens
    for (std::uint32_t i = 1; i < ParseOutput.size(); i++)
    {
        Qn = QName(ParseOutput[i]._NsPrefix.c_str(), ParseOutput[i]._Ident.c_str());

        switch (ParseOutput[i]._IdentType)
        {
            case KDomPath::eNone:
                return ktl::status::internal_error;
                break;

            case KDomPath::eElement:
            {
                DomNode::SPtr Child;
                ktl::StatusCode Res1 = CurrentNode->FindChild(Qn, Child, 0);
                if (!ktl::status::succeeded(Res1))
                {
                    return Res1;
                }
                CurrentNode = Child;
                continue;
            }
            break;

            case KDomPath::eArrayElement:
            {
                if (CurrentArrayIndex >= KDomPath::MaxIndices)
                {
                    return ktl::status::range_not_found;
                }
                std::int32_t IndexValue = -1;
                if (ParseOutput[i]._LiteralIndex != -1)
                {
                    IndexValue = ParseOutput[i]._LiteralIndex;
                }
                else
                {
                    IndexValue = Path._Indices[CurrentArrayIndex++];
                    if (IndexValue == -1)
                    {
                        return ktl::status::invalid_parameter;
                    }
                }

                DomNode::SPtr Child;
                ktl::StatusCode Res1 = CurrentNode->FindChild(Qn, Child, IndexValue);
                if (!ktl::status::succeeded(Res1))
                {
                    return Res1;
                }
                CurrentNode = Child;
                continue;
            }
            break;


            case KDomPath::eAttribute:
            {
                return CurrentNode->GetAttribute(Qn, Value);
            }
            break;
        }
    }

    Value = CurrentNode->GetValue();
    return ktl::status::success;
}

ktl::StatusCode
DomNodeApi::GetNode(/* [in] */ const KDomPath& Path, KIDomNode::SPtr& TargetNode)
{
    std::vector<KDomPath::PToken> ParseOutput;
    ktl::StatusCode Res = Path.Parse(ParseOutput);
    std::int32_t CurrentArrayIndex = 0;

    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    DomNode::SPtr CurrentNode = _BackingNode;
    QName Qn;
    Qn = QName(ParseOutput[0]._NsPrefix.c_str(), ParseOutput[0]._Ident.c_str());
    if (!CurrentNode->NamedDomValue::GetName().IsEqual(Qn))
    {
        return ktl::status::object_path_invalid;
    }

    for (std::uint32_t i = 1; i < ParseOutput.size(); i++)
    {
        Qn = QName(ParseOutput[i]._NsPrefix.c_str(), ParseOutput[i]._Ident.c_str());

        switch (ParseOutput[i]._IdentType)
        {
            case KDomPath::eNone:
                return ktl::status::internal_error;
                break;

            case KDomPath::eElement:
            {
                DomNode::SPtr Child;
                ktl::StatusCode Res1 = CurrentNode->FindChild(Qn, Child, 0);
                if (!ktl::status::succeeded(Res1))
                {
                    return Res1;
                }
                CurrentNode = Child;
                continue;
            }
            break;

            case KDomPath::eArrayElement:
            {
                if (CurrentArrayIndex >= KDomPath::MaxIndices)
                {
                    return ktl::status::range_not_found;
                }
                std::int32_t IndexValue = -1;
                if (ParseOutput[i]._LiteralIndex != -1)
                {
                    IndexValue = ParseOutput[i]._LiteralIndex;
                }
                else
                {
                    IndexValue = Path._Indices[CurrentArrayIndex++];
                    if (IndexValue == -1)
                    {
                        return ktl::status::invalid_parameter;
                    }
                }

                DomNode::SPtr Child;
                ktl::StatusCode Res1 = CurrentNode->FindChild(Qn, Child, IndexValue);
                if (!ktl::status::succeeded(Res1))
                {
                    return Res1;
                }
                CurrentNode = Child;
                continue;
            }
            break;


            case KDomPath::eAttribute:
            {
                // This occurs if the path mistakenly includes an attribute accessor
                return ktl::status::object_type_mismatch;
            }
            break;
        }
    }

    return CurrentNode->GetApiObject(TargetNode);
}

ktl::StatusCode
DomNodeApi::GetNodes(/* [in] */ const KDomPath& Path, /* [out] */ KArray<KIDomNode::SPtr>& ResultSet)
{
    std::vector<KDomPath::PToken> ParseOutput;
    ktl::StatusCode Res = Path.Parse(ParseOutput);
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    DomNode::SPtr CurrentNode = _BackingNode;
    QName Qn;
    Qn = QName(ParseOutput[0]._NsPrefix.c_str(), ParseOutput[0]._Ident.c_str());
    if (!CurrentNode->NamedDomValue::GetName().IsEqual(Qn))
    {
        return ktl::status::object_path_invalid;
    }

    if (ParseOutput.size() < 2)
    {
        return ktl::status::object_path_invalid;
    }

    // Verify the last referenced token is a simple  element name
    if (ParseOutput.back()._IdentType != KDomPath::eElement)
    {
        return ktl::status::object_path_invalid;
    }

    // Get the node parent node by getting the target
    // and then getting its parent.
    KIDomNode::SPtr Temp;
    Res = DomNodeApi::GetNode(Path, Temp);
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    DomNodeApi::SPtr Alias = up_cast<DomNodeApi>(Temp);
    DomNode::SPtr Parent = Alias->GetBackingNode()->_Parent;

    // Now we just need the last token name in the path
    Qn = QName(ParseOutput.back()._NsPrefix.c_str(), ParseOutput.back()._Ident.c_str());

    // Now return the children based on the last token name in the path
    return Parent->GetChildren(Qn, ResultSet);
}

ktl::StatusCode
DomNodeApi::GetCount(/* [in] */ const KDomPath& Path, /* [out] */ std::uint32_t& Count)
{
    std::vector<KDomPath::PToken> ParseOutput;
    ktl::StatusCode Res = Path.Parse(ParseOutput);
    std::int32_t CurrentArrayIndex = 0;
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    DomNode::SPtr CurrentNode = _BackingNode;
    QName Qn;
    Qn = QName(ParseOutput[0]._NsPrefix.c_str(), ParseOutput[0]._Ident.c_str());
    if (!CurrentNode->NamedDomValue::GetName().IsEqual(Qn))
    {
        return ktl::status::object_path_invalid;
    }

    std::uint32_t i = 1;
    for ( ; i < ParseOutput.size(); i++)
    {
        Qn = QName(ParseOutput[i]._NsPrefix.c_str(), ParseOutput[i]._Ident.c_str());

        switch (ParseOutput[i]._IdentType)
        {
            case KDomPath::eNone:
                return ktl::status::internal_error;
                break;

            case KDomPath::eElement:
            {
                DomNode::SPtr Child;
                ktl::StatusCode Res1 = CurrentNode->FindChild(Qn, Child, 0);
                if (!ktl::status::succeeded(Res1))
                {
                    return Res1;
                }
                CurrentNode = Child;
                continue;
            }
            break;

            case KDomPath::eArrayElement:
            {
                if (CurrentArrayIndex >= KDomPath::MaxIndices)
                {
                    return ktl::status::range_not_found;
                }
                std::int32_t IndexValue = -1;
                if (ParseOutput[i]._LiteralIndex != -1)
                {
                    IndexValue = ParseOutput[i]._LiteralIndex;
                }
                else
                {
                    IndexValue = Path._Indices[CurrentArrayIndex++];
                    if (IndexValue == -1)
                    {
                        return ktl::status::invalid_parameter;
                    }
                }

                DomNode::SPtr Child;
                ktl::StatusCode Res1 = CurrentNode->FindChild(Qn, Child, IndexValue);
                if (!ktl::status::succeeded(Res1))
                {
                    return Res1;
                }
                CurrentNode = Child;
                continue;
            }
            break;

            // If an attribute is in the path, the count will be zero or one.
            case KDomPath::eAttribute:
            {
                KVariant DummyValue;
                ktl::StatusCode Res1 = CurrentNode->GetAttribute(Qn, DummyValue);
                if (ktl::status::succeeded(Res1))
                {
                    Count = 1;
                }
                else
                {
                    Count = 0;
                }
                return Res1;
            }
            break;
        }
    }

    // If here, we have reached the target node.  There are two cases.
    // If the target node was an array element, then the count is one.
    if (ParseOutput[--i]._IdentType == KDomPath::eArrayElement)
    {
        Count = 1;
        return ktl::status::success;
    }

    // If the target node was just a name, then we have to go back to the parent
    // and use the last name we found and get the count for that name.
    DomNode::SPtr Parent = CurrentNode->_Parent;
    return Parent->FindChildCount(Qn, Count);
}

ktl::StatusCode
DomNodeApi::GetPath(/* [out] */ KString::SPtr& PathToThis)
try
{
    std::vector<DomNode::SPtr> nodes;
    for (DomNode::SPtr node = _BackingNode; node; node = node->_Parent) { nodes.push_back(node); }
    std::wstring path;
    for (auto it = nodes.rbegin(); it != nodes.rend(); ++it)
    {
        auto& node = *it;
        auto name = node->GetName();
        if (it != nodes.rbegin()) { path += L'/'; }
        if (name.Namespace && *name.Namespace) { path.append(name.Namespace).append(L":"); }
        path += name.Name;
        if (node->_Parent)
        {
            std::uint32_t index = 0;
            if (!ktl::status::succeeded(node->_Parent->FindIndexOfChild(node, index))) { return ktl::status::internal_error; }
            if (index)
            {
                auto suffix = std::format("[{}]", index);
                path.append(suffix.begin(), suffix.end());
            }
        }
    }
    PathToThis = KString::Create(KStringView(path.c_str()), GetThisAllocator(), true);
    return PathToThis ? ktl::status::success : ktl::status::insufficient_resources;
}
catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }

ktl::StatusCode
KIDomNode::ValidateNamespaceAttribute(/* [in][string] */ const wchar_t* Namespace)
{
    ktl::StatusCode status = ktl::status::success;
    KVariant ns;

    status = GetAttribute(QName(L"xmlns"), ns);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    if (std::wstring_view(static_cast<wchar_t const*>(ns)) != Namespace)
    {
        return ktl::status::object_type_mismatch;
    }

    return ktl::status::success;
}

KIDomNode::KIDomNode()
{
}

KIDomNode::~KIDomNode()
{
}

KIMutableDomNode::KIMutableDomNode()
{
}

KIMutableDomNode::~KIMutableDomNode()
{
}


//*** UnicodeOutputStream(Imp) static class implementation
UnicodeOutputStreamImp::UnicodeOutputStreamImp()
    :   _NextOffset(0)
{
}

UnicodeOutputStreamImp::UnicodeOutputStreamImp(std::uint32_t InitialSize)
    :   _NextOffset(0)
{
    ktl::StatusCode        status = KBuffer::Create(InitialSize, _Buffer, GetThisAllocator(), KTL_TAG_DOM);

    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    status = Put(UnicodeBom);
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }
}

KDom::UnicodeOutputStream::UnicodeOutputStream()
{
}

KDom::UnicodeOutputStream::~UnicodeOutputStream()
{
}

UnicodeOutputStreamImp::~UnicodeOutputStreamImp()
{
}

ktl::StatusCode
UnicodeOutputStreamImp::Create(
    /* [out] */ KDom::UnicodeOutputStream::SPtr& Result,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t Tag,
    /* [in] */ std::uint32_t InitialSize)
{
    Result = new (Tag, Allocator) UnicodeOutputStreamImp(InitialSize);
    if (Result == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode    status = Result->Status();
    if (!ktl::status::succeeded(status))
    {
        Result = nullptr;
    }

    return status;
}

__inline ktl::StatusCode
UnicodeOutputStreamImp::GuaranteeSpace(std::uint32_t WCSizeNeeded)
{
    std::uint32_t   sizeNeeded = (WCSizeNeeded * sizeof(wchar_t)) + _NextOffset;

    if (sizeNeeded > _Buffer->QuerySize())
    {
        ktl::StatusCode    status = _Buffer->SetSize(std::max(sizeNeeded, _Buffer->QuerySize() * 2), true);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }
    }

    return ktl::status::success;
}

__inline void*
UnicodeOutputStreamImp::NextBufferAddr()
{
    return (std::byte*)(_Buffer->GetBuffer()) + _NextOffset;
}

__inline ktl::StatusCode
UnicodeOutputStreamImp::AppendToBuffer(/* [in][size_is(WCSize)] */ wchar_t const* Source, /* [in] */ std::uint32_t WCSize)
{
    ktl::StatusCode    status = GuaranteeSpace(WCSize + 1);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    wchar_t*      base = (wchar_t*)NextBufferAddr();
    std::uint64_t       bytesToDo = WCSize * sizeof(wchar_t);
    ktl::DebugAssert([&] { return bytesToDo <= UINT32_MAX; });

    KMemCpySafe(base, (std::uint32_t)bytesToDo, Source, (std::uint32_t)bytesToDo);
    _NextOffset += (std::uint32_t)bytesToDo;
    base[WCSize] = 0;

    return ktl::status::success;
}

KBuffer::SPtr
UnicodeOutputStreamImp::GetBuffer()
{
    return _Buffer;
}

std::uint32_t
UnicodeOutputStreamImp::GetStreamSize()
{
    return _NextOffset;
}



ktl::StatusCode
UnicodeOutputStreamImp::Put(/* [in] */ wchar_t Value)
{
    ktl::StatusCode    status = GuaranteeSpace(1);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    KStringView         output((wchar_t*)NextBufferAddr(), 1);
    ktl::Invariant(output.AppendChar(Value), "output.AppendChar(Value)");

    _NextOffset += (output.Length() * sizeof(wchar_t));
    ktl::DebugAssert([&] { return _NextOffset <= _Buffer->QuerySize(); });

    return ktl::status::success;
}

ktl::StatusCode
UnicodeOutputStreamImp::Put(/* [in] */ std::int32_t Value)
{
    ktl::StatusCode    status = GuaranteeSpace(12);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    KStringView         output((wchar_t*)NextBufferAddr(), 12);
    ktl::Invariant(output.FromLONG(Value), "output.FromLONG(Value)");

    _NextOffset += (output.Length() * sizeof(wchar_t));
    ktl::DebugAssert([&] { return _NextOffset <= _Buffer->QuerySize(); });

    return ktl::status::success;
}

ktl::StatusCode
UnicodeOutputStreamImp::Put(/* [in] */ std::uint32_t Value)
{
    ktl::StatusCode    status = GuaranteeSpace(12);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    KStringView         output((wchar_t*)NextBufferAddr(), 12);
    ktl::Invariant(output.FromULONG(Value), "output.FromULONG(Value)");

    _NextOffset += (output.Length() * sizeof(wchar_t));
    ktl::DebugAssert([&] { return _NextOffset <= _Buffer->QuerySize(); });
    return ktl::status::success;
}

ktl::StatusCode
UnicodeOutputStreamImp::Put(/* [in] */ std::int64_t Value)
{
    ktl::StatusCode    status = GuaranteeSpace(21);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    KStringView         output((wchar_t*)NextBufferAddr(), 21);
    ktl::Invariant(output.FromLONGLONG(Value), "output.FromLONGLONG(Value)");

    _NextOffset += (output.Length() * sizeof(wchar_t));
    ktl::DebugAssert([&] { return _NextOffset <= _Buffer->QuerySize(); });
    return ktl::status::success;
}

ktl::StatusCode
UnicodeOutputStreamImp::Put(/* [in] */ std::uint64_t Value)
{
    ktl::StatusCode    status = GuaranteeSpace(21);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    KStringView         output((wchar_t*)NextBufferAddr(), 21);
    ktl::Invariant(output.FromULONGLONG(Value), "output.FromULONGLONG(Value)");

    _NextOffset += (output.Length() * sizeof(wchar_t));
    ktl::DebugAssert([&] { return _NextOffset <= _Buffer->QuerySize(); });
    return ktl::status::success;
}

ktl::StatusCode
UnicodeOutputStreamImp::Put(/* [in] */ opensf::guid& Value)
{
    ktl::StatusCode    status = GuaranteeSpace(39);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    KStringView         output((wchar_t*)NextBufferAddr(), 39);
    ktl::Invariant(output.FromGUID(Value), "output.FromGUID(Value)");

    _NextOffset += (output.Length() * sizeof(wchar_t));
    ktl::DebugAssert([&] { return _NextOffset <= _Buffer->QuerySize(); });
    return ktl::status::success;
}


ktl::StatusCode
UnicodeOutputStreamImp::Put(/* [in][string] */ const wchar_t* Value)
{
    return AppendToBuffer(Value, static_cast<std::uint32_t>(std::wstring_view(Value).size()));
}

ktl::StatusCode
UnicodeOutputStreamImp::Put(/* [in] */ KUri::SPtr Value)
{
    KStringView view = *Value;
    return AppendToBuffer(static_cast<wchar_t*>(view), view.Length());
}


ktl::StatusCode
UnicodeOutputStreamImp::Put(/* [in] */ KString::SPtr Value)
{
    KStringView view = *Value;
    return AppendToBuffer(static_cast<wchar_t*>(view), view.Length());
}

ktl::StatusCode
UnicodeOutputStreamImp::Put(/* [in] */ KDateTime Value)
{
    KString::SPtr tmp;
    ktl::StatusCode status = Value.ToString(GetThisAllocator(), tmp);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    return AppendToBuffer(static_cast<wchar_t*>(*tmp), tmp->Length());
}

ktl::StatusCode
UnicodeOutputStreamImp::Put(/* [in] */ KDuration Value)
{
    KString::SPtr tmp;
    ktl::StatusCode status = Value.ToString(GetThisAllocator(), tmp);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    return AppendToBuffer(static_cast<wchar_t*>(*tmp), tmp->Length());
}

ktl::StatusCode
UnicodeOutputStreamImp::Put(/* [in] */ bool Value)
{
    KVariant v(Value); // Use the string converter in KVariant for this
    KString::SPtr tmp;
    bool b = v.ToString(GetThisAllocator(), tmp);
    if (!b)
    {
        return ktl::status::insufficient_resources;
    }

    return AppendToBuffer(static_cast<wchar_t*>(*tmp), tmp->Length());
}

//*** KDom static class implementation
ktl::StatusCode
KDom::CreateEmpty(/* [out] */ KIMutableDomNode::SPtr& Result, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Tag)
{
    DomRoot::SPtr           result;
    ktl::StatusCode                status = DomRoot::Create(true, result, Allocator, Tag);
    if (!ktl::status::succeeded(status))
    {
        result = nullptr;
    }

    return result->GetApiObject(Result);
}

ktl::StatusCode
KDom::CreateFromBuffer(
    /* [in] */ KBuffer::SPtr Source,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t Tag,
    /* [out] */ KIMutableDomNode::SPtr& Result)
{
    DomRoot::SPtr           result;
    ktl::StatusCode                status = DomRoot::Create(true, result, Allocator, Tag);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    status = result->CreateFromBuffer(Source);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    return result->GetApiObject(Result);
}

ktl::StatusCode
KDom::CreateReadOnlyFromBuffer(
    /* [in] */ KBuffer::SPtr Source,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t Tag,
    /* [out] */ KIDomNode::SPtr& Result)
{
    DomRoot::SPtr           result;
    ktl::StatusCode                status = DomRoot::Create(false, result, Allocator, Tag);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    status = result->CreateFromBuffer(Source);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    return result->GetApiObject(Result);
}

ktl::StatusCode
KDom::CloneAs(/* [in] */ const KIDomNode::SPtr& Source, /* [out] */ KIMutableDomNode::SPtr& Result)
{
    DomNode::SPtr   result = nullptr;
    ktl::StatusCode        status = ktl::status::success;

    status = ((DomNodeApi*)(Source.RawPtr()))->GetBackingNode()->CloneAs(true, result);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    return result->GetApiObject(Result);
}

ktl::StatusCode
KDom::CloneAs(/* [in] */ KIDomNode::SPtr& Source, /* [out] */ KIDomNode::SPtr& Result)
{
    DomNode::SPtr   result = nullptr;
    ktl::StatusCode        status;

    status = ((DomNodeApi*)(Source.RawPtr()))->GetBackingNode()->CloneAs(false, result);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    return result->GetApiObject(Result);
}

ktl::StatusCode
KDom::CloneAs(/* [in] */ KIMutableDomNode::SPtr& Source, /* [out] */ KIMutableDomNode::SPtr& Result)
{
    KIDomNode::SPtr proxy = Source.RawPtr();
    return CloneAs(proxy, Result);
}


ktl::StatusCode
KDom::ToStream(/* [in] */ const KIDomNode::SPtr& Source, /* [out] */ KIOutputStream& Result)
{
    return ((DomNodeApi*)(Source.RawPtr()))->GetBackingNode()->ToStream(Result);
}

ktl::StatusCode
KDom::ToStream(/* [in] */ KIMutableDomNode::SPtr& Source, /* [out] */ KIOutputStream& Result)
{
    return ((DomNodeApi*)(Source.RawPtr()))->GetBackingNode()->ToStream(Result);
}

ktl::StatusCode
KDom::CreateOutputStream(
    /* [out] */ KSharedPtr<UnicodeOutputStream>& Result,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t Tag,
    /* [in] */ std::uint32_t InitialStreamSize)
{
    return UnicodeOutputStreamImp::Create(Result, Allocator, Tag, InitialStreamSize);
}


ktl::StatusCode
KDom::ToString(
     /* [in] */ KIDomNode::SPtr Source,
     /* [in] */ KAllocator& Allocator,
    /* [out] */ KString::SPtr& String)
{
    if (!Source)
    {
        return ktl::status::invalid_parameter;
    }

    KDom::UnicodeOutputStream::SPtr uioStream;
    ktl::StatusCode status = KDom::CreateOutputStream(uioStream, Allocator, KTL_TAG_TEST);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    status = KDom::ToStream(Source, *uioStream);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    KBuffer::SPtr uioStreamBuffer = uioStream->GetBuffer();
    if (uioStreamBuffer->QuerySize() == 0)
    {
        return ktl::status::internal_error;
    }

    status = uioStreamBuffer->SetSize(uioStream->GetStreamSize(), true);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    KStringView xmlStr(static_cast<wchar_t*>(uioStreamBuffer->GetBuffer()), uioStreamBuffer->QuerySize()/2, uioStreamBuffer->QuerySize()/2);
    xmlStr.SkipBOM();

    String = KString::Create(xmlStr, Allocator);
    if (!String)
    {
        return ktl::status::insufficient_resources;
    }
    return ktl::status::success;
}

ktl::StatusCode
KDom::ToString(
     /* [in] */ KIMutableDomNode::SPtr Source,
     /* [in] */ KAllocator& Allocator,
    /* [out] */ KString::SPtr& String)
{
    KIDomNode::SPtr Root = Source.RawPtr();
    return ToString(Root, Allocator, String);
}



ktl::StatusCode
KDom::FromString(
     /* [in] */ KStringView& Src,
     /* [in] */ KAllocator& Allocator,
    /* [out] */ KIMutableDomNode::SPtr& Dom)
{
    ktl::StatusCode status;
    if (Src.IsEmpty())
    {
        return ktl::status::invalid_parameter;
    }

    KBuffer::SPtr buf;

    auto const capacity = 2ULL * Src.Length() + 2; // Include the BOM and terminator.
    if (capacity > std::numeric_limits<std::uint32_t>::max() / sizeof(wchar_t))
    {
        ktl::Invariant(false, "false");
        return ktl::status::integer_overflow;
    }

    auto const allocLength = static_cast<std::uint32_t>(capacity * sizeof(wchar_t));
    status = KBuffer::Create(allocLength, buf, Allocator);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    KStringView bufferOverlay(static_cast<wchar_t*>(buf->GetBuffer()), allocLength / sizeof(wchar_t));
    bufferOverlay.EnsureBOM();
    bufferOverlay.SkipBOM();
    bufferOverlay.CopyFrom(Src);

    status = KDom::CreateFromBuffer(buf, Allocator, KTL_TAG_DOM, Dom);
    return status;
}


ktl::StatusCode
KDom::FromString(
     /* [in] */ KStringView& Src,
     /* [in] */ KAllocator& Allocator,
    /* [out] */ KIDomNode::SPtr& Dom)
{
    KIMutableDomNode::SPtr tmp;
    ktl::StatusCode res = FromString(Src, Allocator, tmp);
    if (!ktl::status::succeeded(res))
    {
        return res;
    }
    Dom = tmp.RawPtr();
    return ktl::status::success;
}

