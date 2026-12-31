#include "Management/ClusterManager/ImageBuilderProcesses.h"
#include "Common/ProcessUtility.h"
#include "Common/ProcessWait.h"
#include <cerrno>
#include <signal.h>
#include <sys/wait.h>

import std;
import boost.ut;

namespace
{
    using namespace boost::ut;
    using namespace Common;
    using Management::ClusterManager::ImageBuilderProcesses;
    using namespace std::chrono_literals;

    struct Child
    {
        HandleUPtr process;
        pid_t pid = 0;
        ProcessWaitSPtr wait;

        std::future<std::pair<ErrorCode, std::uint32_t>> Wait(TimeSpan timeout = TimeSpan::FromSeconds(5))
        {
            auto done = std::make_shared<std::promise<std::pair<ErrorCode, std::uint32_t>>>();
            wait = ProcessWait::CreateAndStart(Handle(*process, Handle::DUPLICATE()), pid,
                [done](pid_t, ErrorCode const & error, std::uint32_t status) { done->set_value({error, status}); },
                timeout);
            return done->get_future();
        }
    };

    const suite<"ImageBuilderProcesses"> tests = []
    {
        "ImageBuilderProcesses/LaunchUsesExplicitEnvironmentAndArguments"_test = []
        {
            ImageBuilderProcesses processes;
            Child child;
            constexpr wchar_t block[] = L"IB_TEST=two words\0";
            std::vector<wchar_t> env(std::begin(block), std::end(block));
            auto command = ProcessUtility::GetCommandLine(
                L"/bin/sh", LR"(-c "test \"$IB_TEST\" = \"two words\" && test \"$1\" = '/workingDir:two words'" ib /workingDir:"two words")");
            expect(processes.Start(command, env, child.process, child.pid).IsError(ErrorCodeValue::ObjectClosed));
            processes.Enable();
            expect(!processes.Start(L"/no/such/imagebuilder", env, child.process, child.pid).IsSuccess());
            expect(!child.process && child.pid == 0);
            expect(processes.Start(command, env, child.process, child.pid).IsSuccess()) << fatal;
            auto [error, status] = child.Wait().get();
            processes.Finish(child.process, child.pid, !error.IsSuccess());
            expect(error.IsSuccess() && WIFEXITED(status) && WEXITSTATUS(status) == 0);
            expect(!child.process);
        };

        "ImageBuilderProcesses/AbortIsSelectiveAndDisableStopsTheRest"_test = []
        {
            ImageBuilderProcesses processes;
            processes.Enable();
            std::vector<wchar_t> env;
            Child first, second;
            expect(processes.Start(L"/bin/sleep 10", env, first.process, first.pid).IsSuccess()) << fatal;
            auto one = first.Wait();
            expect(processes.Start(L"/bin/sleep 10", env, second.process, second.pid).IsSuccess()) << fatal;
            auto two = second.Wait();
            processes.Abort(first.process->Value);
            auto [error, status] = one.get();
            processes.Finish(first.process, first.pid, !error.IsSuccess());
            expect(error.IsSuccess() && WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL);
            expect(two.wait_for(0s) == std::future_status::timeout);
            processes.Disable();
            auto [otherError, otherStatus] = two.get();
            processes.Finish(second.process, second.pid, !otherError.IsSuccess());
            expect(otherError.IsSuccess() && WIFSIGNALED(otherStatus) && WTERMSIG(otherStatus) == SIGKILL);
            expect(!processes.IsEnabled() && !first.process && !second.process);
        };

        "ImageBuilderProcesses/TimeoutTerminatesAndReapsChild"_test = []
        {
            ImageBuilderProcesses processes;
            processes.Enable();
            std::vector<wchar_t> env;
            Child child;
            expect(processes.Start(L"/bin/sleep 10", env, child.process, child.pid).IsSuccess()) << fatal;
            auto result = child.Wait(TimeSpan::FromMilliseconds(50)).get();
            processes.Finish(child.process, child.pid, !result.first.IsSuccess());
            expect(result.first.IsError(ErrorCodeValue::Timeout));
            auto deadline = std::chrono::steady_clock::now() + 3s;
            while (::kill(child.pid, 0) == 0 && std::chrono::steady_clock::now() < deadline)
                std::this_thread::sleep_for(10ms);
            expect(::kill(child.pid, 0) == -1 && errno == ESRCH);
        };
    };
}
