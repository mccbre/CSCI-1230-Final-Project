#include "trees.h"
#include "species.h"

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <random>

// Helpers, constants/variables
namespace {
// Chance of orange and size
const float kOrangeChance = 0.45f;
const float kOrangeSize = 0.55f;
const glm:: vec3 kOrange(1.0f, 0.5f, 0.05f);
// Chance of flower, size, color options
const float kFlowerChance = 0.8f;
const float kFlowerSize = 0.45f;
const glm:: vec3 kFlowerColors[4] = {
    glm::vec3(0.85f, 0.10f, 0.15f),
    glm::vec3(0.85f, 0.20f, 0.60f),
    glm::vec3(0.95f, 0.95f, 0.90f),
    glm::vec3(1.00f, 0.80f, 0.20f),
};

// Map cylinder onto branch
glm::mat4 branchMatrix(const TurtleBranch &b) {
    glm:: vec3 axis = b.end - b.start;
    float length = glm::length(axis);
    glm:: vec3 dir = axis / length;
    glm:: vec3 helper = std::abs (dir.y) < 0.99f ? glm::vec3(0.f, 1.f, 0.f) : glm::vec3(1.f, 0.f, 0.f);
    glm:: vec3 side = glm:: normalize(glm::cross(dir, helper));
    glm::vec3 other = glm::cross(side, dir);
    float diameter = 2.f * b.radius;
    glm::mat4 m(1.f);
    m[0] = glm::vec4(side * diameter, 0.f);
    m[1] = glm::vec4(dir * length, 0.f);
    m[2] = glm::vec4(other * diameter, 0.f) ;
    m[3] = glm::vec4(0.5f * (b.start + b.end), 1.f);
    return m;
}

// Map sphere onto leaf
glm::mat4 leafMatrix(const TurtleLeaf &leaf, float size, float pitch, const glm:: vec3 &shape) {
    glm::vec3 H = leaf.heading * std::cos(pitch) - leaf.up * std::sin(pitch);
    glm::vec3 U = leaf.heading * std::sin(pitch) + leaf.up * std::cos (pitch);
    glm::vec3 L = leaf.left;
    glm::vec3 center = leaf.position + H * (0.5f * shape.y * size);
    glm::mat4 m(1.f);
    m[0] = glm::vec4(U * (shape.x * size), 0.f);
    m[1] = glm::vec4(H * (shape.y * size), 0.f);
    m[2] = glm::vec4(L * (shape.z * size), 0.f);
    m[3] = glm::vec4(center, 1.f);
    return m;
}

// Scale sphere to make fruit, flowers
glm::mat4 ballMatrix(const glm::vec3 &center, float size) {
    return glm::translate(glm::mat4(1.f), center) * glm::scale(glm::mat4(1.f), glm::vec3(size));
}

// Leaf color (light <-> dark)
glm::vec3 leafColor(int colorIndex, unsigned int seed,
                    const glm:: vec3 &dark, const glm:: vec3 &light) {
    float t = std::fmod(0.21f * float (colorIndex) + 0.13f * float (seed % 7), 1.f);
    return glm::mix(dark, light, t);
}

// Values for topiary ball
const glm::vec3 kTopiaryCenter(0.f, 0.6f, 0.f);
const float kTopiaryRadius = 0.38f;
const int kTopiaryLeaves = 900;

// Helper which allows for tree to become a topiary sphere
bool clipToSphere(const glm::vec3 &a, glm::vec3 &b, const glm::vec3 &c, float R) {
    // Compare distance to center
    if (glm::length(a - c) > R) return false;
    if (glm::length(b - c) <= R) return true;
    // Find where cross sphere
    glm::vec3 d = b - a;
    glm::vec3 f = a - c;
    float A = glm::dot(d, d);
    float B = 2.f * glm::dot(f, d);
    float C = glm::dot(f, f) - R * R;
    float t = (-B + std::sqrt(std::max(0.f, B * B - 4.f * A * C))) / (2.f * A);
    b = a + glm::clamp(t, 0.f, 1.f) * d;
    return true;
}

// L-system and turtle operations for a plant
TurtleResult growPlant(const SpeciesDefinition &s, const TreePlacement &p) {
    int iterations = p.iterations > 0? p.iterations : s.iterations;
    std::string symbols = s.lsystem.derive(s.axiom, iterations, p.seed);
    return interpretTurtle(symbols, s.turtle);
}

// Find top of plant
float plantTop (const TurtleResult &plant, bool includeLeaves) {
    float top = 0.001f;
    for (const TurtleBranch &b : plant.branches) top = std::max({top, b.start.y, b.end.y});
    if (includeLeaves) {
        for (const TurtleLeaf &leaf: plant.leaves) top = std::max(top, leaf.position.y);
    }
    return top;
}

// Builds topiary shaped as a ball
// Spherical shell of leaves
void addTopiary(const TreePlacement &p, const SpeciesDefinition &tree, std::vector<PlantPart> &parts) {
    const glm::vec3 c = kTopiaryCenter;
    const float R = kTopiaryRadius;
    // Random
    std::mt19937 rng(p.seed * 265435761u + 7u);
    std::uniform_real_distribution<float> uni(0.f, 1.f);
    // Darker leaves with flowers
    const glm::vec3 dark = p.fruit ? glm::vec3(0.05f, 0.16f, 0.05f) : glm::vec3(0.08f, 0.26f, 0.08f);
    const glm::vec3 light = p.fruit ? glm::vec3(0.10f, 0.26f, 0.08f) : glm::vec3(0.20f, 0.42f, 0.14f);
    if (p.shape != "ball") {
        // If not shape "ball" - add trunk from ground
        TurtleBranch trunk{glm::vec3(0.f), c, 0.03f, 0};
        parts.push_back({PlantPart::Branch, p.transform * branchMatrix(trunk), tree.bark});
    }
    // Grow regular tree
    TurtleResult plant = growPlant(tree, p);
    float top = plantTop(plant, false);
    // Scale tree so branches fill when clipped
    glm::vec3 base = c - glm::vec3(0.f, R, 0.f);
    float s = 2.6f * R / top;
    glm::mat4 toUnit = glm::translate(glm::mat4(1.f), base) * glm::scale(glm::mat4(1.f), glm::vec3(s));
    // Ball center in tree
    glm::vec3 cL = (c - base) / s;
    float RL = R / s;
    // For each branch
    for (TurtleBranch b : plant.branches) {
        // Keep branches inside ball
        // Clip branches outside of ball
        if (!clipToSphere(b.start, b.end, cL, RL)) continue;
        if (glm::length(b.end - b.start) < 1e-5f) continue;
        parts.push_back({PlantPart::Branch, p. transform * toUnit * branchMatrix(b), tree.bark});
    }
    // Keep leaves inside ball
    const float leafPitch = glm::radians(tree.turtle.leafPitchDegrees);
    for (const TurtleLeaf &leaf : plant.leaves) {
        if (glm::length(leaf.position - cL) > RL) continue;
        parts.push_back({PlantPart::Leaf,
                        p.transform * toUnit * leafMatrix(leaf, tree.turtle.leafSize, leafPitch, tree.leafShape),
                        glm::mix(dark, light, uni(rng))});
    }
    // Extra leaves spread along surface of ball
    // golden angle spiral top to bottom along sphere
    const float golden = float(M_PI) * (3.f - std::sqrt(5.f));
    for (int i = 0; i < kTopiaryLeaves; i++) {
        // height +1 to -1
        float y = 1.f - 2.f * (float(i) + 0.5f) / float(kTopiaryLeaves);
        // Radius at height
        float r = std::sqrt(1.f- y * y);
        float phi = golden * float(i);
        // Outward normal
        glm::vec3 n(r * std::cos(phi), y, r * std::sin(phi));
        // Helper to determine tangent perpendicular to n
        glm::vec3 helper = std::abs(n.y) < 0.9f ? glm::vec3(0.f, 1.f, 0.f) : glm::vec3(1.f, 0.f, 0.f);
        glm::vec3 t = glm::normalize(glm::cross(helper, n));
        // Randomized spin
        float spin = 2.f * float(M_PI) * uni(rng);
        t = t * std::cos(spin) + glm::cross(n, t) * std::sin(spin);
        glm::vec3 b = glm::cross(n, t);
        // Randomize from center
        glm::vec3 pos = c + n * (R * (0.94f + 0.08f * uni(rng)));
        // Randomize leaf size
        float size = 0.05f + 0.02f * uni (rng);
        // Flat leaf
        glm::mat4 m(1.f);
        m[0] = glm::vec4(n * (0.15f * size), 0.f);
        m[1] = glm::vec4(t * size, 0.f);
        m[2] = glm::vec4(b * (0.7f * size), 0.f);
        m[3] = glm::vec4(pos, 1.f);
        parts.push_back({PlantPart::Leaf, p.transform * m, glm::mix(dark, light, uni(rng))});
        // Flower/fruit
        if (p.fruit && uni(rng) < 0.7f) {
            glm::vec3 bloomPos = c + n * (R * 1.01f);
            parts.push_back({PlantPart::Flower, p.transform * ballMatrix(bloomPos, 0.022f),
                             glm::vec3(0.95f, 0.40f, 0.08f)});
        }
    }
}
}

