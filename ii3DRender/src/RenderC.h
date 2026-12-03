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
/* Caller supplies all memory. Output changes only on success; error is UTF-8
   and truncated to fit, including its terminator. No pointers are retained. */
int ii3drender_render(const ii3drender_snapshot*,const ii3drender_options*,uint8_t*,size_t,char*,size_t);
#ifdef __cplusplus
}
#endif
