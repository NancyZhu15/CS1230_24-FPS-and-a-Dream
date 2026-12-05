#include "cityscene.h"
#include <glm/gtc/matrix_transform.hpp>

namespace {

// add one cube shape to the scene
void box(RenderData &scene, glm::vec3 position, glm::vec3 size, glm::vec3 color, int surface = 0, glm::vec2 repeat = glm::vec2(1), glm::vec3 emission = glm::vec3(0), glm::vec2 velocity = glm::vec2(0), float angle = 0.f) {

    RenderShapeData shape{}; // create the shape
    shape.primitive.type = PrimitiveType::PRIMITIVE_CUBE; // all of it is made of cubeeeeeees

    auto &m = shape.primitive.material;
    m.clear();

    m.cAmbient = glm::vec4(color,1); //lights
    m.cDiffuse = glm::vec4(color,1);
    m.cSpecular = glm::vec4(0.25f,0.25f,0.3f,1);
    m.shininess = 24.f;

    //transform cube
    shape.ctm = glm::translate(glm::mat4(1), position) * glm::rotate(glm::mat4(1), angle, glm::vec3(0,1,0)) * glm::scale(glm::mat4(1), size);

    //texture settings
    shape.surface = surface;
    shape.repeat = repeat;
    shape.emission = emission;
    shape.scrollVelocity = velocity;
    scene.shapes.push_back(shape); //push_back() adds it to the list that Realtime::paintGL() loops over.
}

//old code
void pointLight(RenderData &scene, glm::vec3 position, glm::vec3 color) {

    SceneLightData light{};
    light.type = LightType::LIGHT_POINT;
    light.pos = glm::vec4(position,1);
    light.color = glm::vec4(color,1);
    light.function = glm::vec3(1.f,0.025f,0.007f);
    scene.lights.push_back(light);
}

//creates the starting camera, lighting settings, and directional light shared by the city and material test scene.
RenderData baseScene() {

    RenderData scene{};

    scene.globalData = {0.30f,0.85f,0.35f,0.f};
    scene.cameraData.pos = glm::vec4(0,4,22,1);
    scene.cameraData.look = glm::vec4(0,-0.07f,-1,0);
    scene.cameraData.up = glm::vec4(0,1,0,0);
    scene.cameraData.heightAngle = glm::radians(55.f);

    //DIreCTIONAL LIGHT
    SceneLightData moon{};
    moon.type = LightType::LIGHT_DIRECTIONAL;
    moon.dir = glm::vec4(-0.4f,-1.f,-0.3f,0);
    moon.color = glm::vec4(0.28f,0.32f,0.48f,1);
    scene.lights.push_back(moon);

    return scene;
}
}

