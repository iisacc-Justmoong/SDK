#include "Scene.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <tuple>
#include <type_traits>

namespace ii::scene3d {
namespace {
using Result = std::expected<void,Error>;
Result fail(ErrorCode code, const char* why) { return std::unexpected(Error{code,why}); }
bool finite(double n) { return std::isfinite(n); }
bool valid(const Transform& t) {
    return std::all_of(t.matrix.begin(),t.matrix.end(),[](double x){ return finite(x); }) &&
        t.matrix[12]==0 && t.matrix[13]==0 && t.matrix[14]==0 && t.matrix[15]==1;
}
bool valid(const Bounds& b) {
    for (int i=0;i<3;++i) if(!finite(b.minimum[i]) || !finite(b.maximum[i]) || b.minimum[i]>b.maximum[i]) return false;
    return true;
}
Object* find(Scene& s,Id id) { for(auto& o:s.objects) if(o.id==id) return &o; return nullptr; }
const Object* find(const Scene& s,Id id) { for(const auto& o:s.objects) if(o.id==id) return &o; return nullptr; }
Transform multiply(const Transform& a,const Transform& b) {
    Transform c; c.matrix.fill(0);
    for(int r=0;r<4;++r) for(int col=0;col<4;++col) for(int k=0;k<4;++k)
        c.matrix[4*r+col]+=a.matrix[4*r+k]*b.matrix[4*k+col];
    return c;
}
// Inversion is only needed for an explicitly requested world-preserving edit.
std::expected<Transform,Error> inverse(const Transform& t) {
    const auto& m=t.matrix;
    const double a=m[0],b=m[1],c=m[2],d=m[4],e=m[5],f=m[6],g=m[8],h=m[9],i=m[10];
    const double det=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
    if(!finite(det) || det==0) return std::unexpected(Error{ErrorCode::singular_transform,"parent transform is not invertible"});
    Transform x; auto& n=x.matrix;
    n[0]=(e*i-f*h)/det; n[1]=(c*h-b*i)/det; n[2]=(b*f-c*e)/det;
    n[4]=(f*g-d*i)/det; n[5]=(a*i-c*g)/det; n[6]=(c*d-a*f)/det;
    n[8]=(d*h-e*g)/det; n[9]=(b*g-a*h)/det; n[10]=(a*e-b*d)/det;
    for(int row=0;row<3;++row) n[row*4+3]=-(n[row*4]*m[3]+n[row*4+1]*m[7]+n[row*4+2]*m[11]);
    if(!valid(x)) return std::unexpected(Error{ErrorCode::singular_transform,"inverse transform is not finite"});
    return x;
}
// State validation establishes finite matrices, unique IDs and an acyclic tree.
Result validate(const Scene& s) {
    std::map<Id,const Object*> ids;
    for(const auto& o:s.objects) {
        if(!o.id || !ids.emplace(o.id,&o).second) return fail(ErrorCode::invalid_scene,"object IDs must be unique and nonzero");
        if(!valid(o.local) || (o.bounds && !valid(*o.bounds))) return fail(ErrorCode::invalid_scene,"invalid transform or bounds");
        if(o.kind!=Kind::object && o.kind!=Kind::group) return fail(ErrorCode::invalid_scene,"unknown object kind");
        if(o.kind==Kind::group && (!o.geometry.empty() || o.bounds)) return fail(ErrorCode::invalid_scene,"groups cannot own geometry or bounds");
        if(o.geometry.empty() && o.bounds) return fail(ErrorCode::invalid_scene,"bounds require geometry");
    }
    for(const auto& o:s.objects) {
        std::set<Id> ancestors; Id at=o.id;
        while(at) {
            if(!ancestors.insert(at).second) return fail(ErrorCode::cycle,"cyclic hierarchy");
            auto it=ids.find(at); if(it==ids.end()) return fail(ErrorCode::invalid_scene,"parent does not exist");
            at=it->second->parent;
        }
    }
    std::set<std::tuple<Id,std::string,std::string,std::uint32_t,std::uint32_t>> unique;
    for(const auto& t:s.paint_targets) {
        const auto it=ids.find(t.object);
        if(it==ids.end() || it->second->kind!=Kind::object || t.geometry.empty() || t.surface.empty() || it->second->geometry!=t.geometry)
            return fail(ErrorCode::invalid_scene,"painting target does not match object geometry");
        if(!unique.emplace(t.object,t.geometry,t.surface,t.material_slot,t.uv_set).second)
            return fail(ErrorCode::invalid_scene,"duplicate painting target");
    }
    return {};
}
// World matrices are computed solely from the validated snapshot.
std::expected<Transform,Error> world(const Scene& s,Id id) {
    std::vector<const Object*> chain;
    while(id) { const auto* o=find(s,id); if(!o) return std::unexpected(Error{ErrorCode::missing_object,"object does not exist"}); chain.push_back(o); id=o->parent; }
    Transform out;
    for(auto it=chain.rbegin();it!=chain.rend();++it) out=multiply(out,(*it)->local);
    if(!valid(out)) return std::unexpected(Error{ErrorCode::invalid_argument,"world transform overflow"});
    return out;
}
bool is_descendant(const Scene& s,Id node,Id ancestor) {
    while(node) { if(node==ancestor) return true; const auto* o=find(s,node); if(!o) return false; node=o->parent; } return false;
}
void clear_targets(Scene& s,const std::set<Id>& ids) {
    std::erase_if(s.paint_targets,[&](const SurfaceTarget& t){ return ids.contains(t.object); });
}
Result change(Scene& s,const Insert& x,std::vector<Id>& touched,std::vector<Id>&) {
    if(!x.object.id) return fail(ErrorCode::invalid_argument,"zero object ID");
    if(find(s,x.object.id)) return fail(ErrorCode::duplicate_id,"object ID already exists");
    if(x.object.parent && !find(s,x.object.parent)) return fail(ErrorCode::missing_object,"parent does not exist");
    s.objects.push_back(x.object); touched.push_back(x.object.id); if(x.object.parent) touched.push_back(x.object.parent); return {};
}
Result change(Scene& s,const Erase& x,std::vector<Id>& touched,std::vector<Id>& removed) {
    const auto* object=find(s,x.id); if(!object) return fail(ErrorCode::missing_object,"object does not exist");
    if(object->parent) touched.push_back(object->parent);
    std::set<Id> ids; for(const auto& o:s.objects) if(is_descendant(s,o.id,x.id)) ids.insert(o.id);
    for(const auto& o:s.objects) if(ids.contains(o.id)) removed.push_back(o.id);
    clear_targets(s,ids); std::erase_if(s.objects,[&](const Object& o){return ids.contains(o.id);}); return {};
}
Result change(Scene& s,const SetTransform& x,std::vector<Id>& touched,std::vector<Id>&) {
    auto* o=find(s,x.id); if(!o) return fail(ErrorCode::missing_object,"object does not exist");
    if(!valid(x.local)) return fail(ErrorCode::invalid_argument,"transform must be finite and affine");
    o->local=x.local; touched.push_back(x.id); return {};
}
Result change(Scene& s,const SetGeometry& x,std::vector<Id>& touched,std::vector<Id>&) {
    auto* o=find(s,x.id); if(!o) return fail(ErrorCode::missing_object,"object does not exist");
    if(o->kind!=Kind::object || (x.bounds && (!valid(*x.bounds) || x.geometry.empty()))) return fail(ErrorCode::invalid_argument,"invalid geometry or bounds");
    if(o->geometry!=x.geometry) clear_targets(s,{x.id});
    o->geometry=x.geometry; o->bounds=x.bounds; touched.push_back(x.id); return {};
}
Result change(Scene& s,const Reparent& x,std::vector<Id>& touched,std::vector<Id>&) {
    auto* o=find(s,x.id); if(!o || (x.parent && !find(s,x.parent))) return fail(ErrorCode::missing_object,"object or parent does not exist");
    if(x.parent && is_descendant(s,x.parent,x.id)) return fail(ErrorCode::cycle,"reparenting would create a cycle");
    const Id old_parent=o->parent;
    if(x.preserve_world) {
        auto previous=world(s,x.id); if(!previous) return std::unexpected(previous.error());
        auto parent=world(s,x.parent); if(!parent) return std::unexpected(parent.error());
        auto inv=inverse(*parent); if(!inv) return std::unexpected(inv.error());
        o->local=multiply(*inv,*previous);
        if(!valid(o->local)) return fail(ErrorCode::invalid_argument,"reparented transform overflow");
    }
    o->parent=x.parent; touched.push_back(x.id); if(old_parent) touched.push_back(old_parent); if(x.parent) touched.push_back(x.parent); return {};
}
Result change(Scene& s,const Group& x,std::vector<Id>& touched,std::vector<Id>&) {
    if(!x.id || x.members.size()<2) return fail(ErrorCode::invalid_argument,"group requires a nonzero ID and at least two members");
    if(find(s,x.id)) return fail(ErrorCode::duplicate_id,"group ID already exists");
    std::set<Id> members(x.members.begin(),x.members.end());
    if(members.size()!=x.members.size()) return fail(ErrorCode::invalid_argument,"group members must be unique");
    const auto* first=find(s,x.members.front()); if(!first) return fail(ErrorCode::missing_object,"group member does not exist");
    Id parent=first->parent;
    for(Id id:x.members) { const auto* o=find(s,id); if(!o) return fail(ErrorCode::missing_object,"group member does not exist"); if(o->parent!=parent) return fail(ErrorCode::invalid_argument,"group members must be siblings"); }
    Object group; group.id=x.id; group.parent=parent; group.kind=Kind::group;
    for(auto& o:s.objects) if(members.contains(o.id)) { o.parent=x.id; touched.push_back(o.id); }
    s.objects.push_back(std::move(group)); touched.push_back(x.id); if(parent) touched.push_back(parent); return {};
}
Result change(Scene& s,const Ungroup& x,std::vector<Id>& touched,std::vector<Id>& removed) {
    const auto* group=find(s,x.id); if(!group) return fail(ErrorCode::missing_object,"group does not exist");
    if(group->kind!=Kind::group) return fail(ErrorCode::invalid_argument,"object is not a group");
    const auto local=group->local; const auto parent=group->parent;
    for(auto& o:s.objects) if(o.parent==x.id) { o.parent=parent; o.local=multiply(local,o.local); if(!valid(o.local)) return fail(ErrorCode::invalid_argument,"ungrouped transform overflow"); touched.push_back(o.id); }
    std::erase_if(s.objects,[&](const Object& o){return o.id==x.id;}); removed.push_back(x.id); if(parent) touched.push_back(parent); return {};
}
Result change(Scene& s,const Ground& x,std::vector<Id>& touched,std::vector<Id>&) {
    auto* target=find(s,x.id); if(!target) return fail(ErrorCode::missing_object,"object does not exist");
    if(!finite(x.height)) return fail(ErrorCode::invalid_argument,"ground height must be finite");
    double low=std::numeric_limits<double>::infinity(); bool any=false;
    for(const auto& o:s.objects) if(is_descendant(s,o.id,x.id) && !o.geometry.empty()) {
        if(!o.bounds) return fail(ErrorCode::missing_bounds,"all descendant geometry requires bounds");
        auto w=world(s,o.id); if(!w) return std::unexpected(w.error());
        const auto& m=w->matrix; const auto& b=*o.bounds;
        // Linear extrema over an axis-aligned box occur at its corners.
        double y=m[7]; for(int axis=0;axis<3;++axis) y+=m[4+axis]*(m[4+axis]<0 ? b.maximum[axis]:b.minimum[axis]);
        if(!finite(y)) return fail(ErrorCode::invalid_argument,"world bounds overflow");
        low=std::min(low,y); any=true;
    }
    if(!any) return fail(ErrorCode::missing_bounds,"no geometry to ground");
    auto current=world(s,x.id); if(!current) return std::unexpected(current.error());
    current->matrix[7]+=x.height-low;
    auto parent=world(s,target->parent); if(!parent) return std::unexpected(parent.error());
    auto inv=inverse(*parent); if(!inv) return std::unexpected(inv.error());
    target->local=multiply(*inv,*current); if(!valid(target->local)) return fail(ErrorCode::invalid_argument,"ground transform overflow");
    touched.push_back(x.id); return {};
}

// A conservative world enclosure. The scene and geometry remain caller-owned;
// all coordinates are copied values and never refer to a mesh allocation.
struct WorldBox {
    std::array<double,3> minimum{}, maximum{};
};

// A finite affine maps each axis-aligned box extremum to one of its corners.
// This helper only reads a validated, immutable object and world transform.
std::expected<WorldBox,Error> world_box(const Object& object,const Transform& transform) {
    if(!object.bounds) return std::unexpected(Error{ErrorCode::missing_bounds,"all geometry requires bounds"});
    WorldBox result;
    for(int axis=0;axis<3;++axis) {
        double low=transform.matrix[4*axis+3], high=low;
        for(int component=0;component<3;++component) {
            const double coefficient=transform.matrix[4*axis+component];
            const double a=coefficient*object.bounds->minimum[component];
            const double b=coefficient*object.bounds->maximum[component];
            low+=std::min(a,b); high+=std::max(a,b);
        }
        if(!finite(low)||!finite(high))
            return std::unexpected(Error{ErrorCode::invalid_argument,"world bounds overflow"});
        result.minimum[axis]=low; result.maximum[axis]=high;
    }
    return result;
}

// Bounds belong to independent selected subtrees or an unselected obstacle.
// X/Z separation is conservative: it may reject a geometrically valid layout
// but can never publish a collision hidden by an optimistic mesh estimate.
bool separated_on_ground(const WorldBox& a,const WorldBox& b,double clearance) {
    const auto apart=[&](double start,double previous_end) {
        return start>=previous_end && start-previous_end>=clearance;
    };
    return apart(a.minimum[0],b.maximum[0]) || apart(b.minimum[0],a.maximum[0]) ||
           apart(a.minimum[2],b.maximum[2]) || apart(b.minimum[2],a.maximum[2]);
}

// A bounded deterministic placement on the caller's finite plate. This
// transaction owns its temporary boxes and transforms; it never accesses a
// file, printer, renderer or process-wide state. apply() publishes the copied
// scene only after this entire operation and normal validation succeed.
Result change(Scene& s,const PackOnGround& request,std::vector<Id>& touched,std::vector<Id>&) {
    const auto& plate=request.plate;
    if(request.members.empty() || !request.maximum_nodes || !request.maximum_comparisons ||
       s.objects.size()>request.maximum_nodes || request.members.size()>request.maximum_nodes)
        return fail(ErrorCode::limit_exceeded,"invalid selection or packing work allowance");
    if(!finite(plate.minimum_x)||!finite(plate.maximum_x)||!finite(plate.minimum_z)||!finite(plate.maximum_z)||
       !finite(plate.maximum_x-plate.minimum_x)||!finite(plate.maximum_z-plate.minimum_z)||
       plate.minimum_x>=plate.maximum_x || plate.minimum_z>=plate.maximum_z ||
       !finite(request.height)||!finite(request.clearance)||request.clearance<0)
        return fail(ErrorCode::invalid_argument,"invalid ground plate, height or clearance");
    auto remaining=request.maximum_comparisons;
    const auto charge=[&]() { if(!remaining) return false; --remaining; return true; };
    std::set<Id> unique;
    for(Id id:request.members) {
        if(!charge()) return fail(ErrorCode::limit_exceeded,"packing work budget exceeded");
        if(!id || !unique.insert(id).second) return fail(ErrorCode::invalid_argument,"selected objects must be distinct");
        if(!find(s,id)) return fail(ErrorCode::missing_object,"selected object does not exist");
    }
    for(std::size_t i=0;i<request.members.size();++i) for(std::size_t j=0;j<i;++j) {
        if(!charge()) return fail(ErrorCode::limit_exceeded,"packing work budget exceeded");
        if(is_descendant(s,request.members[i],request.members[j]) ||
           is_descendant(s,request.members[j],request.members[i]))
            return fail(ErrorCode::invalid_argument,"selected subtrees overlap");
    }
    std::vector<std::optional<WorldBox>> selected(request.members.size());
    std::vector<WorldBox> occupied;
    occupied.reserve(s.objects.size());
    for(const auto& object:s.objects) {
        if(!charge()) return fail(ErrorCode::limit_exceeded,"packing work budget exceeded");
        if(object.geometry.empty()) continue;
        auto matrix=world(s,object.id); if(!matrix) return std::unexpected(matrix.error());
        auto bounds=world_box(object,*matrix); if(!bounds) return std::unexpected(bounds.error());
        std::optional<std::size_t> owner;
        for(std::size_t i=0;i<request.members.size();++i) {
            if(!charge()) return fail(ErrorCode::limit_exceeded,"packing work budget exceeded");
            if(is_descendant(s,object.id,request.members[i])) { owner=i; break; }
        }
        if(!owner) { occupied.push_back(*bounds); continue; }
        auto& aggregate=selected[*owner];
        if(!aggregate) aggregate=*bounds;
        else for(int axis=0;axis<3;++axis) {
            aggregate->minimum[axis]=std::min(aggregate->minimum[axis],bounds->minimum[axis]);
            aggregate->maximum[axis]=std::max(aggregate->maximum[axis],bounds->maximum[axis]);
        }
    }
    // The original obstacles stay fixed. Proposed boxes are appended below;
    // they must not be mistaken for verified final geometry.
    const std::size_t obstacle_count=occupied.size();
    std::vector<Transform> replacements;
    replacements.reserve(request.members.size());
    for(std::size_t i=0;i<request.members.size();++i) {
        if(!selected[i]) return fail(ErrorCode::missing_bounds,"selected subtree contains no geometry");
        const auto& source=*selected[i];
        const double width=source.maximum[0]-source.minimum[0], depth=source.maximum[2]-source.minimum[2];
        if(!finite(width)||!finite(depth)) return fail(ErrorCode::invalid_argument,"object dimensions overflow");
        std::vector<double> xs{plate.minimum_x}, zs{plate.minimum_z};
        xs.reserve(occupied.size()+1); zs.reserve(occupied.size()+1);
        for(const auto& other:occupied) {
            if(!charge()) return fail(ErrorCode::limit_exceeded,"packing work budget exceeded");
            const double x=other.maximum[0]+request.clearance, z=other.maximum[2]+request.clearance;
            if(finite(x) && x>=plate.minimum_x && x<=plate.maximum_x) xs.push_back(x);
            if(finite(z) && z>=plate.minimum_z && z<=plate.maximum_z) zs.push_back(z);
        }
        std::sort(xs.begin(),xs.end()); xs.erase(std::unique(xs.begin(),xs.end()),xs.end());
        std::sort(zs.begin(),zs.end()); zs.erase(std::unique(zs.begin(),zs.end()),zs.end());
        std::optional<WorldBox> placed;
        for(double z:zs) {
            if(placed) break;
            for(double x:xs) {
                if(!charge()) return fail(ErrorCode::limit_exceeded,"packing work budget exceeded");
                const double right=x+width, bottom=z+depth;
                if(!finite(right)||!finite(bottom)||right>plate.maximum_x||bottom>plate.maximum_z) continue;
                WorldBox candidate=source;
                candidate.minimum[0]=x; candidate.maximum[0]=right;
                candidate.minimum[2]=z; candidate.maximum[2]=bottom;
                bool available=true;
                for(const auto& other:occupied) {
                    if(!charge()) return fail(ErrorCode::limit_exceeded,"packing work budget exceeded");
                    if(!separated_on_ground(candidate,other,request.clearance)) { available=false; break; }
                }
                if(available) { placed=candidate; break; }
            }
        }
        if(!placed) return fail(ErrorCode::invalid_argument,"no safe placement found on the plate");
        auto current=world(s,request.members[i]); if(!current) return std::unexpected(current.error());
        current->matrix[3]+=placed->minimum[0]-source.minimum[0];
        current->matrix[7]+=request.height-source.minimum[1];
        current->matrix[11]+=placed->minimum[2]-source.minimum[2];
        const auto* node=find(s,request.members[i]);
        auto parent=world(s,node->parent); if(!parent) return std::unexpected(parent.error());
        auto inv=inverse(*parent); if(!inv) return std::unexpected(inv.error());
        auto local=multiply(*inv,*current);
        if(!valid(local)) return fail(ErrorCode::invalid_argument,"packed transform overflow");
        replacements.push_back(local);
        occupied.push_back(*placed);
    }
    for(std::size_t i=0;i<request.members.size();++i) {
        find(s,request.members[i])->local=replacements[i];
        touched.push_back(request.members[i]);
    }

    // Converting a distant world position to a local translation can lose
    // significant digits. Recompute the actual detached scene before commit:
    // a plausible proposal is never sufficient evidence of a safe placement.
    std::vector<std::optional<WorldBox>> actual(request.members.size());
    for(const auto& object:s.objects) {
        if(!charge()) return fail(ErrorCode::limit_exceeded,"packing verification budget exceeded");
        if(object.geometry.empty()) continue;
        std::optional<std::size_t> owner;
        for(std::size_t i=0;i<request.members.size();++i) {
            if(!charge()) return fail(ErrorCode::limit_exceeded,"packing verification budget exceeded");
            if(is_descendant(s,object.id,request.members[i])) { owner=i; break; }
        }
        if(!owner) continue;
        auto matrix=world(s,object.id); if(!matrix) return std::unexpected(matrix.error());
        auto bounds=world_box(object,*matrix); if(!bounds) return std::unexpected(bounds.error());
        auto& aggregate=actual[*owner];
        if(!aggregate) aggregate=*bounds;
        else for(int axis=0;axis<3;++axis) {
            aggregate->minimum[axis]=std::min(aggregate->minimum[axis],bounds->minimum[axis]);
            aggregate->maximum[axis]=std::max(aggregate->maximum[axis],bounds->maximum[axis]);
        }
    }
    occupied.resize(obstacle_count);
    for(const auto& item:actual) {
        if(!item) return fail(ErrorCode::missing_bounds,"packed subtree contains no geometry");
        const auto& box=*item;
        const double height_error=std::abs(box.minimum[1]-request.height);
        const double height_scale=std::max({1.0,std::abs(box.minimum[1]),std::abs(request.height)});
        if(box.minimum[0]<plate.minimum_x || box.maximum[0]>plate.maximum_x ||
           box.minimum[2]<plate.minimum_z || box.maximum[2]>plate.maximum_z ||
           !finite(height_error) || height_error>64*std::numeric_limits<double>::epsilon()*height_scale)
            return fail(ErrorCode::invalid_argument,"packed bounds cannot be represented safely");
        for(const auto& other:occupied) {
            if(!charge()) return fail(ErrorCode::limit_exceeded,"packing verification budget exceeded");
            if(!separated_on_ground(box,other,request.clearance))
                return fail(ErrorCode::invalid_argument,"packed bounds overlap after rounding");
        }
        occupied.push_back(box);
    }
    return {};
}
Result change(Scene& s,const SetPaintTargets& x,std::vector<Id>& touched,std::vector<Id>&) {
    for(const auto& t:s.paint_targets) touched.push_back(t.object);
    s.paint_targets=x.targets; for(const auto& t:x.targets) touched.push_back(t.object); return {};
}
}
std::expected<Transform,Error> world_transform(const Scene& scene,Id id) {
    if(auto valid_input=validate(scene); !valid_input) return std::unexpected(valid_input.error());
    if(!id) return std::unexpected(Error{ErrorCode::missing_object,"zero is not an object ID"});
    return world(scene,id);
}
std::expected<Change,Error> apply(const Scene& input,const Command& command) {
    // Check the caller's scene-size authority before the existing hierarchy
    // validator allocates or traverses the scene for a packing request.
    if(const auto* pack=std::get_if<PackOnGround>(&command);
       pack && (!pack->maximum_nodes || input.objects.size()>pack->maximum_nodes))
        return std::unexpected(Error{ErrorCode::limit_exceeded,"packing scene-size budget exceeded"});
    if(auto valid_input=validate(input); !valid_input) return std::unexpected(valid_input.error());
    if(input.revision==std::numeric_limits<std::uint64_t>::max()) return std::unexpected(Error{ErrorCode::limit_exceeded,"revision exhausted"});
    Change out{input,{},{}};
    auto result=std::visit([&](const auto& c){ return change(out.scene,c,out.touched,out.removed); },command);
    if(!result) return std::unexpected(result.error());
    if(auto valid_output=validate(out.scene); !valid_output) return std::unexpected(valid_output.error());
    ++out.scene.revision;
    std::sort(out.touched.begin(),out.touched.end()); out.touched.erase(std::unique(out.touched.begin(),out.touched.end()),out.touched.end());
    return out;
}
}
