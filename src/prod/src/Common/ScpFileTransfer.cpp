// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScpFileTransfer.h"
#include "Common/Global.h"
#include "Common/StringLiteral.h"
#include "Common/macro.h"
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <libssh2.h>
#include <libssh2_sftp.h>

import std;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.os.error;
import opensf.win32.errors;

namespace Common
{
    StringLiteral const TraceSource("File");

    class ScpSessionManagerSingleton
    {
        DENY_COPY(ScpSessionManagerSingleton)

    public:
        class ScpRequest
        {
            friend class ScpSessionManagerSingleton;

        private:
            std::string peer_;
            std::string src_;
            std::string dest_;
            std::string acct_;
            std::string passwd_;

            bool write_;

            std::binary_semaphore completed_{0};
            ErrorCode error_;
            std::size_t szCopied_;
            std::size_t szSrc_;

        public:
            ScpRequest(const std::string &peer, const std::string &acct, const std::string &passwd, const std::string &src, const std::string &dest, bool write)
            : peer_(peer), src_(src), dest_(dest), acct_(acct), passwd_(passwd), write_(write), error_(ErrorCodeValue::Success), szCopied_(0), szSrc_(0)
            {
            }

            void WaitForCompletion() { completed_.acquire(); }

            void SetCompleted() { completed_.release(); }

            ErrorCode GetError() { return error_; }

            std::size_t GetSrcSize() { return szSrc_; }

            std::size_t GetCopiedSize() { return szCopied_; }
        };

        class ScpWorker
        {
        public:
            explicit ScpWorker(std::shared_ptr<ScpRequest> const & first)
                : peerAddr_(first->peer_), account_(first->acct_), password_(first->passwd_)
            {
                queue_.push(first);
            }

            static std::shared_ptr<ScpWorker> Start(std::shared_ptr<ScpRequest> const & first)
            {
                auto worker = std::make_shared<ScpWorker>(first);
                // The manager may replace a closed worker before its thread finishes cleanup.
                std::thread(ScpWorkerThreadStart, worker).detach();
                return worker;
            }

            bool QueueWork(std::shared_ptr<ScpRequest> const & request)
            {
                {
                    std::lock_guard lock(queueLock_);
                    if (closed_) return false;
                    queue_.push(request);
                }
                ready_.notify_one();
                return true;
            }

        private:
            std::string peerAddr_;
            std::string account_;
            std::string password_;

            int errno_ = 0;
            bool closed_ = false;

            std::mutex queueLock_;
            std::condition_variable ready_;
            std::queue<std::shared_ptr<ScpRequest>> queue_;

            std::shared_ptr<ScpRequest> TakeNext()
            {
                std::unique_lock lock(queueLock_);
                if (!ready_.wait_for(lock, std::chrono::seconds(10), [this] { return !queue_.empty(); }))
                {
                    // Retire under the enqueue lock so a racing caller starts a new worker.
                    closed_ = true;
                    return {};
                }

                auto request = std::move(queue_.front());
                queue_.pop();
                return request;
            }

            static void ScpWorkerThreadCleanup(std::shared_ptr<ScpWorker> const & worker, LIBSSH2_SESSION *session, LIBSSH2_SFTP *sftp_session)
            {
                Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0} is cleaning up with errno {1}.", worker->peerAddr_, worker->errno_);

                if (sftp_session)
                {
                    libssh2_sftp_shutdown(sftp_session);
                }

                if (session)
                {
                    worker->errno_ = libssh2_session_last_errno(session);
                    libssh2_session_disconnect(session, "Shutdown");
                    libssh2_session_free(session);
                }

                // clean up the queue
                std::lock_guard lock(worker->queueLock_);
                worker->closed_ = true;
                while (!worker->queue_.empty())
                {
                    auto pRequest = std::move(worker->queue_.front());
                    worker->queue_.pop();
                    pRequest->error_ = ErrorCodeValue::ObjectClosed;
                    pRequest->SetCompleted();
                }
            }

            static void ScpWorkerThreadStart(std::shared_ptr<ScpWorker> worker)
            {
                const char* ScpTmpFileSuffix = "._sftmp_";

                Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0} Created.", worker->peerAddr_);

