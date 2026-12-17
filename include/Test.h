//
// Created by Adrian on 18.06.2025.
//

#ifndef UNITCAKE_TEST_H
#define UNITCAKE_TEST_H
#include "TestResult.h"
#include "TestInfo.h"
#include "Optional.h"
#include <atomic>
#include <ctime>
#include <cstdlib>
#include <chrono>
#include <thread>
#include <iostream>

enum TestStatus{
    INITIALIZED, RUNNING, STOPPED, COMPLETED
};
class Test{
private:
    //Information about the result of the test
    TestResult result_;
protected:
    virtual void setupTest();
    virtual void tearDownTest();
    void handleAssert(bool evaluatedExpression, AssertInfo assertInfo);
public:
    TestStatus status_ = TestStatus::INITIALIZED;
    //General information about the test, not pertaining to its result
    TestInfo testInfo_;
    size_t paramIndex_ = 0;

    virtual ~Test() = default;

    virtual void runTestBody() = 0;
    TestInfo& generateTestInfo(size_t testNumber, std::string testName, std::string testSuiteName, std::string testTypeName);

    TestStatus runTest(Optional<size_t> testParamIndex = Optional<size_t>());
    virtual bool nextParams(Optional<size_t> setIndex = Optional<size_t>()) { return false; };

    Optional<TestResult> getResult() const;
};

#endif //UNITCAKE_TEST_H
