
#ifndef UNITCAKE_HELPERMACROS_H
#define UNITCAKE_HELPERMACROS_H
#include "DeathTestMother.h"
#define ASSERT(expression) handleAssert(expression, {AssertType::ASSERT_TRUE, #expression " is not true"})
#define ASSERT_EQUAL(expr1, expr2) handleAssert((expr1) == (expr2), {AssertType::ASSERT_EQUAL, #expr1 " is not equal to " #expr2})
#define ASSERT_THROW(expr1, expectedException) \
do{\
    static_assert(!std::is_same<expectedException, std::exception>::value, "ASSERT_THROW can not be used with std::exception");                                                                                                                    \
                                                                                                                 \
    bool exceptionThrown = false;                                                                                                                    \
    try{                                                                                                                \
        expr1;                                                                                                           \
    }catch(expectedException&){                                                                                        \
        exceptionThrown = true;\
    }catch(std::exception& e){                                                                                          \
        exceptionThrown = true;\
        std::string assertMessage = #expr1 " throws exception with message \"";                                                                  \
        assertMessage += e.what();                                                                                      \
        assertMessage += "\" not " #expectedException;                                                                    \
        handleAssert(false, {AssertType::ASSERT_THROW, assertMessage});                                                 \
    }catch(...){\
        exceptionThrown = true;\
        std::string assertMessage = #expr1 " should throw " #expectedException ", instead throws something else.";\
        handleAssert(false, {AssertType::ASSERT_THROW, assertMessage});\
    }\
    if(!exceptionThrown){\
        std::string assertMessage =\
        #expr1 " should throw " #expectedException ", instead throws nothing.";                                     \
        handleAssert(false, {AssertType::ASSERT_THROW, assertMessage});\
    }\
}while(0)

inline AssertInfo constructDeathTestAssertInfo(DeathTestResult result) {
    std::string assertMessage;
    switch(result){
        case DeathTestResult::DIED_AT_EXPRESSION:
            break;
        case DeathTestResult::DIED_BEFORE_EXPRESSION:
            assertMessage = "Test died before expression could be reached.";
            break;
        case DeathTestResult::DIED_AFTER_EXPRESSION:
            assertMessage = "Test died only after the expression was passed.";
            break;
        case DeathTestResult::NO_DEATH:
            assertMessage = "Test returned normally instead of dying.";
            break;
        case DeathTestResult::TIMEOUT_AT_EXPRESSION:
            assertMessage = "Test timeouted at the expression.";
            break;
        case DeathTestResult::TIMEOUT_BEFORE_EXPRESSION:
            assertMessage = "Test timeouted before the expression could be reached.";
            break;
        case DeathTestResult::TIMEOUT_AFTER_EXPRESSION:
            assertMessage = "Test timeouted after the expression was passed.";
            break;
        case DeathTestResult::NO_RESULT:
            assertMessage = "Undefined behaviour in death test. No result could be inferred.";
            break;
    }
    return {AssertType::ASSERT_DEATH, assertMessage};
}

#define ASSERT_DEATH(...)\
do{                          \
                           \
    if(DeathTestChild::state_ == DeathTestState::IN_DEATH_TEST){\
        DeathTestChild::changeAndCommunicateState(DeathTestState::AT_EXPRESSION);\
        __VA_ARGS__;\
        DeathTestChild::changeAndCommunicateState(DeathTestState::BEYOND_EXPRESSION);\
        return;\
    }else if(DeathTestChild::state_ == DeathTestState::NOT_IN_DEATH_TEST){\
        DeathTestMother deathTest(testInfo_, paramIndex_);\
        DeathTestResult result = deathTest.run();\
        handleAssert(result == DeathTestResult::DIED_AT_EXPRESSION, constructDeathTestAssertInfo(result));\
    }\
}while(0)

