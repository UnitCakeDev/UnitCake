//
// Created by Adrian on 19.06.2025.
//
#include "UnitCake.h"

bool UnitCake::runAllTests(){
    std::vector<std::string> testSuiteNames = TestRegister::getRegisteredTestSuites();

    for(std::string& testSuite : testSuiteNames){
        runTestSuite(testSuite);
    }

    return true;
}

bool UnitCake::runTestSuite(const std::string& testSuiteName){
    std::cout << "Testing TestSuite " << testSuiteName << std::endl;
    TestSuiteResult testSuiteResult = TestRunner::runTestSuite(testSuiteName);

    return true;
}

bool UnitCake::runTest(const std::string& testSuiteName, const std::string& testName){
    Optional<std::vector<size_t>> testNumbers = TestRegister::fetchTestNumbers(testSuiteName, testName);

    if(testNumbers.isNullOpt()) return false;

    for(size_t testNumber : testNumbers.getVal()){
        Optional<TestResult> testResult = TestRunner::runTest(testSuiteName, testNumber);
    }

    return true;
}

bool UnitCake::init(int argc, char** argv){
    if(argc > 1) {
        std::cout << std::string(argv[1]) << std::endl;
    }
    if(argc >= 6 && std::string(argv[1]) == "--death_test"){
        {
            DeathTestChild::testSuiteName_ = argv[2];
            DeathTestChild::testNumber_ = std::stoull(argv[3]);
            DeathTestChild::statusPipeHandle_ = (uintptr_t)std::stoull(argv[4]);
            DeathTestChild::testParamIndex_ = std::string(argv[5]) == "nullOpt" ? Optional<size_t>() : std::stoull(argv[5]);
            DeathTestChild::changeAndCommunicateState(DeathTestState::IN_DEATH_TEST);
            DeathTestChild::run();
        }
        std::exit(0);
    }
    return true;
}