module;

#include "../../include/opensf/ipc_event_handle.h"

export module opensf.os.ipc_event;
import std;

export namespace opensf::os::ipc_event
{
    using ::opensf::os::ipc_event::handle;
    using ::opensf::os::ipc_event::invalid_handle;

    // The caller owns the event. Linux peers exchange descriptors; Windows peers can use a name.
    std::expected<handle, std::error_code> create(wchar_t const * name = nullptr) noexcept;
    std::error_code signal(handle event) noexcept;
    std::error_code close(handle event) noexcept;

    class service
    {
    public:
        service();
        ~service();

        // Each accepted wait owns a duplicate and completes once on the service thread.
        // A setup error is returned directly, without invoking the callback.
        std::error_code async_wait(handle event, std::function<void(std::error_code)> done,
            std::stop_token stop = {});

    private:
        struct impl;
        std::unique_ptr<impl> impl_;
    };
}
