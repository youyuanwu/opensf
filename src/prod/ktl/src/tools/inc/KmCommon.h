#pragma once
#include <ktl.h>
import opensf.win32.scalars;

void KTestPrintf(const char *Fmt, ...);

typedef
NTSTATUS
(*KU_TEST_CASE)(
    int argc, WCHAR* args[]
    );

//
// An entry to describe a unit test case.
//

typedef struct _KU_TEST_ENTRY {
    PCWSTR          TestCaseName;
    KU_TEST_CASE    TestRoutine;
    PCWSTR          Categories;
    PCWSTR          Help;
} KU_TEST_ENTRY, *PKU_TEST_ENTRY;

typedef const KU_TEST_ENTRY *   PCKU_TEST_ENTRY;

extern const KU_TEST_ENTRY gs_KuTestCases[];
extern const ULONG gs_KuTestCasesSize;

#ifdef KM_LIBRARY
#define ARRAY_SIZE(x)  x ## Size
#else
#define ARRAY_SIZE ARRAYSIZE
#endif

namespace ktl
{
    namespace test
    {
        namespace file
        {
            class TestContext : public KAsyncContextBase {

                K_FORCE_SHARED(TestContext);

            public:

                static NTSTATUS
                Create(/* [out] */ TestContext::SPtr& Context);

                VOID
                Completion(
                    /* [in] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async);

                NTSTATUS
                Wait();

            private:

                KEvent _Event;
                NTSTATUS _Status;
            };

            NTSTATUS
            CreateTestFile(
                /* [in] */ BOOLEAN SparseFile,
                /* [in] */ BOOLEAN IsWriteThrough,
                /* [in] */ BOOLEAN UseFileSystemOnly,
                /* [in] */ ULONGLONG FileSize,
                /* [in] */ ULONG QueueDepth,
                /* [out] */ KWString& TestDirName,
                /* [out] */ KWString& TestFileName,
                /* [out] */ KBlockFile::SPtr& File,
                /* [in][optional] */ LPCWSTR partialFileName = nullptr);
        }
    }
}

