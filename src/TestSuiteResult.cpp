//
// Created by Adrian on 19.06.2025.
//
#include "TestSuiteResult.h"
void TestSuiteResult::print() const{
    std::cout << "TestSuite " << (success_ ? "SUCCEEDED" : "FAILED") << std::endl;

    for(const TestResult& testResult : testResults_){
        testResult.print();
    }
}