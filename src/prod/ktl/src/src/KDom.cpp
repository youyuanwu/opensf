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

    [3] Add the required type to KIOutputStream (KStreams.h)
        -- Add the implemention to the KVariant::ToStream implementation
        -- Add in UnicodeOutputStreamImp for that type

    [4] To support reading back the value, add an addition recognizer
        -- in DomNode::ParserHookBase::AddAttribute (see the other types)
        -- in DomNode::ParserHookBase::AddContent


--*/

#include <format>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <ktl.h>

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
    K_FORCE_SHARED(UnicodeOutputStreamImp);

public:
    NTSTATUS
    static Create(
        KDom::UnicodeOutputStream::SPtr& Result,
        KAllocator& Allocator,
        std::uint32_t Tag,
        std::uint32_t InitialSize);

private:        // KIOutoutStream
    NTSTATUS
    Put(wchar_t Value) override;

    NTSTATUS
    Put(std::int32_t Value) override;

    NTSTATUS
    Put(std::uint32_t Value) override;

    NTSTATUS
    Put(std::int64_t Value) override;

    NTSTATUS
    Put(std::uint64_t Value) override;

    NTSTATUS
    Put(GUID& Value) override;

    NTSTATUS
    Put(/* null-terminated */ const wchar_t* Value) override;

    virtual
    NTSTATUS
    Put(KUri::SPtr Value) override;

    NTSTATUS
    Put(KString::SPtr Value) override;

    NTSTATUS
    Put(KDateTime Value) override;

    NTSTATUS
    Put(KDuration Value) override;

    NTSTATUS
    Put(std::uint8_t Value) override;

    KBuffer::SPtr
    GetBuffer() override;

    std::uint32_t
    GetStreamSize() override;

private:
    UnicodeOutputStreamImp(std::uint32_t InitialSize);

    __inline NTSTATUS
    GuaranteeSpace(std::uint32_t WCSizeNeeded);

    __inline void*
    NextBufferAddr();

    __inline NTSTATUS
    AppendToBuffer(/* WCSize elements */ wchar_t* Source, std::uint32_t WCSize);

private:
    KBuffer::SPtr       _Buffer;
    std::uint32_t               _NextOffset;
};


//*** DOM API Wrapper class
class DomNodeApi : public KIMutableDomNode, public KWeakRefType<DomNodeApi>
{
    K_FORCE_SHARED(DomNodeApi);

public:     // KIMutableDomNode and KIDomNode override
    std::uint8_t
    IsMutable() override;

    KSharedPtr<KIMutableDomNode>
    ToMutableForm() override;

    QName
    GetName() override;

    KVariant&
    GetValue() override;

    std::uint8_t
    GetValueKtlType() override;

    NTSTATUS
    GetAttribute(const QName& AttributeName, KVariant& Value) override;

    NTSTATUS
    GetAllAttributeNames(KArray<QName>& Names) override;

    NTSTATUS
    GetChild(const QName& ChildNodeName, KIDomNode::SPtr& Child, std::int32_t Index) override;

    NTSTATUS
    GetChildValue(const QName& ChildNodeName, KVariant& Value, std::int32_t Index) override;

    NTSTATUS
    GetAllChildren(KArray<KIDomNode::SPtr>& Children) override;

    NTSTATUS
    GetChildren(const QName& ChildNodeName, KArray<KIDomNode::SPtr>& Children) override;

    NTSTATUS
    Select(
        KArray<KIDomNode::SPtr>& Results,
        WherePredicate Where,
        void* Context ) override;

    NTSTATUS
    SetName(const QName& NodeName) override;

    NTSTATUS
    SetValue(const KVariant& Value) override;

    NTSTATUS
    SetValueKtlType(std::uint8_t IsKtlType) override;

    NTSTATUS
    SetAttribute(const QName& AttributeName, const KVariant& Value) override;

    NTSTATUS
    DeleteAttribute(const QName& AttributeName) override;

    NTSTATUS
    AddChild(const QName& ChildNodeName, KIMutableDomNode::SPtr& UpdatableChildAdded, std::int32_t Index) override;

    NTSTATUS
    DeleteChild(const QName& ChildNodeName, std::int32_t Index) override;

    NTSTATUS
    DeleteChildren(QName& ChildNodeName) override;

    NTSTATUS
    AppendChild(const QName& ChildNodeName, KIMutableDomNode::SPtr& UpdatableChildCreated) override;

    NTSTATUS
    SetChildValue(const QName& ChildNodeName, KVariant& Value, std::int32_t Index) override;

    NTSTATUS
    AddChildDom(KIMutableDomNode& DomToAdd, std::int32_t Index = -1) override;

    NTSTATUS
    GetValue(const KDomPath& Path, KVariant& Value);

    NTSTATUS
    GetNode(const KDomPath& Path, KIDomNode::SPtr& Value);

    NTSTATUS
    GetNodes(const KDomPath& Path, KArray<KIDomNode::SPtr>& ResultSet);

    NTSTATUS
    GetCount(const KDomPath& Path, std::uint32_t& Count);

    NTSTATUS
    GetPath(KString::SPtr& PathToThis);

public:
    NTSTATUS
    static Create(DomNode& GraphRoot, DomNode& BackingNode, DomNodeApi::SPtr& Result, KAllocator& Allocator);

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
        std::uint8_t IsEqual(FQN const& To) const
        {
            return *_Namespace == *To._Namespace && *_Name == *To._Name;
        }

        std::uint8_t IsEqual(KIDomNode::QName const& To) const
        {
            return *_Namespace == (To.Namespace ? To.Namespace : L"") && *_Name == (To.Name ? To.Name : L"");
        }

        NTSTATUS
        ToStream(KIOutputStream& Output);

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
    SetName(FQN& Fqn)
    {
        _FQN = Fqn;
    }

    __inline KVariant&
    GetValue()
    {
        return _Value;
    }

    __inline void
    SetValue(const KVariant& Value)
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
    K_FORCE_SHARED(DomElementAttribute);

public:
    DomElementAttribute(FQN& Fqn, const KVariant& Value);

    __inline std::int32_t
    static GetSiblingListOffset()
    {
        return FIELD_OFFSET(DomElementAttribute, _SiblingListEntry);
    }

private:
    KListEntry      _SiblingListEntry;
};


//*** DOM graph node class
class DomNode : public KObject<DomNode>, public KShared<DomNode>, public NamedDomValue
{
    friend class DomRoot;
    friend class DomNodeApi;
    K_FORCE_SHARED_WITH_INHERITANCE(DomNode);

protected:
    class ParserHookBase;

    DomNode(std::uint8_t IsMutable);
    DomNode(std::uint8_t IsMutable, FQN& Fqn, DomNode::SPtr Parent);
    DomNode(DomNode&& From, DomNode& Parent);

    NTSTATUS
    static Create(std::uint8_t IsMutable, FQN& Fqn, DomNode& Parent, DomNode::SPtr& Result, KAllocator& Allocator);

    NTSTATUS
    CreateFromBuffer(KBuffer::SPtr& Source, DomNode::ParserHookBase& ParserHook);

    virtual std::uint8_t
    IsDomRoot()
    {
        return false;
    }

public:
    NTSTATUS
    ToStream(KIOutputStream& Output);

    NTSTATUS
    CloneAs(std::uint8_t Mutable, DomNode::SPtr& Result);

    NTSTATUS
    GetApiObject(KIDomNode::SPtr& Result);

    NTSTATUS
    GetApiObject(KIMutableDomNode::SPtr& Result);

    typedef KDelegate<NTSTATUS(
        std::uint8_t,        // IsElementOpenNotClose
        DomNode&,       // Subject
        std::uint32_t           // Graph depth
    )> GraphWalker;

    NTSTATUS
    WalkGraph(GraphWalker Walker);

public:     // KIDomNode
    __inline std::uint8_t
    IsMutable()
    {
        return _IsMutable;
    }

    KIDomNode::QName
    GetName();

    KVariant&
    GetValue();

    std::uint8_t
    GetValueKtlType();

    NTSTATUS
    GetAttribute(const KIDomNode::QName& AttributeName, KVariant& Value);

    NTSTATUS
    GetAllAttributeNames(KArray<KIDomNode::QName>& Names);

    NTSTATUS
    GetChild(const KIDomNode::QName& ChildNodeName, KIDomNode::SPtr& Child, std::int32_t Index);

    NTSTATUS
    GetChildValue(const KIDomNode::QName& ChildNodeName, KVariant& Value, std::int32_t Index);

    NTSTATUS
    GetAllChildren(KArray<KIDomNode::SPtr>& Children);

    NTSTATUS
    GetChildren(const KIDomNode::QName& ChildNodeName, KArray<KIDomNode::SPtr>& Children);

    NTSTATUS
    Select(KArray<KIDomNode::SPtr>& Results, KIDomNode::WherePredicate Where, void* Context);

    NTSTATUS
    GetValue(KDomPath& Path, KVariant& Value);

    NTSTATUS
    GetNode(KDomPath& Path, KIDomNode::SPtr& Value);

    NTSTATUS
    GetNodes(KDomPath& Path, KArray<KIDomNode::SPtr>& ResultSet);

    NTSTATUS
    GetCount(KDomPath& Path, std::uint32_t& Count);

    NTSTATUS
    GetPath(KString::SPtr& PathToThis);

public:
    //      KIMutableDomNode
    NTSTATUS
    SetName(const KIDomNode::QName& NodeName);

