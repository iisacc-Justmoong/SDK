#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { double x,y,z; } ii3drender_vec3;
typedef struct { double r,g,b,a; } ii3drender_color;
typedef struct { ii3drender_vec3 a,b,c; uint32_t material; } ii3drender_triangle;
typedef struct { ii3drender_vec3 direction; double intensity; } ii3drender_light;
typedef struct {
    ii3drender_vec3 position,target,up; double fov,near_plane,far_plane;
    const ii3drender_triangle* triangles; size_t triangle_count;
    const ii3drender_color* materials; size_t material_count;
    const ii3drender_light* lights; size_t light_count;
    double ambient; ii3drender_color background;
} ii3drender_snapshot;
typedef struct { uint32_t width,height,samples; uint64_t max_work; } ii3drender_options;
/* Versioned textured inputs preserve the original flat C ABI above. Colors
   and texture pixels are linear straight alpha; every array is borrowed for
   the duration of one call. A texture index is used only when has_texture=1. */
typedef struct { double u,v; } ii3drender_vec2;
typedef struct { ii3drender_vec3 a,b,c; uint32_t material; ii3drender_vec2 uv[3]; } ii3drender_triangle_v2;
typedef struct { ii3drender_color color; uint32_t has_texture,texture; } ii3drender_material_v2;
typedef struct { uint32_t width,height; const ii3drender_color *pixels; size_t pixel_count; } ii3drender_texture_v2;
typedef struct {
    ii3drender_vec3 position,target,up; double fov,near_plane,far_plane;
    const ii3drender_triangle_v2 *triangles; size_t triangle_count;
    const ii3drender_material_v2 *materials; size_t material_count;
    const ii3drender_texture_v2 *textures; size_t texture_count;
    const ii3drender_light *lights; size_t light_count;
    double ambient; ii3drender_color background;
} ii3drender_snapshot_v2;
/* Version 3 adds explicit sidedness and alpha policy without changing the
   version-2 ABI. alpha_mode is 0=blend, 1=opaque, 2=mask. */
typedef struct {
    ii3drender_color color; uint32_t has_texture,texture,double_sided,alpha_mode; double alpha_cutoff;
} ii3drender_material_v3;
typedef struct {
    ii3drender_vec3 position,target,up; double fov,near_plane,far_plane;
    const ii3drender_triangle_v2 *triangles; size_t triangle_count;
    const ii3drender_material_v3 *materials; size_t material_count;
    const ii3drender_texture_v2 *textures; size_t texture_count;
    const ii3drender_light *lights; size_t light_count;
    double ambient; ii3drender_color background;
} ii3drender_snapshot_v3;
/* Caller supplies all memory. Output changes only on success; error is UTF-8
   and truncated to fit, including its terminator. No pointers are retained. */
int ii3drender_render(const ii3drender_snapshot*,const ii3drender_options*,uint8_t*,size_t,char*,size_t);
/* Output changes only after the complete bounded textured render succeeds. */
int ii3drender_render_v2(const ii3drender_snapshot_v2*,const ii3drender_options*,uint8_t*,size_t,char*,size_t);
int ii3drender_render_v3(const ii3drender_snapshot_v3*,const ii3drender_options*,uint8_t*,size_t,char*,size_t);
/* Bounded paintable-area mask: one alpha byte per output pixel. UV arrays in
   this interface represent editable texture coordinates; degenerate UVs are
   unpaintable. Output is untouched on any validation or work failure. */
typedef struct {
    double minimum_angle_degrees,maximum_angle_degrees;
    double minimum_texels_per_pixel,maximum_texels_per_pixel;
    uint32_t default_texture_width,default_texture_height;
} ii3drender_paintability;
int ii3drender_paintable_v3(const ii3drender_snapshot_v3*,const ii3drender_options*,
    const ii3drender_paintability*,uint8_t*,size_t,char*,size_t);
/* Version 4 supplies editable-UV/target flags and optional smooth vertex
   normals per triangle. Earlier versions keep their original ABI and use
   face normals. All arrays remain borrowed only until the call returns. */
