#include <ii3DRender>
#include <iostream>
#include <cmath>
#include <limits>
using namespace ii::render3d;
#define CHECK(expr) do { if(!(expr)) { std::cerr<<__LINE__<<": " #expr "\n"; return 1; } } while(false)
int main() {
    Snapshot s; s.camera.position={0,0,3}; s.camera.target={0,0,0};
    s.ambient=1; s.background={0,0,1,1};
    s.materials.push_back({{1,0,0,1}});
    s.triangles.push_back({{-2,-2,0},{2,-2,0},{0,2,0},0});
    Options o; o.width=5; o.height=5; o.samples=1; o.max_work=10000;
    auto image=render(s,o); CHECK(image); CHECK(image->rgba.size()==100);
    auto pixel=[&](int x,int y,int c){return image->rgba[(y*5+x)*4+c];};
    CHECK(pixel(2,2,0)==255 && pixel(2,2,1)==0 && pixel(2,2,2)==0 && pixel(2,2,3)==255);
    CHECK(pixel(0,0,2)==255);
    s.materials.push_back({{0,1,0,1}}); s.triangles.push_back({{-2,-2,1},{2,-2,1},{0,2,1},1});
    image=render(s,o); CHECK(image); CHECK(pixel(2,2,1)==255 && pixel(2,2,0)==0);
    s.ambient=0; s.lights.push_back({{0,0,1},0.5});
    image=render(s,o); CHECK(image); CHECK(pixel(2,2,1)==128);
    s.camera.near_plane=2.5; image=render(s,o); CHECK(image); CHECK(pixel(2,2,0)==128);
    o.samples=4; image=render(s,o); CHECK(image);
    o.max_work=1; CHECK(!render(s,o)); o.max_work=10000; o.width=0; CHECK(!render(s,o));
    o.width=5; o.samples=2; CHECK(!render(s,o)); o.samples=1;
    s.camera.up={0,0,1}; CHECK(!render(s,o)); s.camera.up={0,1,0};
    s.triangles[0].material=20; CHECK(!render(s,o)); s.triangles[0].material=0;
    s.triangles[0].a.x=std::numeric_limits<double>::quiet_NaN(); CHECK(!render(s,o));
    Snapshot tiny; tiny.ambient=1; tiny.materials.push_back({{1,0,0,1}});
    tiny.triangles.push_back({{-1e-8,-1e-8,0},{1e-8,-1e-8,0},{0,1e-8,0},0});
    Options one{1,1,1,100}; auto small=render(tiny,one); CHECK(small && small->rgba[0]==255);
    tiny.triangles[0]={{-2,-2,0},{2,-2,0},{0,2,0},0};
    tiny.ambient=0; tiny.lights.push_back({{std::sqrt(.96),0,.2},2});
    small=render(tiny,one); CHECK(small && small->rgba[0]==102);
    one.max_work=1; auto limited=render(tiny,one); CHECK(!limited && limited.error().code==ErrorCode::limit_exceeded);
    one.max_work=100; CHECK(render(tiny,one));
    std::cout << "render contracts passed\n";
}
