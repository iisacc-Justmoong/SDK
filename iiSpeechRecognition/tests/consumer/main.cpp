#include <iiSpeechRecognition>
#include <stdexcept>
int main() {
    using namespace iiSpeechRecognition;
    auto job=start({"job","backend","en",{4,1,{0,0,0,0}}});
    auto result=finish(job,{"job","backend",true,true,{{0,.5,"hello"}},{}});
    if(result.status!=Status::completed) throw std::runtime_error("installed speech API failed");
}
