//
// Created by Adrian on 18.06.2025.
//

#ifndef UNITCAKE_OPTIONAL_H
#define UNITCAKE_OPTIONAL_H
#include <memory>
#include <stdexcept>
template<typename T>
class Optional{
private:
    std::unique_ptr<T> value_;
    bool nullOpt = true;
public:
    Optional(const T& value) : value_(std::make_unique<T>(value)) { nullOpt = false; }
    Optional(Optional&& other){
        value_ = std::move(other.value_);
        nullOpt = other.nullOpt;
        other.nullOpt = true;
    }
    Optional() = default;

    Optional& operator=(Optional&& other){
        if(this != &other){
            value_ = std::move(other.value_);
            nullOpt = other.nullOpt;
            other.nullOpt = true;
        }
        return *this;
    }

    bool isNullOpt() const { return nullOpt; }

    T& getVal(){
        if(nullOpt){
            throw std::logic_error("bad optional access");
        }
        return *value_;
    }

    T&& moveVal() {
        if(nullOpt){
            throw std::logic_error("bad optional access");
        }
        T result = std::move(*value_);
        value_.reset();
        nullOpt = true;
        return result;
    }
};
#endif //UNITCAKE_OPTIONAL_H
