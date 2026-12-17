//
// Created by Adrian on 21.06.2025.
//

#ifndef UNITCAKE_PARAMGENERATOR_H
#define UNITCAKE_PARAMGENERATOR_H
#include <vector>
template<typename T>
class ParamGenerator{
protected:
    std::vector<T> generatedValues_;
public:
    operator std::vector<T>&() { return generatedValues_; }
};

template<typename T>
struct Range : ParamGenerator<T> {
    Range(T from, T to) {
        for (T v = from; v < to; ++v)
            this->generatedValues_.push_back(v);
    }
};

template<typename T>
struct Values : ParamGenerator<T>{
    template<typename... Args>
    Values(Args&&... args) {
        this->generatedValues_ = std::vector<T>{std::forward<Args>(args)...};
    }
};
#endif //UNITCAKE_PARAMGENERATOR_H
