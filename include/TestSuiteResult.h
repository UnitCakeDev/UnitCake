//
// Created by Adrian on 19.06.2025.
//

#ifndef UNITCAKE_TESTSUITERESULT_H
#define UNITCAKE_TESTSUITERESULT_H
#include "TestResult.h"

struct TestSuiteResult{
    bool success_ = true;
    std::vector<TestResult> testResults_;
    void appendTestResult(const TestResult& testResult) {testResults_.push_back(testResult);}
    void print() const;
};

#endif //UNITCAKE_TESTSUITERESULT_H
