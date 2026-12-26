// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Hosting2/ProcessActivator.Linux.h"
#include <libcgroup.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <signal.h>
#include <dirent.h>
#include <semaphore.h>
#include <termios.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <pwd.h>
#include <grp.h>

module opensf.hosting.process;

import std;
import opensf.common.tracing;

using namespace std;
using namespace Common;
using namespace Hosting2;
using namespace ServiceModel;

StringLiteral const TraceType_Activator("ProcessActivator");

class ProcessActivatorThreadSingleton
{
    DENY_COPY(ProcessActivatorThreadSingleton)

private:
    class ProcessStartupInfoItem
    {
        friend class ProcessActivatorThreadSingleton;

    private:
        char* filename_;
        char** argv_;
        char** envp_;
        char* workdir_;
        uid_t uid_;
        bool detach_;
        ProcessWait::WaitCallback callback_;

        sem_t sema_;
        ErrorCode error_;
        bool processed_;
        pid_t processId_;

        const ResourceGovernancePolicyDescription * resourceGovernanceDescription_;
        const ServicePackageResourceGovernanceDescription * servicePackageResourceDescription_;
        std::string cgroupName_;

    public:
        ProcessStartupInfoItem(char* filename, char** argv, char** envp, char* workdir, uid_t uid, bool detach, ProcessWait::WaitCallback const & callback, const ResourceGovernancePolicyDescription * resourceGovernanceDescription, const ServicePackageResourceGovernanceDescription * servicePackageResourceDescription, const std::string & cgroupName) :
            filename_(filename), argv_(argv), envp_(envp), workdir_(workdir), uid_(uid), detach_(detach), callback_(callback), resourceGovernanceDescription_(resourceGovernanceDescription), servicePackageResourceDescription_(servicePackageResourceDescription), cgroupName_(cgroupName)
        {
            processed_ = false;
            processId_ = 0;
            sem_init(&sema_, 0, 0);
            error_ = ErrorCodeValue::Success;
        }

        bool IsProcessed()   { return processed_; }

        void SetProcessed()  { processed_ = true; }

        pid_t GetProcessId() { return processId_; }

        void WaitForCompletion()
        {
            int ret = 0;
            do
            {
                ret = sem_wait(&sema_);
            } while (ret != 0 && errno == EINTR);
        }

        void SetCompleted() { sem_post(&sema_); }

        ErrorCode GetError() { return error_; }
    };

public:
    static ProcessActivatorThreadSingleton* GetSingleton()
    {
        static ProcessActivatorThreadSingleton* pSingleton = Create();
        return pSingleton;
    }

    ErrorCode CreateProcess(char* filename, char** argv, char** envp, char* workdir, uid_t uid, bool detach,
      ProcessWait::WaitCallback const & callback, pid_t &processid, const ResourceGovernancePolicyDescription * rg,  const ServicePackageResourceGovernanceDescription * spRg, const std::string cgroupName)
    {
        ProcessStartupInfoItem * item = new ProcessStartupInfoItem(filename, argv, envp, workdir, uid, detach, callback, rg, spRg, cgroupName);

        // push into queue
        pthread_mutex_lock(&queueLock_);
        queue_.push_back(item);
        pthread_mutex_unlock(&queueLock_);

        // ask the Thread to process
        sem_post(&queueSema_);

        // wait till process activation is finished
        item->WaitForCompletion();
        ErrorCode error = item->GetError();
        processid = item->GetProcessId();

        pthread_mutex_lock(&queueLock_);
        queue_.remove(item);
        pthread_mutex_unlock(&queueLock_);
        delete item;

        return error;
    }

private:
    sem_t queueSema_;
    pthread_mutex_t queueLock_;
    list<ProcessStartupInfoItem *> queue_;

    ProcessActivatorThreadSingleton()
    {
        pthread_mutex_init(&queueLock_, NULL);
        sem_init(&queueSema_, 0, 0);

        // start the Thread
        int err;
        pthread_t pthread;
        pthread_attr_t attr;

        err = pthread_attr_init(&attr);
        _ASSERTE(err == 0);

        err = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
        _ASSERTE(err == 0);

        err = pthread_create(&pthread, &attr, ThreadStart, this);
        _ASSERTE(err == 0);

        err = pthread_attr_destroy(&attr);
        _ASSERTE(err == 0);
    }

