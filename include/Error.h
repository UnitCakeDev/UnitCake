//
// Created by Adrian on 18.06.2025.
//

#ifndef UNITCAKE_ERROR_H
#define UNITCAKE_ERROR_H
#include <string>
#include "AssertInfo.h"
#include <stdexcept>

enum ErrorType{
    EXCEPTION_THROWN, ASSERTION_FAILED
};
struct Error{
    explicit Error(const AssertInfo& assertInfo);
    explicit Error(const std::exception& e);
    std::string errorMessage_;
    ErrorType errorType_;
};
#endif //UNITCAKE_ERROR_H
