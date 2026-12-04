#pragma once

#include <string>
#include <vector>

class LSystem {
public:
    void addProduction(char predecessor, const std::string &successor, float probability = 1.f);
    std::string derive(const std::string &axiom, int iterations, unsigned int seed) const;
private:
    struct Production {
        char predecessor;
        std::string successor;
        float probability;
    };
    std::vector<Production> m_productions;
};
