
#include "DeathTestMother.h"

#if defined(__linux__)
#include <sched.h>
#include <vector>
struct LinuxPipe{
    int read;
    int write;
};

namespace{
    struct ChildStartupArgs{
        int silenceCout;
        int statusPipeWrite;
        pid_t parentProcessId;
        char* const* argv;
    };

    int childMainBeforeExecl(void* args){
        const ChildStartArguments& castedArgs = *static_cast<const ChildStartArguments*>(args);
        if(setpid(0,0) == -1) _exit(126);
        if(prctl(PR_SET_PDEATHSIG, SIGKILL) == -1) _exit(126);
        if(getppid() != castedArgs.parentProcessId) _exit(126);
        if(dup3(castedArgs.silenceCout, STDOUT_FILENO, 0) == -1) _exit(125);
        if(fcntl(castedArgs.statusPipeWrite, F_SETFD, 0) == -1) _exit(126);
        execv("/proc/self/exe", castedArgs.argv);
        static const char message[] = "exec failed";
        write(STDERR_FILENO, message, sizeof message - 1);
        _exit(127);
    }
}
DeathTestResult DeathTestMother::run(){
    result_ = DeathTestResult::NO_RESULT;

    int silenceCout = open("/dev/null", O_WRONLY | O_CLOEXEC);
    if(!guard(silenceCout,
              OnError::CLEANUP,
              "Open failed on /dev/null")) return result_;

    LinuxPipe linuxPipe;
    int pipeEnds[2];
    if(!guardSuccess(pipe2(pipeEnds, O_CLOEXEC) != -1,
                     OnError::CLEANUP,
                     "Could not create pipe between mother and child. Skipping death test.")) return result_;
    linuxPipe.read = pipeEnds[0];
    linuxPipe.write = pipeEnds[1];
    guard(linuxPipe.read, OnError::PANIC, "Unknown pipe error without OS error.");
    guard(linuxPipe.write, OnError::PANIC, "Unknown pipe error without OS error.");

    const std::string suiteNameArg = testInfo_.testSuiteName_;
    const std::string testNumberArg = std::to_string(testInfo_.testNumber_);
    const std::string pipeHandleArg = std::to_string((uintptr_t)linuxPipe.write);
    const std::string paramIndexArg = testParamIndex_.isNullOpt() ? "nullOpt" : std::to_string(testParamIndex_.getVal());

    std::vector<char*> childArgv = {
            const_cast<char*>("UnitCake"),
            const_cast<char*>("--death_test"),
            const_cast<char*>(suiteNameArg.c_str()),
            const_cast<char*>(testNumberArg.c_str()),
            const_cast<char*>(pipeHandleArg.c_str()),
            const_cast<char*>(paramIndexArg.c_str()),
            nullptr
    };

    ChildStartupArgs childStartupArgs{
        silenceCout,
        linuxPipe.write,
        getpid(),
        childArgv.data()
    };
#if defined(UNITCAKE_TEST_USE_FORK)
    pid_t processId = fork();
    if(processId == 0) deathTestChildMain(&childStartupArgs);
#else
    std::vector<char> childStack(64*1024);
    void* childStackTopAddress = reinterpret_cast<void*>(
            reinterpret_cast<uintptr_t>(
                    childStack.data() + childStack.size()) & ~static_cast<uintptr_t>(15));
    pid_t processId = clone(childMainBeforeExecl, childStackTopAddress, SIGCHLD, &childStartupArgs);
#endif
    if(processId == -1){
        guardSuccess(false,
                     OnError::CLEANUP,
                     "Could not create child process. Skipping death test.");
        return result_;
    }else if(processId > 0){
        if(!handleManager_.registerProcess(processId)){
            std::cerr << "Could not register process with OSHandleManager. Terminating child and skipping death test." << std::endl;
            handleManager_.releaseProcess(processId, false);
            handleManager_.releaseAllHandles();
            return result_;
        }
    }

    handleManager_.releaseHandle(silenceCout);
    handleManager_.releaseHandle(linuxPipe.write);

    if(setpgid(processId, processId) == -1){
        if(!guardSuccess(errno == EACCES && getpgid(processId) == processId,
                         OnError::CLEANUP,
                         "Child failed to register to its group and parent failed to register child. Terminating child and skipping death test.")) return result_;
    }
    guardSuccess(handleManager_.registerJob(processId),
                 OnError::PANIC,
                 "Could not register process group with OSHandleManager. Administrator action may be needed.");

    using clock = std::chrono::steady_clock;
    std::chrono::milliseconds timeout(DEATH_TEST_TIMEOUT);
    const auto timeoutTime = clock::now() + timeout;

    siginfo_t info{};
    bool childTimeout = false;
    bool childExited = false;
    while(true){
        info = siginfo_t{};
        int waitingOnProcess = waitid(P_PID, processId, &info, WEXITED | WNOHANG | WNOWAIT);
        if(info.si_pid == processId){
            childExited = true;
            break;
        }
        //if(waitingOnProcess == -1 && errno == EINTR);
        if(!guardSuccess(waitingOnProcess != -1 || errno == EINTR,
                         OnError::CLEANUP,
                         "waiting on process failed. Trying to terminate child and skip death test.")) return result_;
        if(clock::now() >= timeoutTime){
            childTimeout = true;
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    handleManager_.releaseAllProcesses();

    int readPipeFlags = fcntl(linuxPipe.read, F_GETFL);
    if(!guardSuccess(readPipeFlags != -1,
                 OnError::CLEANUP,
                 "Could not retrieve child pipe read flags. Skipping death test.")) return result_;
    readPipeFlags = readPipeFlags | O_NONBLOCK;//Read() returns -1 instead of blocking on an empty pipe
    if(!guardSuccess(fcntl(linuxPipe.read, F_SETFL, readPipeFlags) != -1,
                 OnError::CLEANUP,
                 "Could not set child pipe read flags. Skipping death test.")) return result_;

    int childExitCode = 0;
    if(childExited){
        if(info.si_code == CLD_EXITED) childExitCode = info.si_status;
        else if(info.si_code == CLD_KILLED || info.si_code == CLD_DUMPED) childExitCode = -1;
    }

    DeathTestState childState = DeathTestState::NOT_IN_DEATH_TEST; ssize_t bytesRead;
    while(true){
        DeathTestState currentState;
        bytesRead = read(linuxPipe.read, &currentState, sizeof(currentState));
        if(bytesRead == static_cast<ssize_t>(sizeof(currentState))){
            childState = currentState;
            continue;
        }
        if(bytesRead == 0) break; //EOF
        if(bytesRead == -1 && errno == EINTR) continue;
        if(bytesRead == -1 && errno == EAGAIN) break; //Pipe empty

        handleManager_.releaseHandle(linuxPipe.read);

        if(!guardSuccess(bytesRead != -1,
                         OnError::CLEANUP,
                         "There was an error reading the child pipe. Skipping death test.")) return result_;
        guardSuccess(false,
                     OnError::CLEANUP,
                     "Child pipe could only be partially read.",
                     false);
        return result_;
    }
    handleManager_.releaseHandle(linuxPipe.read);
    handleManager_.releaseAllHandles();

    switch(childState){
        case DeathTestState::AT_EXPRESSION:
            result_ = childTimeout ? DeathTestResult::TIMEOUT_AT_EXPRESSION : DeathTestResult:: DIED_AT_EXPRESSION;
            break;
        case DeathTestState::BEYOND_EXPRESSION:
            result_ = childTimeout ? DeathTestResult::TIMEOUT_AFTER_EXPRESSION : DeathTestResult::DIED_AFTER_EXPRESSION;
            break;
        case DeathTestState::IN_DEATH_TEST:
            result_ = childTimeout ? DeathTestResult::TIMEOUT_BEFORE_EXPRESSION : DeathTestResult::DIED_BEFORE_EXPRESSION;
            break;
        case DeathTestState::NOT_IN_DEATH_TEST:
            result_ = DeathTestResult::NO_RESULT; //The death test not thinking it is in a death test is undefined behaviour
            break;
    }

    if(childExitCode == 0 && result_ != DeathTestResult::DIED_AFTER_EXPRESSION && !childTimeout){
        result_ = DeathTestResult::NO_RESULT;
    } //The child returning normally despite not reaching beyond the expression is undefined behaviour outside of timeout

    if(childExitCode == 0 && result_ == DeathTestResult::DIED_AFTER_EXPRESSION){
        result_ = DeathTestResult::NO_DEATH;
    } //The DeathTestResult DIED_AFTER_EXPRESSION includes normal "death" through controlled exit. There is an equivocation of two "died" terms here.
    return result_;
}
#endif