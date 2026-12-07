#include "species.h"

// Branching tree
SpeciesDefinition treeSpecies(int iterations) {
    SpeciesDefinition s;
    // A - growing tip
    // F - segment
    // S - segment seed
    // L - leaf
    // [&FL!A]- pitch down, segment, leaf, thinner, new tip
    // "/" to space around parent
    // ' - change color

    // 3 branch
    s.lsystem.addProduction('A', "[&FL!A]/////'[&FL!A]///////'[&FL!A]", 0.6f);
    // 2 branch
    s.lsystem.addProduction('A', "[&FL!A]///////'[&FL!A]", 0.25f);
    // 4 branch
    s.lsystem.addProduction('A', "[&FL!A]/////'[&FL!A]/////'[&FL!A]/////'[&FL!A]", 0.15f);
    // Segments - lengthen
    // Leaves along branch
    s.lsystem.addProduction('F', "S/////F");
    s.lsystem.addProduction('S', "FL");
    // trunk segment, growing tip
    s.axiom = "FA";
    s.iterations = iterations;
    // Colors
    s.bark = glm::vec3(0.33f, 0.24f, 0.16f);
    s.leafDark = glm::vec3(0.12f, 0.35f, 0.10f);
    s.leafLight = glm::vec3(0.35f, 0.55f, 0.15f);
    // Leaf shape
    s.leafShape = glm::vec3(0.25f, 1.5f, 1.0f);
    return s;
}

// Palm Tree
SpeciesDefinition palmSpecies() {
    SpeciesDefinition s;
    // T - trunk tip
    // C - crown
    // P - frond tip
    // ! - taper
    // ' - alternate color
    // _ - bend
    // A - top
    // # - thinner frond stems

    // Trunk - 2 segments added for each iteration, taper, alternating colorm slight bend
    s.lsystem.addProduction('T', "!F'!F'_T");
    // Crown
    // 8 fronds tilted
    // 4 fronds tilted
    // 4 fronds, 2 droops
    s.lsystem.addProduction('C', "A#"
                                 "[&P]/[&P]/[&P]/[&P]/[&P]/[&P]/[&P]/[&P]/"
                                 "[&&P]//[&&P]//[&&P]//[&&P]//"
                                 "[~~P]//[~~P]//[~~P]//[~~P]");
    // Frond grows
    // Droop down, leaf left and right on stem
    // Can have single or double droop
    s.lsystem.addProduction('P', "[+L][-L]F~P", 0.6f) ;
    s.lsystem.addProduction('P', "[+L][-L]F~~P", 0.4f) ;
    s.axiom = "TC";
    s.iterations = 12;
    // Turtle settings
    s.turtle.angleDegrees = 45.f;
    s.turtle.radius = 0.75f;
    s.turtle.radiusScale = 0.985f;
    s.turtle.twigScale = 0.2f;
    s.turtle.bendDegrees = 2.f;
    s.turtle.droopDegrees = 10.f;
    s.turtle.leafSize = 0.7f;
    s.turtle.leafPitchDegrees = -20.f;
    // Colors
    s.bark = glm::vec3(0.62f, 0.56f, 0.46f);
    s.ringedBark = true;
    s.leafDark = glm::vec3(0.30f, 0.50f, 0.16f);
    s.leafLight = glm::vec3(0.52f, 0.66f, 0.24f);
    // Long, thin leaves
    s.leafShape = glm::vec3(0.04f, 3.4f, 0.45f);
    return s;
}

// Shrub
SpeciesDefinition shrubSpecies() {
    SpeciesDefinition s;
    // Same as branching tree
    s.lsystem.addProduction('A', "[&FL!A]/////'[&FL!A]///////'[&FL!A]", 0.6f) ;
    s.lsystem.addProduction('A', "[&FL!A]///////'[&FL!A]", 0.25f);
    s.lsystem.addProduction('A', "[&FLL!A]/////'[&FL!A]/////'[&FL!A]/////'[&FL!A]", 0.15f);
    // 4 stems
    s.axiom = "[&&A]////[&&A]////[&&A]////[&&A]";
    s.iterations = 4;
    s.turtle.radius = 0.08f;
    s.turtle.leafSize = 0.6f;
    // Colors
    s.bark = glm::vec3(0.25f, 0.20f, 0.14f);
    s.leafDark = glm::vec3(0.08f, 0.28f, 0.08f);
    s.leafLight = glm::vec3(0.20f, 0.42f, 0.12f);
    s.leafShape = glm::vec3(0.25f, 1.3f, 1.0f);
    return s;
}