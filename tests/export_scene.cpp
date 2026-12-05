// export the actual c++ scene and mesh for the optional headless gpu checks
#include "gearup/cityscene.h"
#include "gearup/vertexdata.h"
#include "gearup/camerapath.h"
#include "shapes/Cube.h"
#include "camera.h"
#include <iostream>
#include <string>

template<class V> void vector(const V &v, int size) {
    std::cout << '[';
    for(int i=0;i<size;i++) { if(i)std::cout<<','; std::cout<<v[i]; }
    std::cout << ']';
}
void matrix(const glm::mat4 &m) {
    std::cout<<'[';
    for(int c=0;c<4;c++)for(int r=0;r<4;r++) { if(c||r)std::cout<<',';std::cout<<m[c][r]; }
    std::cout<<']';
}
int main(int argc,char **argv) {
    bool material=argc>1 && std::string(argv[1])=="material";
    auto scene=material?makeMaterialTest():makeNeonCity();
    Camera camera(scene.cameraData,960,720);
    if(argc>2) {
        CameraPath path;
        bool overhead=std::string(argv[1])=="overhead";
        path.setPoints(overhead?overheadPath():streetPath());
        float phase=std::stof(argv[2]);
        camera.setPose(path.sample(phase),overhead?glm::vec3(0,3,0):path.sample(phase+0.04f));
    }
    Cube cube;cube.updateParams(1);
    auto vertices=GearUp::texturedVertices(cube.generateShape(),true);
    std::cout<<"{\"vertices\":[";
    for(size_t i=0;i<vertices.size();i++){if(i)std::cout<<',';std::cout<<vertices[i];}
    std::cout<<"],\"view\":";matrix(camera.getViewMatrix());
    std::cout<<",\"projection\":";matrix(camera.getProjectionMatrix(0.1f,100.f));
    std::cout<<",\"cameraPosition\":";vector(glm::vec3(camera.getInverseViewMatrix()[3]),3);
    std::cout<<",\"global\":["<<scene.globalData.ka<<','<<scene.globalData.kd<<','<<scene.globalData.ks<<']';
    std::cout<<",\"lights\":[";
    bool first=true;
    for(auto &l:scene.lights){
        if(!first)std::cout<<',';first=false;
        int type=l.type==LightType::LIGHT_DIRECTIONAL?0:l.type==LightType::LIGHT_POINT?1:2;
        std::cout<<"{\"type\":"<<type<<",\"color\":";vector(l.color,3);
        std::cout<<",\"position\":";vector(l.pos,3);
        std::cout<<",\"direction\":";vector(l.dir,3);
        std::cout<<",\"attenuation\":";vector(l.function,3);
        std::cout<<",\"angle\":"<<l.angle<<",\"penumbra\":"<<l.penumbra<<'}';
    }
    std::cout<<"],\"shapes\":[";first=true;
    for(auto &s:scene.shapes){
        if(!first)std::cout<<',';first=false;
        std::cout<<"{\"model\":";matrix(s.ctm);
        std::cout<<",\"surface\":"<<s.surface<<",\"repeat\":";vector(s.repeat,2);
        std::cout<<",\"velocity\":";vector(s.scrollVelocity,2);
        std::cout<<",\"emission\":";vector(s.emission,3);
        auto &m=s.primitive.material;
        std::cout<<",\"ambient\":";vector(m.cAmbient,3);
        std::cout<<",\"diffuse\":";vector(m.cDiffuse,3);
        std::cout<<",\"specular\":";vector(m.cSpecular,3);
        std::cout<<",\"shininess\":"<<m.shininess<<'}';
    }
    std::cout<<"]}";
}
