export module opensf.os.process_wait;
import std;

export namespace opensf::os::process_wait
{
    // Reap only this child. Preserve the raw wait status; a running child
    // reports resource_unavailable_try_again and a non-child reports no_child_process.
    std::expected<int, std::error_code> try_reap(std::int32_t pid) noexcept;

    class service
    {
    public:
        // SIGCHLD can coalesce: check every registered child on each notification.
        explicit service(std::function<void()> children_changed);
        ~service();

        // Observe exit without reaping or requiring parentage. Setup failures
        // return directly; accepted waits complete once on the service thread.
        std::error_code async_wait(std::int32_t pid, std::function<void(std::error_code)> done,
            std::stop_token stop = {});

    private:
        struct impl;
        std::unique_ptr<impl> impl_;
    };
}
