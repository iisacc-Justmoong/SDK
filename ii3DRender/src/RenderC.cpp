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
    if(pixels>opt->max_work/opt->samples) return fail(err,cap,"render exceeds work limit");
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
namespace {
struct ProjectionOutput {
    const uint8_t* mask;size_t mask_size;
    ii3drender_projection_sample* values;size_t capacity;size_t* written;
    const ii3drender_texture_size* target_sizes=nullptr;size_t target_count=0;
};
template<class SnapshotType>
int render_textured(const SnapshotType* in,const ii3drender_options* opt,uint8_t* out,size_t size,char* err,size_t cap,
                    const ii3drender_paintability* paint=nullptr,const ProjectionOutput* projection=nullptr) {
    if(err&&cap) err[0]=0;
    if(!in||!opt||(!projection && !out) || (projection && (!paint || !projection->mask || !projection->values ||
        !projection->capacity || !projection->written))) return fail(err,cap,"null input or output");
    if((in->triangle_count&&!in->triangles)||(in->material_count&&!in->materials)||
       (in->texture_count&&!in->textures)||(in->light_count&&!in->lights)) return fail(err,cap,"null array");
    const uint64_t pixels=uint64_t(opt->width)*opt->height;
    if(!opt->width||!opt->height||(opt->samples!=1&&opt->samples!=4)||!opt->max_work ||
        (projection ? pixels!=projection->mask_size : pixels>size/(paint ? 1 : 4)))
        return fail(err,cap,"invalid output or render options");
    if(in->triangle_count>opt->max_work||in->light_count>opt->max_work-in->triangle_count||
       in->material_count>opt->max_work||in->texture_count>opt->max_work)
        return fail(err,cap,"scene exceeds work limit");
    uint64_t texture_pixels=0;
    for(size_t i=0;i<in->texture_count;++i) {
        const auto& t=in->textures[i];const auto count=uint64_t(t.width)*t.height;
        if(!t.width||!t.height||!t.pixels||count!=t.pixel_count||count>opt->max_work-texture_pixels)
            return fail(err,cap,"invalid texture or work limit");
        texture_pixels+=count;
    }
    try {
        using namespace ii::render3d;
        Snapshot s;s.camera={vec(in->position),vec(in->target),vec(in->up),in->fov,in->near_plane,in->far_plane};
        s.ambient=in->ambient;s.background=color(in->background);
        if constexpr (requires {in->surface_maps;}) {
            const auto& p=in->surface_maps;
            s.surface_maps={p.bump_scale,p.depth_scale,p.specular_scale,p.minimum_exponent,p.maximum_exponent,p.reflection_scale};
        }
        s.triangles.reserve(in->triangle_count);s.materials.reserve(in->material_count);
        s.textures.reserve(in->texture_count);s.lights.reserve(in->light_count);
        for(size_t i=0;i<in->triangle_count;++i) {
            const auto& t=in->triangles[i];Triangle value{vec(t.a),vec(t.b),vec(t.c),t.material};
            for(size_t k=0;k<3;++k) value.uv[k]={t.uv[k].u,t.uv[k].v};
            value.has_uv=true;
            if constexpr (requires {t.has_uv;t.paintable;t.has_vertex_normals;t.normals;}) {
                if (t.has_uv>1 || t.paintable>1 || t.has_vertex_normals>1)
                    return fail(err,cap,"invalid triangle paint policy");
                value.has_uv=t.has_uv!=0;value.paintable=t.paintable!=0;
                value.has_vertex_normals=t.has_vertex_normals!=0;
                if (value.has_vertex_normals)
                    for (size_t k=0;k<3;++k) value.normals[k]=vec(t.normals[k]);
            }
            s.triangles.push_back(value);
        }
        for(size_t i=0;i<in->material_count;++i) {
            const auto& m=in->materials[i];if(m.has_texture>1) return fail(err,cap,"invalid texture presence");
            Material value{color(m.color)};if(m.has_texture) value.base_color_texture=m.texture;
            if constexpr (requires {m.double_sided;m.alpha_mode;m.alpha_cutoff;}) {
                if(m.double_sided>1 || m.alpha_mode>2) return fail(err,cap,"invalid material surface policy");
                value.double_sided=m.double_sided!=0;
                value.alpha_mode=static_cast<AlphaMode>(m.alpha_mode);
                value.alpha_cutoff=m.alpha_cutoff;
            }
            if constexpr (requires {m.auxiliary_mask;m.auxiliary_textures;}) {
                if(m.auxiliary_mask&~uint32_t{0xff})return fail(err,cap,"invalid auxiliary texture mask");
                for(size_t k=0;k<value.auxiliary_textures.size();++k)
                    if(m.auxiliary_mask&(uint32_t{1}<<k))value.auxiliary_textures[k]=m.auxiliary_textures[k];
                value.roughness=m.roughness;
            }
            s.materials.push_back(value);
        }
        for(size_t i=0;i<in->texture_count;++i) {
            const auto& t=in->textures[i];Texture value{t.width,t.height,{}};value.pixels.reserve(t.pixel_count);
            for(size_t k=0;k<t.pixel_count;++k) value.pixels.push_back(color(t.pixels[k]));
            s.textures.push_back(std::move(value));
        }
        for(size_t i=0;i<in->light_count;++i) s.lights.push_back({vec(in->lights[i].direction),in->lights[i].intensity});
        const Options options{opt->width,opt->height,opt->samples,opt->max_work};
        if (paint) {
            Paintability settings{paint->minimum_angle_degrees,paint->maximum_angle_degrees,
                paint->minimum_texels_per_pixel,paint->maximum_texels_per_pixel,
                paint->default_texture_width,paint->default_texture_height};
            if (projection) {
                if(projection->target_count) {
                    if(!projection->target_sizes || projection->target_count!=in->material_count)
                        return fail(err,cap,"invalid paint target dimensions");
                    settings.target_texture_dimensions.reserve(projection->target_count);
                    for(size_t i=0;i<projection->target_count;++i)
                        settings.target_texture_dimensions.push_back({projection->target_sizes[i].width,projection->target_sizes[i].height});
                }
                auto result=project_paint(s,options,settings,{{projection->mask,projection->mask_size},projection->capacity});
                if (!result) return fail(err,cap,result.error().message.c_str());
                for (size_t i=0;i<result->size();++i) {
                    const auto& value=(*result)[i];
                    projection->values[i]={value.x,value.y,value.triangle,value.material,{value.uv.u,value.uv.v},
                        {value.uv_dx.u,value.uv_dx.v},{value.uv_dy.u,value.uv_dy.v},value.coverage};
                }
                *projection->written=result->size();return 1;
            }
            auto result=paintable_coverage(s,options,settings);
            if(!result) return fail(err,cap,result.error().message.c_str());
            std::copy(result->alpha.begin(),result->alpha.end(),out);return 1;
        }
        auto result=render(s,options);
        if(!result) return fail(err,cap,result.error().message.c_str());
        std::copy(result->rgba.begin(),result->rgba.end(),out);return 1;
    } catch(const std::exception& e) {return fail(err,cap,e.what());} catch(...) {return fail(err,cap,"unknown render failure");}
}
}
extern "C" int ii3drender_render_v2(const ii3drender_snapshot_v2* in,const ii3drender_options* opt,uint8_t* out,size_t size,char* err,size_t cap) {
    return render_textured(in,opt,out,size,err,cap);
}
extern "C" int ii3drender_render_v3(const ii3drender_snapshot_v3* in,const ii3drender_options* opt,uint8_t* out,size_t size,char* err,size_t cap) {
    return render_textured(in,opt,out,size,err,cap);
}
extern "C" int ii3drender_paintable_v3(const ii3drender_snapshot_v3* in,const ii3drender_options* opt,
    const ii3drender_paintability* paint,uint8_t* out,size_t size,char* err,size_t cap) {
    if (!paint) return fail(err,cap,"null paintability policy");
    return render_textured(in,opt,out,size,err,cap,paint);
}
extern "C" int ii3drender_paintable_v4(const ii3drender_snapshot_v4* in,const ii3drender_options* opt,
    const ii3drender_paintability* paint,uint8_t* out,size_t size,char* err,size_t cap) {
    if (!paint) return fail(err,cap,"null paintability policy");
    return render_textured(in,opt,out,size,err,cap,paint);
}
extern "C" int ii3drender_project_v4(const ii3drender_snapshot_v4* in,const ii3drender_options* opt,
    const ii3drender_paintability* paint,const uint8_t* mask,size_t mask_size,ii3drender_projection_sample* values,
    size_t capacity,size_t* written,char* err,size_t cap) {
    const ProjectionOutput projection{mask,mask_size,values,capacity,written};
    return render_textured(in,opt,nullptr,0,err,cap,paint,&projection);
}
extern "C" int ii3drender_project_targets_v4(const ii3drender_snapshot_v4* in,const ii3drender_options* opt,
    const ii3drender_paintability* paint,const ii3drender_texture_size* sizes,size_t size_count,
    const uint8_t* mask,size_t mask_size,ii3drender_projection_sample* values,size_t capacity,
    size_t* written,char* err,size_t cap) {
    const ProjectionOutput projection{mask,mask_size,values,capacity,written,sizes,size_count};
    return render_textured(in,opt,nullptr,0,err,cap,paint,&projection);
}
extern "C" int ii3drender_render_v5(const ii3drender_snapshot_v5* in,const ii3drender_options* opt,
    uint8_t* out,size_t size,char* err,size_t cap) {
    return render_textured(in,opt,out,size,err,cap);
}
extern "C" int ii3drender_paintable_v5(const ii3drender_snapshot_v5* in,const ii3drender_options* opt,
    const ii3drender_paintability* paint,uint8_t* out,size_t size,char* err,size_t cap) {
    if(!paint)return fail(err,cap,"null paintability policy");
    return render_textured(in,opt,out,size,err,cap,paint);
}
extern "C" int ii3drender_project_targets_v5(const ii3drender_snapshot_v5* in,const ii3drender_options* opt,
    const ii3drender_paintability* paint,const ii3drender_texture_size* sizes,size_t size_count,
    const uint8_t* mask,size_t mask_size,ii3drender_projection_sample* values,size_t capacity,
    size_t* written,char* err,size_t cap) {
    const ProjectionOutput projection{mask,mask_size,values,capacity,written,sizes,size_count};
    return render_textured(in,opt,nullptr,0,err,cap,paint,&projection);
}
extern "C" int ii3drender_paint_textures(uint32_t width,uint32_t height,const ii3drender_color* brush,size_t brush_count,
    const ii3drender_paint_texture* textures,size_t texture_count,const ii3drender_paint_target* targets,size_t target_count,
    const ii3drender_projection_sample* samples,size_t sample_count,uint32_t erase,size_t maximum_touched,
    uint64_t maximum_work,uint32_t* changed,char* err,size_t cap) {
    if(err&&cap)err[0]=0;
    if(!brush || !changed || (texture_count&&!textures) || (target_count&&!targets) || (sample_count&&!samples) ||
       erase>1 || !maximum_work || brush_count>maximum_work || texture_count>maximum_work ||
       target_count>maximum_work || sample_count>maximum_work)
        return fail(err,cap,"invalid texture paint arrays or limits");
    uint64_t pixel_count=0;
    for(size_t i=0;i<texture_count;++i) {
        const auto& texture=textures[i];const auto count=uint64_t(texture.width)*texture.height;
        if(!texture.width || !texture.height || !texture.pixels || !texture.output ||
           count!=texture.pixel_count || count>texture.output_count || count>maximum_work-pixel_count)
            return fail(err,cap,"invalid texture paint buffers");
        pixel_count+=count;
    }
    try {
        using namespace ii::render3d;
        std::vector<Color> source;source.reserve(brush_count);
        for(size_t i=0;i<brush_count;++i)source.push_back(color(brush[i]));
        std::vector<Texture> images;images.reserve(texture_count);
        for(size_t i=0;i<texture_count;++i) {
            const auto& in=textures[i];Texture value{in.width,in.height,{}};value.pixels.reserve(in.pixel_count);
            for(size_t j=0;j<in.pixel_count;++j)value.pixels.push_back(color(in.pixels[j]));
            images.push_back(std::move(value));
        }
        std::vector<std::optional<uint32_t>> material;material.reserve(target_count);
        for(size_t i=0;i<target_count;++i) {
            if(targets[i].enabled>1)return fail(err,cap,"invalid texture paint target");
            material.push_back(targets[i].enabled ? std::optional<uint32_t>{targets[i].texture} : std::nullopt);
        }
        std::vector<ProjectionSample> hits;hits.reserve(sample_count);
        for(size_t i=0;i<sample_count;++i) {
            const auto& in=samples[i];hits.push_back({in.x,in.y,in.triangle,in.material,{in.uv.u,in.uv.v},
                {in.uv_dx.u,in.uv_dx.v},{in.uv_dy.u,in.uv_dy.v},in.coverage});
        }
        auto result=paint_textures({width,height,source,images,material,hits,erase!=0,maximum_touched,maximum_work});
        if(!result)return fail(err,cap,result.error().message.c_str());
        for(size_t i=0;i<texture_count;++i)for(size_t j=0;j<textures[i].pixel_count;++j) {
            const auto& p=result->textures[i].pixels[j];textures[i].output[j]={p.r,p.g,p.b,p.a};
        }
        *changed=result->changed ? 1U : 0U;return 1;
    } catch(const std::exception& error) {return fail(err,cap,error.what());}
      catch(...) {return fail(err,cap,"unknown texture paint failure");}
}