RenderData makeNeonCity() {

    auto scene = baseScene();

    box(scene,
        {0,-0.22f,0}, // ground center slightly below y =0
        {58,0.35f,58}, // wide thin slab
        {0.21f,0.23f,0.28f}, // ground color kina gray blue?
        2, // surface
        {18,18});// texture repeasts 18 times on each axis

    // two roads make one intersection, with raised sidewalks around the buildings this is the two perpendicular roads

    box(scene,{0,-0.025f,0},{11,0.05f,58},{0.065f,0.075f,0.11f},2,{8,24}); //11 wide along X, 58 long along Z

    box(scene,{0,-0.02f,0},{58,0.05f,11},{0.065f,0.075f,0.11f},2,{24,8}); //58 long along X, 11 wide along Z.

    glm::vec3 pink(1.f,0.12f,0.55f), cyan(0.08f,0.8f,1.f); // NEON COLORs - super basic for now gotta fix later

    //four building location loop
    for (int sx : {-1,1})

        for (int sz : {-1,1}) {

        float x = sx * 13.f, z = sz * 13.f; // one building in each corner at intersection
        float h = (sx == sz ? 13.f : 10.f); // building height diagona building share same height

        box(scene,{x,0.08f,z},{14,0.22f,14},{0.42f,0.44f,0.49f},2,{9,9}); // side walk + building
        box(scene,{x,h/2.f+0.2f,z},{11,h,11},{0.65f,0.57f,0.62f},1,{5,h/2}); // 14 x 14 slab under building

        glm::vec3 neon = sx == sz ? pink : cyan; //diagonal building match colors

        // small ordinary draws are reused scene geometry, not an instancing claim

        for (int floor = 0; floor < int(h/2); floor++) for (int col = -2; col <= 2; col++) { // either 5 rows or 6 rows

            float y = 1.3f + floor*1.9f;
            box(scene,{x+col*1.8f,y,z-sz*5.53f},{0.65f,0.75f,0.06f},neon,0,{1,1},neon*0.45f); // add windows to two faces
            box(scene,{x-sx*5.53f,y,z+col*1.8f},{0.06f,0.75f,0.65f},neon,0,{1,1},neon*0.45f); // other face
        }
        // an inset dark frame keeps the animated sign easy to spot
        box(scene,{x,3.5f,z-sz*5.68f},{8.4f,1.9f,0.22f},{0.02f,0.025f,0.04f}); //horizontal sign
        box(scene,{x,3.5f,z-sz*5.82f},{8,1.5f,0.07f},{1,1,1},3,{1,1},{1,1,1},{0.10f*sx,0});// darker frame that the sign sits on
        box(scene,{x-sx*5.68f,5.f,z},{0.22f,3.4f,2.f},{0.02f,0.025f,0.04f}); // vertical sign on other face - decided to change it  to horizonal so it looks better...
        box(scene,{x-sx*5.82f,5.f,z},{0.07f,3.f,1.7f},{1,1,1},4,{1,1},{1,1,1},{0.07f*sz,0});

        pointLight(scene,{sx*6.f,5,sz*7.f},neon*1.35f);
    }
    // flat cuboids also make the crosswalks and center lane markings
    for (int s : {-1,1}) { // do on other side of the intersections

        for (int i = -4; i <= 4; i++) { //cross walk stripes 9 stripes

            box(scene,{float(i),0.025f,s*5.f},{0.55f,0.015f,2.f},{0.65f,0.7f,0.76f});
            box(scene,{s*5.f,0.026f,float(i)},{2.f,0.015f,0.55f},{0.65f,0.7f,0.76f});
        }
        for (int i = 10; i < 27; i += 4) { // dashed yellow lines 5 dashes on each road

            box(scene,{0,0.025f,float(s*i)},{0.14f,0.02f,2},{0.9f,0.65f,0.15f});
            box(scene,{float(s*i),0.025f,0},{2,0.02f,0.14f},{0.9f,0.65f,0.15f});
        }
    }
    return scene; // return the whole city :"D
}

//TEST TEST TEST TEST
RenderData makeMaterialTest() {

    //basic scene, directional light, and camera
    auto scene = baseScene();
    scene.cameraData.pos = glm::vec4(0,3.2f,12,1); // camera comes closer
    scene.cameraData.look = glm::vec4(0,-0.08f,-1,0);
    scene.globalData.ka = 0.12f; // ambeient lighting lower

    box(scene,{-2.5f,2,0},{4,4,0.4f},{0.8f,0.65f,0.62f},1,{3,3}); // straight brick wall :D tecture is repeated three times along each axis

    box(scene,{2.5f,2,0},{3.5f,4,0.8f},{0.8f,0.65f,0.62f},1,{3,3},{0,0,0},{0,0},0.5f); //roated brick wall
    //testing if it is sitll profucing the correct oriented lighting even when roated + scaled

    box(scene,{0,-0.15f,2},{12,0.25f,10},{0.45f,0.49f,0.55f},2,{8,8}); //Creates a flat pavement slab.
    // tests a horizontal surface with a different normal map, alongside the vertical brick walls.

    box(scene,{0,5.f,0},{7,1,0.1f},{1,1,1},3,{1,1},{1,1,1},{0.1f,0}); // scrolling sign
    //10 seconds moves through one complete texture repeat

    pointLight(scene,{-4,4,4},{1.f,0.55f,0.7f}); // two colored lights :D
    pointLight(scene,{4,3,3},{0.25f,0.8f,1.f});
    return scene;
}

std::vector<glm::vec3> streetPath() {

    return {{0,3,22},{0,3,12},{0,3,0},{12,3,0},{22,4,0},{12,7,0},{0,9,0},{0,6,28}};
}
std::vector<glm::vec3> overheadPath() { //Y = 19 constant height above buildings

    return {{0,19,25},{18,19,18},{25,19,0},{18,19,-18}, {0,19,-25},{-18,19,-18},{-25,19,0},{-18,19,18}};
}
