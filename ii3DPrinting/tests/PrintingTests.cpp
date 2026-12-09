#include <ii3DPrinting>
#include <cmath>
#include <iostream>
#include <limits>
using namespace ii::printing3d;
#define CHECK(expr) do { if(!(expr)) {std::cerr<<__LINE__<<": " #expr "\n";return 1;} } while(false)
static Mesh tetra() {return {{{0,0,0},{10,0,0},{0,10,0},{0,0,10}},{{0,2,1},{0,1,3},{0,3,2},{1,2,3}}};}
int main() {
    Request r; r.mesh=tetra(); r.unit=Unit::millimetre; r.device={30,30,30}; r.placement_mm={1,2,3};
    auto out=prepare(r); CHECK(out); CHECK(out->mesh_mm.vertices.size()==4 && out->mesh_mm.triangles.size()==4);
    CHECK(out->mesh_mm.vertices[0].x==1 && out->mesh_mm.vertices[0].y==2 && out->mesh_mm.vertices[0].z==3);
    CHECK(out->minimum_mm.x==1 && out->maximum_mm.z==13); CHECK(r.mesh.vertices[0].x==0);
    Request open=r; open.mesh.triangles.pop_back(); auto e=prepare(open); CHECK(!e && e.error().code==ErrorCode::open_or_nonmanifold);
    Request reversed=r; for(auto& t:reversed.mesh.triangles) std::swap(t[1],t[2]); e=prepare(reversed); CHECK(!e && e.error().code==ErrorCode::orientation);
    Request mixed=r; std::swap(mixed.mesh.triangles[0][1],mixed.mesh.triangles[0][2]); e=prepare(mixed); CHECK(!e && e.error().code==ErrorCode::orientation);
    Request too_large=r; too_large.device.x=10; e=prepare(too_large); CHECK(!e && e.error().code==ErrorCode::outside_device);
    Request below=r; below.placement_mm.x=-1; CHECK(!prepare(below));
    Request unused=r; unused.mesh.vertices.push_back({100,0,0}); e=prepare(unused); CHECK(!e && e.error().code==ErrorCode::outside_device);
    Request units=r; units.unit=Unit::inch; units.mesh.vertices[1].x=1; units.mesh.vertices[2].y=1; units.mesh.vertices[3].z=1; units.device={30,30,30}; units.placement_mm={0,0,0};
    out=prepare(units); CHECK(out && std::abs(out->maximum_mm.x-25.4)<1e-9);
    Request invalid=r; invalid.mesh.triangles[0][0]=100; CHECK(!prepare(invalid));
    invalid=r; invalid.mesh.vertices[0].x=std::numeric_limits<double>::infinity(); CHECK(!prepare(invalid));
    invalid=r; invalid.mesh.triangles.push_back(invalid.mesh.triangles[0]); CHECK(!prepare(invalid));
    invalid=r; invalid.max_triangles=3; e=prepare(invalid); CHECK(!e && e.error().code==ErrorCode::limit_exceeded);
    Request vertex_touch=r; vertex_touch.placement_mm={11,11,0}; vertex_touch.device={30,30,30};
    vertex_touch.mesh.vertices.insert(vertex_touch.mesh.vertices.end(),{{-10,0,0},{0,-10,0},{0,0,10}});
    vertex_touch.mesh.triangles.insert(vertex_touch.mesh.triangles.end(),{{0,5,4},{0,4,6},{0,6,5},{4,5,6}});
    e=prepare(vertex_touch); CHECK(!e && e.error().code==ErrorCode::open_or_nonmanifold);
    // An inward closed shell inside an outward shell is a printable cavity;
    // the same shell outside the solid and an exhausted containment budget
    // must be rejected without modifying the input mesh.
    Request cavity=r;cavity.placement_mm={0,0,0};
    cavity.mesh.vertices.insert(cavity.mesh.vertices.end(),{{1,1,1},{2,1,1},{1,2,1},{1,1,2}});
    for (auto face:tetra().triangles) cavity.mesh.triangles.push_back({face[0]+4,face[2]+4,face[1]+4});
    out=prepare(cavity);CHECK(out && out->mesh_mm.triangles.size()==8 && cavity.mesh.vertices[4].x==1);
    auto bounded=cavity;bounded.max_shell_tests=1;e=prepare(bounded);CHECK(!e && e.error().code==ErrorCode::limit_exceeded);
    auto outside=cavity;
    for (std::size_t i=4;i<outside.mesh.vertices.size();++i) outside.mesh.vertices[i].x+=12;
    e=prepare(outside);CHECK(!e && e.error().code==ErrorCode::orientation);
    std::vector<std::uint8_t> bytes{1,2,3};
    std::vector<DeliveryFile> files{{"print.stl","model/stl",bytes},{"meta/part.txt","text/plain",bytes}};
    Delivery delivery{"printer-1","print.stl",Unit::metre,UpAxis::y,files,4,10};
    auto summary=validate_delivery(delivery); CHECK(summary && summary->file_count==2 && summary->byte_count==6);
    delivery.main_file="missing.stl"; CHECK(!validate_delivery(delivery)); delivery.main_file="print.stl";
    files[1].relative_path="../escape"; CHECK(!validate_delivery(delivery)); files[1].relative_path="meta/part.txt";
    delivery.max_bytes=5; CHECK(!validate_delivery(delivery));
    std::cout<<"printing contracts passed\n";
}
