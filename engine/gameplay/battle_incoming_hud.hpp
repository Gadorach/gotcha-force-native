#pragma once
#include "engine/assets/hsd_record_animation.hpp"
#include "engine/gameplay/menu_scene.hpp"
#include "engine/graphics/source_angles.hpp"

namespace gf {
// 80015CC8: one child per sector. A repeating request keeps it visible
// without restarting its timer. The phase survives inactive intervals.
struct BattleIncomingClock {
    struct Sector {u16 left=0,phase=0;bool visible=false;};
    std::array<Sector,4> sectors{};
    u32 tick=0,generation=0;
    void visit(u32 now,u32 owner,u8 mask,u16 hold,u16 step){
        if(!owner){*this={};return;}
        if(generation==owner&&tick==now)return;
        if(generation!=owner||tick+1!=now)sectors={};
        generation=owner;tick=now;
        for(unsigned i=0;i<sectors.size();++i){
            auto& sector=sectors[i];
            const bool requested=mask&(1u<<i);
            if(!sector.visible&&requested){sector.visible=true;sector.left=hold;}
            if(!requested&&!sector.left)sector.visible=false;
            if(sector.visible)sector.phase=u16(sector.phase+step);
            if(sector.left)--sector.left;
        }
    }
};

// Both layouts place their indicators in one full-screen cockpit.
// Convert to local viewport coordinates once, when binding the bank.
class BattleIncomingHud {
    struct Layer {
        MenuScene model;
        f32 x=0,y=0,scale=1;
        s16 rotation=0;
    };
    static constexpr unsigned layers_per_view=8;
    std::vector<Layer> layers_;
    bool projected_=false;
    u16 hold_=0,step_=0;
    f32 base_=0;
    f64 amplitude_=0;
public:
    static constexpr unsigned legacy_bytes=188;
    static constexpr unsigned bytes(bool split){return 44+20*layers_per_view*(split?2:1);}
    bool projected()const{return projected_;}
    bool load(ByteView data,bool split,const HsdRecordAnimationBank& bank,std::string* error){
        const auto fail=[&](const char* why){if(error)*error=std::string("incoming HUD: ")+why;return false;};
        const bool legacy=!split&&data.size==legacy_bytes;
        if(!data.data||(!legacy&&data.size!=bytes(split))||data.be32(0)!=0x47464957||
           data.be16(4)!=(legacy?1:2)||data.be16(6)!=unsigned(split)||data.be16(12)>=4||data.be16(14))
            return fail("profile or layout");
        hold_=data.be16(8);step_=data.be16(10);base_=data.bef32(16);
        amplitude_=std::bit_cast<f64>((u64(data.be32(20))<<32)|data.be32(24));
        if(!hold_||hold_>600||!step_||step_>16384||!(base_>0&&base_<=4)||
           !(amplitude_>=0&&amplitude_<base_))return fail("pulse domain");
        Camera cockpit;
        if(!legacy){
            // 8008CEC8 -> 8008C9D4(3,0). Use the HUD's 640x480 logical
            // canvas, independently of the fighters' world cameras.
            cockpit.fov_y_degrees=data.bef32(28);cockpit.projection_aspect=data.bef32(32);
            cockpit.near_plane=data.bef32(36);cockpit.far_plane=data.bef32(40);
            if(cockpit.projection_aspect!=4.f/3||!cockpit.basis(nullptr))return fail("cockpit lens");
        }

        // 08B90 builds independent ambient + selected groups. Use only
        // the requested chain. An unrelated point light never enters it.
        HsdInitialCockpitLightInputs inputs;
        if(!bank.read_initial_cockpit_light_inputs(&inputs,error))return false;
        const auto& group=inputs.groups[data.be16(12)];
        if(group.nodes.size()!=2||group.loaded_heads.size()!=2||group.animation_descriptors_present||
           group.head!=0||group.nodes[0].next!=1||group.nodes[1].next||
           (group.nodes[0].light.flags&3)!=0||(group.nodes[1].light.flags&3)!=1)
            return fail("static ambient and infinite lights required");
        SceneLighting rig;
        rig.declared=true;
        for(const auto& node:group.nodes)rig.lights.push_back(node.light);
        if(!menu_light_rig_supported(rig))return fail("unsupported selected light group");
        f32 front=0;
        layers_.clear();
        layers_.resize(layers_per_view*(split?2:1));
        for(unsigned i=0;i<layers_.size();++i){
            const auto at=(legacy?28:44)+20*i;
            const auto record=data.be16(at);
            const s16 yaw=std::bit_cast<s16>(data.be16(at+2)),depth=std::bit_cast<s16>(data.be16(at+6));
            auto& layer=layers_[i];
            layer.rotation=std::bit_cast<s16>(data.be16(at+4));
            layer.x=data.bef32(at+8);layer.y=data.bef32(at+12);
            const f32 z=data.bef32(at+16);
            const bool glow=i&1;
            if(!(std::abs(layer.x)<=320&&std::abs(layer.y)<=240&&z<0&&z>=-2000)||
               (yaw!=0&&yaw!=-32768)||(depth!=1&&depth!=-1)||
               (glow&&(z>=front||depth!=(yaw?-1:1))))return fail("layer transform or depth order");
            if(!glow)front=z;
            HsdRecordAnimationTables tables;
            HsdRecordAnimationBinding binding;
            if(!bank.animation_tables(record,&tables)||tables.joint||tables.material||tables.shape||
               !bank.select_compact_textures(record,0,0,0,&binding,error))return fail("static record required");
            auto scene=*binding.scene();
            if(scene.joints.size()!=1||scene.meshes.size()!=1||!scene.textures.empty()||
               scene.joints[0].parent!=kHsdNoJoint||(scene.joints[0].flags&0xe00)||
               scene.joints[0].rotation[0]!=0)return fail("rigid root required");
            auto& mesh=scene.meshes[0];
            if(mesh.hidden||!mesh.colour_write||mesh.texture!=kHsdNoTexture||mesh.indices.empty()||
               mesh.indices.size()>1536||mesh.indices.size()%3||mesh.render_mode!=(glow?0x60004006u:0x2001u)||
               mesh.blend!=glow||(glow&&(mesh.blend_src!=5||mesh.blend_dst!=6)))
                return fail("expected opaque symbol and vertex-coloured glow");
            const f32 origin[]{layer.x,layer.y,z},eye[]{0,0,0};
            const auto c=source_angle_cos(layer.rotation),s=source_angle_sin(layer.rotation);
            for(auto& v:mesh.vertices){
                if(!(std::abs(v.position[0])<=256&&std::abs(v.position[1])<=256&&std::abs(v.position[2])<.001f))
                    return fail("flat geometry required");
                if(yaw)v.position[0]=-v.position[0];
                if(!glow)continue;
                // The half turn about Y and negative Z scale cancel for
                // the front normal. Retain the exported XY components.
                if(!(std::abs(v.normal[0])<=1e-6f&&std::abs(v.normal[1])<=1e-6f&&v.normal[2]==1))
                    return fail("front normal required");
                const auto nx=yaw?-v.normal[0]:v.normal[0],ny=v.normal[1];
                const f32 normal[]{c*nx-s*ny,s*nx+c*ny,v.normal[2]};
                const f32 point[]{layer.x+c*v.position[0]-s*v.position[1],
                                  layer.y+s*v.position[0]+c*v.position[1],z};
                const auto light=light_vertex(rig,point,normal,origin,eye,mesh.material_ambient,
                                               mesh.material_specular,mesh.shininess,true,false);
                for(unsigned k=0;k<4;++k)v.colour[k]=u8((unsigned(v.colour[k])*light.diffuse[k]+127)/255);
            }
            if(glow)mesh.render_mode&=~4u; // diffuse is now in the vertex colours
            scene.lighting={};
            if(!layer.model.load_scene(std::move(scene),error))return false;
            if(!legacy){
                f32 x,y,perspective;
                if(!cockpit.project(origin,&x,&y,&perspective))return fail("layer outside cockpit depth");
                layer.scale=cockpit.size_scale(1,perspective);
                const auto centre=split?(i<layers_per_view?120.f:360.f):240.f;
                layer.x=x-320;layer.y=centre-y;
                if(!(std::abs(layer.x)<=320&&std::abs(layer.y)<=(split?120:240)&&
                     layer.scale>0&&layer.scale<=8))return fail("layer outside its viewport");
            }
        }
        projected_=!legacy;
        return true;
    }
    void visit(BattleIncomingClock& clock,u32 tick,u32 generation,u8 mask)const{
        clock.visit(tick,generation,mask,hold_,step_);
    }
    unsigned draw(RenderEngine& render,const Camera& camera,const BattleIncomingClock& clock,f32 unit,unsigned viewer)const{
        if(viewer>=layers_.size()/layers_per_view)return 0;
        unsigned count=0;
        for(unsigned i=0;i<clock.sectors.size();++i){
            const auto& sector=clock.sectors[i];
            if(!sector.visible)continue;
            const auto sine=source_angle_sin(std::bit_cast<s16>(sector.phase));
            const auto scale=unit*f32(std::fma(amplitude_,f64(sine),f64(base_)));
            // The screen pass has no depth buffer: submit the rear glow
            // before its opaque foreground symbol.
            for(unsigned j:{1u,0u}){
                const auto& layer=layers_[viewer*layers_per_view+2*i+j];
                const auto size=scale*layer.scale;
                count+=layer.model.draw_screen_model(render,camera,camera.viewport_width*.5f+layer.x*unit,
                    camera.viewport_height*.5f-layer.y*unit,source_angle_cos(layer.rotation),
                    source_angle_sin(layer.rotation),size,size);
            }
        }
        return count;
    }
};
} // namespace gf
