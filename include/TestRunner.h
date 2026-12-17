//
// Created by Adrian on 18.06.2025.
//

#ifndef UNITCAKE_TESTRUNNER_H
#define UNITCAKE_TESTRUNNER_H
#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include "Test.h"
#include "TestRegister.h"
#include "TestSuiteResult.h"

#define TEST_TIMEOUT_TIME std::chrono::seconds(10)
class TestRunner{
public:
    static TestSuiteResult runTestSuite(const std::string& testSuiteName);
    static Optional<TestResult> runTest(const std::string& testSuiteName, size_t testNumber, Optional<size_t> testParamIndex = Optional<size_t>());
};
#endif //UNITCAKE_TESTRUNNER_H
