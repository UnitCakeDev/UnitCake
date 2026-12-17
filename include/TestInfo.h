//
// Created by Adrian on 18.06.2025.
//

#ifndef UNITCAKE_TESTINFO_H
#define UNITCAKE_TESTINFO_H
#include <string>
#include <iostream>
struct TestInfo{
    size_t testNumber_;
    std::string testName_;
    std::string testSuiteName_;
    std::string testTypeName_;
    void print() const;
};

#endif //UNITCAKE_TESTINFO_H