#define TEST_CLASS_NAME(testName, testSuiteName) testName##_##testSuiteName
#define TEST(testName, testSuiteName) TEST_WITH_FIXTURE(testName, testSuiteName, Test)
#define TEST_WITH_FIXTURE(testName, testSuiteName, TestFixture)\
struct TEST_CLASS_NAME(testName, testSuiteName) : public TestFixture{                                      \
    static bool registered;                                                                         \
    void runTestBody() override;                                                                    \
};                                                                                                  \
bool TEST_CLASS_NAME(testName, testSuiteName)::registered =                                         \
    TestRegister::registerTest<TEST_CLASS_NAME(testName, testSuiteName)>(#testSuiteName,#testName); \
void TEST_CLASS_NAME(testName, testSuiteName)::runTestBody()

#define TYPED_TEST(testName, testSuiteName, typeList)                                           \
    template<typename TestType>                                                                 \
    struct TEST_CLASS_NAME(testName, testSuiteName) : public Test{                              \
        using TypeParam = TestType;                                                             \
        static bool registered;                                                                 \
        void runTestBody() override;                                                            \
    };                                                                                          \
                                                                                                \
    template<typename TestType>                                                                 \
    bool TEST_CLASS_NAME(testName, testSuiteName)<TestType>::registered = false;                \
    namespace{                                                                                  \
        const bool testName##_##testSuiteName##_autoRegister =                                  \
        ([] {                                                                                   \
            RegisterTypedTestsFromTypeList<TEST_CLASS_NAME(testName, testSuiteName), typeList>  \
                                            ::registerTests(#testSuiteName, #testName);         \
            return true;                                                                        \
        })();                                                                                   \
    }                                                                                           \
    template<typename TestType>                                                                 \
    void TEST_CLASS_NAME(testName, testSuiteName)<TestType>::runTestBody()

#define PARAM_LIST_OBJECT_NAME(paramListName) paramListName##_combObj
#define PARAM_LIST_STRUCT_NAME(paramListName) paramListName##_struct
#define PARAM_LIST(paramListName, listTypes, ARGS)                          \
using paramListName = std::tuple<listTypes>;                                \
struct PARAM_LIST_STRUCT_NAME(paramListName) : ParamCombination<listTypes>{ \
    PARAM_LIST_STRUCT_NAME(paramListName)(){                                \
        generateAll(std::make_tuple(ARGS));                                 \
    }                                                                       \
};                                                                          \
PARAM_LIST_STRUCT_NAME(paramListName) PARAM_LIST_OBJECT_NAME(paramListName)


#define PARAM_TEST(testName, testSuiteName, paramList)                                              \
struct TEST_CLASS_NAME(testName, testSuiteName) : public Test {                                     \
    paramList testParams_;                                                                          \
    static bool registered;                                                                         \
\
    TEST_CLASS_NAME(testName, testSuiteName)() :                                                    \
                        testParams_(PARAM_LIST_OBJECT_NAME(paramList).getCombination(0)) {}         \
\
    void runTestBody() override;                                                                \
\
    bool nextParams(Optional<size_t> setIndex = Optional<size_t>()) override{                                                                 \
        if(!setIndex.isNullOpt()){                                                                  \
            if(setIndex.getVal() >= PARAM_LIST_OBJECT_NAME(paramList).getCombinationCount()) return false;                                    \
            paramIndex_ = setIndex.getVal();\
        }else{                                                                                      \
            if(paramIndex_ >= PARAM_LIST_OBJECT_NAME(paramList).getCombinationCount() - 1) return false;                                      \
            paramIndex_ += 1;\
        }                                                                                           \
        testParams_ = PARAM_LIST_OBJECT_NAME(paramList).getCombination(paramIndex_);                \
        return true;\
    }                                                                                               \
                                                                                                    \
    paramList getParams(){return testParams_;}                                                      \
};                                                                                                  \
bool TEST_CLASS_NAME(testName, testSuiteName)::registered =                                         \
    TestRegister::registerTest<TEST_CLASS_NAME(testName, testSuiteName)>(#testSuiteName, #testName);\
void TEST_CLASS_NAME(testName, testSuiteName)::runTestBody()

#define PARAM_TYPES(...) __VA_ARGS__
#define PARAM_VALUES(...) __VA_ARGS__

#define TYPED_PARAM_TEST(testName, testSuiteName, typeList, paramList)                              \
    template<typename TestType>                                                                     \
    struct TEST_CLASS_NAME(testName, testSuiteName) : public Test{                                  \
        using TypeParam = TestType;                                                                 \
        paramList testParams_;                                                                      \
        static bool registered;                                                                     \
                                                                                                    \
        TEST_CLASS_NAME(testName, testSuiteName)() :                                                \
                        testParams_(PARAM_LIST_OBJECT_NAME(paramList).getCombination(0)) {}         \
                                                                                                    \
        void runTestBody() override;                                                                \
        \
        bool nextParams(Optional<size_t> setIndex = Optional<size_t>()) override{                                                                 \
            if(!setIndex.isNullOpt()){                                                                  \
                if(setIndex.getVal() >= PARAM_LIST_OBJECT_NAME(paramList).getCombinationCount()) return false;                                    \
                paramIndex_ = setIndex.getVal();\
            }else{                                                                                      \
                if(paramIndex_ >= PARAM_LIST_OBJECT_NAME(paramList).getCombinationCount() - 1) return false;                                      \
                paramIndex_ += 1;\
            }                                                                                           \
            testParams_ = PARAM_LIST_OBJECT_NAME(paramList).getCombination(paramIndex_);                \
            return true;\
        }                                                                                           \
        \
        paramList getParams(){return testParams_;}                                                  \
    };                                                                                              \
    \
    template<typename TestType>                                                                     \
    bool TEST_CLASS_NAME(testName, testSuiteName)<TestType>::registered = false;                    \
    namespace{                                                                                      \
        const bool testName##_##testSuiteName##_autoRegister =                                      \
        ([] {                                                                                       \
            RegisterTypedTestsFromTypeList<TEST_CLASS_NAME(testName, testSuiteName), typeList>      \
                                            ::registerTests(#testSuiteName, #testName);             \
            return true;                                                                            \
        })();                                                                                       \
    }                                                                                               \
    template<typename TestType>                                                                     \
    void TEST_CLASS_NAME(testName, testSuiteName)<TestType>::runTestBody()
#endif //UNITCAKE_HELPERMACROS_H
