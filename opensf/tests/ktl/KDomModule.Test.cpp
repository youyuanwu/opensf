import std;
import boost.ut;
import opensf.ktl.dom;

using boost::ut::expect;
using boost::ut::fatal;
using ktl::status::succeeded;

void CheckDom(KAllocator& allocator)
{
    KIMutableDomNode::SPtr root, first, second;
    expect(succeeded(KDom::CreateEmpty(root, allocator, KTL_TAG_TEST))) << fatal;
    expect(succeeded(root->SetName(L"root"))) << fatal;
    expect(succeeded(root->SetValue(KVariant(false)))) << fatal;
    KDom::UnicodeOutputStream::SPtr stream;
    expect(succeeded(KDom::CreateOutputStream(stream, allocator, KTL_TAG_TEST))) << fatal;
    expect(succeeded(KDom::ToStream(root, *stream))) << fatal;
    expect(*static_cast<const wchar_t*>(stream->GetBuffer()->GetBuffer()) == L'\ufeff') << fatal;
    KString::SPtr xml;
    expect(succeeded(KDom::ToString(root, allocator, xml))) << fatal;
    expect(!xml->HasBOM()) << fatal;
    expect(xml->AsView().contains(L"ktl:BOOLEAN") && xml->AsView().contains(L"FALSE")) << fatal;
    KIDomNode::SPtr decoded;
    expect(succeeded(KDom::FromString(*xml, allocator, decoded))) << fatal;
    expect(decoded->GetValue().Type() == KVariant::Type_BOOLEAN && !static_cast<bool>(decoded->GetValue())) << fatal;
    wchar_t name[] = L"item";
    expect(succeeded(root->AddChild({L"ns", name}, first))) << fatal;
    name[0] = L'X';
    expect(succeeded(root->AddChild({L"ns", L"item"}, second))) << fatal;
    expect(std::wstring_view(first->GetName().Name) == L"item") << fatal;
    expect(first->GetName().Name == second->GetName().Name) << fatal;
}

void CheckDomVariant(KAllocator& allocator)
{
    auto source = KVariant::Create(L"<root xmlns=\"urn:\u03a9\"><item xsi:type=\"ktl:LONG\">42</item></root>",
                                   KVariant::Type_KIMutableDomNode_SPtr, allocator);
    expect(source.Type() == KVariant::Type_KIMutableDomNode_SPtr && !source.IsNull()) << fatal;
    KVariant clone;
    expect(source.CloneTo(clone, allocator)) << fatal;
    KIMutableDomNode::SPtr original = source;
    KIMutableDomNode::SPtr copy = clone;
    expect(succeeded(original->ValidateNamespaceAttribute(L"urn:\u03a9")));
    expect(copy->ValidateNamespaceAttribute(L"urn:\u03a9x") == ktl::status::object_type_mismatch);
    KVariant replacement(std::int32_t{7});
    expect(succeeded(original->SetChildValue(L"item", replacement))) << fatal;
    KVariant value;
    expect(succeeded(copy->GetValue(KDomPath(L"root/item"), value))) << fatal;
    expect(value.Type() == KVariant::Type_LONG && static_cast<std::int32_t>(value) == 42);
    expect(succeeded(original->GetValue(KDomPath(L"root/item"), value))) << fatal;
    expect(value.Type() == KVariant::Type_LONG && static_cast<std::int32_t>(value) == 7);

    auto before = allocator.GetAllocsRemaining();
    auto invalid = KVariant::Create(L"<root></other>", KVariant::Type_KIMutableDomNode_SPtr, allocator);
    expect(!invalid && invalid.Status() == K_STATUS_XML_MISMATCHED_ELEMENT);
    expect(allocator.GetAllocsRemaining() == before);
}
