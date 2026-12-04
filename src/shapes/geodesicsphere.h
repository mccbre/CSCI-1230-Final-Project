#pragma once
#include "shape.h"

class GeodesicSphere : public Shape {
public:
    explicit GeodesicSphere(bool raisedPanels = true) : m_raisedPanels(raisedPanels) {}
private:
    void build(int param1, int param2) override;
    void addPanel(const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c);
    void insertFlatPanel(const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c);
    void insertRaisedPanel(const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c);
    void insertUVTriangle(const glm::vec3 &p0, const glm::vec3 &p1, const glm::vec3 &p2,
                          const glm::vec2 &t0, const glm::vec2 &t1, const glm::vec2 &t2);
    bool m_raisedPanels;
};
