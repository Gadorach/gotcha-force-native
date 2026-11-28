#include <array>
#include <cstdio>
#include <cstdlib>
#include <set>
#include "engine/graphics/render_engine.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){if(!ok){std::fprintf(stderr,"owned textures: %s\n",why);std::abort();}}

class Backend final:public IRenderBackend {
public:
    bool initialize(const RenderConfig&,IWindowBackend*,std::string*)override{return true;}
    void shutdown()override{resident.clear();}
    RenderCapabilities capabilities()const override{return {4096,false,false,"owned texture probe"};}
    bool upload_texture(u32 id,const TextureDesc&)override{
        resident.insert(id);++uploads;
        return uploads!=fail_upload;
    }
    bool release_texture(u32 id)override{
        ++releases;
        return id!=fail_release&&resident.erase(id)!=0;
    }
    bool upload_vertices(const Vertex*,std::size_t)override{return true;}
    bool upload_matrix(u32,const f32*)override{return true;}
    void begin_frame(const FrameDesc&)override{}
    void end_frame()override{}
    void present()override{}
    void submit(const DrawCall& call)override{
        check(resident.contains(call.texture),"backend must never see an expired draw handle");
        ++draws;
    }
    std::set<u32> resident;
    unsigned uploads=0,releases=0,draws=0,fail_upload=0;
    u32 fail_release=0;
};

void frame(RenderEngine& render){
    render.begin_frame({});
    render.reset_arena();
    std::array<Vertex,3> vertices{};
    render.append_vertices(vertices.data(),vertices.size());
}

void test(){
    Backend backend,other_backend;
    RenderEngine render(backend),other(other_backend);
    const u8 rgb[4]{255,255,255,255};
    const TextureDesc pixel{1,1,rgb};
    const std::array images{pixel,pixel};
    RenderOwnedTextureLease old,peer,foreign;
    check(render.initialize({},nullptr,nullptr)&&other.initialize({},nullptr,nullptr),"renderer startup");
    check(render.upload_texture_shared(9,pixel)&&render.upload_owned_textures(images,old)&&
          render.upload_owned_textures(images,peer)&&other.upload_owned_textures(images,foreign),"publish complete sets");
    check(!render.initialize({},nullptr,nullptr),"live owned handles forbid reinitialization");
    const auto a=render.owned_texture_handle(old,0),b=render.owned_texture_handle(old,1);
    const auto survivor=render.owned_texture_handle(peer,0);
    check(a&&b==a+1&&survivor!=a&&other.owned_texture_handle(foreign,0)==a&&
          !render.owned_texture_handle(foreign,0)&&!other.release_owned_textures(old),
          "same pixels and numeric handles do not share an owner");
    check(!render.upload_texture(a,pixel)&&!render.upload_texture_shared(a,pixel)&&!render.release_texture(a)&&!backend.releases,
          "legacy texture operations may not write or retire the owned namespace");
    render.clear_shared_texture_upload_error();
    frame(render);
    render.state().texture=a;
    check(render.draw(Primitive::Triangles,0,3)&&!render.release_owned_textures(old)&&!backend.releases&&
          render.end_frame()&&backend.draws==1,"only a closed frame permits release");
    RenderOwnedTextureRelease release;
    backend.fail_release=b;
    check(!render.release_owned_textures(old,&release)&&!release.count()&&!render.owned_texture_handle(old,0)&&
          !render.owned_texture_handle(old,1)&&!backend.resident.contains(a)&&backend.resident.contains(b),
          "partial release unpublishes the entire group and issues no receipt");
    frame(render);
    render.state().texture=b;
    check(!render.draw(Primitive::Triangles,0,3),"a backend-resident but retired handle is not drawable");
    render.state().texture=survivor;
    check(render.draw(Primitive::Triangles,0,3)&&render.end_frame()&&backend.draws==2,"survivor still draws");
    backend.fail_release=0;
    check(render.release_owned_textures(old,&release)&&release.count()==2&&render.owns_texture_release(release)&&
          !other.owns_texture_release(release)&&!render.release_owned_textures(old)&&backend.resident.contains(9),
          "retry returns only the remaining texture and seals the renderer receipt");

    backend.fail_upload=backend.uploads+2;
    check(!render.upload_owned_textures(images,old)&&!render.owned_texture_handle(old,0)&&
          backend.resident.size()==3,"partial upload is rolled back without publishing a set");
    backend.fail_upload=0;
    check(render.upload_owned_textures(images,old)&&render.owned_texture_handle(old,0)>survivor&&
          render.owned_texture_handle(old,0)!=a,"retired handles are never recycled");
    u32 abandoned_handle=0;
    {
        RenderOwnedTextureLease abandoned;
        check(render.upload_owned_textures(std::span(images).first(1),abandoned),"abandonment control");
        abandoned_handle=render.owned_texture_handle(abandoned,0);
    }
    frame(render);
    render.state().texture=abandoned_handle;
    check(backend.resident.contains(abandoned_handle)&&!render.draw(Primitive::Triangles,0,3)&&render.end_frame(),
          "dropping an owner is not an implicit backend release");
    render.shutdown();other.shutdown();
    check(!render.owns_texture_release(release)&&!render.owned_texture_handle(peer,0)&&backend.resident.empty(),
          "shutdown invalidates existing proofs");
    RenderOwnedTextureLease next;
    check(render.initialize({},nullptr,nullptr)&&render.upload_owned_textures(std::span(images).first(1),next)&&
          render.owned_texture_handle(next,0)>abandoned_handle,"restart does not revive old numeric handles");
    render.shutdown();
}
}

int main(){test();}