// Get species type from name in scene file
Species Trees::speciesFromName(const std::string &name) {
    if (name == "palm") return Species::Palm;
    if (name == "shrub") return Species::Shrub;
    if (name == "topiary") return Species::Topiary;
    return Species::Tree;
}

// Builds branches, leaves, flowers/fruit for plants
std::vector<PlantPart> Trees::generateGrove(const std::vector<TreePlacement> &placements, int bushIterations) {
    // Build species once for all plants
    SpeciesDefinition tree = treeSpecies(bushIterations);
    SpeciesDefinition palm = palmSpecies();
    SpeciesDefinition shrub = shrubSpecies();
    std::vector<PlantPart> parts;
    for (const TreePlacement &p : placements) {
        if (p.species == Species::Topiary) {
            // Build topiary
            addTopiary(p, tree, parts);
            continue;
        }
        // Pick species
        const SpeciesDefinition *chosen = &tree;
        if (p.species == Species::Palm) chosen = &palm;
        if (p.species == Species::Shrub) chosen = &shrub;
        const SpeciesDefinition &s = *chosen;
        TurtleResult plant = growPlant(s, p);
        // Scale and transform plant
        glm::mat4 place = p.transform * glm::scale(glm::mat4(1.f), glm::vec3(1.f / plantTop(plant, true)));
        // For each branch (cylinder)
        for (const TurtleBranch &b : plant.branches) {
            // 0 length - can't build
            if (glm::length(b.end - b.start) < 1e-5f) continue;
            glm::vec3 color = s.bark;
            // Palm tree - alternating bark color
            if (s.ringedBark && (b.colorIndex % 2 == 1)) color *= 0.8f;
            parts.push_back({PlantPart::Branch, place * branchMatrix(b), color});
        }
        const float leafPitch = glm::radians(s.turtle.leafPitchDegrees);
        // For each leaf (scaled sphere)
        for (const TurtleLeaf &leaf : plant.leaves) {
            parts.push_back({PlantPart::Leaf, place * leafMatrix(leaf, s.turtle.leafSize, leafPitch, s.leafShape),
                             leafColor (leaf.colorIndex, p.seed, s.leafDark, s.leafLight)});
        }
        if (!p.fruit) continue;
        std::mt19937 extraRng(p.seed * 7919U + 17u);
        std::uniform_real_distribution<float> chance(0.f, 1.f);
        if (p.species == Species::Tree) {
            for (const glm::vec3 &tip : plant.apices) {
                // Oranges below some tips
                if (chance(extraRng) > kOrangeChance) continue;
                glm::vec3 center = tip - glm::vec3(0.f, 0.6f * kOrangeSize, 0.f);
                parts.push_back({PlantPart::Fruit, place * ballMatrix(center, kOrangeSize), kOrange});
            }
        } else if (p.species == Species::Shrub) {
            // Choose flower color for shrub
            glm::vec3 flowerColor = kFlowerColors[p.seed % 4];
            for (const glm::vec3 &tip : plant.apices) {
                // Flower on some tips
                if (chance(extraRng) > kFlowerChance) continue;
                parts.push_back({PlantPart::Flower, place * ballMatrix(tip, kFlowerSize), flowerColor});
            }
        }
    }
    return parts;
}

