
#ifndef UNITCAKE_OSHANDLEMANAGER_H
#define UNITCAKE_OSHANDLEMANAGER_H

#if defined(_WIN32)
#include <windows.h>
#endif
#include <vector>
#include <string>
#include <unordered_set>
#include <iostream>
#include <cstdio>
#if defined(__linux__)
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <csignal>
#endif

enum OnError{
    CLEANUP, PANIC
};
template <typename T>
class OSHandleManager{
    std::unordered_set<T> handleList_;
    std::unordered_set<T> processList_;
    Optional<T> jobHandle_{};
public:
    OSHandleManager() = default;
    OSHandleManager(const OSHandleManager&) = delete;
    OSHandleManager& operator=(const OSHandleManager&) = delete;
    ~OSHandleManager(){
        releaseAllHandles();
    }
    static bool isError(T handle){
#if defined(_WIN32)
        return handle == INVALID_HANDLE_VALUE || handle == NULL;
#else
        return handle == -1;
#endif
    };
    void releaseHandle(T handle, bool erase = true){
#if defined(_WIN32)
        guardSuccess(CloseHandle(handle), OnError::PANIC, "Could not close handle. Killing this process and all registered child processes.");
#else
        guardSuccess(close(handle) != -1, OnError::PANIC, "Could not close handle. Killing this process and all registered child processes.");
#endif
        if(erase) handleList_.erase(handle);
    }
    void releaseProcess(T handle, bool erase = true){
        bool isRegisteredProcess = processList_.find(handle) != processList_.end();
        if(isRegisteredProcess && erase == false){
            std::cerr << "Tried to terminate a process owned by OSHandleManager, without deregistering it.";
            releaseAllProcesses();
            std::exit(1);
        }

#if defined(_WIN32)
        if(isRegisteredProcess && jobHandle_.isNullOpt()){
            std::cerr << "Asked to terminate a registered process without a job assigned to OSHandleManager. Administrator action may be needed.";
            processList_.erase(handle);
            releaseAllProcesses();
            std::exit(1);
        }
        if(!isRegisteredProcess && !GetProcessId(handle)){
            std::cerr << "Non process handle passed to OSHandleManager to terminate. Administrator action may be needed.";
            releaseAllProcesses();
            std::exit(1);
        }

        if(isRegisteredProcess && !jobHandle_.isNullOpt()){
            BOOL inJob = FALSE;
            if(!IsProcessInJob(handle, jobHandle_.getVal(), &inJob)){
                std::cerr << "IsProcessInJob failed. Trying to terminate process anyway.";
            }
            if(inJob == TRUE){
                if(!TerminateJobObject(jobHandle_.getVal(), 1)){
                    std::cerr << "Could not terminate job. Administrator action may be needed.";
                    processList_.erase(handle);
                    releaseAllProcesses();
                    std::exit(1);
                }
            }else{
                std::cerr << "Asked to terminate a registered process, without the correct job assigned. Administrator action may be needed.";
                processList_.erase(handle);
                releaseAllProcesses();
                std::exit(1);
            }

        }
        if(!isRegisteredProcess){
            if(!TerminateProcess(handle, 1)){
                std::cerr << "Failed to terminate process that OSHandleManager doesn't own." << std::endl;
                releaseAllProcesses(); //Safe to call, since isRegisteredProcess is by definition true for all released processes.
                std::exit(1);
            }
        }

        DWORD wait_result = WaitForSingleObject(handle, INFINITE);
        if(wait_result != WAIT_OBJECT_0){
            std::cerr << "The wait on the child process to terminate failed. Administrator action may be needed." << std::endl;
            if(!isRegisteredProcess){
                std::cerr << "Failed to wait on a process to terminate that OSHandleManager doesn't own." << std::endl;
            }else{
                processList_.erase(handle);
            }
            releaseAllProcesses();
            std::exit(1);
        }
#else
        siginfo_t info = {};
        if(waitid(P_PID, handle, &info, WEXITED | WNOHANG | WNOWAIT) != 0 && errno == ECHILD){
            std::cerr << "Asked to terminate a process that isn't a child. Administrator action may be needed." << std::endl;
            if(!isRegisteredProcess){
                releaseAllProcesses();
            }
            std::exit(1);
        }
        int status = 0;
        int sign = jobHandle_.isNullOpt() ? 1 : -1;
        if(!jobHandle_.isNullOpt() && !getpgid(handle) == handle){
            std::cerr << "OSHandleManager has process group assigned, but is asked to release a process that isn't job group leader."
                      << "Terminating process without terminating process group." << std::endl;
            sign = 1;
        }
        if(kill(sign * handle, SIGKILL) == -1){
            std::cerr << "Could not terminate child. Administrator action may be needed." << std::endl;
            if(!isRegisteredProcess){
                std::cerr << "Failed to terminate process that OSHandleManager doesn't own." << std::endl;
                releaseAllProcesses();
            }
            std::exit(1);
        };
        int waitStatus = 0;
        while(true){
            waitStatus = waitpid(handle, &status, 0);
            if(waitStatus == -1 && errno == EINTR) continue;
            if(waitStatus == -1){
                std::cerr << "The wait on the child process to terminate failed. Administrator action may be needed." << std::endl;
                if(!isRegisteredProcess){
                    std::cerr << "Failed to wait on a process to terminate that OSHandleManager doesn't own." << std::endl;
                    releaseAllProcesses();
                }
                std::exit(1);
            }
            break;
        }
#endif
        if(erase) processList_.erase(handle);
    }
    void releaseAllProcesses(){
        std::vector<T> keys;
        keys.reserve(processList_.size());
        for(const auto& entry : processList_) keys.push_back(entry);

        for(const T& handle : keys){
            releaseProcess(handle);
        }
    }
    void releaseAllHandles(){
        releaseAllProcesses();
        for(const T& handle : handleList_){
            releaseHandle(handle, false);
        }
        handleList_.clear();
        jobHandle_ = Optional<T>();
    }

