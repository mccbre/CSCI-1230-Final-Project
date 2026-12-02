#pragma once

#include <vector>
#include <glm/glm.hpp>
#include <GL/glew.h>

class ColorGrading {
public:
    enum class Preset {
        Day,
        Sunset,
        Night
    };
    static constexpr int LUT_SIZE = 32;
    std::vector<float> generateLUT(Preset preset);

    void initialize();
    void destroy();
    GLuint getLUT(Preset preset) const;

private:
    struct GradingParams {
        float exposure = 1.f;
        float contrast = 1.f;
        float saturation = 1.f;

        glm::vec3 shadowTint{1.f};
        glm::vec3 midtoneTint{1.f};
        glm::vec3 highlightTint{1.f};
    };
    GradingParams getGradingParams(Preset preset) const;


    glm::vec3 gradeColor(glm::vec3 color, Preset preset);
    GLuint createLUTTexture(Preset preset);
    GLuint m_dayLUT = 0;
    GLuint m_sunsetLUT = 0;
    GLuint m_nightLUT = 0;
};