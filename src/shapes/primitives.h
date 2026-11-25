#pragma once

#include "shape.h"

// Unit cube centred at the origin. param1 = subdivisions per face edge.
class Cube : public Shape {
private:
    void build(int param1, int param2) override;
    void makeFace(const glm::vec3 &normal, const glm::vec3 &up, int divisions);
};

// Radius-0.5 sphere. param1 = latitude bands, param2 = longitude slices.
class Sphere : public RevolvedShape {
protected:
    int minParam1() const override { return 2; }
    std::vector<ProfileSegment> profile(int param1) const override;
};

// Height-1 cylinder, radius 0.5. param1 = vertical/radial bands, param2 = slices.
class Cylinder : public RevolvedShape {
protected:
    std::vector<ProfileSegment> profile(int param1) const override;
};

// Height-1 cone, base radius 0.5. param1 = vertical/radial bands, param2 = slices.
class Cone : public RevolvedShape {
protected:
    std::vector<ProfileSegment> profile(int param1) const override;
};
