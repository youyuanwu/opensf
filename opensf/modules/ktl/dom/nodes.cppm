/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.dom:nodes

    Description:
      KTL in-memory Document Object Model framework definitions - XML info set based

    History:
      richhas          12-Jan-2012         Initial version.

--*/

export module opensf.ktl.dom:nodes;
import std;
import opensf.ktl.text;
import :path;

export class KVariant;
export class KIMutableDomNode;

//** Common base abstraction for all KDom-based DOM graph node implementations
//
//   This interface provides read-access to an underlying graph node. Allowance is
//   made for runtime type checking for support of the KIMutableDomNode extension
//   to this interface.
//

//**BUG: richhas, xxxxxx, Consider adding overloads for all methods that take a QName in
//                        such that only the name aspect is passed as a string with the
//                        namespace prefix internally defaulting to null.
export class KIDomNode : public KObject<KIDomNode>, public KShared<KIDomNode>
{
    friend class KShared<KIDomNode>;
    friend void ::_delete<KIDomNode>(KIDomNode*);
    friend class KDomPath;

protected:
    KIDomNode();
    KIDomNode(KIDomNode const&) = delete;
    KIDomNode& operator=(KIDomNode const&) = delete;
    virtual ~KIDomNode();

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<KIDomNode>;
    using CSPtr = KSharedPtr<KIDomNode const>;

    //* Fully qualified KIDomNode name (FQN)
    struct QName
    {
        const wchar_t*     Namespace;
        const wchar_t*     Name;

        QName(const wchar_t* Namespace, const wchar_t* Name)
        {
            this->Namespace = Namespace;
            this->Name = Name;
        }

        QName(const wchar_t* Name)
        {
            // Allow for a the defaulted namespace prefix
            this->Namespace = L"";
            this->Name = Name;
        }

        QName()
        {
            this->Name = nullptr;
            this->Namespace = L"";
        }
    };

    //* Determine if a current KIDomNode instance supports the KIMutableDomNode interface
    //
    //  Returns TRUE is the KIMutableDomNode is supported - see ToMutatableForm()
    //
    virtual bool
    IsMutable() = 0;

    //* Gain access to the KIMutableDomNode interface if it is supported
    //
    //  Returns an empty SPtr is KIMutableDomNode is not supported
    //
    virtual KSharedPtr<KIMutableDomNode>
    ToMutableForm() = 0;

    //* Return the FQN of a DOM graph node
    virtual QName
    GetName() = 0;

    //* Return the value of a DOM graph node
    virtual KVariant&
    GetValue() = 0;

    //* Indicate if the value for element is a well-known KTL type
    virtual bool
    GetValueKtlType() = 0;

    //* Return the value of a specific DOM node attribute's value
    //
    //  Only KVariant of Type_UNICODE_STRING is supported.
    //
    //  Returns: STATUS_OBJECT_NAME_NOT_FOUND is named attribute (AttributeName) does not exist
    //
    virtual ktl::StatusCode
    GetAttribute(/* [in] */ const QName& AttributeName, /* [out] */ KVariant& Value) = 0;

    // Return all of a DOM node's attribute names
    virtual ktl::StatusCode
    GetAllAttributeNames(/* [out] */ KArray<QName>& Names) = 0;

    //BUG: richhas, xxxxxx, TODO: Add support for: Get all attr names AND values

    //* Child node access

    //  Return a child DOM graph node
    //
    //  The first child with the name of ChildNodeName is returned if Index is 0.  The last child with the name
	//  of ChildNodeName is returned if Index is -1. Otherwise the commonly named child at the supplied index
	//  is returned (if present).
    //
    //  Parameters: ChildNodeName - FQN of the designed child node
    //              Index - Specific child element within a commonly named set
    //
    //
    //  Returns:    STATUS_OBJECT_NAME_NOT_FOUND if the requested child (ChildNodeName, Index) does not exist.
    //
    //
    virtual ktl::StatusCode
    GetChild(/* [in] */ const QName& ChildNodeName, /* [out] */ KIDomNode::SPtr& Child, /* [in] */ std::int32_t Index = 0) = 0;


    //* Return a child DOM graph node's value - the first child's value with the name of ChildNodeName is
    //  returned if Index is 0, the last if Index is -1, or the commonly named child's value at the supplied
	//  index is returned (if present).
    //
    virtual ktl::StatusCode
    GetChildValue(/* [in] */ const QName& ChildNodeName, /* [out] */ KVariant& Value, /* [in] */ std::int32_t Index = 0) = 0;

    //* Return all children graph nodes of a current node.
    virtual ktl::StatusCode
    GetAllChildren(/* [out] */ KArray<KIDomNode::SPtr>& Children) = 0;

    //* Return all commonly named children graph nodes of a current node.
    virtual ktl::StatusCode
    GetChildren(/* [in] */ const QName& ChildNodeName, /* [out] */ KArray<KIDomNode::SPtr>& Children) = 0;

    //***BUG: richhas, xxxxxx, TODO: Add: get all names AND values

    //** DOM search support
    //***BUG: richhas; xxxxx; Consider adding support for a form of Select() that takes a predicate function and
    //                        returns an expression graph that could be applied remotely.
    //
    typedef KDelegate<std::uint8_t(
        KIDomNode&,                 // Subject
        void*                       // Predicate context
        )> WherePredicate;

    //* Walk a current dom graph applying a provided WherePredicate; returning a result-set selected by that supplied
    //  predicate.
    //
    //  Returns:    STATUS_NOT_IMPLEMETED
    //
    ktl::StatusCode
    virtual Select(
        /* [out] */ KArray<KIDomNode::SPtr>& Results,
        /* [in] */ WherePredicate Where,
        /* [in][optional] */ void* Context = nullptr) = 0;

