#include "Render.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <optional>
namespace ii::render3d {
namespace {
bool finite(double v) {return std::isfinite(v);}
bool finite(Vec3 v) {return finite(v.x)&&finite(v.y)&&finite(v.z);}
bool valid(Color c) {return finite(c.r)&&finite(c.g)&&finite(c.b)&&finite(c.a)&&c.r>=0&&c.r<=1&&c.g>=0&&c.g<=1&&c.b>=0&&c.b<=1&&c.a>=0&&c.a<=1;}
Vec3 add(Vec3 a,Vec3 b) {return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 sub(Vec3 a,Vec3 b) {return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 mul(Vec3 a,double s) {return {a.x*s,a.y*s,a.z*s};}
double dot(Vec3 a,Vec3 b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
Vec3 cross(Vec3 a,Vec3 b) {return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
std::optional<Vec3> unit(Vec3 v) {double n=std::hypot(v.x,v.y,v.z); if(!finite(n)||n<=0) return {}; return mul(v,1/n);}
std::unexpected<Error> error(ErrorCode code,const char* why) {return std::unexpected(Error{code,why});}
struct Face {Vec3 a,edge1,edge2,normal; std::uint32_t material;};
struct Light {Vec3 direction; double intensity;};
std::uint8_t byte(double x) {return static_cast<std::uint8_t>(std::lround(std::clamp(x,0.0,1.0)*255));}
}
std::expected<Image,Error> render(const Snapshot& s,const Options& o) {
    if(!o.width||!o.height||(o.samples!=1&&o.samples!=4)||!o.max_work) return error(ErrorCode::invalid_argument,"dimensions, sample count or work limit are invalid");
    const std::uint64_t pixels=std::uint64_t(o.width)*o.height;
    if(s.triangles.size()>o.max_work || s.lights.size()>o.max_work-s.triangles.size() || s.materials.size()>o.max_work)
        return error(ErrorCode::limit_exceeded,"scene exceeds work limit");
    const std::uint64_t work_per_ray=std::max<std::uint64_t>(1,s.triangles.size()+s.lights.size());
    if(pixels>std::numeric_limits<std::size_t>::max()/4 || pixels>o.max_work/o.samples || pixels*o.samples>o.max_work/work_per_ray)
        return error(ErrorCode::limit_exceeded,"render exceeds output or work limit");
    const auto& c=s.camera;
    if(!finite(c.position)||!finite(c.target)||!finite(c.up)||!finite(c.vertical_fov_degrees)||c.vertical_fov_degrees<=0||c.vertical_fov_degrees>=179||!finite(c.near_plane)||!finite(c.far_plane)||c.near_plane<=0||c.far_plane<=c.near_plane)
        return error(ErrorCode::invalid_argument,"invalid camera");
    auto forward=unit(sub(c.target,c.position));
    if(!forward) return error(ErrorCode::invalid_argument,"camera position and target must differ");
    auto right=unit(cross(*forward,c.up));
    if(!right) return error(ErrorCode::invalid_argument,"camera up must not be parallel to view");
    Vec3 up=cross(*right,*forward);
    if(!valid(s.background)||!finite(s.ambient)||s.ambient<0) return error(ErrorCode::invalid_argument,"invalid background or ambient light");
    for(const auto& m:s.materials) if(!valid(m.base_color)) return error(ErrorCode::invalid_argument,"invalid material color");
    std::vector<Face> geometry; geometry.reserve(s.triangles.size());
    for(const auto& t:s.triangles) {
        if(!finite(t.a)||!finite(t.b)||!finite(t.c)||t.material>=s.materials.size()) return error(ErrorCode::invalid_argument,"invalid triangle or material index");
        auto e1=sub(t.b,t.a),e2=sub(t.c,t.a); auto n=unit(cross(e1,e2));
        if(!finite(e1)||!finite(e2)||!n) return error(ErrorCode::invalid_argument,"degenerate or unrepresentable triangle");
        geometry.push_back({t.a,e1,e2,*n,t.material});
    }
    std::vector<Light> lights; lights.reserve(s.lights.size());
    for(const auto& l:s.lights) {auto n=unit(l.direction); if(!n||!finite(l.intensity)||l.intensity<0) return error(ErrorCode::invalid_argument,"invalid directional light"); lights.push_back({*n,l.intensity});}
    Image image{o.width,o.height,std::vector<std::uint8_t>(static_cast<std::size_t>(pixels)*4)};
    const double scale=std::tan(c.vertical_fov_degrees*std::numbers::pi/360.0), aspect=double(o.width)/o.height;
    const std::array<std::array<double,2>,4> offsets{{{0.25,0.25},{0.75,0.25},{0.25,0.75},{0.75,0.75}}};
    for(std::uint32_t y=0;y<o.height;++y) for(std::uint32_t x=0;x<o.width;++x) {
        std::array<double,4> total{};
        for(std::uint32_t sample=0;sample<o.samples;++sample) {
            const double ox=o.samples==1?0.5:offsets[sample][0],oy=o.samples==1?0.5:offsets[sample][1];
            const double px=(2*(x+ox)/o.width-1)*aspect*scale, py=(1-2*(y+oy)/o.height)*scale;
            auto ray=unit(add(*forward,add(mul(*right,px),mul(up,py))));
            if(!ray) return error(ErrorCode::arithmetic_error,"camera ray overflow");
            const Face* hit=nullptr; double nearest=std::numeric_limits<double>::infinity();
            for(const auto& f:geometry) {
                // Möller–Trumbore intersection, evaluated on both sides.
                const auto p=cross(*ray,f.edge2); const double det=dot(f.edge1,p);
                if(!finite(det)) return error(ErrorCode::arithmetic_error,"intersection overflow");
                if(det==0) continue;
                const double inv=1/det; if(!finite(inv)) return error(ErrorCode::arithmetic_error,"intersection precision exceeded"); const auto t=sub(c.position,f.a); const double u=dot(t,p)*inv;
                if(!finite(u)) return error(ErrorCode::arithmetic_error,"intersection overflow");
                if(u<0||u>1) continue;
                const auto q=cross(t,f.edge1); const double v=dot(*ray,q)*inv;
                if(!finite(v)) return error(ErrorCode::arithmetic_error,"intersection overflow");
                if(v<0||u+v>1) continue;
                const double distance=dot(f.edge2,q)*inv, depth=distance*dot(*ray,*forward);
                if(!finite(distance)||!finite(depth)) return error(ErrorCode::arithmetic_error,"intersection overflow");
                if(distance>0 && depth>=c.near_plane && depth<=c.far_plane && distance<nearest) {nearest=distance; hit=&f;}
            }
            Color color=s.background;
            if(hit) {
                auto normal=dot(hit->normal,*ray)>0 ? mul(hit->normal,-1) : hit->normal;
                double brightness=std::min(1.0,s.ambient);
                for(const auto& l:lights) brightness=std::min(1.0,brightness+std::min(1.0,l.intensity*std::max(0.0,dot(normal,l.direction))));
                color=s.materials[hit->material].base_color; color.r*=brightness; color.g*=brightness; color.b*=brightness;
            }
            total[0]+=color.r; total[1]+=color.g; total[2]+=color.b; total[3]+=color.a;
        }
        const std::size_t at=(std::size_t(y)*o.width+x)*4; for(int i=0;i<4;++i) image.rgba[at+i]=byte(total[i]/o.samples);
    }
    return image;
}
}
