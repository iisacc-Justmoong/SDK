#include <ii3DRender>
int main() { ii::render3d::Snapshot scene; auto image=ii::render3d::render(scene,{1,1,1,1}); return image && image->rgba.size()==4 ? 0 : 1; }
