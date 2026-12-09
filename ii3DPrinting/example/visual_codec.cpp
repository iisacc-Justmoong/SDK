#include <ii3DPrinting>
#include <iiVisualCodec/Asset3D.h>
#include <cmath>
#include <iostream>

// This is application-side orchestration: the printing library does not link
// the codec. A delivery adapter must transmit metres and +Y-up with STL bytes.
int main() {
    using namespace ii::printing3d;
    Request request; request.device={30,30,30};request.placement_mm={1,2,3};
    request.mesh={{{0,0,0},{10,0,0},{0,10,0},{0,0,10}},{{0,2,1},{0,1,3},{0,3,2},{1,2,3}}};
    auto artifact=prepare(request);
    if(!artifact) {std::cerr<<artifact.error().message<<'\n';return 1;}
    ii::visual::geometry::Scene source;source.metres_per_unit=0.001;source.up_axis=ii::visual::geometry::UpAxis::z;
    ii::visual::geometry::Mesh mesh;
    for(auto p:artifact->mesh_mm.vertices)mesh.positions.push_back({p.x,p.y,p.z});
    for(auto t:artifact->mesh_mm.triangles)for(auto index:t)mesh.indices.push_back(index);
    source.meshes.push_back(std::move(mesh));
    ii::visual::geometry::Node node;node.meshes.push_back(0);source.nodes.push_back(std::move(node));
    auto bundle=ii::visual::asset3d::encode(source,ii::visual::asset3d::Format::stl_binary,"print.stl");
    if(!bundle||bundle->files.empty()) {std::cerr<<"STL encoding failed\n";return 2;}
    std::vector<DeliveryFile> files;
    for(const auto& file:bundle->files)files.push_back({file.name,"model/stl",file.bytes});
    Delivery delivery{"printer-adapter",bundle->main_file,Unit::metre,UpAxis::y,files};
    auto ready=validate_delivery(delivery);
    if(!ready||ready->file_count!=bundle->files.size()) {std::cerr<<"delivery validation failed\n";return 6;}
    auto decoded=ii::visual::asset3d::decode(*bundle);
    if(!decoded) {std::cerr<<"STL decoding failed\n";return 3;}
    auto bounds=ii::visual::geometry::bounds(*decoded);
    if(!bounds) {std::cerr<<"STL bounds failed\n";return 4;}
    // iiVisualCodec exports metres and rotates +Z-up to +Y-up: (x,z,-y).
    const auto near=[](double a,double b){return std::abs(a-b)<1e-7;};
    if(!near(bounds->minimum[0],0.001)||!near(bounds->maximum[0],0.011)||
       !near(bounds->minimum[1],0.003)||!near(bounds->maximum[1],0.013)||
       !near(bounds->minimum[2],-0.012)||!near(bounds->maximum[2],-0.002)) {
        std::cerr<<"encoded unit or axis mismatch\n";return 5;
    }
    return 0;
}
