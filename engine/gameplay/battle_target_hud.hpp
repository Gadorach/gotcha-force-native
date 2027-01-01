#pragma once
#include "engine/gameplay/battle_protection.hpp"
#include "engine/gameplay/battle_incoming_hud.hpp"
#include "engine/gameplay/battle_target_anchor.hpp"
#include "engine/gameplay/hsd_record_animation.hpp"
#include "engine/gameplay/menu_scene.hpp"
#include "engine/graphics/source_angles.hpp"
#include "engine/graphics/text.hpp"

namespace gf {
struct BattleTargetMark {
    u8 seat=255;
    u32 generation=0;
    std::array<f32,3> point{};
    bool in_range=false,melee=false,protected_target=false;
    f32 health=0;
    u32 pulse_start=0;
};

// 80080F88 uses slot 0 (gear) for either range bit, slot 1 (broken
// circle) outside lock range. Only a playable close B adds slot 2.
inline void battle_target_mark_state(BattleTargetMark& mark,const std::array<f32,3>& owner,
                                     const std::array<f32,2>& ranges,f32 scale,f32 timer720,u16 status272,
                                     bool primary_melee,const BattlePreparedTarget* prepared=nullptr){
    // 6AE60 computes the range bits before actor travel. 80F88 projects
    // the current shape later, without recomputing those bits.
    const f32 distance=prepared?prepared->distance():borg_melee_distance(owner,mark.point);
    const bool close=ranges[1]>0&&battle_target_close(distance,ranges[1],prepared?prepared->scale:scale);
    mark.in_range=close||distance<=ranges[0];
    mark.melee=close&&primary_melee;
    mark.protected_target=battle_ordinary_protected(timer720,status272);
}

class BattleTargetHud {
public:
    bool load(ByteView bytes,bool split,RenderEngine& render,std::string* error,ByteView badges={},ByteView arrows={},
              ByteView incoming={}){
        incoming_.reset();
        const auto fail=[&](const char* why){if(error)*error=std::string("battle HUD: ")+why;return false;};
        if(!bytes.contains(0,24)||bytes.size>24+(1u<<20)||bytes.be32(0)!=0x47465448||
           bytes.be16(4)!=1||bytes.be16(6)!=unsigned(split))return fail("wrong target profile or layout");
        split_=split;spin_=bytes.be16(16);pulse_=bytes.be16(18);offset_=bytes.bef32(20);
        if(!spin_||spin_>8192||!pulse_||pulse_>8192||!(offset_>=0&&offset_<=160))return fail("motion or offset");
        HsdRecordAnimationBank bank;
        if(!bank.load({bytes.data+24,bytes.size-24},error,true))return false;
        if(incoming.size){
            if(split)return fail("incoming indicators require the single-view cockpit");
            auto hud=std::make_unique<BattleIncomingHud>();
            if(!hud->load(incoming,bank,error))return false;
            incoming_=std::move(hud);
        }
        has_arrows_=false;
        if(arrows.size&&(arrows.size!=10||arrows.be32(0)!=0x47465441||arrows.be16(4)!=1))
            return fail("invalid team target profile");
        const auto record_at=[&](unsigned i){return i<4?bytes.be16(8+2*i):arrows.be16(6+2*(i-4));};
        for(unsigned i=0;i<(arrows.size?6u:4u);++i){
            const u16 record=record_at(i);
            for(unsigned j=0;j<i;++j)if(record==record_at(j))return fail("duplicate record");
            HsdRecordAnimationBinding binding;
            HsdRecordAnimationTables tables;
            const bool bar=i==3;
            if(!bank.animation_tables(record,&tables)||tables.joint||tables.shape||tables.material_clips!=unsigned(!bar)||
               !bank.select_compact_textures(record,bar?0:2,0,0,&binding,error))return fail("record channels");
            const auto& source=*binding.scene();
            if(source.joints.size()!=1||source.meshes.size()!=1||source.textures.size()!=unsigned(!bar)||
               source.joints.front().parent!=kHsdNoJoint||(source.joints.front().flags&0xe00))
                return fail("expected one rigid screen mesh");
            const auto& mesh=source.meshes.front();
            if(mesh.hidden||!mesh.colour_write||mesh.indices.empty()||mesh.indices.size()>1536||
               mesh.indices.size()%3||mesh.render_mode!=(bar?0x2001u:0x60002011u)||
               (!bar&&(!mesh.identity_texture_srt||!mesh.texture_colour_lerp||!mesh.blend||
                        mesh.blend_src!=5||mesh.blend_dst!=6||mesh.texture!=0)))return fail("screen material");
            for(const auto& vertex:mesh.vertices)
                if(!(std::abs(vertex.position[0])<=256&&std::abs(vertex.position[1])<=256&&
                     std::abs(vertex.position[2])<.001f))return fail("flat screen geometry required");
            for(const auto& obj:*binding.objects()){
                if(obj.kind!=hsd_record_detail::Object::Texture)return fail("texture colours only");
                for(const auto& track:obj.tracks)
                    if(!((track.channel>=12&&track.channel<=14)||(track.channel>=16&&track.channel<=18)))
                        return fail("unsupported screen texture track");
            }
            for(unsigned k=0;k<2;++k){
                auto scene=source;
                // These specific unlit roots have no light inputs. The general
                // scene loader still rejects an unsupported scene lighting rig.
                scene.lighting={};
                auto& material=scene.meshes.front();
                if(bar){
                    material.material_colour[0]=k?255:0;
                    material.material_colour[1]=k?0:255;
                    material.material_colour[2]=0;
                }else{
                    HsdRecordAnimationPlayer player;
                    if(!player.bind(binding,error)||!player.request_selectors(0,f32(k),error))return false;
                    const auto& pose=player.pose()->materials.front();
                    if(!pose.has_texture_colours||pose.uv_scale[0]!=1||pose.uv_scale[1]!=1||
                       pose.uv_offset[0]!=0||pose.uv_offset[1]!=0)return fail("expected colour selectors");
                    material.texture_low_colour=pose.texture_low_colour;
                    material.texture_high_colour=pose.texture_high_colour;
                    material.texture_weight=pose.texture_weight;
                }
                auto& model=models_[i][k];
                if(!model.load_scene(std::move(scene),error))return false;
                if(!bar&&model.upload_textures_shared(render,31000)!=1)return fail("texture upload");
            }
        }
        has_arrows_=arrows.size!=0;
        has_badges_=false;
        if(!badges.size)return true;
        if(!badges.contains(0,32)||badges.size>65536||badges.be32(0)!=0x47464e42||badges.be16(4)!=1)
            return fail("invalid name profile");
        for(unsigned i=12;i<=24;i+=4)
            if(!(badges.bef32(i)>=0&&badges.bef32(i)<=160))return fail("name offset");
        name_x_=badges.bef32(split?12:20);name_y_=badges.bef32(split?16:24);name_scale_=badges.bef32(28);
        if(!(name_scale_>0&&name_scale_<=2))return fail("name scale");
        if(!bank.load({badges.data+32,badges.size-32},error,true))return false;
        for(unsigned i=0;i<names_.size();++i){
            const u16 record=badges.be16(6+2*i);
            for(unsigned j=0;j<i;++j)if(record==badges.be16(6+2*j))return fail("duplicate name record");
            HsdRecordAnimationTables tables;
            HsdRecordAnimationBinding binding;
            if(!bank.animation_tables(record,&tables)||tables.joint||tables.material||tables.shape||
               !bank.select_compact_textures(record,0,0,0,&binding,error))return fail("name channels");
            auto scene=*binding.scene();
            if(scene.joints.size()!=1||scene.meshes.size()!=1||scene.textures.size()!=1||
               scene.joints.front().parent!=kHsdNoJoint||(scene.joints.front().flags&0xe00)||
               scene.textures[0].width>512||scene.textures[0].height>256)return fail("name model");
            const auto& mesh=scene.meshes[0];
            if(mesh.hidden||!mesh.colour_write||mesh.indices.empty()||mesh.indices.size()>144||
               mesh.indices.size()%3||mesh.render_mode!=0x60002011u||!mesh.identity_texture_srt||
               mesh.texture_colour_lerp||!mesh.blend||mesh.blend_src!=5||mesh.blend_dst!=6||mesh.texture!=0)
                return fail("name material");
            for(const auto& vertex:mesh.vertices)
                if(!(std::abs(vertex.position[0])<=256&&std::abs(vertex.position[1])<=256&&
                     std::abs(vertex.position[2])<.001f))return fail("flat name required");
            scene.lighting={};
            if(!names_[i].load_scene(std::move(scene),error)||names_[i].upload_textures_shared(render,32000)!=1)
                return fail("name binding");
        }
        has_badges_=true;
        return true;
    }
    static f32 pixel_scale(const Camera& camera,bool split){
        return std::min(camera.viewport_width/640.f,camera.viewport_height/(split?240.f:480.f));
    }
    struct Projection {f32 x=0,y=0,unit=0;};
    bool has_arrows()const{return has_arrows_;}
    const BattleIncomingHud* incoming()const{return incoming_.get();}
    bool project(const Camera& camera,const BattleTargetMark& mark,Projection* out)const{
        f32 x=0,y=0;
        if(!out||mark.seat==255||!camera.project(mark.point.data(),&x,&y,nullptr))return false;
        const f32 unit=pixel_scale(camera,split_);
        const f32 extent=256*unit;
        if(!(x>=-extent&&x<camera.viewport_width+extent&&y>=-extent&&y<camera.viewport_height+extent))return false;
        *out={x,y,unit};
        return true;
    }
    unsigned draw_ring(RenderEngine& render,const Camera& camera,const BattleTargetMark& mark,u32 tick,
                       Projection projection)const{
        const auto [x,y,unit]=projection;
        const s16 angle=s16(u16(spin_*tick));
        const auto c=source_angle_cos(angle),s=source_angle_sin(angle);
        const unsigned key=mark.protected_target;
        unsigned draws=models_[!mark.in_range][key].draw_screen_model(render,camera,x,y,c,s,unit,unit);
        if(mark.melee){
            // 80080F5C reuses the gear transform. The spike mesh already
            // places its tips halfway between the four teeth.
            // 80080990 clears the pulse on the first negative signed angle.
            const auto age=tick-mark.pulse_start;
            const auto phase=s16((u64(age)*pulse_)%((32768u+pulse_-1)/pulse_*pulse_));
            const f32 alpha=.5f+.5f*source_angle_cos(phase);
            draws+=models_[2][key].draw_screen_model(render,camera,x,y,c,s,unit,unit,alpha);
        }
        return draws;
    }
    unsigned draw_arrows(RenderEngine& render,const Camera& camera,const BattleTargetMark& mark,u32 tick,
                         Projection projection)const{
        if(!has_arrows_)return 0;
        // 80080C1C: a teammate's target uses 65536 - the owner's spin.
        const s16 angle=s16(u16(0u-spin_*tick));
        const auto [x,y,unit]=projection;
        return models_[mark.in_range?4:5][mark.protected_target].draw_screen_model(
            render,camera,x,y,source_angle_cos(angle),source_angle_sin(angle),unit,unit);
    }
    unsigned draw_status(RenderEngine& render,const Camera& camera,const BattleTargetMark& mark,
                         Projection projection,unsigned humans,TextRenderer& text)const{
        const auto [x,y,unit]=projection;
        const f32 left=x+offset_*unit,top=y-offset_*unit;
        unsigned draws=models_[3][1].draw_screen_model(render,camera,left,top,1,0,unit,unit);
        draws+=models_[3][0].draw_screen_model(render,camera,left,top,1,0,unit*mark.health,unit);
        const unsigned name=mark.seat<humans&&mark.seat<2?mark.seat:2;
        if(has_badges_)return draws+names_[name].draw_screen_model(render,camera,x+name_x_*unit,y-name_y_*unit,
                                                                   1,0,unit*name_scale_,unit*name_scale_);
        // Older banks only supplied the cockpit.
        const auto label=name==2?"CPU":name?"P2":"P1";
        TextRenderer::Style style;style.scale=std::max(1,s32(unit+.5f));
        auto shadow=style;shadow.r=shadow.g=shadow.b=0;
        const s32 lx=s32(left),ly=s32(top-5*unit)-text.line_height(style);
        draws+=text.draw(render,label,lx+1,ly+1,shadow);
        draws+=text.draw(render,label,lx,ly,style);
        return draws;
    }
private:
    std::unique_ptr<BattleIncomingHud> incoming_;
    std::array<std::array<MenuScene,2>,6> models_;
    std::array<MenuScene,3> names_;
    bool split_=false,has_badges_=false,has_arrows_=false;
    f32 name_x_=0,name_y_=0,name_scale_=0;
    u16 spin_=0,pulse_=0;
    f32 offset_=0;
};
}