    NTSTATUS
    SetValue(const KVariant& Value);

    NTSTATUS
    SetValueKtlType(std::uint8_t IsKtlType);

    NTSTATUS
    SetAttribute(const KIDomNode::QName& AttributeName, const KVariant& Value);

    NTSTATUS
    DeleteAttribute(const KIDomNode::QName& AttributeName);

    NTSTATUS
    AddChild(const KIDomNode::QName& ChildNodeName, KIMutableDomNode::SPtr& UpdatableChildAdded, std::int32_t Index);

    NTSTATUS
    DeleteChild(const KIDomNode::QName& ChildNodeName, std::int32_t Index);

    NTSTATUS
    DeleteChildren(KIDomNode::QName& ChildNodeName);

    NTSTATUS
    AppendChild(
        const KIDomNode::QName& ChildNodeName,
        KIMutableDomNode::SPtr& UpdatableChildCreated);

    NTSTATUS
    SetChildValue(const KIDomNode::QName& ChildNodeName, KVariant& Value, std::int32_t Index);

    NTSTATUS
    AddChildDom(DomNode& DomToAdd, std::int32_t Index);

protected:
    NTSTATUS
    FindChild(
        const KIDomNode::QName& ChildNodeName,
        DomNode::SPtr& Child,
        std::int32_t Index);

    NTSTATUS
    FindChildCount(
         KIDomNode::QName& ChildNodeName,
        std::uint32_t& Count);

    NTSTATUS
    FindIndexOfChild(
         DomNode::SPtr Target,
        std::uint32_t& Index
        );

    NTSTATUS
    AddChild(DomNode& NewChild, std::int32_t AtOrBefore);

    NTSTATUS
    RemoveChild(const KIDomNode::QName& ChildNodeName, std::int32_t At = -1);

    DomElementAttribute::SPtr
    FindAttribute(const KIDomNode::QName& AttributeName);

    virtual NTSTATUS
    GetOrCreateQName(const KIDomNode::QName& QName, FQN& Fqn);

    NTSTATUS
    AddAttribute(DomElementAttribute::SPtr NewAttr);

    NTSTATUS
    InternalSetAttribute(const KIDomNode::QName& AttributeName, const KVariant& Value);

    NTSTATUS
    RemoveAttribute(const KIDomNode::QName& QName);

    NTSTATUS
    AttributuesToStream(KIOutputStream& Output);

    NTSTATUS
    GetApiObject(DomNodeApi::SPtr& Result);

    NTSTATUS
    CommonAddChild(const KIDomNode::QName& ChildNodeName, KIMutableDomNode::SPtr& UpdatableChildAdded, std::int32_t Index = -1);

private:
    std::uint8_t const                   _IsMutable;
    DomNode*                        _Parent;
    std::vector<DomNode::SPtr>      _Children;
    KNodeList<DomElementAttribute>  _Attributes;
    KWeakRef<DomNodeApi>::SPtr      _ApiObj;
    std::uint8_t                         _IsValueDefaulted;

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
    K_FORCE_SHARED(DomRoot);

public:
    NTSTATUS
    static Create(std::uint8_t IsMutable, DomRoot::SPtr& Result, KAllocator& Allocator, std::uint32_t Tag);

    NTSTATUS
    CreateFromBuffer(KBuffer::SPtr& Source);

    NTSTATUS
    GetOrCreateQName(
        wchar_t* Namespace,
        std::uint32_t NamespaceSize,
        wchar_t* Name,
        std::uint32_t NameSize,
        NamedDomValue::FQN& Fqn);

    NTSTATUS
    GetOrCreateQName(const KIDomNode::QName& QName, NamedDomValue::FQN& Fqn);

    std::uint8_t
    IsDomRoot()
    {
        return true;
    }

    __inline std::mutex& GetGraphLock() { return _GraphLock; }

private:
    DomRoot(std::uint8_t IsMutable);

    NTSTATUS
    GetOrCreateQName(
        std::wstring_view NamespaceKey,
        std::wstring_view NameKey,
        NamedDomValue::FQN& Fqn);

private:
    std::shared_ptr<std::wstring const> Intern(std::wstring_view text);
    std::unordered_map<std::wstring_view, std::shared_ptr<std::wstring const>> _DomStrings;
    std::mutex                                           _GraphLock;
};


//*** KXmlParser extension class - generates KDom* components as parsing progresses
class DomNode::ParserHookBase : public KXmlParser::IHook
{
    K_DENY_COPY(ParserHookBase);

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
    std::uint8_t                 _CurrentNodeTypeDefaulted;
    ElementFactory          _ElementFactory;

private:    // IHook implementation
    NTSTATUS
    OpenElement(
        /* ElementNsLength elements */ wchar_t* ElementNs,
        std::uint32_t  ElementNsLength,
        /* ElementNameLength elements */ wchar_t* ElementName,
        std::uint32_t  ElementNameLength,
        /* null-terminated */ const wchar_t* StartElementSection);

    NTSTATUS
    AddAttribute(
        std::uint8_t HeaderAttributes,    // Set to true if these are the <?xml header attributes
        /* AttributeNsLength elements */ wchar_t* AttributeNs,
        std::uint32_t  AttributeNsLength,
        /* AttributeNameLength elements */ wchar_t* AttributeName,
        std::uint32_t  AttributeNameLength,
        /* ValueLength elements */ wchar_t* Value,
        std::uint32_t  ValueLength);

    NTSTATUS
    CloseAllAttributes();

    NTSTATUS AddContent(
        std::uint32_t  ContentIndex,
        std::uint32_t  ContentType,
        /* ContentLength elements */ wchar_t* ContentText,
        std::uint32_t  ContentLength);

    NTSTATUS
    CloseElement(std::uint32_t ElementSectionLength);

    NTSTATUS
    Done(std::uint8_t Error);

    std::uint8_t
    ElementWhitespacePreserved();
};




//*** NamedDomValue::FQN implementation

//* Serialize an FQN instance to an KIOutputStream (as text)
NTSTATUS
NamedDomValue::FQN::ToStream(KIOutputStream& Output)
{
    NTSTATUS        status;

    if (_Namespace && !_Namespace->empty())
    {
        status = Output.Put(_Namespace->c_str());
        if (!NT_SUCCESS(status))
        {
            return status;
        }

        status = Output.Put(L':');
        if (!NT_SUCCESS(status))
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
DomRoot::DomRoot(std::uint8_t IsMutable)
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

NTSTATUS
DomRoot::GetOrCreateQName(
    std::wstring_view NamespaceKey,
    std::wstring_view NameKey,
    NamedDomValue::FQN& Fqn)
{
    if (NamespaceKey.size() > UINT16_MAX || NameKey.size() > UINT16_MAX) { return STATUS_INVALID_PARAMETER; }
    try
    {
        Fqn = {Intern(NamespaceKey), Intern(NameKey)};
        return STATUS_SUCCESS;
    }
    catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
}

NTSTATUS
DomRoot::GetOrCreateQName(
    wchar_t* Namespace,
    std::uint32_t NamespaceSize,
    wchar_t* Name,
    std::uint32_t NameSize,
    NamedDomValue::FQN& Fqn)
{
    return GetOrCreateQName(Namespace ? std::wstring_view(Namespace, NamespaceSize) : std::wstring_view{},
                            std::wstring_view(Name, NameSize), Fqn);
}

NTSTATUS
DomRoot::GetOrCreateQName(
    const KIDomNode::QName& QName,
    FQN& Fqn)
{
    return GetOrCreateQName(QName.Namespace ? QName.Namespace : L"", QName.Name ? QName.Name : L"", Fqn);
}

NTSTATUS
DomRoot::Create(std::uint8_t IsMutable, DomRoot::SPtr& Result, KAllocator& Allocator, std::uint32_t Tag)
{
    Result = _new(Tag, Allocator) DomRoot(IsMutable);
    if (Result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    NTSTATUS        status = Result->Status();
    if (!NT_SUCCESS(status))
    {
        Result = nullptr;
    }

    return (status);
}

NTSTATUS
DomRoot::CreateFromBuffer(KBuffer::SPtr& Source)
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

            NTSTATUS                status = STATUS_SUCCESS;
            DomNode::SPtr           result;

            status = DomNode::Create(Root.IsMutable(), Fqn, *Parent, result, Allocator);
            if (!NT_SUCCESS(status))
            {
                result = nullptr;
            }

            return result.RawPtr();
        }
    };

    ParserHookBase  parserHook(GetThisAllocator(), *this, Local::ElementFactory);

    return __super::CreateFromBuffer(Source, parserHook);
}



//*** DomNode class implementation
DomNode::DomNode()
    :    NamedDomValue(),
        _IsMutable(false),
        _Parent(nullptr),
        _Attributes(DomElementAttribute::GetSiblingListOffset()),
        _IsValueDefaulted(false)
{
    KFatal(false);      // Never called
}

DomNode::DomNode(std::uint8_t IsMutable)
    :   NamedDomValue(),
        _IsMutable(IsMutable),
        _Parent(nullptr),
        _Attributes(DomElementAttribute::GetSiblingListOffset()),
        _IsValueDefaulted(false)
{
}

DomNode::DomNode(std::uint8_t IsMutable, FQN& Fqn, DomNode::SPtr Parent)
    :   NamedDomValue(Fqn, KVariant()),
        _IsMutable(IsMutable),
        _Parent(Parent.RawPtr()),
        _Attributes(DomElementAttribute::GetSiblingListOffset()),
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

