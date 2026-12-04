#pragma once

#include "shapes/shape.h"

class Lagoon : public Shape {
public:
    static float outline(float angle);

private:
    void build(int param1, int param2) override;
    static constexpr int kSlices = 96;
};
