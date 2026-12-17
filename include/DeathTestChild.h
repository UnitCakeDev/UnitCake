
#ifndef UNITCAKE_DEATHTESTCHILD_H
#define UNITCAKE_DEATHTESTCHILD_H
#include <vector>
#if defined(_WIN32)
    #include <windows.h>
#elif defined(__linux__)
    #include <unistd.h>
    #include <sys/wait.h>
    #include <sys/types.h>
    #include <sys/prctl.h>
    #include <csignal>
    #include <cstdint>
    #include <signal.h>
    #include <cerrno>
    #include <chrono>
    #include <cstdio>
    #include <thread>
    #include <fcntl.h>
#else
    #error "Unsupported platform"
#endif

#include "TestRunner.h"

enum DeathTestState{
    NOT_IN_DEATH_TEST, IN_DEATH_TEST, AT_EXPRESSION, BEYOND_EXPRESSION
};
class DeathTestChild{
public:
    static DeathTestState state_;
    static size_t testNumber_;
    static std::string testSuiteName_;
    static uintptr_t statusPipeHandle_;
    static Optional<size_t> testParamIndex_;

    static void changeAndCommunicateState(DeathTestState state);
    static void run();
};

#endif //UNITCAKE_DEATHTESTCHILD_H