    ///@throws -1 if handle is an error and onError == OnError::Cleanup
    void manageHandle(T handle, OnError onError, const char* errorMessage){
        if(!guardSuccess(!isError(handle), onError, errorMessage)) throw -1;
        handleList_.insert(handle);
    }
    bool guardSuccess(bool success, OnError onError, const char* errorMessage, bool parseErrNo = true){
        if(!success){
#if defined(_WIN32)
            if(parseErrNo) std::cerr << errorMessage << " Last error: " << GetLastError() << ")" << std::endl;
            else std::cerr << errorMessage << std::endl;
#else
            if(parseErrNo) std::perror(errorMessage);
            else std::cerr << errorMessage << std::endl;
#endif
            switch(onError){
                case OnError::PANIC:
                    releaseAllProcesses();
                    std::exit(1);
                case OnError::CLEANUP:
                    releaseAllHandles();
                    return false;
                default:
                    std::exit(1);
            }
        }
        return true;
    }

    bool registerJob(T handle){
        if(!jobHandle_.isNullOpt()){
            std::cerr << "OSHandleManager already has a job assigned. Once assigned it must not change." << std::endl;
            return false;
        }
        jobHandle_ = Optional<T>(handle);
        return true;
    }

    bool registerProcess(T handle){
#if defined(_WIN32)
        if(jobHandle_.isNullOpt()){
            std::cerr << "Process cannot be registered with an OSHandleManager without an assigned job.";
            return false;
        }
        if(!GetProcessId(handle)){
            std::cerr << "Non-process handle was given to OSHandleManager. Administrator action may be needed." << std::endl;
            releaseAllProcesses();
            std::exit(1);
        }
        switch(WaitForSingleObject(handle, 0)){
            case WAIT_TIMEOUT:
                break;
            case WAIT_OBJECT_0:
                std::cerr << "Tried to register process with OSHandleManager that has exited." << std::endl;
                return false;
            default:
                std::cerr << "OSHandleManager failed to register process due to invalid handle or insufficient permissions. Administrator action may be needed." << std::endl;
                releaseAllProcesses();
                std::exit(1);
        }
        BOOL processInJob = FALSE;
        if(!IsProcessInJob(handle, jobHandle_.getVal(), &processInJob) || processInJob == FALSE){
            std::cerr << "Process cannot be registered with OSHandleManager if the process is not assigned the correct job." << std::endl;
            return false;
        }
#else
        siginfo_t info{};
        if(waitid(P_PID, handle, &info, WEXITED | WNOHANG | WNOWAIT) != 0){
            std::perror("waitid failed on process trying to register with OSHandleManager");
            return false;
        }
#endif
        processList_.insert(handle);
        return true;
    }
};


#endif