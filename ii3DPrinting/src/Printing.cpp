#include "Printing.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <utility>
#include <vector>
namespace ii::printing3d {
namespace {
std::unexpected<Error> error(ErrorCode c,const char* m) {return std::unexpected(Error{c,m});}
bool finite(Vec3 p) {return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
struct Use {std::size_t face; int edge; bool ascending;};
using Edge=std::pair<std::uint32_t,std::uint32_t>;
// Long-double arithmetic and a per-shell origin reduce cancellation of volume.
struct V {long double x,y,z;};
V difference(Vec3 p,Vec3 origin) {return {static_cast<long double>(p.x)-origin.x,static_cast<long double>(p.y)-origin.y,static_cast<long double>(p.z)-origin.z};}
V cross(V a,V b) {return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
long double dot(V a,V b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
bool finite(V a) {return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
struct Shell {
    std::vector<std::size_t> faces;
    Vec3 lo{},hi{};
    long double volume=0;
    std::optional<std::size_t> parent;
};

// Classify one point with normalized solid angles. No host state is accessed;
// the borrowed vertices and faces remain unchanged. Boundary/precision cases
// return no value so an ambiguous cavity cannot be published as printable.
std::optional<bool> contains_point(const Shell& shell,Vec3 point,const Mesh& mesh,const std::vector<Vec3>& vertices) {
    long double angle=0;
    for(const auto face:shell.faces) {
        V p[3];
        for(int i=0;i<3;++i) {
            p[i]=difference(vertices[mesh.triangles[face][i]],point);
            const auto length=std::hypot(p[i].x,p[i].y,p[i].z);
            if(!std::isfinite(length)||length==0) return std::nullopt;
            p[i]={p[i].x/length,p[i].y/length,p[i].z/length};
        }
        angle+=2*std::atan2(dot(p[0],cross(p[1],p[2])),1+dot(p[0],p[1])+dot(p[1],p[2])+dot(p[2],p[0]));
    }
    if(!std::isfinite(angle)) return std::nullopt;
    const auto magnitude=std::abs(angle),pi=std::numbers::pi_v<long double>;
    if(magnitude<pi) return false;
    if(magnitude>3*pi) return true;
    return std::nullopt;
}
bool contains_bounds(const Shell& a,const Shell& b) {
    return a.lo.x<=b.lo.x&&a.lo.y<=b.lo.y&&a.lo.z<=b.lo.z&&
           a.hi.x>=b.hi.x&&a.hi.y>=b.hi.y&&a.hi.z>=b.hi.z;
}
}
// Portable relative virtual paths prevent a delivery provider from receiving
// absolute paths or traversal components; actual publication remains external.
std::expected<DeliverySummary,Error> validate_delivery(const Delivery& d) {
    const auto text_valid=[](std::string_view value) {
        return !value.empty() && std::none_of(value.begin(),value.end(),[](unsigned char c){return c<32||c==127;});
    };
    const auto path_valid=[&](std::string_view path) {
        if(!text_valid(path)||path.front()=='/'||path.find('\\')!=path.npos||path.find(':')!=path.npos) return false;
        std::size_t begin=0;
        while(begin<=path.size()) {
            auto end=path.find('/',begin); if(end==path.npos) end=path.size();
            auto part=path.substr(begin,end-begin); if(part.empty()||part=="."||part=="..") return false;
            if(end==path.size()) break;
            begin=end+1;
        }
        return true;
    };
    switch(d.unit) {case Unit::millimetre:case Unit::centimetre:case Unit::metre:case Unit::inch:break; default:return error(ErrorCode::invalid_argument,"unknown delivery unit");}
    switch(d.up_axis) {case UpAxis::x:case UpAxis::y:case UpAxis::z:break; default:return error(ErrorCode::invalid_argument,"unknown delivery up axis");}
    if(!text_valid(d.destination)||!path_valid(d.main_file)||!d.max_files||!d.max_bytes) return error(ErrorCode::invalid_argument,"invalid destination, main path or delivery limits");
    if(d.files.empty()||d.files.size()>d.max_files) return error(ErrorCode::limit_exceeded,"delivery file count outside limits");
    std::set<std::string_view> paths; std::size_t total=0; bool found_main=false;
    for(const auto& file:d.files) {
        if(!path_valid(file.relative_path)||!text_valid(file.content_type)||!paths.insert(file.relative_path).second) return error(ErrorCode::invalid_argument,"invalid or duplicate delivery file path or content type");
        if(file.bytes.size()>d.max_bytes-total) return error(ErrorCode::limit_exceeded,"delivery byte limit exceeded");
        total+=file.bytes.size();
        if(file.relative_path==d.main_file) {if(file.bytes.empty()) return error(ErrorCode::invalid_argument,"main output is empty"); found_main=true;}
    }
    if(!found_main) return error(ErrorCode::invalid_argument,"main output is absent from delivery");
    return DeliverySummary{d.files.size(),total};
}
std::expected<Artifact,Error> prepare(const Request& r) {
    if(!finite(r.device)||r.device.x<=0||r.device.y<=0||r.device.z<=0||!finite(r.placement_mm)) return error(ErrorCode::invalid_argument,"device dimensions and placement must be finite; dimensions must be positive");
    double factor;
    switch(r.unit) {case Unit::millimetre: factor=1; break; case Unit::centimetre: factor=10; break; case Unit::metre: factor=1000; break; case Unit::inch: factor=25.4; break; default: return error(ErrorCode::invalid_argument,"unknown length unit");}
    const auto& mesh=r.mesh;
    if(!r.max_vertices||!r.max_triangles||!r.max_shell_tests||mesh.vertices.size()>r.max_vertices||mesh.triangles.size()>r.max_triangles||mesh.vertices.size()>std::numeric_limits<std::uint32_t>::max()) return error(ErrorCode::limit_exceeded,"mesh exceeds input limits");
    if(mesh.vertices.empty()||mesh.triangles.empty()) return error(ErrorCode::invalid_mesh,"mesh is empty");
    Artifact artifact; artifact.mesh_mm.triangles=mesh.triangles; artifact.mesh_mm.vertices.reserve(mesh.vertices.size());
    bool first=true;
    for(auto v:mesh.vertices) {
        if(!finite(v)) return error(ErrorCode::invalid_mesh,"vertex is not finite");
        Vec3 p{v.x*factor+r.placement_mm.x,v.y*factor+r.placement_mm.y,v.z*factor+r.placement_mm.z};
        if(!finite(p)) return error(ErrorCode::invalid_mesh,"unit conversion or placement overflow");
        artifact.mesh_mm.vertices.push_back(p);
        if(first) {artifact.minimum_mm=p;artifact.maximum_mm=p;first=false;}
        else {artifact.minimum_mm.x=std::min(artifact.minimum_mm.x,p.x);artifact.minimum_mm.y=std::min(artifact.minimum_mm.y,p.y);artifact.minimum_mm.z=std::min(artifact.minimum_mm.z,p.z);artifact.maximum_mm.x=std::max(artifact.maximum_mm.x,p.x);artifact.maximum_mm.y=std::max(artifact.maximum_mm.y,p.y);artifact.maximum_mm.z=std::max(artifact.maximum_mm.z,p.z);}
    }
    const auto& vertices=artifact.mesh_mm.vertices;
    std::map<Edge,std::vector<Use>> edges;
    std::set<std::array<std::uint32_t,3>> unique_faces;
    std::vector<std::vector<std::size_t>> incidence(vertices.size());
    std::vector<std::array<std::size_t,3>> neighbors(mesh.triangles.size());
    for(std::size_t face=0;face<mesh.triangles.size();++face) {
        auto t=mesh.triangles[face]; auto sorted=t; std::sort(sorted.begin(),sorted.end());
        if(sorted[2]>=vertices.size()||sorted[0]==sorted[1]||sorted[1]==sorted[2]) return error(ErrorCode::invalid_mesh,"triangle contains invalid or repeated vertex indices");
        if(!unique_faces.insert(sorted).second) return error(ErrorCode::invalid_mesh,"duplicate triangle");
        auto n=cross(difference(vertices[t[1]],vertices[t[0]]),difference(vertices[t[2]],vertices[t[0]]));
        if(!finite(n)||(n.x==0&&n.y==0&&n.z==0)) return error(ErrorCode::invalid_mesh,"triangle is degenerate or unrepresentable");
        for(auto v:t) {
            incidence[v].push_back(face);
        }
        for(int i=0;i<3;++i) {
            auto a=t[i],b=t[(i+1)%3]; auto key=std::minmax(a,b);
            auto& uses=edges[{key.first,key.second}]; uses.push_back({face,i,a<b});
            if(uses.size()>2) return error(ErrorCode::open_or_nonmanifold,"edge belongs to more than two triangles");
        }
    }
    for(const auto& [key,uses]:edges) {
        (void)key;
        if(uses.size()!=2) return error(ErrorCode::open_or_nonmanifold,"mesh has an open edge");
        if(uses[0].ascending==uses[1].ascending) return error(ErrorCode::orientation,"adjacent triangles have inconsistent winding");
        neighbors[uses[0].face][uses[0].edge]=uses[1].face;
        neighbors[uses[1].face][uses[1].edge]=uses[0].face;
    }
    // An edge-manifold can still have two separate surface fans touching at a vertex.
    std::vector<std::size_t> marks(mesh.triangles.size(),std::numeric_limits<std::size_t>::max());
    for(std::size_t vertex=0;vertex<incidence.size();++vertex) if(!incidence[vertex].empty()) {
        std::vector<std::size_t> stack{incidence[vertex].front()}; marks[stack[0]]=vertex; std::size_t count=0;
        while(!stack.empty()) {
            auto face=stack.back(); stack.pop_back(); ++count; const auto& t=mesh.triangles[face];
            for(int e=0;e<3;++e) if(t[e]==vertex||t[(e+1)%3]==vertex) {
                auto next=neighbors[face][e]; if(marks[next]!=vertex) {marks[next]=vertex;stack.push_back(next);}
            }
        }
        if(count!=incidence[vertex].size()) return error(ErrorCode::open_or_nonmanifold,"vertex has disconnected surface fans");
    }
    std::vector<bool> visited(mesh.triangles.size());
    std::vector<Shell> shells;
    for(std::size_t root=0;root<mesh.triangles.size();++root) if(!visited[root]) {
        const auto origin=vertices[mesh.triangles[root][0]];
        Shell shell;shell.lo=origin;shell.hi=origin;
        std::vector<std::size_t> stack{root}; visited[root]=true;
        while(!stack.empty()) {
            const auto face=stack.back(); stack.pop_back(); const auto& t=mesh.triangles[face];
            shell.faces.push_back(face);
            shell.volume+=dot(difference(vertices[t[0]],origin),cross(difference(vertices[t[1]],origin),difference(vertices[t[2]],origin)));
            if(!std::isfinite(shell.volume)) return error(ErrorCode::invalid_mesh,"shell volume overflow");
            for(const auto index:t) {
                const auto p=vertices[index];
                shell.lo.x=std::min(shell.lo.x,p.x);shell.lo.y=std::min(shell.lo.y,p.y);shell.lo.z=std::min(shell.lo.z,p.z);
                shell.hi.x=std::max(shell.hi.x,p.x);shell.hi.y=std::max(shell.hi.y,p.y);shell.hi.z=std::max(shell.hi.z,p.z);
            }
            for(auto next:neighbors[face]) if(!visited[next]) {visited[next]=true;stack.push_back(next);}
        }
        if(shell.volume==0) return error(ErrorCode::orientation,"shell has zero signed volume");
        shells.push_back(std::move(shell));
    }
    std::size_t shellWork=0;
    for(std::size_t i=0;i<shells.size();++i) for(std::size_t j=0;j<shells.size();++j) {
        if(i==j) continue;
        if(shellWork>=r.max_shell_tests) return error(ErrorCode::limit_exceeded,"shell containment exceeds its work limit");
        ++shellWork;
        if(std::abs(shells[j].volume)<=std::abs(shells[i].volume)||!contains_bounds(shells[j],shells[i])) continue;
        if(shells[j].faces.size()>r.max_shell_tests-shellWork) return error(ErrorCode::limit_exceeded,"shell containment exceeds its work limit");
        shellWork+=shells[j].faces.size();
        const auto point=vertices[mesh.triangles[shells[i].faces.front()][0]];
        const auto contained=contains_point(shells[j],point,mesh,vertices);
        if(!contained) return error(ErrorCode::orientation,"shell containment is ambiguous");
        if(*contained&&(!shells[i].parent||std::abs(shells[j].volume)<std::abs(shells[*shells[i].parent].volume))) shells[i].parent=j;
    }
    for(const auto& shell:shells)
        if(shell.volume<0&&(!shell.parent||shells[*shell.parent].volume<0))
            return error(ErrorCode::orientation,"inward shell is not enclosed by an outward shell");
    const auto& lo=artifact.minimum_mm; const auto& hi=artifact.maximum_mm;
    if(lo.x<0||lo.y<0||lo.z<0||hi.x>r.device.x||hi.y>r.device.y||hi.z>r.device.z) return error(ErrorCode::outside_device,"placed mesh lies outside the device volume");
    return artifact;
}
}
