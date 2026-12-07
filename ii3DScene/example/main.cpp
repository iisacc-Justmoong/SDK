#include <ii3DScene>
int main() { ii::scene3d::Scene scene; ii::scene3d::Object object; object.id=1; return ii::scene3d::apply(scene,ii::scene3d::Insert{object}) ? 0 : 1; }
