#include "Render.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <exception>
#include <limits>
#include <new>
#include <numbers>
#include <optional>
#include <utility>
namespace ii::render3d {
namespace {
bool finite(double v) {return std::isfinite(v);}
bool finite(Vec2 v) {return finite(v.u)&&finite(v.v);}
bool finite(Vec3 v) {return finite(v.x)&&finite(v.y)&&finite(v.z);}
bool valid(Color c) {return finite(c.r)&&finite(c.g)&&finite(c.b)&&finite(c.a)&&c.r>=0&&c.r<=1&&c.g>=0&&c.g<=1&&c.b>=0&&c.b<=1&&c.a>=0&&c.a<=1;}
Vec3 add(Vec3 a,Vec3 b) {return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 sub(Vec3 a,Vec3 b) {return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 mul(Vec3 a,double s) {return {a.x*s,a.y*s,a.z*s};}
double dot(Vec3 a,Vec3 b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
Vec3 cross(Vec3 a,Vec3 b) {return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
std::optional<Vec3> unit(Vec3 v) {double n=std::hypot(v.x,v.y,v.z); if(!finite(n)||n<=0) return {}; return mul(v,1/n);}
std::unexpected<Error> error(ErrorCode code,const char* why) {return std::unexpected(Error{code,why});}
struct Face {Vec3 a,edge1,edge2,normal; std::uint32_t material; std::array<Vec2,3> uv;bool has_uv,paintable;
    std::array<Vec3,3> normals;bool has_vertex_normals;};
struct Light {Vec3 direction; double intensity;};
struct Hit {std::size_t face; double distance,u,v;};
struct Bounds {Vec3 minimum,maximum;};
struct BvhNode {Bounds bounds;std::size_t begin=0,end=0,left=0,right=0;bool leaf=false;};
struct BvhKey {std::uint32_t code;std::size_t face;};
struct Bvh {std::vector<BvhNode> nodes;std::vector<BvhKey> order;};
Bounds triangle_bounds(const Triangle& t) {
    const auto lower=[](double value){return std::nextafter(value,-std::numeric_limits<double>::infinity());};
    const auto upper=[](double value){return std::nextafter(value,std::numeric_limits<double>::infinity());};
    return {{lower(std::min({t.a.x,t.b.x,t.c.x})),lower(std::min({t.a.y,t.b.y,t.c.y})),lower(std::min({t.a.z,t.b.z,t.c.z}))},
            {upper(std::max({t.a.x,t.b.x,t.c.x})),upper(std::max({t.a.y,t.b.y,t.c.y})),upper(std::max({t.a.z,t.b.z,t.c.z}))}};
}
Bounds merge(Bounds a,Bounds b) {
    return {{std::min(a.minimum.x,b.minimum.x),std::min(a.minimum.y,b.minimum.y),std::min(a.minimum.z,b.minimum.z)},
            {std::max(a.maximum.x,b.maximum.x),std::max(a.maximum.y,b.maximum.y),std::max(a.maximum.z,b.maximum.z)}};
}
std::uint32_t spread_bits(std::uint32_t value) {
    value&=1023U;value=(value|(value<<16))&0x030000ffU;value=(value|(value<<8))&0x0300f00fU;
    value=(value|(value<<4))&0x030c30c3U;return (value|(value<<2))&0x09249249U;
}
// A stable Morton ordering and balanced ranges give a bounded-depth tree.
// All geometry is immutable and no external device or cache is accessed.
Bvh build_bvh(const std::vector<Triangle>& triangles) {
    Bvh result;if(triangles.empty())return result;
    std::vector<Bounds> bounds;bounds.reserve(triangles.size());
    auto overall=triangle_bounds(triangles.front());
    for(const auto& triangle:triangles) {const auto box=triangle_bounds(triangle);bounds.push_back(box);overall=merge(overall,box);}
    const auto quantize=[](double value,double low,double high) {
        // Halving first avoids overflowing when finite bounds straddle zero.
        if(!finite(value)||!finite(low)||!finite(high))return std::uint32_t{0};
        const double span=high*.5-low*.5;
        if(span<=0)return std::uint32_t{0};
        const auto normalized=std::clamp((value*.5-low*.5)/span,0.,1.);
        return std::uint32_t(normalized*1023.);
    };
    result.order.reserve(triangles.size());
    for(std::size_t i=0;i<triangles.size();++i) {
        const auto& b=bounds[i];
        const Vec3 center{b.minimum.x*.5+b.maximum.x*.5,b.minimum.y*.5+b.maximum.y*.5,b.minimum.z*.5+b.maximum.z*.5};
        const auto x=quantize(center.x,overall.minimum.x,overall.maximum.x);
        const auto y=quantize(center.y,overall.minimum.y,overall.maximum.y);
        const auto z=quantize(center.z,overall.minimum.z,overall.maximum.z);
        result.order.push_back({spread_bits(x)|(spread_bits(y)<<1)|(spread_bits(z)<<2),i});
    }
    std::sort(result.order.begin(),result.order.end(),[](const auto& a,const auto& b) {
        return a.code==b.code ? a.face<b.face : a.code<b.code;
    });
    const auto build=[&](auto&& self,std::size_t begin,std::size_t end)->std::size_t {
        const auto index=result.nodes.size();result.nodes.push_back({});
        auto box=bounds[result.order[begin].face];
        for(auto i=begin+1;i<end;++i)box=merge(box,bounds[result.order[i].face]);
        result.nodes[index].bounds=box;result.nodes[index].begin=begin;result.nodes[index].end=end;
        constexpr std::size_t leaf_size=8;
        if(end-begin<=leaf_size) {result.nodes[index].leaf=true;return index;}
        const auto middle=begin+(end-begin)/2;
        const auto left=self(self,begin,middle),right=self(self,middle,end);
        result.nodes[index].left=left;result.nodes[index].right=right;return index;
    };
    build(build,0,triangles.size());return result;
}
bool intersects(Bounds bounds,Vec3 origin,Vec3 direction,double maximum) {
    double near=0,far=maximum;
    const std::array low{bounds.minimum.x,bounds.minimum.y,bounds.minimum.z};
    const std::array high{bounds.maximum.x,bounds.maximum.y,bounds.maximum.z};
    const std::array start{origin.x,origin.y,origin.z},ray{direction.x,direction.y,direction.z};
    for(std::size_t axis=0;axis<3;++axis) {
        if(ray[axis]==0) {if(start[axis]<low[axis] || start[axis]>high[axis])return false;continue;}
        auto first=(low[axis]-start[axis])/ray[axis],last=(high[axis]-start[axis])/ray[axis];
        if(first>last)std::swap(first,last);
        near=std::max(near,first);far=std::min(far,last);if(far<near)return false;
    }
    return far>=0;
}
bool shared_edge(const Face& a,const Face& b) {
    if (a.material!=b.material || dot(a.normal,b.normal)<1-1e-12) return false;
    const std::array av{a.a,add(a.a,a.edge1),add(a.a,a.edge2)};
    const std::array bv{b.a,add(b.a,b.edge1),add(b.a,b.edge2)};
    unsigned common=0;
    for (const auto& p:av) for (const auto& q:bv)
        if (p.x==q.x && p.y==q.y && p.z==q.z) {++common;break;}
    return common>=2;
}
bool on_edge(const Hit& hit) {
    constexpr double tolerance=1e-12;
    return std::abs(hit.u)<=tolerance || std::abs(hit.v)<=tolerance || std::abs(1-hit.u-hit.v)<=tolerance;
}
std::uint8_t byte(double x) {return static_cast<std::uint8_t>(std::lround(std::clamp(x,0.0,1.0)*255));}
// UVs repeat and use a top-left origin. Input and dimensions were validated
// before rendering; the texture storage remains owned by the snapshot.
Color sample(const Texture& texture,double u,double v) {
    u-=std::floor(u);v-=std::floor(v);
    const auto x=std::min<std::uint32_t>(std::uint32_t(u*texture.width),texture.width-1);
    const auto y=std::min<std::uint32_t>(std::uint32_t(v*texture.height),texture.height-1);
    return texture.pixels[std::size_t(y)*texture.width+x];
}
// Intersect a neighboring camera ray with the same infinite triangle plane.
// This estimates UV derivatives even at triangle edges, without accidentally
// sampling a different occluding surface or wrapping a repeated UV seam.
std::optional<Vec2> plane_uv(const Face& face,Vec3 origin,Vec3 ray) {
    const auto p=cross(ray,face.edge2);const double det=dot(face.edge1,p);
    if (!finite(det) || det==0) return {};
    const double inv=1/det;const auto t=sub(origin,face.a);
    const double u=dot(t,p)*inv;const auto q=cross(t,face.edge1);const double v=dot(ray,q)*inv;
    const double distance=dot(face.edge2,q)*inv;
    if (!finite(u) || !finite(v) || !finite(distance) || distance<=0) return {};
    const double a=1-u-v;
    const Vec2 result{a*face.uv[0].u+u*face.uv[1].u+v*face.uv[2].u,
                      a*face.uv[0].v+u*face.uv[1].v+v*face.uv[2].v};
    return finite(result) ? std::optional{result} : std::nullopt;
}
struct CoreOutput {Image image;Coverage coverage;std::vector<ProjectionSample> projection;};
}
static std::expected<CoreOutput,Error> render_impl(const Snapshot& s,const Options& o,const Paintability* paint,
                                                   const ProjectionMask* projection=nullptr) {
    if(!o.width||!o.height||(o.samples!=1&&o.samples!=4)||!o.max_work) return error(ErrorCode::invalid_argument,"dimensions, sample count or work limit are invalid");
    if (paint && (!finite(paint->minimum_angle_degrees) || !finite(paint->maximum_angle_degrees) ||
        paint->minimum_angle_degrees<0 || paint->maximum_angle_degrees>90 ||
        paint->minimum_angle_degrees>paint->maximum_angle_degrees ||
        !finite(paint->minimum_texels_per_pixel) || !finite(paint->maximum_texels_per_pixel) ||
        paint->minimum_texels_per_pixel<=0 || paint->maximum_texels_per_pixel<paint->minimum_texels_per_pixel ||
        !paint->default_texture_width || !paint->default_texture_height))
        return error(ErrorCode::invalid_argument,"invalid paintability policy");
    if(paint && !paint->target_texture_dimensions.empty()) {
        if(paint->target_texture_dimensions.size()!=s.materials.size() ||
           paint->target_texture_dimensions.size()>o.max_work)
            return error(ErrorCode::invalid_argument,"invalid paint target dimensions");
        for(const auto size:paint->target_texture_dimensions)
            if(!size[0] || !size[1])return error(ErrorCode::invalid_argument,"invalid paint target dimensions");
    }
    const std::uint64_t pixels=std::uint64_t(o.width)*o.height;
    if (projection && (!paint || projection->coverage.size()!=pixels || !projection->maximum_samples ||
        projection->maximum_samples>o.max_work)) return error(ErrorCode::invalid_argument,"invalid projection mask or sample limit");
    if(s.triangles.size()>o.max_work || s.lights.size()>o.max_work-s.triangles.size() || s.materials.size()>o.max_work)
        return error(ErrorCode::limit_exceeded,"scene exceeds work limit");
    const auto& c=s.camera;
    if(!finite(c.position)||!finite(c.target)||!finite(c.up)||!finite(c.vertical_fov_degrees)||c.vertical_fov_degrees<=0||c.vertical_fov_degrees>=179||!finite(c.near_plane)||!finite(c.far_plane)||c.near_plane<=0||c.far_plane<=c.near_plane)
        return error(ErrorCode::invalid_argument,"invalid camera");
    auto forward=unit(sub(c.target,c.position));
    if(!forward) return error(ErrorCode::invalid_argument,"camera position and target must differ");
    auto right=unit(cross(*forward,c.up));
    if(!right) return error(ErrorCode::invalid_argument,"camera up must not be parallel to view");
    Vec3 up=cross(*right,*forward);
    if(!valid(s.background)||!finite(s.ambient)||s.ambient<0) return error(ErrorCode::invalid_argument,"invalid background or ambient light");
    const auto& surface=s.surface_maps;
    if(!finite(surface.bump_scale)||!finite(surface.depth_scale)||!finite(surface.specular_scale)||
       !finite(surface.minimum_exponent)||!finite(surface.maximum_exponent)||!finite(surface.reflection_scale)||
       surface.bump_scale<0 || surface.depth_scale<0 || surface.specular_scale<0 || surface.specular_scale>1 ||
       surface.minimum_exponent<1 || surface.maximum_exponent<surface.minimum_exponent || surface.maximum_exponent>1000000 ||
       surface.reflection_scale<0 || surface.reflection_scale>1)
        return error(ErrorCode::invalid_argument,"invalid surface-map policy");
    bool transparent=false,auxiliary_shading=false;std::uint64_t texture_pixels=0;
    for(const auto& t:s.textures) {
        const auto count=std::uint64_t(t.width)*t.height;
        if(!t.width||!t.height||count!=t.pixels.size()) return error(ErrorCode::invalid_argument,"invalid texture dimensions");
        if(count>o.max_work-texture_pixels) return error(ErrorCode::limit_exceeded,"textures exceed work limit");
        texture_pixels+=count;
        for(const auto& p:t.pixels) {
            if(!valid(p)) return error(ErrorCode::invalid_argument,"invalid texture color");
            transparent=transparent || p.a<1;
        }
    }
    for(const auto& m:s.materials) {
        if(!valid(m.base_color) || (m.base_color_texture && *m.base_color_texture>=s.textures.size()) ||
           !finite(m.alpha_cutoff) || m.alpha_cutoff<0 || m.alpha_cutoff>1 || !finite(m.roughness) || m.roughness<0 || m.roughness>1 ||
           (m.alpha_mode!=AlphaMode::blend && m.alpha_mode!=AlphaMode::opaque && m.alpha_mode!=AlphaMode::mask))
            return error(ErrorCode::invalid_argument,"invalid material color or texture");
        transparent=transparent || m.base_color.a<1;
        for(const auto texture:m.auxiliary_textures)
            if(texture && *texture>=s.textures.size())return error(ErrorCode::invalid_argument,"invalid auxiliary texture index");
        const auto opacity=m.auxiliary_textures[static_cast<std::size_t>(AuxiliaryTexture::opacity)];
        transparent=transparent || opacity.has_value();
        auxiliary_shading=auxiliary_shading || std::any_of(m.auxiliary_textures.begin(),m.auxiliary_textures.end(),
            [](const auto& texture){return texture.has_value();});
    }
    // Charge scene preparation and each actual traversal rather than assuming
    // every ray touches every triangle. A limit failure discards the entire
    // detached result; no partially rendered image or projection is returned.
    std::uint64_t work=0;
    const auto charge=[&](std::uint64_t amount) {
        if(amount>o.max_work-work)return false;work+=amount;return true;
    };
    std::uint64_t active_pixels=pixels;
    if (projection) {
        if (pixels>o.max_work) return error(ErrorCode::limit_exceeded,"projection mask exceeds work limit");
        active_pixels=std::count_if(projection->coverage.begin(),projection->coverage.end(),[](auto alpha){return alpha!=0;});
    }
    if(pixels>std::numeric_limits<std::size_t>::max()/4 || !charge(pixels) ||
       active_pixels>(o.max_work-work)/o.samples || !charge(active_pixels*o.samples) ||
       !charge(texture_pixels) || !charge(s.materials.size()) || !charge(s.lights.size()))
        return error(ErrorCode::limit_exceeded,"render exceeds output or work limit");
    const auto levels=std::uint64_t(std::bit_width(std::uint64_t(s.triangles.size())))+1;
    if(levels>(o.max_work-work)/2 || s.triangles.size()>(o.max_work-work)/(2*levels) ||
       !charge(std::uint64_t(s.triangles.size())*(2*levels)))
        return error(ErrorCode::limit_exceeded,"scene acceleration exceeds work limit");
    std::vector<Face> geometry; geometry.reserve(s.triangles.size());
    for(const auto& t:s.triangles) {
        if(!finite(t.a)||!finite(t.b)||!finite(t.c)||t.material>=s.materials.size()||
           !finite(t.uv[0])||!finite(t.uv[1])||!finite(t.uv[2])) return error(ErrorCode::invalid_argument,"invalid triangle, UV or material index");
        auto e1=sub(t.b,t.a),e2=sub(t.c,t.a); auto n=unit(cross(e1,e2));
        if(!finite(e1)||!finite(e2)||!n) return error(ErrorCode::invalid_argument,"degenerate or unrepresentable triangle");
        auto normals=t.normals;
        if (t.has_vertex_normals) for (auto& vertex:normals) {
            if (!finite(vertex)) return error(ErrorCode::invalid_argument,"invalid vertex normal");
            // Zero normals occur in valid imported geometry; the geometric
            // normal is the only meaningful fallback for that vertex.
            vertex=unit(vertex).value_or(*n);
        }
        geometry.push_back({t.a,e1,e2,*n,t.material,t.uv,t.has_uv,t.paintable,normals,t.has_vertex_normals});
    }
    const auto bvh=build_bvh(s.triangles);
    std::vector<Light> lights; lights.reserve(s.lights.size());
    for(const auto& l:s.lights) {auto n=unit(l.direction); if(!n||!finite(l.intensity)||l.intensity<0) return error(ErrorCode::invalid_argument,"invalid directional light"); lights.push_back({*n,l.intensity});}
    Image image{o.width,o.height,{}};
    if(!paint)image.rgba.resize(static_cast<std::size_t>(pixels)*4);
    Coverage coverage{o.width,o.height,{}};
    if (paint && !projection) coverage.alpha.resize(static_cast<std::size_t>(pixels));
    std::vector<ProjectionSample> projected;
    const double scale=std::tan(c.vertical_fov_degrees*std::numbers::pi/360.0), aspect=double(o.width)/o.height;
    const std::array<std::array<double,2>,4> offsets{{{0.25,0.25},{0.75,0.25},{0.25,0.75},{0.75,0.75}}};
    std::vector<Hit> hits;
    std::vector<std::size_t> pending;pending.reserve(std::bit_width(geometry.size())+1);
    const std::uint64_t fixed_shading=8+(auxiliary_shading ? 64 : 0)+(paint ? 32 : 0);
    const bool shading_fits=fixed_shading<=o.max_work && s.lights.size()<=(o.max_work-fixed_shading)/2;
    const auto shading_work=shading_fits ? fixed_shading+std::uint64_t(s.lights.size())*2 : std::uint64_t{};
    for(std::uint32_t y=0;y<o.height;++y) for(std::uint32_t x=0;x<o.width;++x) {
        const auto mask=projection ? projection->coverage[std::size_t(y)*o.width+x] : std::uint8_t{255};
        if (projection && !mask) continue;
        // Samples accumulate premultiplied; final output is straight alpha.
        std::array<double,4> total{};double total_paint=0;
        for(std::uint32_t sample_index=0;sample_index<o.samples;++sample_index) {
            const double ox=o.samples==1?0.5:offsets[sample_index][0],oy=o.samples==1?0.5:offsets[sample_index][1];
            const double px=(2*(x+ox)/o.width-1)*aspect*scale, py=(1-2*(y+oy)/o.height)*scale;
            auto ray=unit(add(*forward,add(mul(*right,px),mul(up,py))));
            if(!ray) return error(ErrorCode::arithmetic_error,"camera ray overflow");
            std::optional<Hit> nearest;hits.clear();pending.clear();
            if(!bvh.nodes.empty())pending.push_back(0);
            while(!pending.empty()) {
                if(!charge(1))return error(ErrorCode::limit_exceeded,"render traversal exceeds work limit");
                const auto node_index=pending.back();pending.pop_back();const auto& node=bvh.nodes[node_index];
                if(!intersects(node.bounds,c.position,*ray,!transparent && nearest ? nearest->distance : std::numeric_limits<double>::infinity()))continue;
                if(!node.leaf) {pending.push_back(node.right);pending.push_back(node.left);continue;}
                for(auto entry=node.begin;entry<node.end;++entry) {
                if(!charge(1))return error(ErrorCode::limit_exceeded,"render intersection exceeds work limit");
                const auto index=bvh.order[entry].face;
                const auto& f=geometry[index];
                // The material controls whether the reverse face participates.
                const auto p=cross(*ray,f.edge2); const double det=dot(f.edge1,p);
                if(!finite(det)) return error(ErrorCode::arithmetic_error,"intersection overflow");
                if(det==0 || (det<0 && !s.materials[f.material].double_sided)) continue;
                const double inv=1/det; if(!finite(inv)) return error(ErrorCode::arithmetic_error,"intersection precision exceeded");
                const auto t=sub(c.position,f.a); const double u=dot(t,p)*inv;
                if(!finite(u)) return error(ErrorCode::arithmetic_error,"intersection overflow");
                if(u<0||u>1) continue;
                const auto q=cross(t,f.edge1); const double v=dot(*ray,q)*inv;
                if(!finite(v)) return error(ErrorCode::arithmetic_error,"intersection overflow");
                if(v<0||u+v>1) continue;
                const double distance=dot(f.edge2,q)*inv, depth=distance*dot(*ray,*forward);
                if(!finite(distance)||!finite(depth)) return error(ErrorCode::arithmetic_error,"intersection overflow");
                if(distance<=0 || depth<c.near_plane || depth>c.far_plane) continue;
                Hit hit{index,distance,u,v};
                if(transparent) hits.push_back(hit);
                else if(!nearest || distance<nearest->distance || (distance==nearest->distance && index<nearest->face))nearest=hit;
                }
            }
            const auto sorting=std::uint64_t(std::bit_width(hits.size()));
            if(transparent && sorting && hits.size()>(o.max_work-work)/sorting)
                return error(ErrorCode::limit_exceeded,"transparent hit sorting exceeds work limit");
            if(transparent && !charge(std::uint64_t(hits.size())*sorting))
                return error(ErrorCode::limit_exceeded,"transparent hit sorting exceeds work limit");
            if(transparent) std::sort(hits.begin(),hits.end(),[](const Hit& a,const Hit& b) {
                return a.distance==b.distance ? a.face<b.face : a.distance<b.distance;
            });
            const auto shaded=[&](const Hit& hit)->std::optional<Color> {
                const auto& face=geometry[hit.face];auto normal=dot(face.normal,*ray)>0 ? mul(face.normal,-1) : face.normal;
                const auto& material=s.materials[face.material];Color value=material.base_color;
                const double a=1-hit.u-hit.v;
                const double u=a*face.uv[0].u+hit.u*face.uv[1].u+hit.v*face.uv[2].u;
                const double v=a*face.uv[0].v+hit.u*face.uv[1].v+hit.v*face.uv[2].v;
                if(!finite(u)||!finite(v))return {};
                const auto map=[&](AuxiliaryTexture kind)->std::optional<std::uint32_t> {
                    return material.auxiliary_textures[static_cast<std::size_t>(kind)];
                };
                const auto gray=[](Color color) {return std::clamp((.2126*color.r+.7152*color.g+.0722*color.b)*color.a,0.,1.);};
                const auto bump=map(AuxiliaryTexture::bump),depth=map(AuxiliaryTexture::depth);
                if(face.has_uv && ((bump && surface.bump_scale>0) || (depth && surface.depth_scale>0))) {
                    const double du1=face.uv[1].u-face.uv[0].u,dv1=face.uv[1].v-face.uv[0].v;
                    const double du2=face.uv[2].u-face.uv[0].u,dv2=face.uv[2].v-face.uv[0].v;
                    const double det=du1*dv2-du2*dv1;
                    if(!finite(det))return {};
                    if(det!=0) {
                        const auto tangent=mul(sub(mul(face.edge1,dv2),mul(face.edge2,dv1)),1/det);
                        const auto bitangent=mul(sub(mul(face.edge2,du1),mul(face.edge1,du2)),1/det);
                        const auto tangent_length=std::hypot(tangent.x,tangent.y,tangent.z);
                        const auto bitangent_length=std::hypot(bitangent.x,bitangent.y,bitangent.z);
                        const auto t=unit(tangent),b=unit(bitangent);
                        if(!finite(tangent_length)||!finite(bitangent_length))return {};
                        if(t && b && tangent_length>0 && bitangent_length>0) {
                            double gu=0,gv=0;
                            const auto accumulate=[&](std::optional<std::uint32_t> index,double strength) {
                                if(!index || strength==0)return;
                                const auto& texture=s.textures[*index];
                                const double sx=1./texture.width,sy=1./texture.height;
                                gu+=(gray(sample(texture,u+sx,v))-gray(sample(texture,u-sx,v)))*texture.width*.5*strength/tangent_length;
                                gv+=(gray(sample(texture,u,v+sy))-gray(sample(texture,u,v-sy)))*texture.height*.5*strength/bitangent_length;
                            };
                            accumulate(bump,surface.bump_scale);accumulate(depth,surface.depth_scale);
                            if(!finite(gu)||!finite(gv))return {};
                            const auto perturbed=unit(sub(normal,add(mul(*t,gu),mul(*b,gv))));
                            if(!perturbed)return {};normal=*perturbed;
                        }
                    }
                }
                double brightness=std::min(1.0,s.ambient);
                for(const auto& l:lights) brightness=std::min(1.0,brightness+std::min(1.0,l.intensity*std::max(0.0,dot(normal,l.direction))));
                if(material.base_color_texture) {
                    const auto texel=sample(s.textures[*material.base_color_texture],
                        u,v);
                    value.r*=texel.r;value.g*=texel.g;value.b*=texel.b;value.a*=texel.a;
                }
                if(material.alpha_mode==AlphaMode::opaque) value.a=1;
                else if(material.alpha_mode==AlphaMode::mask) value.a=value.a>=material.alpha_cutoff ? 1 : 0;
                const auto opacity=map(AuxiliaryTexture::opacity);
                if(opacity) {
                    const auto map=sample(s.textures[*opacity],u,v);
                    value.a*=gray(map);
                }
                value.r*=brightness;value.g*=brightness;value.b*=brightness;
                const auto specular=map(AuxiliaryTexture::specular_color),shine=map(AuxiliaryTexture::shininess),
                    roughness=map(AuxiliaryTexture::roughness),reflection=map(AuxiliaryTexture::reflectivity);
                if(surface.specular_scale>0 && (specular || shine || roughness || reflection)) {
                    const double rough=roughness ? gray(sample(s.textures[*roughness],u,v)) : material.roughness;
                    const double gloss=shine ? gray(sample(s.textures[*shine],u,v)) : 1-rough;
                    const double exponent=surface.minimum_exponent+(surface.maximum_exponent-surface.minimum_exponent)*gloss;
                    const double reflect=reflection ? gray(sample(s.textures[*reflection],u,v))*surface.reflection_scale : 1.;
                    const Color spec=specular ? sample(s.textures[*specular],u,v) : Color{1,1,1,1};
                    double highlight=0;
                    for(const auto& light:lights) {
                        const auto half=unit(sub(light.direction,*ray));if(!half)continue;
                        highlight+=light.intensity*std::pow(std::max(0.,dot(normal,*half)),exponent);
                    }
                    if(!finite(highlight))return {};
                    highlight=std::clamp(highlight*surface.specular_scale*reflect*(1-rough*.5)*spec.a,0.,1.);
                    value.r=std::min(1.,value.r+highlight*spec.r);value.g=std::min(1.,value.g+highlight*spec.g);
                    value.b=std::min(1.,value.b+highlight*spec.b);
                }
                const auto emission=map(AuxiliaryTexture::self_illumination);
                if(emission) {
                    const auto map=sample(s.textures[*emission],u,v);
                    value.r=std::min(1.,value.r+map.r*map.a);value.g=std::min(1.,value.g+map.g*map.a);
                    value.b=std::min(1.,value.b+map.b*map.a);
                }
                return value;
            };
            struct PaintHit {double falloff=0;Vec2 uv,dx,dy;};
            const auto paintCoverage=[&](const Hit& hit)->PaintHit {
                if (!paint) return {};
                const auto& face=geometry[hit.face];if (!face.has_uv || !face.paintable) return {};
                auto normal=face.normal;
                if (face.has_vertex_normals) {
                    const auto a=1-hit.u-hit.v;
                    normal=unit(add(mul(face.normals[0],a),
                        add(mul(face.normals[1],hit.u),mul(face.normals[2],hit.v)))).value_or(face.normal);
                }
                const double cosine=std::clamp(std::abs(dot(normal,*ray)),0.,1.);
                const double angle=std::acos(cosine)*180./std::numbers::pi;
                double falloff=1;
                if (angle>paint->minimum_angle_degrees) {
                    if (angle>=paint->maximum_angle_degrees) return {};
                    falloff=(paint->maximum_angle_degrees-angle)/
                        (paint->maximum_angle_degrees-paint->minimum_angle_degrees);
                }
                const auto cameraRay=[&](double sx,double sy)->std::optional<Vec3> {
                    const double qx=(2*sx/o.width-1)*aspect*scale,qy=(1-2*sy/o.height)*scale;
                    return unit(add(*forward,add(mul(*right,qx),mul(up,qy))));
                };
                const auto rx=cameraRay(x+ox+1,y+oy),ry=cameraRay(x+ox,y+oy+1);
                if (!rx || !ry) return {};
                const auto uv0=plane_uv(face,c.position,*ray),uvx=plane_uv(face,c.position,*rx),uvy=plane_uv(face,c.position,*ry);
                if (!uv0 || !uvx || !uvy) return {};
                const auto& material=s.materials[face.material];
                const auto width=!paint->target_texture_dimensions.empty() ? paint->target_texture_dimensions[face.material][0] :
                    material.base_color_texture ? s.textures[*material.base_color_texture].width : paint->default_texture_width;
                const auto height=!paint->target_texture_dimensions.empty() ? paint->target_texture_dimensions[face.material][1] :
                    material.base_color_texture ? s.textures[*material.base_color_texture].height : paint->default_texture_height;
                const double a=(uvx->u-uv0->u)*width,b=(uvx->v-uv0->v)*height;
                const double c0=(uvy->u-uv0->u)*width,d=(uvy->v-uv0->v)*height;
                const double scale0=std::max({std::abs(a),std::abs(b),std::abs(c0),std::abs(d)});
                if (!finite(scale0) || scale0<=0) return {};
                const double na=a/scale0,nb=b/scale0,nc=c0/scale0,nd=d/scale0;
                const double sum=na*na+nb*nb+nc*nc+nd*nd,det=na*nd-nb*nc;
                const double maximum=scale0*std::sqrt((sum+std::sqrt(std::max(0.,sum*sum-4*det*det)))/2);
                const double minimum=maximum>0 ? scale0*std::abs(det)/(maximum/scale0) : 0;
                if (!finite(minimum) || !finite(maximum) || minimum<paint->minimum_texels_per_pixel ||
                    maximum>paint->maximum_texels_per_pixel) return {};
                return {falloff,*uv0,{uvx->u-uv0->u,uvx->v-uv0->v},{uvy->u-uv0->u,uvy->v-uv0->v}};
            };
            std::array<double,4> pixel{};double remaining=1;
            const auto over=[&](Color color) {
                const double weight=remaining*color.a;
                pixel[0]+=weight*color.r;pixel[1]+=weight*color.g;pixel[2]+=weight*color.b;pixel[3]+=weight;
                remaining*=1-color.a;
            };
            const auto emit=[&](const Hit& hit,const PaintHit& footprint,double weight)->bool {
                if (!projection || weight<=0) return true;
                if (projected.size()>=projection->maximum_samples) return false;
                const auto& face=geometry[hit.face];
                if (!finite(footprint.uv) || !finite(footprint.dx) || !finite(footprint.dy)) return false;
                projected.push_back({x,y,hit.face,face.material,footprint.uv,footprint.dx,footprint.dy,
                                     weight*double(mask)/(255.*o.samples)});
                return true;
            };
            if(transparent) {
                const Hit* previous=nullptr;
                for(const auto& hit:hits) {
                    // Two triangles on the same plane both include their
                    // shared edge. Composite that edge once, while retaining
                    // distinct coplanar surfaces that do not share geometry.
                    const bool duplicate=previous && on_edge(*previous) && on_edge(hit) &&
                        std::abs(previous->distance-hit.distance)<=
                            1e-12*std::max({1.,std::abs(previous->distance),std::abs(hit.distance)}) &&
                        shared_edge(geometry[previous->face],geometry[hit.face]);
                    if(!duplicate) {
                        if(!shading_fits || !charge(shading_work))return error(ErrorCode::limit_exceeded,"material shading exceeds work limit");
                        const auto shaded_value=shaded(hit);if(!shaded_value)return error(ErrorCode::arithmetic_error,"material shading overflow");
                        const auto value=*shaded_value;
                        if (paint) {
                            const auto footprint=paintCoverage(hit);const auto weight=remaining*value.a*footprint.falloff;
                            total_paint+=weight;
                            // A transparent texel still belongs to its mesh:
                            // projection may paint it while paintable-area
                            // selection continues to reflect visible alpha.
                            const auto projected_weight=remaining*footprint.falloff;
                            if (!emit(hit,footprint,projected_weight)) return error(ErrorCode::limit_exceeded,"paint projection exceeds its sample budget");
                        }
                        over(value);
                    }
                    previous=&hit;
                    if(remaining<=0) break;
                }
            }
            else if(nearest) {
                if(!shading_fits || !charge(shading_work))return error(ErrorCode::limit_exceeded,"material shading exceeds work limit");
                const auto shaded_value=shaded(*nearest);if(!shaded_value)return error(ErrorCode::arithmetic_error,"material shading overflow");
                const auto value=*shaded_value;
                if (paint) {
                    const auto footprint=paintCoverage(*nearest);const auto weight=remaining*value.a*footprint.falloff;
                    total_paint+=weight;
                    if (!emit(*nearest,footprint,weight)) return error(ErrorCode::limit_exceeded,"paint projection exceeds its sample budget");
                }
                over(value);
            }
            over(s.background);
            for(int i=0;i<4;++i) total[i]+=pixel[i];
        }
        if(!paint) {
            const std::size_t at=(std::size_t(y)*o.width+x)*4;
            for(int i=0;i<3;++i) image.rgba[at+i]=byte(total[3]>0 ? total[i]/total[3] : 0);
            image.rgba[at+3]=byte(total[3]/o.samples);
        } else if(!projection) coverage.alpha[std::size_t(y)*o.width+x]=byte(total_paint/o.samples);
    }
    return CoreOutput{std::move(image),std::move(coverage),std::move(projected)};
}
std::expected<Image,Error> render(const Snapshot& scene,const Options& options) try {
    auto output=render_impl(scene,options,nullptr);
    if (!output) return std::unexpected(std::move(output.error()));
    return std::move(output->image);
} catch(const std::bad_alloc&) {return error(ErrorCode::limit_exceeded,"cannot allocate render data");}
  catch(const std::exception&) {return error(ErrorCode::limit_exceeded,"render allocation exceeds its limits");}
std::expected<Coverage,Error> paintable_coverage(const Snapshot& scene,const Options& options,const Paintability& paint) try {
    auto output=render_impl(scene,options,&paint);
    if (!output) return std::unexpected(std::move(output.error()));
    return std::move(output->coverage);
} catch(const std::bad_alloc&) {return error(ErrorCode::limit_exceeded,"cannot allocate paintable coverage");}
  catch(const std::exception&) {return error(ErrorCode::limit_exceeded,"paintable coverage allocation exceeds its limits");}
std::expected<std::vector<ProjectionSample>,Error> project_paint(
    const Snapshot& scene,const Options& options,const Paintability& paint,const ProjectionMask& mask) {
    try {
        auto output=render_impl(scene,options,&paint,&mask);
        if (!output) return std::unexpected(std::move(output.error()));
        return std::move(output->projection);
    } catch (const std::bad_alloc&) {return error(ErrorCode::limit_exceeded,"cannot allocate paint projection");}
      catch (const std::exception&) {return error(ErrorCode::limit_exceeded,"paint projection allocation exceeds its limits");}
}
}