typedef struct {
    ii3drender_vec3 a,b,c; uint32_t material; ii3drender_vec2 uv[3];
    uint32_t has_uv,paintable,has_vertex_normals; ii3drender_vec3 normals[3];
} ii3drender_triangle_v4;
typedef struct {
    ii3drender_vec3 position,target,up; double fov,near_plane,far_plane;
    const ii3drender_triangle_v4 *triangles; size_t triangle_count;
    const ii3drender_material_v3 *materials; size_t material_count;
    const ii3drender_texture_v2 *textures; size_t texture_count;
    const ii3drender_light *lights; size_t light_count;
    double ambient; ii3drender_color background;
} ii3drender_snapshot_v4;
int ii3drender_paintable_v4(const ii3drender_snapshot_v4*,const ii3drender_options*,
    const ii3drender_paintability*,uint8_t*,size_t,char*,size_t);
/* Bounded screen-to-UV projection; output and written count change only on
   success. The mask contains width*height bytes. Capacity also grants the
   maximum number of samples; all arrays are borrowed for this call only. */
typedef struct {
    uint32_t x,y; size_t triangle; uint32_t material; ii3drender_vec2 uv,uv_dx,uv_dy; double coverage;
} ii3drender_projection_sample;
int ii3drender_project_v4(const ii3drender_snapshot_v4*,const ii3drender_options*,
    const ii3drender_paintability*,const uint8_t*,size_t,ii3drender_projection_sample*,size_t,size_t*,char*,size_t);
/* Optional actual target-map dimensions, one pair per render material. */
typedef struct {uint32_t width,height;} ii3drender_texture_size;
int ii3drender_project_targets_v4(const ii3drender_snapshot_v4*,const ii3drender_options*,
    const ii3drender_paintability*,const ii3drender_texture_size*,size_t,const uint8_t*,size_t,
    ii3drender_projection_sample*,size_t,size_t*,char*,size_t);
/* Version 5 adds eight optional material-map indices. Bit positions are bump,
   specular color, opacity, shininess, self-illumination, reflectivity,
   roughness and depth. Surface response uses the supplied policy. */
typedef struct {
    ii3drender_color color;uint32_t has_texture,texture,double_sided,alpha_mode;double alpha_cutoff;
    uint32_t auxiliary_mask,auxiliary_textures[8];double roughness;
} ii3drender_material_v5;
typedef struct {
    double bump_scale,depth_scale,specular_scale,minimum_exponent,maximum_exponent,reflection_scale;
} ii3drender_surface_policy;
typedef struct {
    ii3drender_vec3 position,target,up;double fov,near_plane,far_plane;
    const ii3drender_triangle_v4 *triangles;size_t triangle_count;
    const ii3drender_material_v5 *materials;size_t material_count;
    const ii3drender_texture_v2 *textures;size_t texture_count;
    const ii3drender_light *lights;size_t light_count;
    double ambient;ii3drender_color background;ii3drender_surface_policy surface_maps;
} ii3drender_snapshot_v5;
int ii3drender_render_v5(const ii3drender_snapshot_v5*,const ii3drender_options*,uint8_t*,size_t,char*,size_t);
int ii3drender_paintable_v5(const ii3drender_snapshot_v5*,const ii3drender_options*,
    const ii3drender_paintability*,uint8_t*,size_t,char*,size_t);
int ii3drender_project_targets_v5(const ii3drender_snapshot_v5*,const ii3drender_options*,
    const ii3drender_paintability*,const ii3drender_texture_size*,size_t,const uint8_t*,size_t,
    ii3drender_projection_sample*,size_t,size_t*,char*,size_t);
/* A material target maps to one entry of the texture array when enabled.
   Each output array must be distinct and have room for the entire texture.
   All outputs and changed remain untouched on failure. Brush colors are
   linear; projected coverage already contains brush alpha. */
typedef struct { uint32_t enabled,texture; } ii3drender_paint_target;
typedef struct {
    uint32_t width,height;const ii3drender_color* pixels;size_t pixel_count;
    ii3drender_color* output;size_t output_count;
} ii3drender_paint_texture;
int ii3drender_paint_textures(uint32_t,uint32_t,const ii3drender_color*,size_t,
    const ii3drender_paint_texture*,size_t,const ii3drender_paint_target*,size_t,
    const ii3drender_projection_sample*,size_t,uint32_t,size_t,uint64_t,uint32_t*,char*,size_t);
#ifdef __cplusplus
}
#endif
