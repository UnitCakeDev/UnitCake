
#ifndef UNITCAKE_DEATHTESTMOTHER_H
#define UNITCAKE_DEATHTESTMOTHER_H
#include "TestInfo.h"
#include "DeathTestChild.h"
#include "OSHandleManager.h"

#define DEATH_TEST_TIMEOUT 2000
enum DeathTestResult{
    DIED_AT_EXPRESSION, DIED_BEFORE_EXPRESSION, DIED_AFTER_EXPRESSION, NO_DEATH,
    TIMEOUT_AT_EXPRESSION, TIMEOUT_BEFORE_EXPRESSION, TIMEOUT_AFTER_EXPRESSION, NO_RESULT
};
class DeathTestMother{
private:
#if defined(_WIN32)
    OSHandleManager<HANDLE> handleManager_{};
#else
    OSHandleManager<int> handleManager_{};
#endif
    DeathTestResult result_ = DeathTestResult::NO_RESULT;
    const TestInfo& testInfo_;
    Optional<size_t> testParamIndex_ = Optional<size_t>();
public:
    DeathTestMother(const TestInfo& testInfo, Optional<size_t> testParamIndex = Optional<size_t>()) : testInfo_(testInfo), testParamIndex_(std::move(testParamIndex)) {}
    DeathTestResult run();

    template<typename T>
    bool guard(T handle, OnError onError, const char* errorMessage){
        try{
            handleManager_.manageHandle(handle, onError, errorMessage);
            return true;
        }catch(...){
            return false;
        }
    };

    bool guardSuccess(bool success, OnError onError, const char* errorMessage, bool parseErrNo = true){
        return handleManager_.guardSuccess(success, onError, errorMessage, parseErrNo);
    }
};
#endif //UNITCAKE_DEATHTESTMOTHER_H
