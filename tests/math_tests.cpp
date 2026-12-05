#include "gearup/camerapath.h"
#include "gearup/cityscene.h"
#include "gearup/vertexdata.h"
#include "camera.h"
#include "shapes/Cube.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <iostream>
#include <stdexcept>

void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}
bool finite(glm::vec3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }

int main() {
    try {
        CameraPath path;
        require(path.sample(0.f)==glm::vec3(0),"empty path");
        path.setPoints({{1,2,3}});
        require(path.sample(0.5f)==glm::vec3(1,2,3),"short path fallback");
        path.setPoints({{1,2,3},{1,2,3},{1,2,3},{1,2,3}});
        require(!path.valid() && finite(path.sample(1.f)),"zero length path");
        for (auto points : {streetPath(),overheadPath()}) {
            path.setPoints(points);
            require(path.valid(),"demo path validity");
            require(glm::length(path.sample(0)-path.sample(1))<0.0001f,"loop position");
            require(glm::length(path.sample(-0.2f)-path.sample(0.8f))<0.0001f,"reverse wrapping");
            auto before = path.sample(0)-path.sample(-0.0001f);
            auto after = path.sample(0.0001f)-path.sample(0);
            require(glm::dot(glm::normalize(before),glm::normalize(after))>0.995f,"loop tangent continuity");
            float minStep=1e9f,maxStep=0;
            for (int i=0;i<1000;i++) {
                float phase=i/1000.f;
                auto p=path.sample(phase);
                require(finite(p),"finite camera position");
                float step=glm::length(path.sample(phase+0.001f)-p);
                minStep=std::min(minStep,step); maxStep=std::max(maxStep,step);
            }
            require(maxStep/minStep<1.06f,"arc-length speed consistency");
        }
        Cube cube; cube.updateParams(3);
        auto original=cube.generateShape();
        auto vertices=GearUp::texturedVertices(original,true);
        require(vertices.size()/14==original.size()/6,"vertex count preserved");
        for (size_t i=0;i<vertices.size();i+=14) {
            glm::vec3 n(vertices[i+3],vertices[i+4],vertices[i+5]);
            glm::vec3 t(vertices[i+8],vertices[i+9],vertices[i+10]);
            glm::vec3 b(vertices[i+11],vertices[i+12],vertices[i+13]);
            require(glm::dot(glm::cross(t,b),n)>0.999f,"cube tangent orientation");
            require(vertices[i+6]>=-0.0001f && vertices[i+6]<=1.0001f,"uv u range");
            require(vertices[i+7]>=-0.0001f && vertices[i+7]<=1.0001f,"uv v range");
            glm::mat4 model=glm::rotate(glm::mat4(1),0.7f,glm::vec3(0,1,0))*glm::scale(glm::mat4(1),glm::vec3(-2,4,0.5f));
            glm::vec3 wn=glm::normalize(glm::transpose(glm::inverse(glm::mat3(model)))*n);
            glm::vec3 wt=glm::mat3(model)*t;
            wt=glm::normalize(wt-wn*glm::dot(wn,wt));
            require(std::abs(glm::dot(wn,wt))<0.0001f,"scaled normal tangent perpendicularity");
        }
        bool rejected=false;
        try { GearUp::texturedVertices({1,2,3},true); } catch (const std::invalid_argument &) { rejected=true; }
        require(rejected,"invalid vertex data rejected");
        auto scene=makeNeonCity();
        require(!scene.shapes.empty() && scene.lights.size()<=8,"city render data");
        int textured=0,signs=0;
        for (const auto &s:scene.shapes) {
            require(std::abs(glm::determinant(glm::mat3(s.ctm)))>0.f,"valid shape transform");
            textured += s.surface==1 || s.surface==2;
            signs += s.surface==3;
        }
        require(textured>0 && signs==8,"city material coverage");
        Camera camera(scene.cameraData,800,600);
        path.setPoints(streetPath());
        for (int i=0;i<=1000;i++) {
            auto p=path.sample(i/1000.f);
            for (const auto &shape : scene.shapes) {
                glm::vec3 object = glm::vec3(glm::inverse(shape.ctm) * glm::vec4(p,1));
                require(!(std::abs(object.x)<0.5f && std::abs(object.y)<0.5f && std::abs(object.z)<0.5f),"street camera must stay outside scene geometry");
            }
            auto target=path.sample(i/1000.f+0.04f);
            camera.setPose(p,target);
            auto identity=camera.getViewMatrix()*camera.getInverseViewMatrix();
            for (int col=0;col<4;col++) for (int row=0;row<4;row++)
                require(std::abs(identity[col][row]-(col==row?1.f:0.f))<0.0001f,"view inverse consistency");
        }
        camera.setPose({0,0,0},{0,1,0});
        require(std::isfinite(camera.getViewMatrix()[0][0]),"vertical look fallback");
        camera.setPose({0,0,0},{0,0,0});
        require(std::isfinite(camera.getViewMatrix()[0][0]),"zero direction fallback");
        std::cout << "PASS: spline loop/reverse/speed/degeneracy, cube uv frames, scaled transforms, city data, camera poses\n";
    } catch (const std::exception &e) {
        std::cerr << "FAIL: " << e.what() << '\n'; return 1;
    }
}