    static ProcessActivatorThreadSingleton* Create()
    {
        ProcessActivatorThreadSingleton* pSingleton = new ProcessActivatorThreadSingleton();

        return pSingleton;
    }

    static void* ThreadStart(void* arg)
    {
        ProcessActivatorThreadSingleton *pObj = (ProcessActivatorThreadSingleton*)arg;
        ProcessWaitSPtr pwait;

        while(true) {
            int ret = 0;
            do {
                ret = sem_wait(&pObj->queueSema_);
            } while (ret != 0 && errno == EINTR);

            pthread_mutex_lock(&pObj->queueLock_);
            ProcessStartupInfoItem *item = 0;
            for (auto i = pObj->queue_.begin(); i != pObj->queue_.end(); ++i)
            {
                if (!(*i)->IsProcessed())
                {
                    item = (*i);  break;
                }
            }
            pthread_mutex_unlock(&pObj->queueLock_);

            if (item)
            {
                // get gid in parent to avoid deadlock
                long ngroups_max;
                ngroups_max = sysconf(_SC_NGROUPS_MAX);
                struct passwd pwd;
                struct passwd *pw;
                int bufsz = sysconf(_SC_GETPW_R_SIZE_MAX);
                bufsz = bufsz > 0 ? bufsz : 1024;
                char* buf = new char[bufsz];
                gid_t *groups = new gid_t[ngroups_max];
                int ngroups = ngroups_max;
                pid_t pID, ppid;
                ProcessWait::WaitCallback exitCallback = item->callback_;
                struct cgroup *cgroupObj = nullptr;

                int ret = getpwuid_r(item->uid_, &pwd, buf, bufsz, &pw);
                if ( 0 != ret || pw == 0)
                {
                    TraceWarning(TraceTaskCodes::Hosting, TraceType_Activator,
                                 "ProcessActivator failed to get uid info for {0}. return: {1}, errno: {2}",
                                 item->uid_, ret, errno);
                    item->error_.Overwrite(ErrorCodeValue::OperationFailed);
                    goto Cleanup;
                }

                ret = getgrouplist(pw->pw_name, pw->pw_gid, (gid_t *) groups, &ngroups);
                if (ret == -1)
                {
                    TraceWarning(TraceTaskCodes::Hosting, TraceType_Activator,
                                 "ProcessActivator failed to get groups for {0}, return: {1}, errno: {2}",
                                 item->uid_, ret, errno);
                    item->error_.Overwrite(ErrorCodeValue::OperationFailed);
                    goto Cleanup;
                }

                ProcessWait::Setup(); // Must be called before first process creation

                if (!item->cgroupName_.empty())
                {
                    auto error = ProcessActivator::CreateCgroup(item->cgroupName_, item->resourceGovernanceDescription_, item->servicePackageResourceDescription_, &cgroupObj);
                    if (error)
                    {
                        TraceWarning(TraceTaskCodes::Hosting, TraceType_Activator,
                                     "Cgroup setup failed for {0} with error {1}, description of error if available {2}",
                                     item->cgroupName_, error, cgroup_get_last_errno());
                        item->error_.Overwrite(ErrorCodeValue::OperationFailed);
                        goto Cleanup;
                    }
                    else
                    {
                        TraceInfo(TraceTaskCodes::Hosting, TraceType_Activator,
                                     "Cgroup setup success for {0}",
                                     item->cgroupName_);
                    }
                }

                ppid = getpid();
                pID = fork();
                if (pID == 0)  // child
                {
                    //add the process to the appropriate cgroup
                    if (cgroupObj)
                    {
                        auto error = cgroup_attach_task_pid(cgroupObj, getpid());
                        if (error)
                        {
                            TraceWarning(TraceTaskCodes::Hosting, TraceType_Activator,
                                 "Cgroup process attach failed for {0} with error {1}, description of error if available {2}",
                                 item->cgroupName_, error, cgroup_get_last_errno());
                            abort();
                        }
                    }
                    if(item->workdir_)
                    {
                        DIR* dir = opendir(item->workdir_);
                        if(dir)
                        {
                            closedir(dir);
                            chdir(item->workdir_);
                        }
                    }

                    // make it session leader
                    setsid();

                    // setup pseudo tty
                    int fdm, fds;
                    char* pts_name;
                    fdm = posix_openpt(O_RDWR);
                    if (fdm < 0 || unlockpt(fdm) < 0
                        || (pts_name = ptsname(fdm)) == 0
                        || (fds = open(pts_name, O_RDWR)) == 0
                        || ioctl(fds, TIOCSCTTY, NULL) < 0)
                    {
                        TraceWarning(TraceTaskCodes::Hosting, TraceType_Activator, "ProcessActivator: setup ptty failed with error {0}", errno);
                        abort();
                    }

                    if (dup2(fds, STDIN_FILENO) < 0)
                    {
                        TraceWarning(TraceTaskCodes::Hosting, TraceType_Activator, "ProcessActivator: dup stdio failed with error {0}", errno);
                        abort();
                    }

                    // set gid and groups
                    if (setgid(pw->pw_gid) == -1)
                    {
                        TraceWarning(TraceTaskCodes::Hosting, TraceType_Activator, "ProcessActivator: setgid failed with error {0}", errno);
                        abort();
                    }
                    if (0 == getuid() || 0 == geteuid())
                    {
                        if (setgroups(ngroups, groups) == -1)
                        {
                            TraceWarning(TraceTaskCodes::Hosting, TraceType_Activator, "ProcessActivator: setgroups failed with error {0}", errno);
                            abort();
                        }
                    }

                    // setuid
                    if(item->uid_ && setuid(item->uid_) != 0)
                    {
                        TraceWarning(TraceTaskCodes::Hosting, TraceType_Activator, "ProcessActivator: setuid failed with error {0}", errno);
                        abort();
                    }

                    if (!item->detach_)
                    {
                        // if parent exits, signal SIGKILL
                        prctl(PR_SET_PDEATHSIG, SIGKILL);
                        if (ppid != getppid()) abort();
                    }

                    // umask
                    //umask(0002);

                    // execute
                    auto retv=execve(item->filename_, item->argv_, item->envp_);
                    TraceInfo(TraceTaskCodes::Hosting, TraceType_Activator, "ProcessActivator: execve failed to start {0}. ret={1}, err={2}", item->filename_, retv, errno);

                    // in case execve fails
                    abort();
                }

                // parent
                if (pID < 0)  // failed to fork
                {
                    item->error_.Overwrite(ErrorCodeValue::OperationFailed);
                    TraceWarning(TraceTaskCodes::Hosting, TraceType_Activator, "fork failed. err={0}.", errno);
                    goto Cleanup;
                }

                item->error_.Overwrite(ErrorCodeValue::Success);
                item->processId_ = pID;

                pwait = ProcessWait::Create();
                pwait->StartWait(
                    pID,
                    [pwait, exitCallback](pid_t pid, ErrorCode const & waitResult, DWORD exitCode)
                    {
                        TraceInfo(TraceTaskCodes::Hosting, TraceType_Activator, "wait callback called for process {0}, waitResult={1}, exitCode={2}", pid, waitResult, exitCode);
                        DWORD signalCode = WTERMSIG(exitCode);
                        if (signalCode == SIGINT)
                        {
                            exitCode = STATUS_CONTROL_C_EXIT;
                        }
                        else if (signalCode == SIGKILL)
                        {
                            exitCode = ProcessActivator::ProcessDeactivateExitCode;
                        }
                        exitCallback(pid, waitResult, exitCode);
                    });

Cleanup:
                delete[] buf;
                delete[] groups;
                if (cgroupObj)
                {
                    cgroup_free(&cgroupObj);
                }

                // no matter success or not, it has been processed.
                item->processed_ = true;
                sem_post(&item->sema_);
            }
        }
    }
};

ErrorCode Hosting2::StartProcess(
    char * filename, char ** argv, char ** envp, char * workdir, uid_t uid, bool detach,
    ProcessWait::WaitCallback const & callback, pid_t & processId,
    ResourceGovernancePolicyDescription const * resourceGovernance,
    ServicePackageResourceGovernanceDescription const * packageGovernance,
    string const & cgroupName)
{
    return ProcessActivatorThreadSingleton::GetSingleton()->CreateProcess(
        filename, argv, envp, workdir, uid, detach, callback, processId,
        resourceGovernance, packageGovernance, cgroupName);
}
