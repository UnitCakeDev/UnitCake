//
// Created by Adrian on 18.06.2025.
//
#include "TestRunner.h"

TestSuiteResult TestRunner::runTestSuite(const std::string& testSuiteName){
    TestSuiteResult testSuiteResult;
    size_t testCount = TestRegister::fetchTestCount(testSuiteName);

    for(size_t i = 0; i < testCount; ++i){
        Optional<TestResult> result = runTest(testSuiteName, i);
        if(result.isNullOpt()){
            std::cout << "NO RESULT" << std::endl;
            testSuiteResult.success_ = false;
        }else{
            const TestResult& testResult = result.getVal();
            testResult.print();
            testSuiteResult.success_ = testSuiteResult.success_ && testResult.success_;
            testSuiteResult.appendTestResult(testResult);
        }
    }



    return testSuiteResult;
}

void workerThread(Test& test, TestStatus& statusResult, bool& workCompleted, std::mutex& dataLock, std::condition_variable& completionNotifier, Optional<size_t>& testParamIndex){

    statusResult = test.runTest(std::move(testParamIndex));

    {
        std::lock_guard<std::mutex> lockGuard(dataLock);
        workCompleted = true;
    }
    completionNotifier.notify_one();
}

void watchdogThread(bool& workCompleted, std::mutex& dataLock, std::condition_variable& completionNotifier){
    std::unique_lock<std::mutex> lock(dataLock);
    if(!completionNotifier.wait_for(lock, TEST_TIMEOUT_TIME, [&workCompleted] {return workCompleted;})){
        std::cerr << "TEST TIMEOUT";
        std::exit(EXIT_FAILURE);
    }
}

Optional<TestResult> TestRunner::runTest(const std::string& testSuiteName, size_t testNumber, Optional<size_t> testParamIndex){
    Test& test = TestRegister::fetchTest(testSuiteName, testNumber);

    test.testInfo_.print();

    std::mutex dataLock;
    std::condition_variable completionNotifier;
    TestStatus status = test.status_;
    bool workCompleted = false;

    std::thread worker(workerThread, std::ref(test), std::ref(status), std::ref(workCompleted), std::ref(dataLock), std::ref(completionNotifier), std::ref(testParamIndex));
    std::thread watchdog(watchdogThread, std::ref(workCompleted), std::ref(dataLock), std::ref(completionNotifier));

    worker.join();
    watchdog.join();

    if(status != TestStatus::COMPLETED){
        throw std::logic_error("Attempted to run a test that was already running");
    }

    return test.getResult();
}