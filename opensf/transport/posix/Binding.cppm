export module opensf.transport.binding:backend;
import ssc.tls.openssl;

namespace opensf::transport::credentials
{
    export using native_binding = ssc::tls::openssl::binding;
}
