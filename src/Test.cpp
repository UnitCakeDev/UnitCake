//
// Created by Adrian on 18.06.2025.
//
#include "Test.h"
#include <stdexcept>

void Test::setupTest(){}
void Test::tearDownTest(){}

TestInfo& Test::generateTestInfo(size_t testNumber , std::string testName, std::string testSuiteName, std::string testTypeName){
    testInfo_ = {testNumber, testName, testSuiteName, testTypeName};
    return testInfo_;
}
void Test::handleAssert(bool evaluatedExpression, AssertInfo assertInfo){
    if(not evaluatedExpression){
        const Error assertionFailed(assertInfo);
        result_.appendError(assertionFailed);
    }
}
TestStatus Test::runTest(Optional<size_t> testParamIndex){
    if(status_ != TestStatus::INITIALIZED) return status_;

    status_ = TestStatus::RUNNING;

    if(!testParamIndex.isNullOpt()) nextParams(testParamIndex.getVal());
    do{
        setupTest();
        try{
            runTestBody();
        }catch(std::exception& e){
            const Error exceptionThrown(e);
            result_.appendError(exceptionThrown);
        }
        tearDownTest();
    }while(nextParams() && testParamIndex.isNullOpt());

    result_.success_ = result_.errors_.empty();
    status_ = TestStatus::COMPLETED;
    return status_;
}

Optional<TestResult> Test::getResult() const{
    if(status_ != TestStatus::COMPLETED){
        return Optional<TestResult>();
    }
    return Optional<TestResult>(result_);
}