
#include "DeathTestChild.h"

DeathTestState DeathTestChild::state_ = DeathTestState::NOT_IN_DEATH_TEST;
size_t DeathTestChild::testNumber_ = 0;
std::string DeathTestChild::testSuiteName_;
uintptr_t DeathTestChild::statusPipeHandle_;
Optional<size_t> DeathTestChild::testParamIndex_ = Optional<size_t>();

void DeathTestChild::changeAndCommunicateState(DeathTestState state) {
    state_ = state;
#if defined(_WIN32)
    DWORD n;
    WriteFile((HANDLE)statusPipeHandle_, &state, sizeof state, &n, nullptr);
#elif defined(__linux__)
    write(statusPipeHandle_, &state, sizeof(state));
#endif
}

void DeathTestChild::run(){
#if defined(_WIN32)
    SetErrorMode(SEM_NOGPFAULTERRORBOX | SEM_FAILCRITICALERRORS); //Making sure the child doesn't get stuck in a windows error dialog
#endif
    TestRunner::runTest(testSuiteName_, testNumber_, std::move(testParamIndex_));
}