#pragma once
/* C binding: handles and returned strings are caller-owned; no global state. */
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct ii3dscene_handle ii3dscene_handle;
typedef struct { uint64_t object; const char* geometry; const char* surface; uint32_t material_slot, uv_set; } ii3dscene_target;
typedef struct {
    uint32_t operation; uint64_t id, parent; int flag, has_bounds;
    double matrix[16], minimum[3], maximum[3], height;
    const char* geometry; const uint64_t* ids; size_t id_count;
    const ii3dscene_target* targets; size_t target_count;
} ii3dscene_command;
/* An additive packing request: ids and error output are borrowed only during
   the synchronous call. Bounds use scene world coordinates. A successful
   call replaces the handle's scene in one transaction; failures preserve it.
   The caller serializes access to the handle and supplies both work limits. */
typedef struct {
    const uint64_t* ids; size_t id_count;
    double minimum_x, maximum_x, minimum_z, maximum_z, height, clearance;
    size_t maximum_nodes, maximum_comparisons;
} ii3dscene_ground_pack;
typedef struct { uint64_t id,parent; int kind,has_bounds; double matrix[16],minimum[3],maximum[3]; const char* geometry; } ii3dscene_object;
/* Operation numbers: 1 insert, 2 erase, 3 transform, 4 geometry, 5 reparent,
   6 group, 7 ungroup, 8 ground, 9 replace painting targets. flag means group
   on insert, preserve world on reparent. Error strings last until next apply. */
ii3dscene_handle* ii3dscene_create(void);
void ii3dscene_destroy(ii3dscene_handle*);
int ii3dscene_apply(ii3dscene_handle*,const ii3dscene_command*,const char** error);
int ii3dscene_pack(ii3dscene_handle*,const ii3dscene_ground_pack*,const char** error);
uint64_t ii3dscene_revision(const ii3dscene_handle*);
size_t ii3dscene_object_count(const ii3dscene_handle*);
int ii3dscene_object_at(const ii3dscene_handle*,size_t,ii3dscene_object*);
/* Last successful transaction's affected IDs, borrowed until the next success. */
size_t ii3dscene_touched_count(const ii3dscene_handle*);
uint64_t ii3dscene_touched_at(const ii3dscene_handle*,size_t);
size_t ii3dscene_removed_count(const ii3dscene_handle*);
uint64_t ii3dscene_removed_at(const ii3dscene_handle*,size_t);
int ii3dscene_world(ii3dscene_handle*,uint64_t,double matrix[16],const char** error);
size_t ii3dscene_target_count(const ii3dscene_handle*);
int ii3dscene_target_at(const ii3dscene_handle*,size_t,ii3dscene_target*);
#ifdef __cplusplus
}
#endif
