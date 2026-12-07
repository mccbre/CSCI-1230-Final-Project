#pragma once

#include <glm/glm.hpp>
#include <vector>

// Base class for all tessellated primitives. Produces an interleaved
// vertex array per vertex, CCW front faces.
class Shape {
public:
    static constexpr int kFloatsPerVertex = 12;

    // 12 floats
    struct Vertex {
        glm::vec3 pos;
        glm::vec3 normal;
        glm::vec2 uv;
        glm::vec4 tangent;
    };

    virtual ~Shape() = default;

    // Rebuilds the vertex data for the given tessellation parameters.
    // Parameters are clamped to each shape's minimum so it never disappears.
    const std::vector<float> &generate(int param1, int param2);

    const std::vector<float> &getVertexData() const { return m_vertexData; }

protected:
    virtual void build(int param1, int param2) = 0;
    virtual int minParam1() const { return 1; }
    virtual int minParam2() const { return 1; }

    void insertVertex(const glm::vec3 &pos, const glm::vec3 &normal);
    void insertTriangle(const glm::vec3 &p0, const glm::vec3 &p1, const glm::vec3 &p2,
                        const glm::vec3 &n0, const glm::vec3 &n1, const glm::vec3 &n2);
    void insertVertex(const Vertex &v);
    void insertTriangle(const Vertex &a, const Vertex &b, const Vertex &c);

    std::vector<float> m_vertexData;
};

// A shape made by revolving one or more 2D profile curves (in the r-y plane)
// around the y-axis. Sphere, cone and cylinder differ only in their profiles.
class RevolvedShape : public Shape {
public:
    struct ProfilePoint {
        float r, y;        // distance from the y-axis, height
        float nr, ny;      // outward normal in the r-y plane
    };
    // One continuous curve with a smooth normal; the shape's surface is
    // the union of all its segments. Each segment is traced from the top of
    // the shape toward the bottom along the outside surface, so the
    // resulting triangles face outward.
    using ProfileSegment = std::vector<ProfilePoint>;

protected:
    virtual std::vector<ProfileSegment> profile(int param1) const = 0;

    int minParam2() const override { return 3; }

private:
    void build(int param1, int param2) override;
    void revolveSegment(const ProfileSegment &segment, int slices);
};
