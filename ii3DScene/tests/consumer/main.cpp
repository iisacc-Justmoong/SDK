#include <ii3DScene>
#include <ii3DRender>
#include <ii3DPrinting>
#include <array>
#include <cmath>
#include <iostream>
int main() {
    using namespace ii::scene;
    Scene scene; Object part; part.id=1;part.geometry="tetra";part.bounds=Bounds{{0,0,0},{10,10,10}};
    part.local.matrix[3]=1;part.local.matrix[7]=2;part.local.matrix[11]=3;
    auto change=ii::scene::apply(scene,Insert{part}); if(!change)return 1; scene=std::move(change->scene);
    Object empty;empty.id=2;change=ii::scene::apply(scene,Insert{empty});if(!change)return 2;scene=std::move(change->scene);
    change=ii::scene::apply(scene,Group{3,{1,2}});if(!change)return 3;scene=std::move(change->scene);
    Transform t;t.matrix[3]=2;t.matrix[7]=3;t.matrix[11]=1;
    change=ii::scene::apply(scene,SetTransform{3,t});if(!change)return 4;scene=std::move(change->scene);
    change=ii::scene::apply(scene,Ground{3,0});if(!change)return 5;scene=std::move(change->scene);
    auto world=world_transform(scene,1);if(!world)return 6;
    const auto& m=world->matrix;
    const std::array<std::array<double,3>,4> source{{{0,0,0},{10,0,0},{0,10,0},{0,0,10}}};
    const std::array<std::array<std::uint32_t,3>,4> faces{{{0,2,1},{0,1,3},{0,3,2},{1,2,3}}};
    std::array<ii::render3d::Vec3,4> vertices;
    ii::printing3d::Request print;print.device={50,50,50};print.placement_mm={0,20,0};
    for(std::size_t i=0;i<source.size();++i) {
        auto p=source[i];double x=m[0]*p[0]+m[1]*p[1]+m[2]*p[2]+m[3];
        double y=m[4]*p[0]+m[5]*p[1]+m[6]*p[2]+m[7];
        double z=m[8]*p[0]+m[9]*p[1]+m[10]*p[2]+m[11];
        vertices[i]={x,y,z};print.mesh.vertices.push_back({x,-z,y});
    }
    print.mesh.triangles.assign(faces.begin(),faces.end());
    auto artifact=ii::printing3d::prepare(print);
    if(!artifact){std::cerr<<artifact.error().message<<'\n';return 7;}
    if(std::abs(artifact->minimum_mm.z)>1e-9||std::abs(artifact->maximum_mm.x-13)>1e-9)return 8;
    ii::render3d::Snapshot render;render.camera.position={8,5,30};render.camera.target={8,5,5};render.ambient=1;
    render.materials.push_back({{1,0,0,1}});
    for(auto f:faces)render.triangles.push_back({vertices[f[0]],vertices[f[1]],vertices[f[2]],0});
    auto image=ii::render3d::render(render,{16,16,1,2000});if(!image)return 9;
    bool red=false;for(std::size_t i=0;i<image->rgba.size();i+=4)if(image->rgba[i])red=true;
    return red?0:10;
}
