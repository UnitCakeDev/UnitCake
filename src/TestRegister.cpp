//
// Created by Adrian on 18.06.2025.
//
#include "TestRegister.h"
TestRegister::RegisteredTests& TestRegister::accessRegisteredTests() {
    static RegisteredTests instance;
    return instance;
}

Test& TestRegister::fetchTest(const std::string& testSuiteName, size_t testNumber){
    return *accessRegisteredTests()[testSuiteName][testNumber];
}

size_t TestRegister::fetchTestCount(const std::string& testSuiteName){
    return accessRegisteredTests()[testSuiteName].size();
}

Optional<std::vector<size_t>> TestRegister::fetchTestNumbers(const std::string& testSuiteName, const std::string& testName){
    std::vector<size_t> testNumbers;
    for(size_t i = 0; i < fetchTestCount(testSuiteName); ++i){
        if(fetchTest(testSuiteName, i).testInfo_.testName_ == testName){
            testNumbers.push_back(i);
        }
    }

    if(testNumbers.empty()) return {};
    else return {testNumbers};
}

std::vector<std::string> TestRegister::getRegisteredTestSuites(){
    std::vector<std::string> testSuiteNames;
    testSuiteNames.reserve(accessRegisteredTests().size());

    for(const auto& pair : accessRegisteredTests()){
        testSuiteNames.emplace_back(pair.first);
    }

    return testSuiteNames;
}