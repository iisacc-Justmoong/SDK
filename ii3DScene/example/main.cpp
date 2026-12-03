#include <ii3DScene>
int main() { ii::scene::Scene scene; ii::scene::Object object; object.id=1; return ii::scene::apply(scene,ii::scene::Insert{object}) ? 0 : 1; }
