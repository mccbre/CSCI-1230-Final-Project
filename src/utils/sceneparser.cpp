#include "sceneparser.h"
#include "scenefilereader.h"
#include "transforms.h"
#include <glm/gtx/transform.hpp>

#include <chrono>
#include <iostream>

// bool SceneParser::parse(std::string filepath, RenderData &renderData) {
//     ScenefileReader fileReader = ScenefileReader(filepath);
//     bool success = fileReader.readJSON();
//     if (!success) {
//         return false;
//     }

//     // TODO: Use your Lab 5 code here

//     return true;
// }


namespace {

glm::mat4 toMatrix(const SceneTransformation &t) {
    switch (t.type) {
    case TransformationType::TRANSFORMATION_TRANSLATE: return transforms::translate(t.translate);
    case TransformationType::TRANSFORMATION_SCALE:     return transforms::scale(t.scale);
    case TransformationType::TRANSFORMATION_ROTATE:    return transforms::rotate(t.rotate, t.angle);
    case TransformationType::TRANSFORMATION_MATRIX:    return t.matrix;
    }
    return glm::mat4(1.f);
}

// Depth-first traversal: each node's CTM is its parent's CTM times its own
// transformations, applied in the order they are listed.
void traverse(const SceneNode *node, glm::mat4 ctm, RenderData &renderData) {
    for (const SceneTransformation *t : node->transformations) {
        ctm = ctm * toMatrix(*t);
    }

    for (const ScenePrimitive *prim : node->primitives) {
        renderData.shapes.push_back(RenderShapeData{*prim, ctm});
    }

    for (const SceneLight *light : node->lights) {
        SceneLightData data;
        data.id       = light->id;
        data.type     = light->type;
        data.color    = light->color;
        data.function = light->function;
        data.pos      = ctm * glm::vec4(0.f, 0.f, 0.f, 1.f);
        data.dir      = ctm * glm::vec4(glm::vec3(light->dir), 0.f);
        data.penumbra = light->penumbra;
        data.angle    = light->angle;
        data.width    = light->width;
        data.height   = light->height;
        renderData.lights.push_back(data);
    }

    // BRYCE PAR-TICKLES!!!
    // launchers fire from the node's origin, like point lights
    for (const SceneFireworkData *fw : node->fireworks) {
        renderData.fireworks.push_back(RenderFireworkData{*fw, glm::vec3(ctm * glm::vec4(0.f, 0.f, 0.f, 1.f))});
    }
    // MORE BRYCE STUFF???

    for (const SceneNode *child : node->children) {
        traverse(child, ctm, renderData);
    }
}

} // namespace

bool SceneParser::parse(std::string filepath, RenderData &renderData) {
    ScenefileReader fileReader = ScenefileReader(filepath);
    bool success = fileReader.readJSON();
    if (!success) {
        return false;
    }

    renderData.globalData = fileReader.getGlobalData();
    renderData.cameraData = fileReader.getCameraData();
    renderData.shapes.clear();
    renderData.lights.clear();
    renderData.fireworks.clear();   // PARTICLE BRYCE

    traverse(fileReader.getRootNode(), glm::mat4(1.f), renderData);
    return true;
}
