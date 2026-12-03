#include <iiTimelineRender>
#include <stdexcept>
int main() {
    using namespace iiTimelineRender;
    Cache cache;
    RenderRequest request{"job","doc","revision","profile",{0,1},{},{}};
    auto work=plan(cache,request);
    cache=complete(cache,work,{{0,"derived"}});
    if(cache.entries.size()!=1 || clear(cache).discard != std::vector<std::string>{"derived"})
        throw std::runtime_error("installed timeline API failed");
}
