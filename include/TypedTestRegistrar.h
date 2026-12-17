//
// Created by Adrian on 20.06.2025.
//

#ifndef UNITCAKE_TYPEDTESTREGISTRAR_H
#define UNITCAKE_TYPEDTESTREGISTRAR_H
#include <string>
#include <typeinfo>
#include <TestRegister.h>

template<typename... Ts>
struct TypeList {};

template <typename T>
constexpr const char* compilerFunctionString(){
#if defined(__clang__) || defined(__GNUC__) || defined(__INTEL_COMPILER) || defined(__INTEL_LLVM_COMPILER)
    return __PRETTY_FUNCTION__;
#elif defined(_MSC_VER)
    return __FUNCSIG__;
#else
    return typeid(T).name();
#endif
}

template <typename T>
std::string typeName(){
    const char* compilerStringRaw = compilerFunctionString<T>();
    std::string compilerString(compilerStringRaw);

#if defined(__clang__) || defined(__GNUC__) || defined(__INTEL_COMPILER) || defined(__INTEL_LLVM_COMPILER)
    std::string key = "T = ";
    std::string keyEnd = "]";
#elif defined(_MSC_VER)
    std::string key = "type_name<";
    std::string keyEnd = ">(void)";
#endif
    size_t keyStartPos = compilerString.find(key);

    if(keyStartPos != std::string::npos){
        size_t typeStartPos = keyStartPos + key.size();
        size_t typeEndPos = compilerString.find(keyEnd, keyStartPos);

        if(typeEndPos != std::string::npos){
            return compilerString.substr(typeStartPos, typeEndPos - typeStartPos);
        }
    }

    return typeid(T).name();
}

template<template<typename> class TestClass, typename List>
struct RegisterTypedTestsFromTypeList;

template<template<typename> class TestClass, typename... Ts>
struct RegisterTypedTestsFromTypeList<TestClass, TypeList<Ts...>> {
    static void registerTests(const std::string& testSuiteName, const std::string& testName) {
        (void)std::initializer_list<int>{
                (TestClass<Ts>::registered =
                         TestRegister::registerTest<TestClass<Ts>>(testSuiteName, testName, typeName<Ts>()), 0)...
        };
    }
};

#endif //UNITCAKE_TYPEDTESTREGISTRAR_H
