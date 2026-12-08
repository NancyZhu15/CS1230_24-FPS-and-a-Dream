#include "sceneparser.h"
#include "scenefilereader.h"
#include <glm/gtx/transform.hpp>

#include <chrono>
#include <iostream>


// COPYED FROM LAB

// Visit a scene node, process its data, and then visit its children.
void traverseSceneGraph(SceneNode* node,glm::mat4 parentCTM,RenderData& renderData) {

    glm::mat4 currentCTM = parentCTM;// Start node with transformation inherited from its parent.

    for (SceneTransformation* transform : node->transformations) { // Apply every transformation stored in this node.
        if (transform->type == TransformationType::TRANSFORMATION_TRANSLATE) {

            currentCTM = currentCTM *glm::translate(transform->translate);  // Apply a translation.
        }
        else if (transform->type == TransformationType::TRANSFORMATION_SCALE) {

            currentCTM = currentCTM *glm::scale(transform->scale);// Apply scaling along x, y, and z.
        }

        else if (transform->type == TransformationType::TRANSFORMATION_ROTATE) {

            currentCTM = currentCTM *glm::rotate(transform->angle,transform->rotate);// Apply an axis-angle rotation.
        }

        else if (transform->type == TransformationType::TRANSFORMATION_MATRIX) {
            currentCTM = currentCTM * transform->matrix;// Apply a custom transformation matrix.
        }
    }

    for (ScenePrimitive* primitive : node->primitives) { // Add every primitive in this node to the render list.
        RenderShapeData shapeData;

        shapeData.primitive = *primitive; // Copy the primitive's information.

        shapeData.ctm = currentCTM; // Store the complete transformation from object space to world space.

        shapeData.emission = glm::vec3(primitive->material.cEmissive);

        renderData.shapes.push_back(shapeData);
    }

    for (SceneLight* light : node->lights) { // Add every light in this node to the render list.
        SceneLightData lightData{};

        lightData.id = light->id;
        lightData.type = light->type;
        lightData.color = light->color;
        lightData.function = light->function;
        lightData.penumbra = light->penumbra;
        lightData.angle = light->angle;
        lightData.width = light->width;
        lightData.height = light->height;

        lightData.pos = currentCTM * glm::vec4(0.f, 0.f, 0.f, 1.f); // A point light starts at the origin

        lightData.dir = currentCTM * glm::vec4(glm::vec3(light->dir), 0.f); // Transform the light's direction as a vector.

        renderData.lights.push_back(lightData);
    }

    // Recursively process every child node.
    for (SceneNode* child : node->children) {
        traverseSceneGraph(child, currentCTM, renderData);
    }
}

bool SceneParser::parse(std::string filepath, RenderData &renderData) {
    ScenefileReader fileReader = ScenefileReader(filepath);
    bool success = fileReader.readJSON();
    if (!success) {
        return false;
    }

    // TODO: Use your Lab 5 code here

    // copy the scene lighting and camera settings
    renderData.globalData = fileReader.getGlobalData();
    renderData.cameraData = fileReader.getCameraData();

    // clear the old objects and lights before loading another scene
    renderData.shapes.clear();
    renderData.lights.clear();

    // collect the shapes and lights with their world transformations
    traverseSceneGraph(fileReader.getRootNode(), glm::mat4(1.f), renderData);

    return true;
}
