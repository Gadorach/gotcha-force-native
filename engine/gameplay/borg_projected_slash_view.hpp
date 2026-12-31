#pragma once
#include "engine/gameplay/animated_model_scene.hpp"
#include "engine/gameplay/borg_projected_slash.hpp"

namespace gf {
// One binding per effect bank and record pair. The caller owns the shared
// model queue and viewport. Every submission replaces the complete transform
// and (on the fade record) alpha, including the first visit after reuse.
class BorgProjectedSlashView {
public:
    static constexpr u8 queue_mask=36; // 9A6A8
    bool load(const HsdRecordAnimationBank& bank,const BorgSlashSpec& spec,RenderEngine& render,
              u32 first_texture,u32 texture_limit,std::string* error,u32* next_texture=nullptr){
        ready_=false;
        if(spec.record==spec.fade_record||!first_texture||first_texture>texture_limit)return false;
        records_={spec.record,spec.fade_record};
        for(unsigned stage=0;stage<2;++stage)for(unsigned palette=0;palette<2;++palette){
            auto& scene=scenes_[stage][palette];
            if(!scene.load_compact_textures(bank,records_[stage],2,0,0,error)||
               !scene.supports_material_window(1)||!scene.request_selectors(0,f32(palette),error))return false;
            const auto count=scene.asset()->textures.size();
            if(count>texture_limit-first_texture||scene.upload_textures_shared(render,first_texture)!=count)return false;
            first_texture+=u32(count);
            scene.set_untextured_billboards(true);
            scene.set_enabled(true);
        }
        if(next_texture)*next_texture=first_texture;
        ready_=true;return true;
    }
    AnimatedModelScene* prepare(const BorgProjectedSlash& child,u8 viewer_team,std::string* error){
        const unsigned stage=child.fading();
        if(!ready_||!child.visible()||records_[stage]!=child.record())return nullptr;
        auto& scene=scenes_[stage][child.viewer_material(viewer_team)];
        if(!scene.set_root_world(child.frame(),error)||
           (stage&&!scene.replace_after_material_callbacks_alpha(child.alpha(),error)))return nullptr;
        return &scene;
    }
private:
    std::array<std::array<AnimatedModelScene,2>,2> scenes_;
    std::array<u8,2> records_{};
    bool ready_=false;
};
}
