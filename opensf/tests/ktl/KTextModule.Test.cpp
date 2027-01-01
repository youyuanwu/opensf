import std;
import boost.ut;
import opensf.ktl.text;

static_assert(std::is_constructible_v<KStringView, opensf::utf16::counted_string const&>);
static_assert(!std::is_constructible_v<KStringViewA, opensf::utf16::counted_string const&>);

void CheckModuleText(KAllocator& allocator)
{
    using boost::ut::expect;
    using boost::ut::fatal;
    using ktl::status::succeeded;

    wchar_t units[]{L'a', 0, L'b'};
    KStringView view(units, 3, 3);
    auto descriptor = view.ToUNICODE_STRING();
    KWString owned(allocator, descriptor);
    KString::SPtr shared;
    expect(succeeded(KString::Create(shared, allocator, descriptor))) << fatal;
    auto expected = K_DefaultHashFunction(KMemRef(sizeof(units), units));
    expect(K_DefaultHashFunction(view) == expected && K_DefaultHashFunction(owned) == expected);
    expect(K_DefaultHashFunction(shared) == expected && shared->AsView() == owned.AsView());

    KSharedBufferString::SPtr mapped;
    expect(succeeded(KSharedBufferString::Create(mapped, view, allocator))) << fatal;
    units[2] = L'c';
    expect(mapped->AsView() == owned.AsView() && mapped->AsView() != view.AsView());

    KLocalStringA<8> narrow;
    expect(narrow.CopyFrom(KStringViewA("0x1f"))) << fatal;
    std::uint64_t number = 0;
    expect(narrow.ToULONGLONG(number) && number == 31);
}
