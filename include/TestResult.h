//
// Created by Adrian on 18.06.2025.
//

#ifndef UNITCAKE_TESTRESULT_H
#define UNITCAKE_TESTRESULT_H
#include "Error.h"
#include "TestInfo.h"
#include <vector>
#include <iostream>

struct TestResult{
    bool success_ = false;
    std::vector<Error> errors_;

    void appendError(const Error& err) {errors_.push_back(err);}
    void print() const;
};

#endif //UNITCAKE_TESTRESULT_H