NTSTATUS
DomNode::Create(std::uint8_t IsMutable, FQN& Fqn, DomNode& Parent, DomNode::SPtr& Result, KAllocator& Allocator)
{
    Result = _new(KTL_TAG_DOM, Allocator) DomNode(IsMutable, Fqn, &Parent);
    if (Result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    NTSTATUS        status = Result->Status();
    if (!NT_SUCCESS(status))
    {
        Result = nullptr;
    }

    return status;
}

//* Deserialize a read-only DOM graph node from the contents of a supplied source KBuffer
NTSTATUS
DomNode::CreateFromBuffer(KBuffer::SPtr& Source, DomNode::ParserHookBase& ParserHook)
{
     if (Source->QuerySize() < sizeof(wchar_t))
     {
         return STATUS_BUFFER_TOO_SMALL;
     }

     if (*(wchar_t*)(Source->GetBuffer()) != KTextFile::UnicodeBom)
     {
         // Not flagged as a UNICODE stream
         return STATUS_OBJECT_TYPE_MISMATCH;
     }

     KXmlParser::SPtr       parser;
     NTSTATUS               status = KXmlParser::Create(parser, GetThisAllocator(), KTL_TAG_DOM);
     if (!NT_SUCCESS(status))
     {
         return status;
     }

     return parser->Parse(((wchar_t*)(Source->GetBuffer())) + 1, Source->QuerySize() - sizeof(wchar_t), ParserHook);
}

//* Depth first graph enumerator
NTSTATUS
DomNode::WalkGraph(GraphWalker Walker)
{
    // Stack imp - avoids recursive call-stack usage
    class StackFrame
    {
    public:
        DomNode&        _Node;
        std::uint32_t           _ChildIx;
        std::uint8_t         _IsDomRootNode;

    public:
        StackFrame(DomNode& Node)
            :   _Node(Node),
                _ChildIx(0),
                _IsDomRootNode(Node.IsDomRoot())
        {
        }

    private:
        StackFrame()                                
            :   _Node(*((DomNode*)nullptr))
        { 
            KInvariant(false);
        }

        StackFrame(StackFrame const&)               
            :   _Node(*((DomNode*)nullptr))
        { 
            KInvariant(false);
        }
        
        StackFrame& operator = (StackFrame const& Other)    
        { 
            KInvariant(false); return const_cast<StackFrame&>(Other);
        }
    };

    // Allocate local stack
    // BUG: RLH: possible overflow
    StackFrame *const   stack = (StackFrame*)_new(KTL_TAG_DOM, GetThisAllocator())
                                                 std::uint8_t[sizeof(StackFrame) * KXmlParser::MaxNestedElements];
                        KFinally([stack]() {_delete(stack); });

    if (stack == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    StackFrame*         csf = stack + (KXmlParser::MaxNestedElements - 1);  // current stack frame pointer
    std::uint32_t               stackDepth = 0;                                     // Used for indentation generation
    NTSTATUS            status;

    new(csf) StackFrame(*this);         // Init TOS with this DomNode

    ProcessCurrentNode:
    {
        status = Walker(true, csf->_Node, stackDepth);
        if (!NT_SUCCESS(status))
        {
            return status;
        }

        std::uint8_t     hasChildren = csf->_Node._Children.size() > 0;
        std::uint8_t     hasValue = csf->_Node.NamedDomValue::GetValue().Type() != KVariant::KVariantType::Type_EMPTY;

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

                KAssert(csf > stack);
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
        if (!NT_SUCCESS(status))
        {
            return status;
        }

        csf++;
        if (csf != (stack + (KXmlParser::MaxNestedElements)))
        {
            KAssert(stackDepth > 0);
            stackDepth--;
            goto ContinueWithCurrentNode;
        }
    }

    return STATUS_SUCCESS;
}


//* Serialize a DOM graph node into a supplied KIOutputStream - does not recurse on the
//  call stack - kernel friendly
//
NTSTATUS
DomNode::ToStream(KIOutputStream& Output)
{
    // Local helper methods
    struct Local
    {
        KIOutputStream*     _Output;

        NTSTATUS
        OutputTabs(std::uint32_t Count)
        {
            NTSTATUS        status = STATUS_SUCCESS;
            for (std::uint32_t ix = 0; ix < Count; ix++)
            {
                status = _Output->Put(L"   ");
                if (!NT_SUCCESS(status))
                {
                    return status;
                }
            }

            return STATUS_SUCCESS;
        }

        NTSTATUS
        OutputElementClosure(NamedDomValue::FQN& Name)
        {
            NTSTATUS status = _Output->Put(L"</");
            if (!NT_SUCCESS(status))
            {
                return status;
            }

            status = Name.ToStream(*_Output);
            if (!NT_SUCCESS(status))
            {
                return status;
            }

            return _Output->Put(L'>');
        }


        NTSTATUS
        Walker(std::uint8_t IsOpenElement, DomNode& Node, std::uint32_t GraphDepth)
        {
            NTSTATUS        status = STATUS_SUCCESS;
            std::uint8_t         hasChildren = Node._Children.size() > 0;
            std::uint8_t         hasValue = Node.NamedDomValue::GetValue().Type() != KVariant::KVariantType::Type_EMPTY;

            if (IsOpenElement)
            {
                // Put out element indentation and start-of-element for TOS
                status = OutputTabs(GraphDepth);
                if (!NT_SUCCESS(status))
                {
                    return status;
                }

                status = _Output->Put(L'<');
                if (!NT_SUCCESS(status))
                {
                    return status;
                }

                status = Node.NamedDomValue::GetName().ToStream(*_Output);
                if (!NT_SUCCESS(status))
                {
                    return status;
                }

                status = Node.AttributuesToStream(*_Output);
                if (!NT_SUCCESS(status))
                {
                    return status;
                }

                status = _Output->Put(L'>');
                if (!NT_SUCCESS(status))
                {
                    return status;
                }

                if (hasValue)
                {
                    status = Node.NamedDomValue::GetValue().ToStream(*_Output);
                    if (!NT_SUCCESS(status))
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
                    if (!NT_SUCCESS(status))
                    {
                        return status;
                    }
                }

                status = OutputElementClosure(Node.NamedDomValue::GetName());
                if (!NT_SUCCESS(status))
                {
                    return status;
                }

                return _Output->Put(L'\n');
            }

            return STATUS_SUCCESS;
        }
    }                       local;

    local._Output = &Output;
    return WalkGraph(GraphWalker(&local, &Local::Walker));
}

//* Clone this graph branch as a Mutable or non-Mutable copy
NTSTATUS
DomNode::CloneAs(std::uint8_t Mutable, DomNode::SPtr& Result)
{
    // Local helper methods
    class Local
    {
    private:
        Local(Local const&)
            :   _Allocator(*(KAllocator*)nullptr)
        {
            KInvariant(false);
        }

        Local const& operator = (Local const& Other)
        {
            KInvariant(false);
            return const_cast<Local const&>(Other);
        }

    public:
        KAllocator&         _Allocator;
        std::uint8_t             _IsMutable;
        DomRoot::SPtr       _Root;
        DomNode::SPtr       _Parent;
        DomNode::SPtr       _LastNode;
        std::uint32_t               _GraphDepth;

        Local(std::uint8_t IsMutable, KAllocator& Allocator)
            :   _Allocator(Allocator),
                _GraphDepth(0),
                _IsMutable(IsMutable)
        {
        }

        NTSTATUS
        Walker(std::uint8_t IsOpenElement, DomNode& Node, std::uint32_t GraphDepth)
        {
            // NOTE: Generally the strings in Node are reused (i.e. no copies) for the clone
            NTSTATUS        status = STATUS_SUCCESS;

            if (IsOpenElement)
            {
                DomNode::SPtr       newNode;

                if (_Root == nullptr)
                {
                    // creating the root
                    status = DomRoot::Create(_IsMutable, _Root, _Allocator, KTL_TAG_DOM);
                    if (!NT_SUCCESS(status))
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
                        KAssert((_GraphDepth + 1) == GraphDepth);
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

                    newNode = _new(KTL_TAG_DOM, _Allocator) DomNode(_IsMutable, Node.NamedDomValue::GetName(), _Parent);
                    if (newNode == nullptr)
                    {
                        return STATUS_INSUFFICIENT_RESOURCES;
                    }
                }
                KAssert(_GraphDepth == GraphDepth);

                // Copy any value
                newNode->_IsValueDefaulted = Node._IsValueDefaulted;
                newNode->NamedDomValue::SetValue(Node.GetValue());
                status = newNode->NamedDomValue::GetValue().Status();
                if (!NT_SUCCESS(status))
                {
                    return status;
                }

                // Copy any attributes
                DomElementAttribute*    currAttr = Node._Attributes.PeekHead();
                while (currAttr != nullptr)
                {
                    DomElementAttribute::SPtr   newAttr;

                    newAttr = _new(KTL_TAG_DOM, _Allocator) DomElementAttribute(currAttr->GetName(), currAttr->GetValue());
                    if (newAttr == nullptr)
                    {
                        return STATUS_INSUFFICIENT_RESOURCES;
                    }

                    status = newNode->AddAttribute(newAttr);
                    if (!NT_SUCCESS(status))
                    {
                        return status;
                    }

                    currAttr = Node._Attributes.Successor(currAttr);
                }

                if (newNode->_Parent != nullptr)
                {
                    status = newNode->_Parent->AddChild(*newNode, -1);
                    if (!NT_SUCCESS(status))
                    {
                        return status;
                    }
                }

                _LastNode = std::move(newNode);
            }

            return STATUS_SUCCESS;
        }
    };

    Local               local(Mutable, GetThisAllocator());
    NTSTATUS            status = WalkGraph(GraphWalker(&local, &Local::Walker));

    if (!NT_SUCCESS(status))
    {
        Result = nullptr;
        return status;
    }

    Result = local._Root.RawPtr();
    return STATUS_SUCCESS;
}

//* Serialize a DOM graph node's attributes into a supplied KIOutputStream
NTSTATUS
DomNode::AttributuesToStream(KIOutputStream& Output)
{
    NTSTATUS                status = STATUS_SUCCESS;
    DomElementAttribute*    currentAttr = _Attributes.PeekHead();
    while (currentAttr != nullptr)
    {
        status = Output.Put(L' ');
        if (!NT_SUCCESS(status))
        {
            return status;
        }

        status = currentAttr->GetName().ToStream(Output);
        if (!NT_SUCCESS(status))
        {
            return status;
        }

        status = Output.Put(L"=\"");
        if (!NT_SUCCESS(status))
        {
            return status;
        }

        KVariant&       attr = currentAttr->GetValue();
        NTSTATUS        status1 = Output.Put((wchar_t*)attr);
        if (!NT_SUCCESS(status1))
        {
            return status1;
        }

        status1 = Output.Put(L'"');
        if (!NT_SUCCESS(status1))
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

    return STATUS_SUCCESS;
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

std::uint8_t
DomNode::GetValueKtlType()
{
    return !_IsValueDefaulted;
}

NTSTATUS
DomNode::GetAttribute(const KIDomNode::QName& AttributeName, KVariant& Value)
{
    DomElementAttribute::SPtr    da = FindAttribute(AttributeName);
    if (da != nullptr)
    {
        Value = da->GetValue();
        return STATUS_SUCCESS;
    }

    Value = KVariant();
    return STATUS_OBJECT_NAME_NOT_FOUND;
}

NTSTATUS
DomNode::GetAllAttributeNames(KArray<KIDomNode::QName>& Names)
{
    Names.Clear();
    DomElementAttribute*    currentAttr = _Attributes.PeekHead();
    while (currentAttr != nullptr)
    {
        FQN                 fqn = currentAttr->GetName();
        KIDomNode::QName    qn;

        qn.Name = fqn._Name->c_str();
        qn.Namespace = fqn._Namespace->c_str();

        NTSTATUS status = Names.Append(qn);
        if (!NT_SUCCESS(status))
        {
            return status;
        }

        currentAttr = _Attributes.Successor(currentAttr);
    }

    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::GetChild(const KIDomNode::QName& ChildNodeName, KIDomNode::SPtr& Child, std::int32_t Index)
{
    DomNode::SPtr       child;
    NTSTATUS            status = FindChild(ChildNodeName, child, Index);

    if (!NT_SUCCESS(status))
    {
        Child = nullptr;
        return status;
    }

    return child->GetApiObject(Child);
}

NTSTATUS
DomNode::GetChildValue(const KIDomNode::QName& ChildNodeName, KVariant& Value, std::int32_t Index)
{
    DomNode::SPtr   child;
    NTSTATUS        status = FindChild(ChildNodeName, child, Index);

    if (!NT_SUCCESS(status))
    {
        Value = KVariant();
        return status;
    }

    Value = child->NamedDomValue::GetValue();
    status = Value.Status();
    if (!NT_SUCCESS(status))
    {
        Value = KVariant();
    }

    return status;
}

NTSTATUS
DomNode::GetAllChildren(KArray<KIDomNode::SPtr>& Children)
{
    Children.Clear();

    for (std::uint32_t ix = 0; ix < _Children.size(); ix++)
    {
        KIDomNode::SPtr     childApiObj;
        NTSTATUS            status = _Children[ix]->GetApiObject(childApiObj);
        if (!NT_SUCCESS(status))
        {
            return status;
        }

        status = Children.Append(std::move(childApiObj));
        if (!NT_SUCCESS(status))
        {
            return status;
        }
    }

    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::GetChildren(const KIDomNode::QName& ChildNodeName, KArray<KIDomNode::SPtr>& Children)
{
    Children.Clear();

    for (std::uint32_t ix = 0; ix < _Children.size(); ix++)
    {
        if (_Children[ix]->NamedDomValue::GetName().IsEqual(ChildNodeName))
        {
            KIDomNode::SPtr     childApiObj;
            NTSTATUS            status = _Children[ix]->GetApiObject(childApiObj);
            if (!NT_SUCCESS(status))
            {
                return status;
            }

            status = Children.Append(childApiObj);
            if (!NT_SUCCESS(status))
            {
                return status;
            }
        }
    }

    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::Select(KArray<KIDomNode::SPtr>& Results, KIDomNode::WherePredicate Where, void* Context)
{
    static_cast<void>(Results);
    static_cast<void>(Where);
    static_cast<void>(Context);
    
    return STATUS_NOT_IMPLEMENTED;
}

NTSTATUS
DomNode::FindChild(const KIDomNode::QName& ChildNodeName, DomNode::SPtr& Child, std::int32_t Index)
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
                    return STATUS_SUCCESS;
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
                return STATUS_SUCCESS;
            }
        }
    }

    Child = nullptr;
    return STATUS_OBJECT_NAME_NOT_FOUND;
}

NTSTATUS
DomNode::FindChildCount(KIDomNode::QName& ChildNodeName, std::uint32_t& Count)
{
    Count = 0;

    for (std::uint32_t i = 0; i < _Children.size(); i++)
    {
        if (_Children[i]->NamedDomValue::GetName().IsEqual(ChildNodeName))
        {
            Count++;
        }
    }

    return STATUS_SUCCESS;
}


NTSTATUS
DomNode::FindIndexOfChild(DomNode::SPtr Target, std::uint32_t& Index)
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
            return STATUS_SUCCESS;
        }
    }

    return STATUS_NOT_FOUND;
}