                struct addrinfo hints;
                struct addrinfo *peer, *peeriter;
                memset(&hints, 0, sizeof(struct addrinfo));
                hints.ai_family = AF_UNSPEC;
                hints.ai_socktype = SOCK_STREAM;
                int ret = getaddrinfo(worker->peerAddr_.c_str(), "ssh", &hints, &peer);
                if(0 != ret)
                {
                    worker->errno_ = opensf::os::errno_code().value();
                    ScpWorkerThreadCleanup(worker, 0, 0);
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0}: getaddrinfo failed with error: {1}.", worker->peerAddr_, gai_strerror(ret));
                    return;
                }
                int sock = socket(AF_INET, SOCK_STREAM, 0);
                if(-1 == sock)
                {
                    worker->errno_ = opensf::os::errno_code().value();
                    ScpWorkerThreadCleanup(worker, 0, 0);
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0}: socket failed with errno {1}.", worker->peerAddr_, worker->errno_);
                    return;
                }

                bool connected = false;
                struct sockaddr_in *sin;
                peeriter = peer;
                while (peeriter)
                {
                    sin = (struct sockaddr_in *) peeriter->ai_addr;
                    if (connect(sock, (struct sockaddr*)(sin), sizeof(struct sockaddr_in)) == 0)
                    {
                        connected = true;
                        break;
                    }
                    peeriter = peeriter->ai_next;
                }

                if (!connected)
                {
                    worker->errno_ = opensf::os::errno_code().value();
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0}: connect failed with errno {1}.", worker->peerAddr_, worker->errno_);
                    freeaddrinfo(peer);
                    ScpWorkerThreadCleanup(worker, 0, 0);
                    return;
                }
                freeaddrinfo(peer);

                LIBSSH2_SESSION *session = libssh2_session_init();

                if (!session)
                {
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ssh session initialization failed.");
                    worker->errno_ = ENOMEM;
                    ScpWorkerThreadCleanup(worker, 0, 0);
                    return;
                }

                int rc = libssh2_session_handshake(session, sock);

                if (rc) {
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0}: ssh session handshake failed with {1}.", worker->peerAddr_, rc);
                    ScpWorkerThreadCleanup(worker, session, 0);
                    return;
                }

                if (libssh2_userauth_password(session, worker->account_.c_str(), worker->password_.c_str()))
                {
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0}: ssh authentication failed.", worker->peerAddr_);
                    ScpWorkerThreadCleanup(worker, session, 0);
                    return;
                }

                LIBSSH2_SFTP *sftp_session = libssh2_sftp_init(session);
                if (!sftp_session)
                {
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0}: sftp session initialization failed.", worker->peerAddr_);
                    ScpWorkerThreadCleanup(worker, session, sftp_session);
                    return;
                }

                // process the queue items
                while (auto pRequest = worker->TakeNext())
                {
                    Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0} is processing request: Src: {1}, Dest: {2}, Op: {3}",
                                    pRequest->peer_, pRequest->src_, pRequest->dest_,
                                    pRequest->write_ ? "Upload" : "Download");
                    if (pRequest->write_)
                    {
                        struct stat srcinfo;
                        if (stat(pRequest->src_.c_str(), &srcinfo) != 0)
                        {
                            Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to stat source file {0}", pRequest->src_);
                            pRequest->error_.Overwrite(ErrorCodeValue::FileNotFound);
                            pRequest->SetCompleted();
                            continue;
                        }

                        pRequest->szSrc_ = srcinfo.st_size;

                        int srcfile = open(pRequest->src_.c_str(), O_RDONLY | O_CLOEXEC);
                        if (srcfile < 0) {
                            Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to open source file {0}", pRequest->src_);
                            pRequest->error_.Overwrite(ErrorCodeValue::FileNotFound);
                            pRequest->SetCompleted();
                            continue;
                        }

                        std::string tmpdest = pRequest->dest_ + ScpTmpFileSuffix;
                        LIBSSH2_CHANNEL *channel = libssh2_scp_send(session, tmpdest.c_str(), srcinfo.st_mode & 0777, (unsigned long)srcinfo.st_size);
                        if (!channel)
                        {
                            close(srcfile);
                            Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to open scp channel for {0}. {1}", tmpdest, libssh2_session_last_errno(session));
                            pRequest->error_.Overwrite(static_cast<ErrorCodeValue::Enum>(opensf::win32::FromWin32(opensf::win32::PathNotFound)));
                            pRequest->SetCompleted();
                            continue;
                        }

                        char buf[4096];
                        bool internal_failure = false;
                        std::size_t totalsize = 0;
                        do
                        {
                            ssize_t nread = read(srcfile, buf, sizeof(buf));
                            if (nread <= 0) {
                                if (nread < 0 && opensf::os::errno_code() == std::errc::interrupted) continue;
                                break;
                            }
                            char* ptr = buf;
                            do
                            {
                                rc = libssh2_channel_write(channel, ptr, nread);
                                if (rc < 0)
                                {
                                    Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to write scp channel. {0}", libssh2_session_last_errno(session));
                                    pRequest->error_.Overwrite(ErrorCodeValue::SendFailed);
                                    internal_failure = true;
                                    break;
                                }
                                else
                                {
                                    ptr += rc;
                                    nread -= rc;
                                    totalsize += rc;
                                    pRequest->szCopied_ += rc;
                                }
                            } while (nread);
                        } while (!internal_failure);

                        if (srcfile >= 0)
                        {
                            close(srcfile);
                        }

                        libssh2_channel_send_eof(channel);
                        libssh2_channel_wait_eof(channel);
                        libssh2_channel_wait_closed(channel);
                        libssh2_channel_free(channel);

                        if (libssh2_sftp_rename(sftp_session, tmpdest.c_str(), pRequest->dest_.c_str()))
                        {
                            pRequest->error_.Overwrite(ErrorCode::FromErrno(libssh2_sftp_last_error(sftp_session)));
                            pRequest->SetCompleted();
                            continue;
                        }
                        pRequest->SetCompleted();
                    }

                    else // if (pRequest->write_)
                    {
                        std::string tmpdest = pRequest->dest_ + ScpTmpFileSuffix;
                        int destfile = open(tmpdest.c_str(), O_CREAT | O_WRONLY | O_TRUNC | O_CLOEXEC, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
                        if (destfile < 0) {
                            auto error = opensf::os::errno_code();
                            Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to create tmp target file {0}. {1}", tmpdest, error.value());
                            pRequest->error_.Overwrite(ErrorCode::FromErrno(error.value()));
                            pRequest->SetCompleted();
                            continue;
                        }

                        struct stat srcinfo;
                        LIBSSH2_CHANNEL *channel = libssh2_scp_recv(session, pRequest->src_.c_str(), &srcinfo);

                        if (!channel)
                        {
                            close(destfile);
                            Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to open scp channel for {0}. {1}", pRequest->src_, libssh2_session_last_errno(session));
                            pRequest->error_.Overwrite(static_cast<ErrorCodeValue::Enum>(opensf::win32::FromWin32(opensf::win32::PathNotFound)));
                            pRequest->SetCompleted();
                            continue;
                        }
                        pRequest->szSrc_ = srcinfo.st_size;

                        std::size_t got = 0;
                        char buf[4096];
                        while (got < srcinfo.st_size)
                        {
                            int amount = sizeof(buf);

                            if((srcinfo.st_size - got) < amount)
                            {
                                amount = (int)(srcinfo.st_size - got);
                            }

                            rc = libssh2_channel_read(channel, buf, amount);

                            if(rc > 0)
                            {
                                int remaining = rc;
                                char* ptr = buf;
                                do
                                {
                                    ssize_t nwrite = write(destfile, ptr, remaining);
                                    if (nwrite < 0)
                                    {
                                        auto error = opensf::os::errno_code();
                                        if (error == std::errc::interrupted) continue;
                                        Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to write file content");
                                        pRequest->error_.Overwrite(ErrorCode::FromErrno(error.value()));
                                        break;
                                    }
                                    else
                                    {
                                        remaining -= nwrite;
                                        ptr += nwrite;
                                        pRequest->szCopied_ += nwrite;
                                    }
                                } while (remaining != 0);
                            }
                            else if(rc < 0)
                            {
                                auto error = ErrorCode::FromErrno();
                                Trace.WriteInfo(TraceSource, L"SCPCopy", "Failed to read from scp channel {0}", libssh2_session_last_errno(session));
                                pRequest->error_.Overwrite(error);
                                break;
                            }
                            got += rc;
                        }

                        close(destfile);
                        if (rename(tmpdest.c_str(), pRequest->dest_.c_str()) != 0)
                        {
                            pRequest->error_.Overwrite(ErrorCode::FromErrno());
                        }

                        libssh2_channel_send_eof(channel);
                        libssh2_channel_wait_eof(channel);
                        libssh2_channel_wait_closed(channel);
                        pRequest->SetCompleted();

                        libssh2_channel_free(channel);
                    }
                }

                ScpWorkerThreadCleanup(worker, session, sftp_session);
                close(sock);

                Trace.WriteInfo(TraceSource, L"SCPCopy", "ScpCopy worker to {0} Exited.", worker->peerAddr_);
            }
        };

    private:
        friend Global<ScpSessionManagerSingleton> make_global<ScpSessionManagerSingleton>();
        ScpSessionManagerSingleton() = default;

    public:
        static ScpSessionManagerSingleton* GetSingleton()
        {
            static auto singleton = make_global<ScpSessionManagerSingleton>();
            static int rc = libssh2_init(0);
            assert(rc == 0);

            return singleton.get();
        }

        std::shared_ptr<ScpRequest> QueueWork(const std::string & peer, const std::string & acct, const std::string &passwd, const std::string & src, const std::string & dest, bool write)
        {
            auto request = std::make_shared<ScpRequest>(peer, acct, passwd, src, dest, write);
            std::lock_guard lock(apiLock_);
            auto & worker = workers_[peer + ":" + acct + ":" + passwd];
            if (!worker || !worker->QueueWork(request))
            {
                worker = ScpWorker::Start(request);
            }
            return request;
        }

    private:
        std::mutex apiLock_;
        std::map<std::string, std::shared_ptr<ScpWorker>> workers_;
    };

    ErrorCode ScpFileTransfer::Copy(std::wstring const & src, std::wstring const & dest,
        std::wstring const & acct, std::wstring const & pwd)
    {
        bool isWrite = false;
        std::string peerA, acctA, pwdA;
        StringUtility::Utf16ToUtf8(acct, acctA);
        StringUtility::Utf16ToUtf8(pwd, pwdA);

        // for scp copy
        if(src.find(L":/")!=std::wstring::npos || dest.find(L":/")!=std::wstring::npos)
        {
            std::string srcA, destA;
            StringUtility::Utf16ToUtf8(src, srcA);
            StringUtility::Utf16ToUtf8(dest, destA);
            std::replace(srcA.begin(), srcA.end(), '\\', '/');
            std::replace(destA.begin(), destA.end(), '\\', '/');

            auto scpSeparatorPos = destA.find(":/");
            if(scpSeparatorPos == std::string::npos)
            {
                // Preserve the private mode for newly created download directories.
                std::filesystem::path parent;
                for (auto const & component : std::filesystem::path(destA).parent_path())
                {
                    parent /= component;
                    if (::mkdir(parent.c_str(), S_IRWXU) != 0 && !opensf::os::errno_is(std::errc::file_exists))
                    {
                        return ErrorCode::FromErrno();
                    }
                }
            }
            else
            {
                peerA = destA.substr(0, scpSeparatorPos);
                destA = destA.substr(scpSeparatorPos + 1);
                isWrite = true;
            }

            if (!isWrite)
            {
                scpSeparatorPos = srcA.find(":/");
                if(scpSeparatorPos != std::string::npos)
                {
                    peerA = srcA.substr(0, scpSeparatorPos);
                    srcA = srcA.substr(scpSeparatorPos + 1);
                }
            }

            ScpSessionManagerSingleton *pScpSessionManager = ScpSessionManagerSingleton::GetSingleton();

            auto pRequest = pScpSessionManager->QueueWork(peerA, acctA, pwdA, srcA, destA, isWrite);
            pRequest->WaitForCompletion();
            ErrorCode err = pRequest->GetError();

            Trace.WriteInfo(TraceSource, L"SCPCopy", "Finish ScpCopy: src: {0}, dest: {1}, account: {2}, Ret: {3}, SrcSize: {4}, CopiedSize: {5}, Session Id: {6}. ",
                            src, dest, acct, pRequest->GetError(), pRequest->GetSrcSize(), pRequest->GetCopiedSize(), (int) syscall(__NR_gettid));

            return err;
        }
        else
        {
            return ErrorCodeValue::OperationFailed;
        }
    }
}