    //* Validate the the Dom has the expected xnlns attribute.
    ktl::StatusCode
    ValidateNamespaceAttribute(/* [in][string] */ const wchar_t* Namespace);

    // Path-based functions
    //

    //* Return child node value (node or attribute) via path
    virtual ktl::StatusCode
    GetValue(/* [in] */ const KDomPath& Path, /* [out] */ KVariant& Value) = 0;

    //* Return child node via path
    virtual ktl::StatusCode
    GetNode(/* [in] */ const KDomPath& Path, /* [out] */ KIDomNode::SPtr& Value) = 0;

    //* Return child node via path
    virtual ktl::StatusCode
    GetNodes(/* [in] */ const KDomPath& Path, /* [out] */ KArray<KIDomNode::SPtr>& ResultSet) = 0;

    //* Return the count of nodes at the specified path
    virtual ktl::StatusCode
    GetCount(/* [in] */ const KDomPath& Path, /* [out] */ std::uint32_t& Count) = 0;

    virtual ktl::StatusCode
    GetPath(/* [out] */ KString::SPtr& PathToThis) = 0;
};


//**  Interface representing a node within a DOM graph with allowance for mutation
export class KIMutableDomNode : public KIDomNode
{
    friend class KShared<KIMutableDomNode>;
    friend void ::_delete<KIMutableDomNode>(KIMutableDomNode*);

protected:
    KIMutableDomNode();
    KIMutableDomNode(KIMutableDomNode const&) = delete;
    KIMutableDomNode& operator=(KIMutableDomNode const&) = delete;
    ~KIMutableDomNode() override;

public:
    using SPtr = KSharedPtr<KIMutableDomNode>;
    using CSPtr = KSharedPtr<KIMutableDomNode const>;

    //* Change/Set the FQN of a DOM graph node.
    ktl::StatusCode
    virtual SetName(/* [in] */ const QName& NodeName) = 0;

    //* Change/Set the value of a DOM graph node.
    ktl::StatusCode
    virtual SetValue(/* [in] */ const KVariant& Value) = 0;

    //* Modify element as a well-known KTL type
    ktl::StatusCode
    virtual SetValueKtlType(/* [in] */ bool IsKtlType) = 0;

    //* Add an unique Attribute on a DOM graph node.
    //
    //  Only KVariant of Type_UNICODE_STRING is supported.
    //
    ktl::StatusCode
    virtual SetAttribute(/* [in] */ const QName& AttributeName, /* [in] */ const KVariant& Value) = 0;

    //* Remove an Attribute on a DOM graph node.
    //
    //  Returns: STATUS_OBJECT_NAME_NOT_FOUND is the named attribute is missing
    //
    ktl::StatusCode
    virtual DeleteAttribute(/* [in] */ const QName& AttributeName) = 0;

    //* Create a new child DOM graph node on a current graph node.
    //
    //  If an Index value is provided, the new element is added at that offset within a set of commonly named
    //  graph nodes. If an Index value of -1 (default) is provided, the new child is appended to the such a named
    //  set.
    //
    ktl::StatusCode
    virtual AddChild(/* [in] */ const QName& ChildNodeName, /* [out] */ KIMutableDomNode::SPtr& UpdatableChildAdded, /* [in] */ std::int32_t Index = -1) = 0;

    //* Remove an existing child DOM graph node from a current graph node.
    //
    //  If an Index value is provided, the Index-ith commonly commonly named graph node is removed. If a value of 0 (default)
    //  is provided, the first such named child graph node is removed from such a set. If a value of -1 is provided, the last
	//  such named child graph node is removed from such a set.
    //
    //  Returns: STATUS_OBJECT_NAME_NOT_FOUND is the indexed child identified is missing from the named set
    //
    ktl::StatusCode
    virtual DeleteChild(/* [in] */ const QName& ChildNodeName, /* [in] */ std::int32_t Index = 0) = 0;

    //* Remove all commonly named child DOM graph nodes from a current graph node.
    ktl::StatusCode
    virtual DeleteChildren(/* [in] */ QName& ChildNodeName) = 0;

    //* Add a new child DOM graph node on a current graph node.
    ktl::StatusCode
    virtual AppendChild(
        /* [in] */ const QName& ChildNodeName,
        /* [out] */ KIMutableDomNode::SPtr& UpdatableChildCreated) = 0;

    //* Set the Index-ith commonly named child graph node's value.
	//
	//  If Index is -1, the value from the last commonly named child graph node is set.
    //
    //  Returns: STATUS_OBJECT_NAME_NOT_FOUND is the indexed child identified is missing from the named set
    //
    ktl::StatusCode
    virtual SetChildValue(/* [in] */ const QName& ChildNodeName, /* [in] */ KVariant& Value, /* [in] */ std::int32_t Index = 0) = 0;


    //* Add a DOM and it descendents (DomToAdd) as a child at the specified location (Index)
    //  in the current DomNode. DomToAdd must be a complete DOM (no parent).
    //
    //  If an Index value is provided, the new element is added at that offset within a set of commonly named
    //  graph nodes. If an Index value of -1 (default) is provided, the new child is appended to such a named
    //  set.
    //
    //  Returns: STATUS_OBJECT_NAME_NOT_FOUND - is the indexed child identified is missing from the named
    //                                          identified by DomToAdd's name.
    //           STATUS_INVALID_PARAMETER_1   - DomToAdd is not reference to "complete" DOM
    //
    ktl::StatusCode
    virtual AddChildDom(/* [in] */ KIMutableDomNode& DomToAdd, /* [in] */ std::int32_t Index = -1) = 0;
};