NTSTATUS
DomNode::AddChild(DomNode& NewChild, std::int32_t AtOrBefore)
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
                    return STATUS_SUCCESS;
                }

                currentIndex++;
            }
        }
        return STATUS_OBJECT_NAME_NOT_FOUND;
    }

    // No existing children w/the same name or indexing is not specifed
    _Children.emplace_back(&NewChild);
    return STATUS_SUCCESS;
}
catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }

NTSTATUS
DomNode::RemoveChild(const KIDomNode::QName& ChildNodeName, std::int32_t At)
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
                    return STATUS_SUCCESS;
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
                return STATUS_SUCCESS;
            }
        }
    }

    return STATUS_OBJECT_NAME_NOT_FOUND;
}



DomElementAttribute::SPtr
DomNode::FindAttribute(const KIDomNode::QName& AttributeName)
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

NTSTATUS
DomNode::GetOrCreateQName(const KIDomNode::QName& QName, FQN& Fqn)
{
    return GetRoot().GetOrCreateQName(QName, Fqn);
}

NTSTATUS
DomNode::AddAttribute(DomElementAttribute::SPtr NewAttr)
{
    _Attributes.AppendTail(NewAttr.RawPtr());
    NewAttr->AddRef();                              // #1: Reversed in RemoveAttribute() and ctor()
    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::InternalSetAttribute(const KIDomNode::QName& AttributeName, const KVariant& Value)
{
    FQN         fqn;
    NTSTATUS    status = GetOrCreateQName(AttributeName, fqn);

    if (!NT_SUCCESS(status))
    {
        return status;
    }

    DomElementAttribute::SPtr   da = FindAttribute(AttributeName);
    if (da != nullptr)
    {
        da->SetValue(Value);
        return STATUS_SUCCESS;
    }

    // Create new Attribute instance and add to the collection
    da = _new(KTL_TAG_DOM, GetThisAllocator()) DomElementAttribute(fqn, Value);
    if (da == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    return AddAttribute(da);
}

NTSTATUS
DomNode::RemoveAttribute(const KIDomNode::QName& QName)
{
    DomElementAttribute*    currentAttr = _Attributes.PeekHead();
    while (currentAttr != nullptr)
    {
        if (currentAttr->GetName().IsEqual(QName))
        {
            KFatal(_Attributes.Remove(currentAttr) != nullptr);
            currentAttr->Release();             // #1: Reverses #1 in AddAttribute()
            return STATUS_SUCCESS;
        }
        currentAttr = _Attributes.Successor(currentAttr);
    }

    return STATUS_OBJECT_NAME_NOT_FOUND;
}

NTSTATUS
DomNode::GetApiObject(DomNodeApi::SPtr& Result)
{
    DomNodeApi::SPtr  apiObj;
    if (_ApiObj != nullptr)
    {
        apiObj = _ApiObj->TryGetTarget();
    }

    if (apiObj == nullptr)
    {
        NTSTATUS status = DomNodeApi::Create(GetRoot(), *this, apiObj, GetThisAllocator());
        if (!NT_SUCCESS(status))
        {
            Result = nullptr;
            return status;
        }

        std::mutex&  rootLock = GetRoot().GetGraphLock();
        K_LOCK_BLOCK(rootLock)
        {
            if (_ApiObj == nullptr)
            {
                _ApiObj = apiObj->GetWeakRef();
            }
        }
    }

    Result = std::move(apiObj);
    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::GetApiObject(KIDomNode::SPtr& Result)
{
    DomNodeApi::SPtr    apiObj;
    NTSTATUS            status = GetApiObject(apiObj);
    if (!NT_SUCCESS(status))
    {
        Result = nullptr;
        return status;
    }

    Result = apiObj.RawPtr();
    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::GetApiObject(KIMutableDomNode::SPtr& Result)
{
    DomNodeApi::SPtr    apiObj;
    NTSTATUS            status = GetApiObject(apiObj);
    if (!NT_SUCCESS(status))
    {
        Result = nullptr;
        return status;
    }

    Result = apiObj.RawPtr();
    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::SetName(const KIDomNode::QName& NodeName)
{
    if (!_IsMutable)
    {
        return STATUS_NOT_SUPPORTED;
    }

    FQN         fqn;
    NTSTATUS    status = GetOrCreateQName(NodeName, fqn);

    if (!NT_SUCCESS(status))
    {
        return status;
    }

    NamedDomValue::SetName(fqn);
    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::SetValue(const KVariant& Value)
{
    if (!_IsMutable)
    {
        return STATUS_NOT_SUPPORTED;
    }

    NamedDomValue::SetValue(Value);
    return NamedDomValue::GetValue().Status();
}

NTSTATUS
DomNode::SetValueKtlType(std::uint8_t IsKtlType)
{
    if (!_IsMutable)
    {
        return STATUS_NOT_SUPPORTED;
    }

    _IsValueDefaulted = !IsKtlType;
    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::SetAttribute(const KIDomNode::QName& AttributeName, const KVariant& Value)
{
    if (!_IsMutable)
    {
        return STATUS_NOT_SUPPORTED;
    }
    return InternalSetAttribute(AttributeName, Value);
}

NTSTATUS
DomNode::DeleteAttribute(const KIDomNode::QName& AttributeName)
{
    if (!_IsMutable)
    {
        return STATUS_NOT_SUPPORTED;
    }
    return RemoveAttribute(AttributeName);
}

NTSTATUS
DomNode::AddChild(const KIDomNode::QName& ChildNodeName, KIMutableDomNode::SPtr& UpdatableChildAdded, std::int32_t Index)
{
    if (!_IsMutable)
    {
        return STATUS_NOT_SUPPORTED;
    }
    return CommonAddChild(ChildNodeName, UpdatableChildAdded, Index);
}

NTSTATUS
DomNode::DeleteChild(const KIDomNode::QName& ChildNodeName, std::int32_t Index)
{
    if (!_IsMutable)
    {
        return STATUS_NOT_SUPPORTED;
    }
    return RemoveChild(ChildNodeName, Index);
}

NTSTATUS
DomNode::DeleteChildren(KIDomNode::QName& ChildNodeName)
{
    if (!_IsMutable)
    {
        return STATUS_NOT_SUPPORTED;
    }

    for (auto ix = std::ssize(_Children) - 1; ix >= 0; ix--)
    {
        if (_Children[ix]->NamedDomValue::GetName().IsEqual(ChildNodeName))
        {
            _Children.erase(_Children.begin() + ix);
        }
    }

    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::AppendChild(
    const KIDomNode::QName& ChildNodeName,
    KIMutableDomNode::SPtr& UpdatableChildCreated)
{
    if (!_IsMutable)
    {
        return STATUS_NOT_SUPPORTED;
    }
    return CommonAddChild(ChildNodeName, UpdatableChildCreated);
}

NTSTATUS
DomNode::AddChildDom(DomNode& DomToAdd, std::int32_t Index)
{
    if (!_IsMutable)
    {
        return STATUS_NOT_SUPPORTED;
    }

    if (!DomToAdd.IsDomRoot() || !DomToAdd._IsMutable)
    {
        return STATUS_INVALID_PARAMETER_1;
    }

    struct Local
    {
        NTSTATUS
        static CreateAndMove(DomNode& From, DomNode& Parent, DomNode::SPtr& Result)
        {
            Result = _new(KTL_TAG_DOM, From.GetThisAllocator()) DomNode((DomNode&&)From, Parent);
            if (Result == nullptr)
            {
                return STATUS_INSUFFICIENT_RESOURCES;
            }

            NTSTATUS        status = Result->Status();
            if (!NT_SUCCESS(status))
            {
                Result = nullptr;
            }

            return status;
        }
    };

    // Allocate before transferring ownership from the source DOM.
    try { _Children.reserve(_Children.size() + 1); }
    catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }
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
                    NTSTATUS    status = Local::CreateAndMove(DomToAdd, *this, newChild);
                    if (!NT_SUCCESS(status))
                    {
                        return status;
                    }

                    _Children.insert(_Children.begin() + i, std::move(newChild));
                    return STATUS_SUCCESS;
                }

                currentIndex++;
            }
        }
        return STATUS_OBJECT_NAME_NOT_FOUND;
    }

    // No existing children w/the same name or indexing is not specifed
    NTSTATUS    status = Local::CreateAndMove(DomToAdd, *this, newChild);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    _Children.push_back(std::move(newChild));
    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::SetChildValue(const KIDomNode::QName& ChildNodeName, KVariant& Value, std::int32_t Index)
{
    if (!_IsMutable)
    {
        return STATUS_NOT_SUPPORTED;
    }

    DomNode::SPtr   child;
    NTSTATUS        status = FindChild(ChildNodeName, child, Index);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    child->NamedDomValue::SetValue(Value);
    return child->NamedDomValue::GetValue().Status();
}

NTSTATUS
DomNode::CommonAddChild(const KIDomNode::QName& ChildNodeName, KIMutableDomNode::SPtr& UpdatableChildAdded, std::int32_t Index)
{
    UpdatableChildAdded = nullptr;

    FQN         fqn;
    NTSTATUS    status = GetOrCreateQName(ChildNodeName, fqn);

    if (!NT_SUCCESS(status))
    {
        return status;
    }

    DomNode::SPtr   newChild;

    status = Create(true, fqn, *this, newChild, GetThisAllocator());
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    status = DomNode::AddChild(*newChild, Index);
    if (!NT_SUCCESS(status))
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

NTSTATUS
DomNode::ParserHookBase::OpenElement(
    /* ElementNsLength elements */ wchar_t* ElementNs,
    std::uint32_t  ElementNsLength,
    /* ElementNameLength elements */ wchar_t* ElementName,
    std::uint32_t  ElementNameLength,
    /* null-terminated */ const wchar_t* StartElementSection)
{
    NTSTATUS                status = STATUS_SUCCESS;
    NamedDomValue::FQN      elementName;

    static_cast<void>(StartElementSection);

    status = _DomRoot.GetOrCreateQName(
        ElementNs,
        ElementNsLength,
        ElementName,
        ElementNameLength,
        elementName);

    if (!NT_SUCCESS(status))
    {
        return status;
    }

    DomNode::SPtr    newEle = _ElementFactory(_DomRoot, _CurrentNode.RawPtr(), elementName, _Allocator);

    if (newEle == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (_CurrentNode != nullptr)
    {
        status = _CurrentNode->AddChild(*newEle, -1);
        if (!NT_SUCCESS(status))
        {
            return status;
        }
    }

    _CurrentNode = std::move(newEle);
    _CurrentNodeType = KVariant::KVariantType::Type_KString_SPtr;
    _CurrentNodeTypeDefaulted = true;
    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::ParserHookBase::AddAttribute(
    std::uint8_t HeaderAttributes,    // Set to true if these are the <?xml header attributes
    /* AttributeNsLength elements */ wchar_t* AttributeNs,
    std::uint32_t  AttributeNsLength,
    /* AttributeNameLength elements */ wchar_t* AttributeName,
    std::uint32_t  AttributeNameLength,
    /* ValueLength elements */ wchar_t* Value,
    std::uint32_t  ValueLength)
{
    // Drop header attributes
    if (HeaderAttributes)
    {
        // BUG richhas, xxxxxx, consider what special support there should be for header attributes
        return STATUS_SUCCESS;
    }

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
            return STATUS_SUCCESS;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameLONG) &&
                 (memcmp(KXmlTypeNameLONG, Value, SizeOfKXmlTypeNameLONG * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_LONG;
            _CurrentNodeTypeDefaulted = false;
            return STATUS_SUCCESS;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameULONG) &&
                 (memcmp(KXmlTypeNameULONG, Value, SizeOfKXmlTypeNameULONG * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_ULONG;
            _CurrentNodeTypeDefaulted = false;
            return STATUS_SUCCESS;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameLONGLONG) &&
                 (memcmp(KXmlTypeNameLONGLONG, Value, SizeOfKXmlTypeNameLONGLONG * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_LONGLONG;
            _CurrentNodeTypeDefaulted = false;
            return STATUS_SUCCESS;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameULONGLONG) &&
                 (memcmp(KXmlTypeNameULONGLONG, Value, SizeOfKXmlTypeNameULONGLONG * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_ULONGLONG;
            _CurrentNodeTypeDefaulted = false;
            return STATUS_SUCCESS;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameBOOLEAN) &&
                 (memcmp(KXmlTypeNameBOOLEAN, Value, SizeOfKXmlTypeNameBOOLEAN * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_BOOLEAN;
            _CurrentNodeTypeDefaulted = false;
            return STATUS_SUCCESS;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameDURATION) &&
                 (memcmp(KXmlTypeNameDURATION, Value, SizeOfKXmlTypeNameDURATION * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_KDuration;
            _CurrentNodeTypeDefaulted = false;
            return STATUS_SUCCESS;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameDATETIME) &&
                 (memcmp(KXmlTypeNameDATETIME, Value, SizeOfKXmlTypeNameDATETIME * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_KDateTime;
            _CurrentNodeTypeDefaulted = false;
            return STATUS_SUCCESS;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameURI) &&
                 (memcmp(KXmlTypeNameURI, Value, SizeOfKXmlTypeNameURI * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_KUri_SPtr;
            _CurrentNodeTypeDefaulted = false;
            return STATUS_SUCCESS;
        }
        else if ((ValueLength == SizeOfKXmlTypeNameSTRING) &&
                 (memcmp(KXmlTypeNameSTRING, Value, SizeOfKXmlTypeNameSTRING * sizeof(wchar_t)) == 0))
        {
            _CurrentNodeType = KVariant::KVariantType::Type_KString_SPtr;
            _CurrentNodeTypeDefaulted = false;
            return STATUS_SUCCESS;
        }

        if ((ValueLength >= SizeOfKXmlTypeNameLONG) &&
            (memcmp(KtlXmlTypePrefix, Value, SizeOfKXmlTypeNameLONG * sizeof(wchar_t)) == 0))
        {
            // invalid reserved ktl:<type>
            return STATUS_INVALID_INFO_CLASS;
        }

        // let all other types default to string
    }

    NamedDomValue::FQN      attrName;
    NTSTATUS                status = STATUS_SUCCESS;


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

    if (!NT_SUCCESS(status))
    {
        return status;
    }

    status = _CurrentNode->InternalSetAttribute(
        KIDomNode::QName(attrName._Namespace->c_str(), attrName._Name->c_str()),
        tmp);

    return status;
}

NTSTATUS
DomNode::ParserHookBase::CloseAllAttributes()
{
    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::ParserHookBase::AddContent(
    std::uint32_t  ContentIndex,
    std::uint32_t  ContentType,
    /* ContentLength elements */ wchar_t* ContentText,
    std::uint32_t  ContentLength)
{
    NTSTATUS        status = STATUS_SUCCESS;

    static_cast<void>(ContentIndex);
    static_cast<void>(ContentType);

    _CurrentNode->_IsValueDefaulted = _CurrentNodeTypeDefaulted;

    switch (_CurrentNodeType)
    {
        case KVariant::KVariantType::Type_GUID:
        {
            KStringView     input(ContentText, ContentLength, ContentLength);
            GUID            value;

            if (!input.ToGUID(value))
            {
                status = STATUS_INVALID_PARAMETER_1;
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
                status = STATUS_INVALID_PARAMETER_1;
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
                status = STATUS_INVALID_PARAMETER_1;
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
                status = STATUS_INVALID_PARAMETER_1;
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
                status = STATUS_INVALID_PARAMETER_1;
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
            KFatal(false);
    }

    _CurrentNodeType = KVariant::KVariantType::Type_EMPTY;
    return status;
}

NTSTATUS
DomNode::ParserHookBase::CloseElement(std::uint32_t ElementSectionLength)
{
    static_cast<void>(ElementSectionLength);
    
    // Make allowance for null strings - AddContent() not called for empty elements

    if (_CurrentNodeType == KVariant::KVariantType::Type_KString_SPtr)
    {
        _CurrentNode->_IsValueDefaulted = _CurrentNodeTypeDefaulted;
        _CurrentNode->GetValue() = KVariant::Create(L"", _Allocator);
        NTSTATUS  status = _CurrentNode->GetValue().Status();
        if (!NT_SUCCESS(status))
        {
            return status;
        }
        _CurrentNodeType = KVariant::KVariantType::Type_EMPTY;
    }

    if (_CurrentNodeType != KVariant::KVariantType::Type_EMPTY)
    {
        return STATUS_INVALID_PARAMETER_1;          // Indicate element value error
    }

    _CurrentNode = _CurrentNode->GetParent();
    return STATUS_SUCCESS;
}

NTSTATUS
DomNode::ParserHookBase::Done(std::uint8_t Error)
{
    static_cast<void>(Error);
    return STATUS_SUCCESS;
}

std::uint8_t
DomNode::ParserHookBase::ElementWhitespacePreserved()
{
    return false;
}


//*** DomNodeApi implementation
NTSTATUS
DomNodeApi::Create(DomNode& GraphRoot, DomNode& BackingNode, DomNodeApi::SPtr& Result, KAllocator& Allocator)
{
    // Create a API wrapper object
    Result = _new(KTL_TAG_DOM, Allocator) DomNodeApi(GraphRoot, BackingNode);
    if (Result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    return STATUS_SUCCESS;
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

std::uint8_t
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

std::uint8_t
DomNodeApi::GetValueKtlType()
{
    if (_BackingNode == nullptr)
    {
        return false;
    }

    return _BackingNode->GetValueKtlType();
}

NTSTATUS
DomNodeApi::GetAttribute(const QName& AttributeName, KVariant& Value)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->GetAttribute(AttributeName, Value);
}

NTSTATUS
DomNodeApi::GetAllAttributeNames(KArray<QName>& Names)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->GetAllAttributeNames(Names);
}

NTSTATUS
DomNodeApi::GetChild(const QName& ChildNodeName, KIDomNode::SPtr& Child, std::int32_t Index)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->GetChild(ChildNodeName, Child, Index);
}

NTSTATUS
DomNodeApi::GetChildValue(const QName& ChildNodeName, KVariant& Value, std::int32_t Index)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->GetChildValue(ChildNodeName, Value, Index);
}

NTSTATUS
DomNodeApi::GetAllChildren(KArray<KIDomNode::SPtr>& Children)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->GetAllChildren(Children);
}

NTSTATUS
DomNodeApi::GetChildren(const QName& ChildNodeName, KArray<KIDomNode::SPtr>& Children)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->GetChildren(ChildNodeName, Children);
}

NTSTATUS
DomNodeApi::Select(
    KArray<KIDomNode::SPtr>& Results,
    WherePredicate Where,
    void* Context )
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->Select(Results, Where, Context);
}

NTSTATUS
DomNodeApi::SetName(const QName& NodeName)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->SetName(NodeName);
}

NTSTATUS
DomNodeApi::SetValue(const KVariant& Value)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->SetValue(Value);
}

NTSTATUS
DomNodeApi::SetValueKtlType(std::uint8_t IsKtlType)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->SetValueKtlType(IsKtlType);
}

NTSTATUS
DomNodeApi::SetAttribute(const QName& AttributeName, const KVariant& Value)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->SetAttribute(AttributeName, Value);
}

NTSTATUS
DomNodeApi::DeleteAttribute(const QName& AttributeName)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->DeleteAttribute(AttributeName);
}

NTSTATUS
DomNodeApi::AddChild(const QName& ChildNodeName, KIMutableDomNode::SPtr& UpdatableChildAdded, std::int32_t Index)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->AddChild(ChildNodeName, UpdatableChildAdded, Index);
}

NTSTATUS
DomNodeApi::DeleteChild(const QName& ChildNodeName, std::int32_t Index)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->DeleteChild(ChildNodeName, Index);
}

NTSTATUS
DomNodeApi::DeleteChildren(QName& ChildNodeName)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->DeleteChildren(ChildNodeName);
}

NTSTATUS
DomNodeApi::AppendChild(const QName& ChildNodeName, KIMutableDomNode::SPtr& UpdatableChildCreated)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->AppendChild(ChildNodeName, UpdatableChildCreated);
}

NTSTATUS
DomNodeApi::SetChildValue(const QName& ChildNodeName, KVariant& Value, std::int32_t Index)
{
    if (_BackingNode == nullptr)
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->SetChildValue(ChildNodeName, Value, Index);
}

NTSTATUS
DomNodeApi::AddChildDom(KIMutableDomNode& DomToAdd, std::int32_t Index)
{
    if ((_BackingNode == nullptr) || (((DomNodeApi*)&DomToAdd)->_BackingNode == nullptr))
    {
        return STATUS_INVALID_HANDLE;
    }

    return _BackingNode->AddChildDom(*((DomNodeApi*)(&DomToAdd))->_BackingNode, Index);
}


NTSTATUS
DomNodeApi::GetValue(const KDomPath& Path, KVariant& Value)
{
    std::vector<KDomPath::PToken> ParseOutput;
    NTSTATUS Res = Path.Parse(ParseOutput);
    std::int32_t CurrentArrayIndex = 0;
    if (!NT_SUCCESS(Res))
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
        return STATUS_OBJECT_PATH_INVALID;
    }

    // Check the remaining tokens
    for (std::uint32_t i = 1; i < ParseOutput.size(); i++)
    {
        Qn = QName(ParseOutput[i]._NsPrefix.c_str(), ParseOutput[i]._Ident.c_str());

        switch (ParseOutput[i]._IdentType)
        {
            case KDomPath::eNone:
                return STATUS_INTERNAL_ERROR;
                break;

            case KDomPath::eElement:
            {
                DomNode::SPtr Child;
                NTSTATUS Res1 = CurrentNode->FindChild(Qn, Child, 0);
                if (!NT_SUCCESS(Res1))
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
                    return STATUS_RANGE_NOT_FOUND;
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
                        return STATUS_INVALID_PARAMETER;
                    }
                }

                DomNode::SPtr Child;
                NTSTATUS Res1 = CurrentNode->FindChild(Qn, Child, IndexValue);
                if (!NT_SUCCESS(Res1))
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
    return STATUS_SUCCESS;
}

NTSTATUS
DomNodeApi::GetNode(const KDomPath& Path, KIDomNode::SPtr& TargetNode)
{
    std::vector<KDomPath::PToken> ParseOutput;
    NTSTATUS Res = Path.Parse(ParseOutput);
    std::int32_t CurrentArrayIndex = 0;

    if (!NT_SUCCESS(Res))
    {
        return Res;
    }

    DomNode::SPtr CurrentNode = _BackingNode;
    QName Qn;
    Qn = QName(ParseOutput[0]._NsPrefix.c_str(), ParseOutput[0]._Ident.c_str());
    if (!CurrentNode->NamedDomValue::GetName().IsEqual(Qn))
    {
        return STATUS_OBJECT_PATH_INVALID;
    }

    for (std::uint32_t i = 1; i < ParseOutput.size(); i++)
    {
        Qn = QName(ParseOutput[i]._NsPrefix.c_str(), ParseOutput[i]._Ident.c_str());

        switch (ParseOutput[i]._IdentType)
        {
            case KDomPath::eNone:
                return STATUS_INTERNAL_ERROR;
                break;

            case KDomPath::eElement:
            {
                DomNode::SPtr Child;
                NTSTATUS Res1 = CurrentNode->FindChild(Qn, Child, 0);
                if (!NT_SUCCESS(Res1))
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
                    return STATUS_RANGE_NOT_FOUND;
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
                        return STATUS_INVALID_PARAMETER;
                    }
                }

                DomNode::SPtr Child;
                NTSTATUS Res1 = CurrentNode->FindChild(Qn, Child, IndexValue);
                if (!NT_SUCCESS(Res1))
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
                return STATUS_OBJECT_TYPE_MISMATCH;
            }
            break;
        }
    }

    return CurrentNode->GetApiObject(TargetNode);
}

