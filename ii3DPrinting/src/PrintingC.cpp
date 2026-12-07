#include "PrintingC.h"
#include "Printing.h"
#include <algorithm>
#include <cstring>
#include <exception>
namespace {
ii::printing3d::Vec3 vec(ii3dprinting_vec3 v) {return {v.x,v.y,v.z};}
ii3dprinting_vec3 cvec(ii::printing3d::Vec3 v) {return {v.x,v.y,v.z};}
int fail(int* code,char* out,size_t cap,int value,const char* why) {if(code)*code=value;if(out&&cap){auto n=std::min(cap-1,std::strlen(why));std::memcpy(out,why,n);out[n]=0;}return 0;}
}
extern "C" int ii3dprinting_prepare_with_work_limit(const ii3dprinting_request* in,size_t max_shell_tests,ii3dprinting_vec3* out,size_t count,ii3dprinting_vec3 bounds[2],int* code,char* err,size_t cap) {
    if(code) *code=0;
    if(err&&cap) err[0]=0;
    if(!in||!out||!bounds||(in->vertex_count&&!in->vertices)||(in->triangle_count&&!in->triangles)) return fail(code,err,cap,1,"null input or output");
    if(count<in->vertex_count) return fail(code,err,cap,1,"output buffer is too small");
    if(in->unit<0||in->unit>3) return fail(code,err,cap,1,"unknown input unit");
    if(in->vertex_count>in->max_vertices||in->triangle_count>in->max_triangles) return fail(code,err,cap,2,"mesh exceeds input limits");
    try {
        using namespace ii::printing3d;
        Request request; request.unit=static_cast<Unit>(in->unit);request.device=vec(in->device);request.placement_mm=vec(in->placement_mm);request.max_vertices=in->max_vertices;request.max_triangles=in->max_triangles;request.max_shell_tests=max_shell_tests;
        for(size_t i=0;i<in->vertex_count;++i) request.mesh.vertices.push_back(vec(in->vertices[i]));
        for(size_t i=0;i<in->triangle_count;++i) {auto t=in->triangles[i];request.mesh.triangles.push_back({t.a,t.b,t.c});}
        auto result=ii::printing3d::prepare(request);
        if(!result) return fail(code,err,cap,1+static_cast<int>(result.error().code),result.error().message.c_str());
        for(size_t i=0;i<result->mesh_mm.vertices.size();++i)out[i]=cvec(result->mesh_mm.vertices[i]);
        bounds[0]=cvec(result->minimum_mm);bounds[1]=cvec(result->maximum_mm);return 1;
    } catch(const std::exception& e) {return fail(code,err,cap,1,e.what());} catch(...) {return fail(code,err,cap,1,"unknown printing failure");}
}

extern "C" int ii3dprinting_prepare(const ii3dprinting_request* in,ii3dprinting_vec3* out,size_t count,ii3dprinting_vec3 bounds[2],int* code,char* err,size_t cap) {
    return ii3dprinting_prepare_with_work_limit(in,ii::printing3d::Request{}.max_shell_tests,out,count,bounds,code,err,cap);
}

extern "C" int ii3dprinting_validate_delivery(const ii3dprinting_delivery* in,ii3dprinting_delivery_summary* out,int* code,char* err,size_t cap) {
    if(code) *code=0;
    if(err&&cap) err[0]=0;
    if(!in||!out||!in->destination||!in->main_file||(in->file_count&&!in->files)) return fail(code,err,cap,1,"null delivery input or output");
    if(in->file_count>in->max_files) return fail(code,err,cap,2,"delivery file count exceeds limit");
    try {
        using namespace ii::printing3d;
        std::vector<DeliveryFile> files;files.reserve(in->file_count);
        for(size_t i=0;i<in->file_count;++i) {
            const auto& f=in->files[i];
            if(!f.relative_path||!f.content_type||(f.size&&!f.bytes)) return fail(code,err,cap,1,"null delivery file field");
            files.push_back({f.relative_path,f.content_type,std::span<const std::uint8_t>(f.bytes,f.size)});
        }
        Delivery request{in->destination,in->main_file,static_cast<Unit>(in->unit),static_cast<UpAxis>(in->up_axis),files,in->max_files,in->max_bytes};
        auto result=ii::printing3d::validate_delivery(request);
        if(!result) return fail(code,err,cap,1+static_cast<int>(result.error().code),result.error().message.c_str());
        *out={result->file_count,result->byte_count};return 1;
    } catch(const std::exception& e) {return fail(code,err,cap,1,e.what());} catch(...) {return fail(code,err,cap,1,"unknown delivery failure");}
}
