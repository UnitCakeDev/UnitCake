//
// Created by Adrian on 21.06.2025.
//

#ifndef UNITCAKE_PARAMCOMBINATION_H
#define UNITCAKE_PARAMCOMBINATION_H
#include <vector>
template<typename... Ts>
class ParamCombination{
private:
    std::vector<std::tuple<Ts...>> paramCombinations_;
public:

    template<std::size_t I = 0>
    typename std::enable_if<I == sizeof...(Ts), void>::type
    generateRecursive(std::tuple<Ts...>& current, const std::tuple<std::vector<Ts>...>& paramLists) {
        paramCombinations_.push_back(current);
    }

    template<std::size_t I = 0>
    typename std::enable_if<I < sizeof...(Ts), void>::type
    generateRecursive(std::tuple<Ts...>& current, const std::tuple<std::vector<Ts>...>& paramLists) {
        const auto& vec = std::get<I>(paramLists);
        for (const auto& val : vec) {
            std::get<I>(current) = val;
            generateRecursive<I + 1>(current, paramLists);
        }
    }

    void generateAll(const std::tuple<std::vector<Ts>...>& paramLists) {
        std::tuple<Ts...> current{};
        generateRecursive(current, paramLists);
    }

    std::tuple<Ts...> getCombination(std::size_t combinationIndex){
        return paramCombinations_[combinationIndex];
    }

    std::size_t getCombinationCount(){return paramCombinations_.size();}
};

#endif //UNITCAKE_PARAMCOMBINATION_H
