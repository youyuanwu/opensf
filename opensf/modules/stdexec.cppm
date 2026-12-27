module;

#include <stdexec/execution.hpp>
#include <exec/async_scope.hpp>
#include <exec/start_detached.hpp>
#include <exec/static_thread_pool.hpp>
#include <exec/task.hpp>

export module opensf.stdexec;

// Keep the SDK's sender and task types identical to the header-only API.
export namespace stdexec
{
    using ::stdexec::completion_signatures;
    using ::stdexec::connect;
    using ::stdexec::connect_result_t;
    using ::stdexec::continues_on;
    using ::stdexec::env_of_t;
    using ::stdexec::get_env;
    using ::stdexec::get_stop_token;
    using ::stdexec::inline_scheduler;
    using ::stdexec::inplace_stop_source;
    using ::stdexec::inplace_stop_token;
    using ::stdexec::just;
    using ::stdexec::just_error;
    using ::stdexec::just_stopped;
    using ::stdexec::let_value;
    using ::stdexec::on;
    using ::stdexec::operation_state;
    using ::stdexec::operation_state_tag;
    using ::stdexec::prop;
    using ::stdexec::read_env;
    using ::stdexec::receiver;
    using ::stdexec::receiver_tag;
    using ::stdexec::run_loop;
    using ::stdexec::schedule;
    using ::stdexec::scheduler;
    using ::stdexec::sender;
    using ::stdexec::sender_in;
    using ::stdexec::sender_tag;
    using ::stdexec::sender_to;
    using ::stdexec::set_error;
    using ::stdexec::set_error_t;
    using ::stdexec::set_stopped;
    using ::stdexec::set_stopped_t;
    using ::stdexec::set_value;
    using ::stdexec::set_value_t;
    using ::stdexec::start;
    using ::stdexec::starts_on;
    using ::stdexec::stop_callback_for_t;
    using ::stdexec::stop_token_of_t;
    using ::stdexec::sync_wait;
    using ::stdexec::then;
    using ::stdexec::upon_error;
    using ::stdexec::upon_stopped;
    using ::stdexec::when_all;
    using ::stdexec::write_env;
}

export namespace experimental::execution
{
    using ::exec::async_scope;
    using ::exec::start_detached;
    using ::exec::static_thread_pool;
    using ::exec::task;
}

export namespace exec = experimental::execution;
