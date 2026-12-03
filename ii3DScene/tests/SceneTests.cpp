#include <ii3DScene>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
using namespace ii::scene;
#define CHECK(expr) do { if (!(expr)) { std::cerr << __LINE__ << ": " #expr "\n"; return 1; } } while (false)
static Transform translate(double x,double y,double z) { Transform t; t.matrix[3]=x; t.matrix[7]=y; t.matrix[11]=z; return t; }
static const Object& object(const Scene& s, Id id) { for (const auto& x:s.objects) if(x.id==id) return x; std::abort(); }
int main() {
    Scene s;
    Object a; a.id=1; a.geometry="mesh-a"; a.bounds=Bounds{{-1,-2,-1},{1,2,1}}; a.local=translate(2,5,0);
    auto r=apply(s, Insert{a}); CHECK(r); s=r->scene; CHECK(s.revision==1); CHECK(s.objects.size()==1);
    CHECK(!apply(s,Insert{a})); CHECK(s.objects.size()==1);
    Object b; b.id=2; b.geometry="mesh-b"; b.bounds=Bounds{{0,0,0},{1,1,1}}; b.local=translate(-1,3,0);
    r=apply(s,Insert{b}); CHECK(r); s=r->scene;
    r=apply(s,Group{3,{1,2}}); CHECK(r); s=r->scene;
    CHECK(object(s,1).parent==3 && object(s,2).parent==3 && object(s,3).kind==Kind::group);
    CHECK(object(s,1).geometry=="mesh-a" && object(s,2).geometry=="mesh-b");
    r=apply(s,SetTransform{3,translate(0,10,0)}); CHECK(r); s=r->scene;
    r=apply(s,Ground{3,0}); CHECK(r); s=r->scene;
    // Both children had minimum Y=13 in world coordinates before grounding.
    CHECK(std::abs(object(s,3).local.matrix[7]+3)<1e-10);
    auto world=world_transform(s,1); CHECK(world && std::abs(world->matrix[7]-2)<1e-10);
    r=apply(s,Ungroup{3}); CHECK(r); s=r->scene;
    CHECK(s.objects.size()==2 && object(s,1).parent==0 && object(s,2).parent==0);
    CHECK(std::abs(object(s,1).local.matrix[7]-2)<1e-10);
    CHECK(std::abs(object(s,2).local.matrix[7])<1e-10);
    r=apply(s,SetPaintTargets{{SurfaceTarget{1,"mesh-a","face-7",2,1}}}); CHECK(r); s=r->scene;
    CHECK(s.paint_targets.size()==1);
    CHECK(!apply(s,SetPaintTargets{{SurfaceTarget{1,"wrong","face-7",0,0}}}));
    r=apply(s,SetGeometry{1,"mesh-c",Bounds{{0,0,0},{2,2,2}}}); CHECK(r); s=r->scene;
    CHECK(s.paint_targets.empty());
    r=apply(s,Reparent{2,1}); CHECK(r); CHECK(r->touched==std::vector<Id>({1,2})); s=r->scene;
    CHECK(object(s,2).parent==1 && std::abs(object(s,2).local.matrix[7]+2)<1e-10);
    CHECK(!apply(s,Reparent{1,2}));
    r=apply(s,Erase{1}); CHECK(r); CHECK(r->scene.objects.empty()); CHECK(r->removed.size()==2);
    Scene malformed=s; malformed.objects.push_back(malformed.objects.front()); CHECK(!apply(malformed,Erase{1}));
    Scene missing; Object c; c.id=4; c.geometry="mesh"; CHECK(apply(missing,Insert{c}));
    auto q=apply(missing,Insert{c}); CHECK(q); CHECK(!apply(q->scene,Ground{4,0}));
    Object d; d.id=5; d.local.matrix[0]=std::numeric_limits<double>::quiet_NaN(); CHECK(!apply(missing,Insert{d}));
    Scene singular; Object p; p.id=10; p.local.matrix[0]=0;
    auto add=apply(singular,Insert{p}); CHECK(add); singular=add->scene;
    Object child; child.id=11; add=apply(singular,Insert{child}); CHECK(add); singular=add->scene;
    auto rejected=apply(singular,Reparent{11,10}); CHECK(!rejected && rejected.error().code==ErrorCode::singular_transform);
    CHECK(object(singular,11).parent==0);
    CHECK(!apply(singular,Group{12,{10,10}}));
    CHECK(!world_transform(singular,99));
    std::cout << "scene contracts passed\n";
}
