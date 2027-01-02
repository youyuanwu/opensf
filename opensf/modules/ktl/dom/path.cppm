/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.dom:path

    Description:
      Kernel Tempate Library (KTL): KDomPath

      Path helper/parser for KDom-related objects.

    History:
      raymcc          26-Jul-2012         Initial version.

--*/

export module opensf.ktl.dom:path;
import std;
import opensf.ktl.status;

export class KDomPath
{
    void* operator new(std::size_t) = delete;
    void operator delete(void*) = delete;
    KDomPath(KDomPath const&) = delete;
    KDomPath& operator=(KDomPath const&) = delete;

public:
    static constexpr std::uint32_t MaxIndices = 3;

    // KDomPath constructor
    //
    // This is the only usable/public function in the class.  The rest is hidden and for private
    // use by DOM implementations.
    //
    // The caller can specifiy a literal path, or a parameterized path for arrays.
    //
    //  Dom->GetValue(KDomPath(L"a/b/c"), Val);                 Value at element
    //  Dom->GetValue(KDomPath(L"a/b/c[]", ix), Val);           Value from an array of 'c'
    //  Dom->GetValue(KDomPath(L"a/b/c[]/d[]", ix, ix2), Val);  Value from two-level array of 'c' and 'd'
    //  Dom->GetValue(KDomPath(L"a/b/c/@x"), Val);              Value from an attribute
    //  Dom->GetValue(KDomPath(L"ns1:a/ns2:b/c/@ns3:x"), Val);  Value based on namespace prefixes
    //
    //  Notes:
    //      (a) Arrays can exist up to three levels in this implementation.
    //      (b) Namespace prefixes are tested literally as tokens and do not do real-time namespace lookup/matching.
    //
    //
    KDomPath(/* [in] */ const wchar_t* RawPath, std::int32_t Index1 = -1, std::int32_t Index2 = -1, std::int32_t Index3 = -1)
    {
        _RawPath = RawPath;
        _Indices[0] = Index1;
        _Indices[1] = Index2;
        _Indices[2] = Index3;
    }

    ~KDomPath() {}

    // The content below this is only used by code that needs to invoke the parser (DOM etc.), not end-user callers.
    //
    enum { eNone = 0, eElement = 1, eArrayElement = 2, eAttribute = 3 };

    struct PToken
    {
        std::wstring _Ident;
        std::wstring _NsPrefix;
        std::uint32_t _IdentType = eElement;
        std::int32_t _LiteralIndex = -1;
    };


    ktl::StatusCode Parse(std::vector<PToken>& output) const;

    const wchar_t* _RawPath;
    std::int32_t    _Indices[MaxIndices];
};
