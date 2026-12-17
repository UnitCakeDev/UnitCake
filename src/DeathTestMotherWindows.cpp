
#include "DeathTestMother.h"

#if defined(_WIN32)
DeathTestResult DeathTestMother::run(){
    result_ = DeathTestResult::NO_RESULT;

    SECURITY_ATTRIBUTES securityAttributes{ sizeof securityAttributes, nullptr, TRUE};
    HANDLE silenceCout = CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_WRITE, &securityAttributes, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if(!guard(silenceCout,
              OnError::CLEANUP,
              "Creation of NUL handle to mute child failed. Skipping death test.")) return result_;

    HANDLE parentCerr = GetStdHandle(STD_ERROR_HANDLE);
    if(!guardSuccess(parentCerr != NULL && parentCerr != INVALID_HANDLE_VALUE,
              OnError::CLEANUP,
              "Could not retrieve STD_ERROR_HANDLE for mother. Skipping death test.")) return result_;

    HANDLE childCerr = nullptr;
    if(!guardSuccess(DuplicateHandle(GetCurrentProcess(), parentCerr, GetCurrentProcess(), &childCerr, 0, TRUE, DUPLICATE_SAME_ACCESS),
                     OnError::CLEANUP,
                     "Could not duplicate parent Cerr handle for child. Skipping death test.")) return result_;
    if(!guard(childCerr,
              OnError::CLEANUP,
              "Cerr handle for child is invalid. Skipping death test.")) return result_;

    HANDLE read, write;
    if(!guardSuccess(CreatePipe(&read, &write, &securityAttributes, 0),
                     OnError::CLEANUP,
                     "Could not create pipe between mother and child. Skipping death test.")) return result_;
    guard(read, OnError::PANIC, "Unknown pipe error without OS error.");
    guard(write, OnError::PANIC, "Unknown pipe error without OS error.");

    if(!guardSuccess(SetHandleInformation(read, HANDLE_FLAG_INHERIT, 0),
                     OnError::CLEANUP,
                     "Could not set handle information for parent pipe read end. Skipping death test.")) return result_;

    HANDLE job = CreateJobObjectA(nullptr, nullptr);
    if(!guard(job,
              OnError::CLEANUP,
              "Could not create job object for child. Skipping death test.")) return result_;
    guardSuccess(handleManager_.registerJob(job),
                 OnError::PANIC,
                 "OSHandleManager for mother could not register a job. Administrator action may be needed.");

    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits {};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_ACTIVE_PROCESS | JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    limits.BasicLimitInformation.ActiveProcessLimit = 1;

    if(!guardSuccess(SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof limits),
                     OnError::CLEANUP,
                     "Could not set job object information. Skipping death test.")) return result_;

    char path[MAX_PATH];
    DWORD pathLength = GetModuleFileNameA(nullptr, path, MAX_PATH);

    if(!guardSuccess( pathLength != 0 && pathLength < MAX_PATH,
                     OnError::CLEANUP,
                     "Could not fetch the path of UnitCake binary. Skipping death test.")) return result_;

    std::string paramIndexArg = testParamIndex_.isNullOpt() ? "nullOpt" : std::to_string(testParamIndex_.getVal());
    std::string commandLine = std::string("\"") + path +
                                                    "\" --death_test \""
                                                    + testInfo_.testSuiteName_ + "\" "
                                                    + std::to_string(testInfo_.testNumber_) + " "
                                                    + std::to_string((uintptr_t)write) + " "
                                                    + paramIndexArg;

    STARTUPINFOA startupInfo{sizeof startupInfo};
    startupInfo.dwFlags = STARTF_USESTDHANDLES;
    startupInfo.hStdOutput = silenceCout;
    startupInfo.hStdError = childCerr;

    PROCESS_INFORMATION processInfo{};
    DWORD flags = CREATE_SUSPENDED;
    BOOL processCreated = CreateProcessA(nullptr, &commandLine[0], nullptr, nullptr, TRUE, flags, nullptr, nullptr, &startupInfo, &processInfo);
    if(!processCreated && GetLastError() == ERROR_ACCESS_DENIED){ //TODO: Create option to disable breakaways
        flags = CREATE_SUSPENDED | CREATE_BREAKAWAY_FROM_JOB; //On older systems the child may need to breakaway from the mother's job.
        processCreated = CreateProcessA(nullptr, &commandLine[0], nullptr, nullptr, TRUE, flags, nullptr, nullptr, &startupInfo, &processInfo);
    }
    if(!guardSuccess(processCreated,
                 OnError::CLEANUP,
                 "Could not create child process. Skipping death test.")) return result_;

    guard(processInfo.hProcess, OnError::PANIC, "Process Info error without OS error."); //These errors can never occur as long as the kernel stays sane. Guard just registers them.
    guard(processInfo.hThread,OnError::PANIC, "Process Info error without OS error.");

    BOOL jobAssigned = AssignProcessToJobObject(job, processInfo.hProcess);
    if(!jobAssigned){
        DWORD assignError = GetLastError(); //Caching assign error in case last error gets overwritten somehow even though releaseProcess can't fail non-destructively
        handleManager_.releaseProcess(processInfo.hProcess, false);
        SetLastError(assignError);
    }

    if(!guardSuccess(jobAssigned != FALSE,
                     OnError::CLEANUP,
                     "Could not assign job object to child. Terminating child and skipping death test.")) return result_;

    if(!handleManager_.registerProcess(processInfo.hProcess)){
        std::cerr << "Could not register process with OSHandleManager. Terminating child and skipping death test." << std::endl;
        handleManager_.releaseProcess(processInfo.hProcess, false);
        handleManager_.releaseAllHandles();
        return result_;
    }

    handleManager_.releaseHandle(write);
    handleManager_.releaseHandle(silenceCout);
    handleManager_.releaseHandle(childCerr);

    if(!guardSuccess(ResumeThread(processInfo.hThread) != (DWORD)-1,
                 OnError::CLEANUP,
                 "Resuming child thread failed. Terminating child and skipping death test.")) return result_;

    DWORD waitResult = WaitForSingleObject(processInfo.hProcess, DEATH_TEST_TIMEOUT);
    if(!guardSuccess(waitResult == WAIT_OBJECT_0 || waitResult == WAIT_TIMEOUT,
                 OnError::CLEANUP,
                 "Waiting on child failed. Terminating child and skipping death test.")) return result_;
    bool childTimeout = waitResult == WAIT_TIMEOUT;
    if(childTimeout) handleManager_.releaseAllProcesses();

    DeathTestState childState = DeathTestState::NOT_IN_DEATH_TEST; DWORD n;
    while(ReadFile(read, &childState, sizeof childState, &n, nullptr)){}

    if(!guardSuccess(GetLastError() == ERROR_BROKEN_PIPE,
            OnError::CLEANUP,
            "File read error: Death test result could not be read. Terminating child and skipping death test.")) return result_;

    DWORD childExitCode = 0;
    if(!guardSuccess(GetExitCodeProcess(processInfo.hProcess, &childExitCode),
                     OnError::CLEANUP,
                     "Couldn't get the exit code of child. Trying to terminate child and skipping death test.")) return result_;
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