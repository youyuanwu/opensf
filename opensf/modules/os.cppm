export module opensf.os;

#if defined(OPENSF_HAS_NATIVE_SERVICES)
export import opensf.os.async_file;
export import opensf.os.child_process;
export import opensf.os.ipc_event;
#endif
#if defined(OPENSF_HAS_DESCRIPTOR_LOOP)
export import opensf.os.descriptor_loop;
#endif
#if defined(OPENSF_HAS_IPC_SOCKET)
export import opensf.os.ipc_socket;
#endif
#if defined(OPENSF_HAS_PROCESS_MONITORING)
export import opensf.os.process_metrics;
export import opensf.os.process_wait;
#endif
export import opensf.os.block_file;
export import opensf.os.diagnostics;
export import opensf.os.environment;
export import opensf.os.error;
export import opensf.os.file;
export import opensf.os.identity;
export import opensf.os.network;
export import opensf.os.process;
export import opensf.os.socket;
export import opensf.os.system;
