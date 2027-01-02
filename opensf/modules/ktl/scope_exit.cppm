export module opensf.ktl.scope_exit;
import std;

export namespace ktl
{
    template<class F>
    class [[nodiscard]] ScopeExit
    {
    public:
        explicit ScopeExit(F cleanup) : cleanup_(std::move(cleanup)) {}
        ScopeExit(ScopeExit const&) = delete;
        ScopeExit& operator=(ScopeExit const&) = delete;
        ~ScopeExit() { cleanup_(); }

    private:
        F cleanup_;
    };
}