NTSTATUS
DomNodeApi::GetNodes(const KDomPath& Path, KArray<KIDomNode::SPtr>& ResultSet)
{
    std::vector<KDomPath::PToken> ParseOutput;
    NTSTATUS Res = Path.Parse(ParseOutput);
    if (!NT_SUCCESS(Res))
    {
        return Res;
    }

    DomNode::SPtr CurrentNode = _BackingNode;
    QName Qn;
    Qn = QName(ParseOutput[0]._NsPrefix.c_str(), ParseOutput[0]._Ident.c_str());
    if (!CurrentNode->NamedDomValue::GetName().IsEqual(Qn))
    {
        return STATUS_OBJECT_PATH_INVALID;
    }

    if (ParseOutput.size() < 2)
    {
        return STATUS_OBJECT_PATH_INVALID;
    }

    // Verify the last referenced token is a simple  element name
    if (ParseOutput.back()._IdentType != KDomPath::eElement)
    {
        return STATUS_OBJECT_PATH_INVALID;
    }

    // Get the node parent node by getting the target
    // and then getting its parent.
    KIDomNode::SPtr Temp;
    Res = DomNodeApi::GetNode(Path, Temp);
    if (!NT_SUCCESS(Res))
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

NTSTATUS
DomNodeApi::GetCount(const KDomPath& Path, std::uint32_t& Count)
{
    std::vector<KDomPath::PToken> ParseOutput;
    NTSTATUS Res = Path.Parse(ParseOutput);
    std::int32_t CurrentArrayIndex = 0;
    if (!NT_SUCCESS(Res))
    {
        return Res;
    }

    DomNode::SPtr CurrentNode = _BackingNode;
    QName Qn;
    Qn = QName(ParseOutput[0]._NsPrefix.c_str(), ParseOutput[0]._Ident.c_str());
    if (!CurrentNode->NamedDomValue::GetName().IsEqual(Qn))
    {
        return STATUS_OBJECT_PATH_INVALID;
    }

    std::uint32_t i = 1;
    for ( ; i < ParseOutput.size(); i++)
    {
        Qn = QName(ParseOutput[i]._NsPrefix.c_str(), ParseOutput[i]._Ident.c_str());

        switch (ParseOutput[i]._IdentType)
        {
            case KDomPath::eNone:
                return STATUS_INTERNAL_ERROR;
                break;

            case KDomPath::eElement:
            {
                DomNode::SPtr Child;
                NTSTATUS Res1 = CurrentNode->FindChild(Qn, Child, 0);
                if (!NT_SUCCESS(Res1))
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
                    return STATUS_RANGE_NOT_FOUND;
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
                        return STATUS_INVALID_PARAMETER;
                    }
                }

                DomNode::SPtr Child;
                NTSTATUS Res1 = CurrentNode->FindChild(Qn, Child, IndexValue);
                if (!NT_SUCCESS(Res1))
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
                NTSTATUS Res1 = CurrentNode->GetAttribute(Qn, DummyValue);
                if (NT_SUCCESS(Res1))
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
        return STATUS_SUCCESS;
    }

    // If the target node was just a name, then we have to go back to the parent
    // and use the last name we found and get the count for that name.
    DomNode::SPtr Parent = CurrentNode->_Parent;
    return Parent->FindChildCount(Qn, Count);
}

NTSTATUS
DomNodeApi::GetPath(KString::SPtr& PathToThis)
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
            if (!NT_SUCCESS(node->_Parent->FindIndexOfChild(node, index))) { return STATUS_INTERNAL_ERROR; }
            if (index)
            {
                auto suffix = std::format("[{}]", index);
                path.append(suffix.begin(), suffix.end());
            }
        }
    }
    PathToThis = KString::Create(KStringView(path.c_str()), GetThisAllocator(), true);
    return PathToThis ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;
}
catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }

