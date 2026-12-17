//
// Created by Adrian on 19.06.2025.
//
#include "TestResult.h"

void TestResult::print() const{
    std::cout << (success_ ? "SUCCEEDED" : "FAILED:") << std::endl;

    for(const Error& error : errors_){
        std::cout << error.errorMessage_ << std::endl;
    }
}