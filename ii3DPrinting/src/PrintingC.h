#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {double x,y,z;} ii3dprinting_vec3;
typedef struct {uint32_t a,b,c;} ii3dprinting_triangle;
typedef struct {
    const ii3dprinting_vec3* vertices; size_t vertex_count;
    const ii3dprinting_triangle* triangles; size_t triangle_count;
    int unit; ii3dprinting_vec3 device,placement_mm; size_t max_vertices,max_triangles;
} ii3dprinting_request;
typedef struct { const char* relative_path; const char* content_type; const uint8_t* bytes; size_t size; } ii3dprinting_delivery_file;
typedef struct { const char* destination; const char* main_file; int unit,up_axis; const ii3dprinting_delivery_file* files; size_t file_count,max_files,max_bytes; } ii3dprinting_delivery;
typedef struct { size_t file_count,byte_count; } ii3dprinting_delivery_summary;
/* Unit is 0/1/2/3 for mm/cm/m/inch; up axis is 0/1/2 for +X/+Y/+Z.
   Views are borrowed for the call; no transmission or filesystem access occurs. */
int ii3dprinting_validate_delivery(const ii3dprinting_delivery*,ii3dprinting_delivery_summary*,int* error_code,char* error,size_t error_capacity);
/* Unit 0/1/2/3 means mm/cm/m/inch. On success the caller-provided array gets
   normalized vertices in input order and bounds receives min,max. Triangles
   retain their indices. No output is modified on failure; no pointer retained. */
int ii3dprinting_prepare(const ii3dprinting_request*,ii3dprinting_vec3*,size_t,ii3dprinting_vec3 bounds[2],int* error_code,char* error,size_t error_capacity);
/* As above, with an explicit bound on shell nesting comparisons and face tests. */
int ii3dprinting_prepare_with_work_limit(const ii3dprinting_request*,size_t max_shell_tests,ii3dprinting_vec3*,size_t,ii3dprinting_vec3 bounds[2],int* error_code,char* error,size_t error_capacity);
#ifdef __cplusplus
}
#endif
