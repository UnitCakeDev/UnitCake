//
// Created by Adrian on 18.06.2025.
//
#include "Error.h"

Error::Error(const AssertInfo& assertInfo){
    errorType_ = ErrorType::ASSERTION_FAILED;
    errorMessage_ = "   ASSERTION FAILED: " + assertInfo.assertMessage;
}

Error::Error(const std::exception& e){
    errorType_ = ErrorType::EXCEPTION_THROWN;
    errorMessage_ = "   EXCEPTION THROWN: ";
    errorMessage_ += e.what();
}