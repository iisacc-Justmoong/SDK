#include "SceneC.h"
#include "Scene.h"
#include <algorithm>
#include <exception>
#include <limits>
#include <new>
#include <stdexcept>
#include <string>
#include <vector>
struct ii3dscene_handle { ii::scene3d::Scene scene; std::vector<ii::scene3d::Id> touched,removed; std::string error; };
namespace {
using namespace ii::scene3d;
std::string string_or_empty(const char* p) { return p ? p : ""; }
Transform transform(const ii3dscene_command& c) { Transform t; std::copy_n(c.matrix,16,t.matrix.begin()); return t; }
std::optional<Bounds> bounds(const ii3dscene_command& c) {
    if(!c.has_bounds) return std::nullopt;
    Bounds b; std::copy_n(c.minimum,3,b.minimum.begin()); std::copy_n(c.maximum,3,b.maximum.begin()); return b;
}
}
extern "C" {
ii3dscene_handle* ii3dscene_create(void) { return new(std::nothrow) ii3dscene_handle; }
void ii3dscene_destroy(ii3dscene_handle* h) { delete h; }
int ii3dscene_apply(ii3dscene_handle* h,const ii3dscene_command* c,const char** error) {
    if(error) *error=nullptr;
    if(!h || !c) { if(error) *error="null handle or command"; return 0; }
    try {
        using namespace ii::scene3d;
        Command command;
        switch(c->operation) {
        case 1: { Object o; o.id=c->id; o.parent=c->parent; o.kind=c->flag ? Kind::group:Kind::object; o.local=transform(*c); o.geometry=string_or_empty(c->geometry); o.bounds=bounds(*c); command=Insert{std::move(o)}; break; }
        case 2: command=Erase{c->id}; break;
        case 3: command=SetTransform{c->id,transform(*c)}; break;
        case 4: command=SetGeometry{c->id,string_or_empty(c->geometry),bounds(*c)}; break;
        case 5: command=Reparent{c->id,c->parent,c->flag!=0}; break;
        case 6: { if(c->id_count && !c->ids) throw std::invalid_argument("null group IDs"); std::vector<Id> ids; if(c->id_count) ids.assign(c->ids,c->ids+c->id_count); command=Group{c->id,std::move(ids)}; break; }
        case 7: command=Ungroup{c->id}; break;
        case 8: command=Ground{c->id,c->height}; break;
        case 9: { if(c->target_count && !c->targets) throw std::invalid_argument("null targets"); std::vector<SurfaceTarget> targets; for(size_t i=0;i<c->target_count;++i) { const auto& t=c->targets[i]; targets.push_back({t.object,string_or_empty(t.geometry),string_or_empty(t.surface),t.material_slot,t.uv_set}); } command=SetPaintTargets{std::move(targets)}; break; }
        default: throw std::invalid_argument("unknown operation");
        }
        auto result=ii::scene3d::apply(h->scene,command);
        if(!result) { h->error=result.error().message; if(error) *error=h->error.c_str(); return 0; }
        h->scene=std::move(result->scene); h->touched=std::move(result->touched); h->removed=std::move(result->removed); h->error.clear(); return 1;
    } catch(const std::exception& e) { h->error=e.what(); if(error) *error=h->error.c_str(); return 0; }
    catch(...) { h->error="unknown scene failure"; if(error) *error=h->error.c_str(); return 0; }
}
int ii3dscene_pack(ii3dscene_handle* h,const ii3dscene_ground_pack* request,const char** error) {
    if(error) *error=nullptr;
    if(!h || !request) { if(error) *error="null handle or packing request"; return 0; }
    try {
        if(request->id_count && !request->ids) throw std::invalid_argument("null packing IDs");
        if(request->id_count>request->maximum_nodes ||
           request->id_count>static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max())/sizeof(uint64_t))
            throw std::invalid_argument("packing selection exceeds its size allowance");
        ii::scene3d::PackOnGround command;
        if(request->id_count) command.members.assign(request->ids,request->ids+request->id_count);
        command.plate={request->minimum_x,request->maximum_x,request->minimum_z,request->maximum_z};
        command.height=request->height; command.clearance=request->clearance;
        command.maximum_nodes=request->maximum_nodes; command.maximum_comparisons=request->maximum_comparisons;
        auto result=ii::scene3d::apply(h->scene,command);
        if(!result) { h->error=result.error().message; if(error) *error=h->error.c_str(); return 0; }
        h->scene=std::move(result->scene); h->touched=std::move(result->touched);
        h->removed=std::move(result->removed); h->error.clear(); return 1;
    } catch(const std::exception& e) { h->error=e.what(); if(error) *error=h->error.c_str(); return 0; }
    catch(...) { h->error="unknown scene failure"; if(error) *error=h->error.c_str(); return 0; }
}
uint64_t ii3dscene_revision(const ii3dscene_handle* h) { return h ? h->scene.revision : 0; }
size_t ii3dscene_object_count(const ii3dscene_handle* h) { return h ? h->scene.objects.size() : 0; }
int ii3dscene_object_at(const ii3dscene_handle* h,size_t n,ii3dscene_object* out) {
    if(!h || !out || n>=h->scene.objects.size()) return 0;
    const auto& o=h->scene.objects[n]; out->id=o.id; out->parent=o.parent; out->kind=o.kind==ii::scene3d::Kind::group; out->has_bounds=o.bounds.has_value(); out->geometry=o.geometry.c_str();
    std::copy(o.local.matrix.begin(),o.local.matrix.end(),out->matrix);
    if(o.bounds) { std::copy(o.bounds->minimum.begin(),o.bounds->minimum.end(),out->minimum); std::copy(o.bounds->maximum.begin(),o.bounds->maximum.end(),out->maximum); }
    else { std::fill_n(out->minimum,3,0.0); std::fill_n(out->maximum,3,0.0); }
    return 1;
}
size_t ii3dscene_touched_count(const ii3dscene_handle* h) {return h?h->touched.size():0;}
uint64_t ii3dscene_touched_at(const ii3dscene_handle* h,size_t n) {return h&&n<h->touched.size()?h->touched[n]:0;}
size_t ii3dscene_removed_count(const ii3dscene_handle* h) {return h?h->removed.size():0;}
uint64_t ii3dscene_removed_at(const ii3dscene_handle* h,size_t n) {return h&&n<h->removed.size()?h->removed[n]:0;}
int ii3dscene_world(ii3dscene_handle* h,uint64_t id,double matrix[16],const char** error) {
    if(error)*error=nullptr;
    if(!h||!matrix) {if(error)*error="null handle or matrix";return 0;}
    try {
        auto result=ii::scene3d::world_transform(h->scene,id);
        if(!result) {h->error=result.error().message;if(error)*error=h->error.c_str();return 0;}
        std::copy(result->matrix.begin(),result->matrix.end(),matrix);return 1;
    } catch(const std::exception& e) {h->error=e.what();if(error)*error=h->error.c_str();return 0;}
    catch(...) {h->error="unknown scene failure";if(error)*error=h->error.c_str();return 0;}
}
size_t ii3dscene_target_count(const ii3dscene_handle* h) { return h ? h->scene.paint_targets.size() : 0; }
int ii3dscene_target_at(const ii3dscene_handle* h,size_t n,ii3dscene_target* out) {
    if(!h || !out || n>=h->scene.paint_targets.size()) return 0;
    const auto& t=h->scene.paint_targets[n]; *out={t.object,t.geometry.c_str(),t.surface.c_str(),t.material_slot,t.uv_set}; return 1;
}
}
