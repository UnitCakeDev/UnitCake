//
// Created by Adrian on 18.06.2025.
//

#ifndef UNITCAKE_ASSERTINFO_H
#define UNITCAKE_ASSERTINFO_H
#include <string>

enum AssertType{
    ASSERT_TRUE, ASSERT_FALSE, ASSERT_EQUAL, ASSERT_NOT_EQUAL, ASSERT_THROW, ASSERT_DEATH
};
struct AssertInfo{
    AssertType type_;
    std::string assertMessage;
};
#endif //UNITCAKE_ASSERTINFO_H
