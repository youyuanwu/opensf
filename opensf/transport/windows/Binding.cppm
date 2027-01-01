export module opensf.transport.binding:backend;
import ssc.tls.schannel;

namespace opensf::transport::credentials
{
    export using native_binding = ssc::tls::schannel::binding;
}
