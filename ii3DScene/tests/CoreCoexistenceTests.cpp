#include <iiSDKCore/Scene/Scene.h>
#include <ii3DScene>

#include <type_traits>

// The stateful Core scene and detached 3D graph must be usable together;
// successful compilation proves the common public headers do not collide.
static_assert(!std::is_same_v<ii::scene::Scene, ii::scene3d::Scene>);

int main() {
    ii::scene3d::Scene scene;
    ii::scene3d::Object object;
    object.id=1;
    const auto result=ii::scene3d::apply(scene,ii::scene3d::Insert{object});
    return result && result->scene.objects.size()==1 && scene.objects.empty() ? 0 : 1;
}