NTSTATUS
KIDomNode::ValidateNamespaceAttribute(/* null-terminated */ const wchar_t* Namespace)
{
    NTSTATUS status = STATUS_SUCCESS;
    KVariant ns;

    status = GetAttribute(QName(L"xmlns"), ns);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    if (wcscmp((wchar_t*)ns, Namespace) != 0)
    {
        return STATUS_OBJECT_TYPE_MISMATCH;
    }

    return STATUS_SUCCESS;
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
    NTSTATUS        status = KBuffer::Create(InitialSize, _Buffer, GetThisAllocator(), KTL_TAG_DOM);

    if (!NT_SUCCESS(status))
    {
        SetConstructorStatus(status);
        return;
    }

    status = Put(KTextFile::UnicodeBom);
    if (!NT_SUCCESS(status))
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

NTSTATUS
UnicodeOutputStreamImp::Create(
    KDom::UnicodeOutputStream::SPtr& Result,
    KAllocator& Allocator,
    std::uint32_t Tag,
    std::uint32_t InitialSize)
{
    Result = _new(Tag, Allocator) UnicodeOutputStreamImp(InitialSize);
    if (Result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    NTSTATUS    status = Result->Status();
    if (!NT_SUCCESS(status))
    {
        Result = nullptr;
    }

    return status;
}

__inline NTSTATUS
UnicodeOutputStreamImp::GuaranteeSpace(std::uint32_t WCSizeNeeded)
{
    std::uint32_t   sizeNeeded = (WCSizeNeeded * sizeof(wchar_t)) + _NextOffset;

    if (sizeNeeded > _Buffer->QuerySize())
    {
        NTSTATUS    status = _Buffer->SetSize(__max(sizeNeeded, (_Buffer->QuerySize() * 2)), true);
        if (!NT_SUCCESS(status))
        {
            return status;
        }
    }

    return STATUS_SUCCESS;
}

__inline void*
UnicodeOutputStreamImp::NextBufferAddr()
{
    return (std::uint8_t*)(_Buffer->GetBuffer()) + _NextOffset;
}

__inline NTSTATUS
UnicodeOutputStreamImp::AppendToBuffer(/* WCSize elements */ wchar_t* Source, std::uint32_t WCSize)
{
    NTSTATUS    status = GuaranteeSpace(WCSize + 1);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    wchar_t*      base = (wchar_t*)NextBufferAddr();
    std::uint64_t       bytesToDo = WCSize * sizeof(wchar_t);
    KAssert(bytesToDo <= UINT32_MAX);

    KMemCpySafe(base, (std::uint32_t)bytesToDo, Source, (std::uint32_t)bytesToDo);
    _NextOffset += (std::uint32_t)bytesToDo;
    base[WCSize] = 0;

    return STATUS_SUCCESS;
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



NTSTATUS
UnicodeOutputStreamImp::Put(wchar_t Value)
{
    NTSTATUS    status = GuaranteeSpace(1);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    KStringView         output((wchar_t*)NextBufferAddr(), 1);
    KFatal(output.AppendChar(Value));

    _NextOffset += (output.Length() * sizeof(wchar_t));
    KAssert(_NextOffset <= _Buffer->QuerySize());

    return STATUS_SUCCESS;
}

NTSTATUS
UnicodeOutputStreamImp::Put(std::int32_t Value)
{
    NTSTATUS    status = GuaranteeSpace(12);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    KStringView         output((wchar_t*)NextBufferAddr(), 12);
    KFatal(output.FromLONG(Value));

    _NextOffset += (output.Length() * sizeof(wchar_t));
    KAssert(_NextOffset <= _Buffer->QuerySize());

    return STATUS_SUCCESS;
}

NTSTATUS
UnicodeOutputStreamImp::Put(std::uint32_t Value)
{
    NTSTATUS    status = GuaranteeSpace(12);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    KStringView         output((wchar_t*)NextBufferAddr(), 12);
    KFatal(output.FromULONG(Value));

    _NextOffset += (output.Length() * sizeof(wchar_t));
    KAssert(_NextOffset <= _Buffer->QuerySize());
    return STATUS_SUCCESS;
}

NTSTATUS
UnicodeOutputStreamImp::Put(std::int64_t Value)
{
    NTSTATUS    status = GuaranteeSpace(21);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    KStringView         output((wchar_t*)NextBufferAddr(), 21);
    KFatal(output.FromLONGLONG(Value));

    _NextOffset += (output.Length() * sizeof(wchar_t));
    KAssert(_NextOffset <= _Buffer->QuerySize());
    return STATUS_SUCCESS;
}

NTSTATUS
UnicodeOutputStreamImp::Put(std::uint64_t Value)
{
    NTSTATUS    status = GuaranteeSpace(21);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    KStringView         output((wchar_t*)NextBufferAddr(), 21);
    KFatal(output.FromULONGLONG(Value));

    _NextOffset += (output.Length() * sizeof(wchar_t));
    KAssert(_NextOffset <= _Buffer->QuerySize());
    return STATUS_SUCCESS;
}

NTSTATUS
UnicodeOutputStreamImp::Put(GUID& Value)
{
    NTSTATUS    status = GuaranteeSpace(39);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    KStringView         output((wchar_t*)NextBufferAddr(), 39);
    KFatal(output.FromGUID(Value));

    _NextOffset += (output.Length() * sizeof(wchar_t));
    KAssert(_NextOffset <= _Buffer->QuerySize());
    return STATUS_SUCCESS;
}


NTSTATUS
UnicodeOutputStreamImp::Put(/* null-terminated */ const wchar_t* Value)
{
    return AppendToBuffer(const_cast<wchar_t*>(Value), (std::uint32_t)wcslen(Value));
}

NTSTATUS
UnicodeOutputStreamImp::Put(KUri::SPtr Value)
{
    KStringView view = *Value;
    return AppendToBuffer(static_cast<wchar_t*>(view), view.Length());
}


NTSTATUS
UnicodeOutputStreamImp::Put(KString::SPtr Value)
{
    KStringView view = *Value;
    return AppendToBuffer(static_cast<wchar_t*>(view), view.Length());
}

NTSTATUS
UnicodeOutputStreamImp::Put(KDateTime Value)
{
    KString::SPtr tmp;
    NTSTATUS status = Value.ToString(GetThisAllocator(), tmp);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    return AppendToBuffer(static_cast<wchar_t*>(*tmp), tmp->Length());
}

NTSTATUS
UnicodeOutputStreamImp::Put(KDuration Value)
{
    KString::SPtr tmp;
    NTSTATUS status = Value.ToString(GetThisAllocator(), tmp);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    return AppendToBuffer(static_cast<wchar_t*>(*tmp), tmp->Length());
}

NTSTATUS
UnicodeOutputStreamImp::Put(std::uint8_t Value)
{
    KVariant v(Value); // Use the string converter in KVariant for this
    KString::SPtr tmp;
    std::uint8_t b = v.ToString(GetThisAllocator(), tmp);
    if (!b)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    return AppendToBuffer(static_cast<wchar_t*>(*tmp), tmp->Length());
}

//*** KDom static class implementation
NTSTATUS
KDom::CreateEmpty(KIMutableDomNode::SPtr& Result, KAllocator& Allocator, std::uint32_t Tag)
{
    DomRoot::SPtr           result;
    NTSTATUS                status = DomRoot::Create(true, result, Allocator, Tag);
    if (!NT_SUCCESS(status))
    {
        result = nullptr;
    }

    return result->GetApiObject(Result);
}

NTSTATUS
KDom::CreateFromBuffer(
    KBuffer::SPtr Source,
    KAllocator& Allocator,
    std::uint32_t Tag,
    KIMutableDomNode::SPtr& Result)
{
    DomRoot::SPtr           result;
    NTSTATUS                status = DomRoot::Create(true, result, Allocator, Tag);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    status = result->CreateFromBuffer(Source);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    return result->GetApiObject(Result);
}

NTSTATUS
KDom::CreateReadOnlyFromBuffer(
    KBuffer::SPtr Source,
    KAllocator& Allocator,
    std::uint32_t Tag,
    KIDomNode::SPtr& Result)
{
    DomRoot::SPtr           result;
    NTSTATUS                status = DomRoot::Create(false, result, Allocator, Tag);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    status = result->CreateFromBuffer(Source);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    return result->GetApiObject(Result);
}

NTSTATUS
KDom::CloneAs(const KIDomNode::SPtr& Source, KIMutableDomNode::SPtr& Result)
{
    DomNode::SPtr   result = nullptr;
    NTSTATUS        status = STATUS_SUCCESS;

    status = ((DomNodeApi*)(Source.RawPtr()))->GetBackingNode()->CloneAs(true, result);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    return result->GetApiObject(Result);
}

NTSTATUS
KDom::CloneAs(KIDomNode::SPtr& Source, KIDomNode::SPtr& Result)
{
    DomNode::SPtr   result = nullptr;
    NTSTATUS        status;

    status = ((DomNodeApi*)(Source.RawPtr()))->GetBackingNode()->CloneAs(false, result);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    return result->GetApiObject(Result);
}

NTSTATUS
KDom::CloneAs(KIMutableDomNode::SPtr& Source, KIMutableDomNode::SPtr& Result)
{
    KIDomNode::SPtr proxy = Source.RawPtr();
    return CloneAs(proxy, Result);
}


NTSTATUS
KDom::ToStream(const KIDomNode::SPtr& Source, KIOutputStream& Result)
{
    return ((DomNodeApi*)(Source.RawPtr()))->GetBackingNode()->ToStream(Result);
}

NTSTATUS
KDom::ToStream(KIMutableDomNode::SPtr& Source, KIOutputStream& Result)
{
    return ((DomNodeApi*)(Source.RawPtr()))->GetBackingNode()->ToStream(Result);
}

NTSTATUS
KDom::CreateOutputStream(
    KSharedPtr<UnicodeOutputStream>& Result,
    KAllocator& Allocator,
    std::uint32_t Tag,
    std::uint32_t InitialStreamSize)
{
    return UnicodeOutputStreamImp::Create(Result, Allocator, Tag, InitialStreamSize);
}


NTSTATUS
KDom::ToString(
     KIDomNode::SPtr Source,
     KAllocator& Allocator,
    KString::SPtr& String)
{
    if (!Source)
    {
        return STATUS_INVALID_PARAMETER;
    }

    KDom::UnicodeOutputStream::SPtr uioStream;
    NTSTATUS status = KDom::CreateOutputStream(uioStream, Allocator, KTL_TAG_TEST);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    status = KDom::ToStream(Source, *uioStream);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    KBuffer::SPtr uioStreamBuffer = uioStream->GetBuffer();
    if (uioStreamBuffer->QuerySize() == 0)
    {
        return STATUS_INTERNAL_ERROR;
    }

    status = uioStreamBuffer->SetSize(uioStream->GetStreamSize(), true);
    if (!NT_SUCCESS(status))
    {
        return status;
    }

    KStringView xmlStr(static_cast<wchar_t*>(uioStreamBuffer->GetBuffer()), uioStreamBuffer->QuerySize()/2, uioStreamBuffer->QuerySize()/2);
    xmlStr.SkipBOM();

    String = KString::Create(xmlStr, Allocator);
    if (!String)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    return STATUS_SUCCESS;
}

NTSTATUS
KDom::ToString(
     KIMutableDomNode::SPtr Source,
     KAllocator& Allocator,
    KString::SPtr& String)
{
    KIDomNode::SPtr Root = Source.RawPtr();
    return ToString(Root, Allocator, String);
}



NTSTATUS
KDom::FromString(
     KStringView& Src,
     KAllocator& Allocator,
    KIMutableDomNode::SPtr& Dom)
{
    NTSTATUS status;
    if (Src.IsEmpty())
    {
        return STATUS_INVALID_PARAMETER;
    }

    KBuffer::SPtr buf;

    auto const capacity = 2ULL * Src.Length() + 2; // Include the BOM and terminator.
    std::uint32_t allocLength;
    if (__builtin_mul_overflow(capacity, sizeof(wchar_t), &allocLength))
    {
        KInvariant(false);
        return STATUS_INTEGER_OVERFLOW;
    }

    status = KBuffer::Create(allocLength, buf, Allocator);
    if (!NT_SUCCESS(status))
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


NTSTATUS
KDom::FromString(
     KStringView& Src,
     KAllocator& Allocator,
    KIDomNode::SPtr& Dom)
{
    KIMutableDomNode::SPtr tmp;
    NTSTATUS res = FromString(Src, Allocator, tmp);
    if (!NT_SUCCESS(res))
    {
        return res;
    }
    Dom = tmp.RawPtr();
    return STATUS_SUCCESS;
}

