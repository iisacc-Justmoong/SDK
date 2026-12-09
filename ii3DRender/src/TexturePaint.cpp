#include "Render.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <limits>
#include <map>
#include <new>
#include <utility>

namespace ii::render3d {
namespace {
std::unexpected<Error> fail(ErrorCode code,const char* message) {return std::unexpected(Error{code,message});}
bool valid(Color color) {
    const auto unit=[](double value){return std::isfinite(value) && value>=0 && value<=1;};
    return unit(color.r)&&unit(color.g)&&unit(color.b)&&unit(color.a);
}
struct Point {double x,y;};
// The convex intersection of a parallelogram and an axis-aligned texel has
// at most eight vertices. Fixed storage keeps each bounded visit allocation-free.
struct Polygon {std::array<Point,12> points{};std::size_t count=0;};
Polygon clip(Polygon input,int axis,double edge,bool greater) {
    Polygon output;
    if(!input.count)return output;
    const auto component=[&](Point p){return axis==0 ? p.x : p.y;};
    const auto inside=[&](Point p){return greater ? component(p)>=edge : component(p)<=edge;};
    auto previous=input.points[input.count-1];bool was_inside=inside(previous);
    for(std::size_t i=0;i<input.count;++i) {
        const auto current=input.points[i];const bool is_inside=inside(current);
        if(is_inside!=was_inside) {
            const auto a=component(previous),b=component(current);
            const double t=(edge-a)/(b-a);
            output.points[output.count++]={previous.x+t*(current.x-previous.x),previous.y+t*(current.y-previous.y)};
        }
        if(is_inside)output.points[output.count++]=current;
        previous=current;was_inside=is_inside;
    }
    return output;
}
double overlap(const Polygon& footprint,std::int64_t x,std::int64_t y) {
    auto polygon=clip(footprint,0,double(x),true);
    polygon=clip(polygon,0,double(x)+1,false);
    polygon=clip(polygon,1,double(y),true);
    polygon=clip(polygon,1,double(y)+1,false);
    double area=0;
    for(std::size_t i=0;i<polygon.count;++i) {
        // Translate to the texel origin before taking the cross product so
        // large but valid texture dimensions do not erase small areas.
        const auto a=polygon.points[i],b=polygon.points[(i+1)%polygon.count];
        area+=(a.x-double(x))*(b.y-double(y))-(a.y-double(y))*(b.x-double(x));
    }
    return std::clamp(std::abs(area)*.5,0.,1.);
}
std::uint32_t repeat(std::int64_t value,std::uint32_t size) {
    const auto modulus=static_cast<std::int64_t>(size);
    auto wrapped=value%modulus;if(wrapped<0)wrapped+=modulus;
    return static_cast<std::uint32_t>(wrapped);
}
struct Deposit {double alpha=0,r=0,g=0,b=0;};
}

std::expected<TexturePaintResult,Error> paint_textures(const TexturePaintRequest& request) try {
    const auto pixels=std::uint64_t(request.width)*request.height;
    if(!request.width || !request.height || pixels!=request.brush.size() ||
       !request.maximum_work || !request.maximum_touched_pixels ||
       pixels>request.maximum_work || request.textures.size()>request.maximum_work ||
       request.material_textures.size()>request.maximum_work || request.samples.size()>request.maximum_work)
        return fail(ErrorCode::invalid_argument,"invalid texture paint inputs or limits");
    std::uint64_t work=pixels;
    const auto charge=[&](std::uint64_t amount) {
        if(amount>request.maximum_work-work)return false;work+=amount;return true;
    };
    if(!charge(request.material_textures.size()) || !charge(request.samples.size()))
        return fail(ErrorCode::limit_exceeded,"texture paint input exceeds work limit");
    for(const auto& color:request.brush)if(!valid(color))return fail(ErrorCode::invalid_argument,"invalid brush color");
    for(const auto& texture:request.textures) {
        const auto count=std::uint64_t(texture.width)*texture.height;
        if(!texture.width || !texture.height || count!=texture.pixels.size())
            return fail(ErrorCode::invalid_argument,"invalid paint texture dimensions");
        if(!charge(count))return fail(ErrorCode::limit_exceeded,"paint textures exceed work limit");
        for(const auto& color:texture.pixels)if(!valid(color))return fail(ErrorCode::invalid_argument,"invalid paint texture color");
    }
    for(const auto target:request.material_textures)
        if(target && *target>=request.textures.size())return fail(ErrorCode::invalid_argument,"paint material texture is out of range");
    std::map<std::pair<std::size_t,std::size_t>,Deposit> deposits;
    for(const auto& sample:request.samples) {
        if(sample.x>=request.width || sample.y>=request.height || sample.material>=request.material_textures.size() ||
           !std::isfinite(sample.coverage) || sample.coverage<0 || sample.coverage>1 ||
           !std::isfinite(sample.uv.u) || !std::isfinite(sample.uv.v) ||
           !std::isfinite(sample.uv_dx.u) || !std::isfinite(sample.uv_dx.v) ||
           !std::isfinite(sample.uv_dy.u) || !std::isfinite(sample.uv_dy.v))
            return fail(ErrorCode::invalid_argument,"invalid projected paint sample");
        const auto target=request.material_textures[sample.material];
        if(!target || sample.coverage==0)continue;
        const auto& texture=request.textures[*target];
        const double cx=(sample.uv.u-std::floor(sample.uv.u))*texture.width;
        const double cy=(sample.uv.v-std::floor(sample.uv.v))*texture.height;
        const double ax=sample.uv_dx.u*texture.width,ay=sample.uv_dx.v*texture.height;
        const double bx=sample.uv_dy.u*texture.width,by=sample.uv_dy.v*texture.height;
        const double rx=(std::abs(ax)+std::abs(bx))*.5,ry=(std::abs(ay)+std::abs(by))*.5;
        // Bound before converting to integer coordinates. A huge derivative
        // cannot be visited within this request's work budget in any case.
        if(!std::isfinite(rx)||!std::isfinite(ry)||rx>double(request.maximum_work)||ry>double(request.maximum_work)||
           rx>double(std::numeric_limits<std::int64_t>::max()/4)||ry>double(std::numeric_limits<std::int64_t>::max()/4))
            return fail(ErrorCode::limit_exceeded,"projected paint footprint exceeds work limit");
        const auto left=static_cast<std::int64_t>(std::floor(cx-rx));
        const auto right=static_cast<std::int64_t>(std::ceil(cx+rx));
        const auto top=static_cast<std::int64_t>(std::floor(cy-ry));
        const auto bottom=static_cast<std::int64_t>(std::ceil(cy+ry));
        if(right<=left || bottom<=top)continue;
        const auto columns=std::uint64_t(right-left),rows=std::uint64_t(bottom-top);
        if(columns>(request.maximum_work-work)/rows || !charge(columns*rows))
            return fail(ErrorCode::limit_exceeded,"projected paint footprint exceeds work limit");
        const Polygon footprint{{{{cx-(ax+bx)*.5,cy-(ay+by)*.5},
            {cx+(ax-bx)*.5,cy+(ay-by)*.5},{cx+(ax+bx)*.5,cy+(ay+by)*.5},
            {cx+(-ax+bx)*.5,cy+(-ay+by)*.5}}},4};
        const auto brush=request.brush[std::size_t(sample.y)*request.width+sample.x];
        for(auto y=top;y<bottom;++y)for(auto x=left;x<right;++x) {
            const auto amount=overlap(footprint,x,y)*sample.coverage;
            if(amount<=0)continue;
            const auto pixel=std::size_t(repeat(y,texture.height))*texture.width+repeat(x,texture.width);
            const auto key=std::pair{std::size_t(*target),pixel};
            auto found=deposits.find(key);
            if(found==deposits.end()) {
                if(deposits.size()>=request.maximum_touched_pixels)
                    return fail(ErrorCode::limit_exceeded,"paint stroke exceeds touched-pixel limit");
                found=deposits.emplace(key,Deposit{}).first;
            }
            auto& deposit=found->second;deposit.alpha+=amount;
            deposit.r+=amount*brush.r;deposit.g+=amount*brush.g;deposit.b+=amount*brush.b;
        }
    }
    TexturePaintResult result{{request.textures.begin(),request.textures.end()},false};
    for(const auto& [key,deposit]:deposits) {
        if(!std::isfinite(deposit.alpha) || !std::isfinite(deposit.r) || !std::isfinite(deposit.g) ||
           !std::isfinite(deposit.b) || deposit.alpha<=0)
            return fail(ErrorCode::arithmetic_error,"paint accumulation overflow");
        auto& destination=result.textures[key.first].pixels[key.second];const auto before=destination;
        const double alpha=std::clamp(deposit.alpha,0.,1.);
        if(request.erase) {
            destination.a*=1-alpha;
            if(destination.a==0)destination.r=destination.g=destination.b=0;
        } else {
            const auto out=alpha+destination.a*(1-alpha);
            destination.r=(deposit.r/deposit.alpha*alpha+destination.r*destination.a*(1-alpha))/out;
            destination.g=(deposit.g/deposit.alpha*alpha+destination.g*destination.a*(1-alpha))/out;
            destination.b=(deposit.b/deposit.alpha*alpha+destination.b*destination.a*(1-alpha))/out;
            destination.a=out;
            destination.r=std::clamp(destination.r,0.,1.);
            destination.g=std::clamp(destination.g,0.,1.);
            destination.b=std::clamp(destination.b,0.,1.);
        }
        result.changed=result.changed || before.r!=destination.r || before.g!=destination.g ||
            before.b!=destination.b || before.a!=destination.a;
    }
    return result;
} catch(const std::bad_alloc&) {return fail(ErrorCode::limit_exceeded,"insufficient memory for texture paint");}
  catch(const std::exception&) {return fail(ErrorCode::limit_exceeded,"texture paint allocation exceeds its limits");}
}
