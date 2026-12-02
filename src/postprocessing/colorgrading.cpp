#include "colorgrading.h"

std::vector<float> ColorGrading::generateLUT(Preset preset){
    // 3D LUT
    std::vector<float> data;
    data.reserve(LUT_SIZE * LUT_SIZE * LUT_SIZE * 3);
    // map pixel RGB to LUT
    for (int b = 0; b < LUT_SIZE; b++) {
        for (int g = 0; g < LUT_SIZE; g++) {
            for (int r = 0; r < LUT_SIZE; r++) {
                glm::vec3 color(
                    float(r) / (LUT_SIZE - 1),
                    float(g) / (LUT_SIZE - 1),
                    float(b) / (LUT_SIZE - 1)
                    );

                color = gradeColor(color, preset);
                color = glm::clamp(color, 0.f, 1.f);

                data.push_back(color.r);
                data.push_back(color.g);
                data.push_back(color.b);
            }
        }
    }

    return data;
}
GLuint ColorGrading::createLUTTexture(Preset preset){
    auto data = generateLUT(preset);
    GLuint texture = 0;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_3D, texture);

    glTexImage3D(GL_TEXTURE_3D, 0, GL_RGB16F, LUT_SIZE, LUT_SIZE, LUT_SIZE, 0, GL_RGB, GL_FLOAT, data.data());
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_3D, 0);
    return texture;
}
void ColorGrading::initialize() {
    destroy();
    m_dayLUT = createLUTTexture(Preset::Day);
    m_sunsetLUT = createLUTTexture(Preset::Sunset);
    m_nightLUT = createLUTTexture(Preset::Night);
}
void ColorGrading::destroy() {
    glDeleteTextures(1, &m_dayLUT);
    glDeleteTextures(1, &m_sunsetLUT);
    glDeleteTextures(1, &m_nightLUT);

    m_dayLUT = 0;
    m_sunsetLUT = 0;
    m_nightLUT = 0;
}
GLuint ColorGrading::getLUT(Preset preset) const {
    switch (preset) {
    case Preset::Day:
        return m_dayLUT;

    case Preset::Sunset:
        return m_sunsetLUT;

    case Preset::Night:
        return m_nightLUT;
    }

    return 0;
}
glm::vec3 ColorGrading::gradeColor(glm::vec3 color, Preset preset) {
    GradingParams params = getGradingParams(preset);

    const glm::vec3 luminanceWeights(0.2126f, 0.7152f, 0.0722f);
    color *= params.exposure;
    color = (color - 0.5f) * params.contrast + 0.5f;
    float luminance = glm::dot(color, luminanceWeights);

    color = glm::mix(glm::vec3(luminance), color, params.saturation);
    luminance = glm::clamp(glm::dot(color, luminanceWeights), 0.f, 1.f);

    float shadows = 1.f - glm::smoothstep(0.f, 0.5f, luminance);
    float highlights = glm::smoothstep(0.5f, 1.f, luminance);
    float midtones = 1.f - shadows - highlights;

    glm::vec3 tint =
        shadows * params.shadowTint +
        midtones * params.midtoneTint +
        highlights * params.highlightTint;

    color *= tint;

    return glm::clamp(color, 0.f, 1.f);
}
ColorGrading::GradingParams ColorGrading::getGradingParams(Preset preset) const {
    GradingParams params;

    switch (preset) {
    case Preset::Day:
        params.exposure = 1.05f;
        params.contrast = 1.05f;
        params.saturation = 1.05f;

        params.shadowTint    = {0.95f, 0.98f, 1.05f};
        params.midtoneTint   = {1.00f, 1.00f, 1.00f};
        params.highlightTint = {1.02f, 1.02f, 1.00f};
        break;

    case Preset::Sunset:
        params.exposure = 0.95f;
        params.contrast = 1.10f;
        params.saturation = 1.15f;

        params.shadowTint    = {1.05f, 0.75f, 1.20f};
        params.midtoneTint   = {1.15f, 0.95f, 0.80f};
        params.highlightTint = {1.10f, 1.02f, 0.85f};
        break;

    case Preset::Night:
        params.exposure = 0.85f;
        params.contrast = 1.25f;
        params.saturation = 1.30f;

        params.shadowTint    = {0.75f, 0.55f, 1.30f};
        params.midtoneTint   = {0.95f, 0.80f, 1.15f};
        params.highlightTint = {1.00f, 1.00f, 1.00f};
        break;
    }

    return params;
}