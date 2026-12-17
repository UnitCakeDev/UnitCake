//
// Created by Adrian on 19.06.2025.
//

#ifndef UNITCAKE_UNITCAKE_H
#define UNITCAKE_UNITCAKE_H
#include <string>
#include <vector>
#include "TestRunner.h"
#include "TypedTestRegistrar.h"
#include "ParamGenerator.h"
#include "ParamCombination.h"
#include "HelperMacros.h"
#include "DeathTestChild.h"

struct UnitCake{
    static bool runAllTests();
    static bool runTest(const std::string& testSuiteName, const std::string& testName);
    static bool runTestSuite(const std::string& testSuiteName);
    static bool init(int argc, char** argv);
};

#endif //UNITCAKE_UNITCAKE_H
