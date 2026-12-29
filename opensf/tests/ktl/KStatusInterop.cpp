#include <KtlStatus.h>
#include <ntdef.h>
#include <ntstatus.h>
#include <kstatus.h>
#include <type_traits>

static_assert(std::is_same_v<ktl::StatusCode, NTSTATUS>);

#define KTL_STATUS(name, legacy, bits) \
    static_assert(ktl::status::name == legacy); \
    static_assert(ktl::status::succeeded(ktl::status::name) == NT_SUCCESS(legacy)); \
    static_assert(ktl::status::is_error(ktl::status::name) == NT_ERROR(legacy));
#include <KtlStatus.def>
#undef KTL_STATUS

static_assert(KtlStatusCode(STATUS_SEVERITY_ERROR, FacilityLogger, 1) == K_STATUS_LOG_STRUCTURE_FAULT);
static_assert(KtlStatusFacilityCode(K_STATUS_LOG_STRUCTURE_FAULT) == FacilityLogger);
static_assert(ktl::status::succeeded(K_STATUS_NOT_STARTED));
static_assert(ktl::status::is_error(K_STATUS_SHUTDOWN_PENDING));
