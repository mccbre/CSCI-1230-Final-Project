#pragma once
#include <glm/glm.hpp>
#include <string>
#include "lsystem.h"
#include "turtle.h"


struct SpeciesDefinition {
    LSystem lsystem;
    std::string axiom;
    int iterations = 4;
    TurtleSettings turtle;
    glm::vec3 bark;
    bool ringedBark = false;
    glm::vec3 leafDark;
    glm::vec3 leafLight;
    glm::vec3 leafShape;
};

SpeciesDefinition treeSpecies(int iterations);
SpeciesDefinition palmSpecies();
SpeciesDefinition shrubSpecies();