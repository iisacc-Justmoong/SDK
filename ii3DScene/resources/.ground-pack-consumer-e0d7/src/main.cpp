#include <ii3DScene>
#include <iostream>

// This detached consumer uses only installed public headers and a scene it
// owns. It never creates a window, reads a device or mutates shared state.
int main() {
    using namespace ii::scene;
    Scene source;
    Object first; first.id=1; first.geometry="mesh"; first.bounds=Bounds{{0,0,0},{1,1,1}};
    first.local.matrix[7]=2; source.objects.push_back(first);
    const auto result=apply(source,PackOnGround{{1},{0,4,0,4},0,0,8,1000});
    if (!result || result->scene.revision!=1 || source.revision!=0 ||
        result->scene.objects.front().local.matrix[7]!=0) return 1;
    std::cout << "GROUND_PACK_INSTALLED_CPP_OK\n";
}
