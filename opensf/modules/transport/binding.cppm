export module opensf.transport.binding;
export import :backend;
import std;

export namespace opensf::transport::credentials
{
    class binding
    {
    public:
        explicit binding(native_binding value) : value_(std::move(value)) {}

    private:
        friend struct binding_access;
        native_binding value_;
    };

    struct binding_access
    {
        static native_binding const & get(binding const & value) { return value.value_; }
    };
}
