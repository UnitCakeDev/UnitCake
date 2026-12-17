//
// Created by Adrian on 19.06.2025.
//
#include "TestInfo.h"
void TestInfo::print() const{
    std::cout << "Test " << testNumber_ << " (" << testName_ << ")";
    if(!testTypeName_.empty()) std::cout << "<" << testTypeName_ << ">";
    std::cout << std::endl;
}