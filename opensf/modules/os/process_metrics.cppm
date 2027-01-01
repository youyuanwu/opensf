export module opensf.os.process_metrics;
import std;

export namespace opensf::os
{
    // Memory sizes are in bytes. Data is the native throttle counter:
    // data and stack on Linux, process commit charge on Windows.
    struct process_metrics
    {
        std::size_t virtual_size;
        std::size_t resident_size;
        std::size_t data_size;
        std::size_t peak_virtual_size;
        std::size_t peak_resident_size;
        std::uint32_t thread_count;
    };

    class process_metrics_reader
    {
    public:
        process_metrics_reader() noexcept;
        ~process_metrics_reader();
        process_metrics_reader(process_metrics_reader const &) = delete;
        process_metrics_reader & operator=(process_metrics_reader const &) = delete;

        std::error_code open() noexcept;
        // The throttle samples data size without collecting peaks or thread counts.
        std::expected<std::size_t, std::error_code> data_size() const noexcept;
        std::expected<process_metrics, std::error_code> read() const;

    private:
        std::intptr_t handle_;
    };
}
