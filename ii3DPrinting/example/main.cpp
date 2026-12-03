#include <ii3DPrinting>
int main() { ii::printing3d::Request request; request.device={100,100,100}; request.mesh={{{0,0,0},{1,0,0},{0,1,0},{0,0,1}},{{0,2,1},{0,1,3},{0,3,2},{1,2,3}}}; return ii::printing3d::prepare(request) ? 0 : 1; }
