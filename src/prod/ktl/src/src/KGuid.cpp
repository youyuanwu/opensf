module opensf.ktl.types;

extern "C++" void KGuid::CreateNew()
{
    Set(opensf::new_guid());
}
