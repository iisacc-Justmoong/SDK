#include "RenderC.h"
#include "Render.h"
#include <algorithm>
#include <cstring>
#include <exception>
#include <string>
namespace {
ii::render3d::Vec3 vec(ii3drender_vec3 v) {return {v.x,v.y,v.z};}
ii::render3d::Color color(ii3drender_color c) {return {c.r,c.g,c.b,c.a};}
int fail(char* out,size_t capacity,const char* why) { if(out&&capacity) {size_t n=std::min(capacity-1,std::strlen(why)); std::memcpy(out,why,n); out[n]=0;} return 0; }
}
extern "C" int ii3drender_render(const ii3drender_snapshot* in,const ii3drender_options* opt,uint8_t* out,size_t size,char* err,size_t cap) {
    if(err&&cap) err[0]=0;
    if(!in||!opt||!out) return fail(err,cap,"null input or output");
    if((in->triangle_count&&!in->triangles)||(in->material_count&&!in->materials)||(in->light_count&&!in->lights)) return fail(err,cap,"null array");
    const uint64_t pixels=uint64_t(opt->width)*opt->height;
    if(pixels>size/4) return fail(err,cap,"output buffer is too small");
    if(!opt->width||!opt->height||(opt->samples!=1&&opt->samples!=4)||!opt->max_work) return fail(err,cap,"invalid render options");
    if(in->triangle_count>opt->max_work||in->light_count>opt->max_work-in->triangle_count||in->material_count>opt->max_work) return fail(err,cap,"scene exceeds work limit");
    const uint64_t work_per_ray=std::max<uint64_t>(1,in->triangle_count+in->light_count);
    if(pixels>opt->max_work/opt->samples||pixels*opt->samples>opt->max_work/work_per_ray) return fail(err,cap,"render exceeds work limit");
    try {
        using namespace ii::render3d;
        Snapshot s; s.camera={vec(in->position),vec(in->target),vec(in->up),in->fov,in->near_plane,in->far_plane};
        s.ambient=in->ambient; s.background=color(in->background);
        for(size_t i=0;i<in->triangle_count;++i) {const auto& t=in->triangles[i];s.triangles.push_back({vec(t.a),vec(t.b),vec(t.c),t.material});}
        for(size_t i=0;i<in->material_count;++i) s.materials.push_back({color(in->materials[i])});
        for(size_t i=0;i<in->light_count;++i) s.lights.push_back({vec(in->lights[i].direction),in->lights[i].intensity});
        auto result=ii::render3d::render(s,Options{opt->width,opt->height,opt->samples,opt->max_work});
        if(!result) return fail(err,cap,result.error().message.c_str());
        std::copy(result->rgba.begin(),result->rgba.end(),out); return 1;
    } catch(const std::exception& e) {return fail(err,cap,e.what());} catch(...) {return fail(err,cap,"unknown render failure");}
}
