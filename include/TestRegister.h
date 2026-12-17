//
// Created by Adrian on 18.06.2025.
//

#ifndef UNITCAKE_TESTREGISTER_H
#define UNITCAKE_TESTREGISTER_H
#include <vector>
#include <unordered_map>
#include "Test.h"

class TestRegister{
private:
    using RegisteredTests = std::unordered_map<std::string, std::vector<std::unique_ptr<Test>>>;
    static RegisteredTests& accessRegisteredTests();

    TestRegister() {}
public:

    template<typename TestClassName>
    static bool registerTest(const std::string& testSuiteName, const std::string& testName, const std::string testTypeName = ""){
        static_assert(std::is_base_of<Test, TestClassName>::value, "Test must be derived from UnitCake::Test");
        TestClassName testInstance;
        testInstance.generateTestInfo(fetchTestCount(testSuiteName), testName, testSuiteName, testTypeName);
        accessRegisteredTests()[testSuiteName].push_back(std::make_unique<TestClassName>(testInstance));
        return true;
    }

    static Test& fetchTest(const std::string& testSuiteName, size_t testNumber);
    static size_t fetchTestCount(const std::string& testSuiteName);
    static Optional<std::vector<size_t>> fetchTestNumbers(const std::string& testSuiteName, const std::string& testName);

    static std::vector<std::string> getRegisteredTestSuites();

    TestRegister(const TestRegister&) = delete;
    TestRegister& operator=(const TestRegister&) = delete;
};

#endif //UNITCAKE_TESTREGISTER_H
