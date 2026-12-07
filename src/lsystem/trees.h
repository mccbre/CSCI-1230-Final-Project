#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <string>

struct PlantPart {
    // enum Kind { Branch, Leaf };
    enum Kind { Branch, Leaf, Fruit, Flower };
    Kind kind;
    glm::mat4 model;
    glm::vec3 color;
};

enum class Species { Tree, Palm, Shrub, Topiary };

struct TreePlacement {
    glm::mat4 transform;
    unsigned int seed;
    bool fruit = false;
    Species species = Species::Tree;
    std::string shape = "sphere";
    int iterations = 0;
};

namespace Trees {
Species speciesFromName(const std::string &name);
std::vector<PlantPart> generateGrove(const std::vector<TreePlacement> &placements, int bushIterations);
}
