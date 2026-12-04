#include "lsystem.h"

#include <random>

// Adds rewrite rule to l-system
void LSystem::addProduction(char predecessor, const std::string &successor, float probability) {
    m_productions.push_back({predecessor, successor, probability});
}

// Rewrites axiom based on number of iterations passed in
std::string LSystem::derive(const std::string &axiom, int iterations, unsigned int seed) const {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> uniform(0.f, 1.f);
    std::string current = axiom;
    // For each iteration
    // Rewrite symbol of previous string
    for (int step = 0; step < iterations; step++) {
        std::string next;
        // Reserve to avoid reallocation
        next.reserve(current.size() * 4);
        for (char symbol : current) {
            // Sum of probabilities of rules for symbol
            float total = 0.f;
            for (const Production &p : m_productions) {
                if (p.predecessor == symbol) total += p.probability;
            }
            // No rule
            if (total <= 0.f) {
                // Copy symbol
                next += symbol;
                continue;
            }
            // Weighted random pick
            float pick = uniform(rng) * total;
            const Production *chosen = nullptr;
            for (const Production &p : m_productions) {
                if (p.predecessor != symbol) continue;
                chosen = &p;
                pick -= p.probability;
                if (pick <= 0.f) break;
            }
            next += chosen->successor;
        }
        current = next;
    }
    return current;
}