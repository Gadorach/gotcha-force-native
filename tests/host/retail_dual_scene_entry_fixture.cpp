// Two independent original archive deliveries into two real physical actor seats.
#include "retail_contact_effect_archive.hpp"
#include "retail_scene_entry.hpp"
#include "retail_stage_grid_replay.hpp"
#include "retail_world_moving_receiver.hpp"
#include "retail_remote_area_pair.hpp"
#include "retail_remote_area_geometry.hpp"
#include "retail_remote_area_damage.hpp"
#include "retail_remote_pose_stages.hpp"
#include "retail_remote_look_carry.hpp"
#include "retail_tau_idle_pose.hpp"
#include "retail_remote_post_hit.hpp"
#include "retail_remote_area_reaction.hpp"
#include "retail_bomber_flight.hpp"
#include "retail_loaded_rig_binding.hpp"
#include "retail_world_body_exit.hpp"
#include "retail_world_match_end.hpp"
#include "retail_world_team_pair.hpp"
#include "retail_world_allied_ko.hpp"
#include "retail_live_type60.hpp"
#include "retail_live_b_stock.hpp"
#include "retail_live_wire_stock.hpp"
#include "retail_live_type33.hpp"
#include "retail_type60_flight.hpp"
#include "retail_type60_turn_contact.hpp"
#include "retail_type60_selection.hpp"
#include "retail_type60_lock_loss.hpp"
#include <algorithm>
#include <memory>
#include <string_view>

namespace {
using namespace retail_fixture;
namespace archive=retail_contact_effect_archive;
namespace contact=retail_stationary_contact;
namespace scheduler=retail_scene_entry;
constexpr u32 actors=0x81020000,actor_stride=0x1E00,scene=scheduler::scene,mode=0x8103E000;
constexpr u32 stage=0x81048000,pools=0x81063000,basis=0x81060000;
constexpr u32 shape=0x81070000,shape_stride=0x200,pad=0x803C727C;
constexpr u32 body_pass_end=0x80087CF0,present_body=0x8005A580;
constexpr u32 attack_count=0x8043B5A0-21328,attack_list=0x803C477C;
constexpr u32 bomb=0x8107B000,bomb_shape=0x8107A000,bomb_bucket=0x803C706C+10*4;
constexpr u32 factory=0x800E058C,area_factory=0x80085E00;
constexpr u32 child=0x8107B800,child_shape=0x8107A200,common_hits=0x8107D000;
constexpr u32 next_area=0x8107C000,next_shape=0x8107A400;
constexpr u32 common_view_owner=0x81064040;
constexpr std::array<u16,2> models{0x000A,0x0106},members{495,504},hp{180,220};
constexpr std::array<size_t,2> motion_sizes{368160,435104},view_sizes{241128,171236};
constexpr std::array<u16,2> remote_models{0x000A,0x0107},remote_members{495,505};
constexpr std::array<size_t,2> remote_motion_sizes{368160,410368},remote_view_sizes{241128,184796};
constexpr std::array<u16,2> melee_models{0x0807,0x0807},melee_members{626,626};
constexpr std::array<size_t,2> melee_motion_sizes{192512,192512},melee_view_sizes{60072,60072};
constexpr std::array<u16,2> emperor_models{0x0E04,0x0106},emperor_members{684,504};
constexpr std::array<size_t,2> emperor_motion_sizes{0,435104},emperor_view_sizes{174048,171236};
constexpr std::array<u16,2> hover_models{0x0900,0x0A00},hover_members{634,647};
constexpr std::array<size_t,2> hover_motion_sizes{204096,398528},hover_view_sizes{214208,214868};
constexpr std::array<u16,2> live_size_models{0x000A,0x0902},live_size_members{495,636};
constexpr std::array<size_t,2> live_size_motion_sizes{368160,222304},live_size_view_sizes{241128,182700};
constexpr std::array<u16,2> drop_models{0x0102,0x0600},drop_members{500,575};
constexpr std::array<size_t,2> drop_motion_sizes{407232,350016},drop_view_sizes{215948,180648};
constexpr std::array<u16,2> scaled_drop_models{0x0400,0x0600},scaled_drop_members{539,575};
constexpr std::array<size_t,2> scaled_drop_motion_sizes{167104,350016},scaled_drop_view_sizes{183480,180648};
constexpr std::array<u16,2> alt_drop_models{0x0D02,0x0D03},alt_drop_members{674,675};
constexpr std::array<size_t,2> alt_drop_motion_sizes{0,0},alt_drop_view_sizes{141940,130044};
struct LedgeBody {u16 model,member,hp,limit;u32 config,spec,motion,view;};
constexpr std::array<LedgeBody,8> ledge_cohort{{
    {0x000A,495,180,40,0x802D3EE0,432,368160,241128},
    {0x0004,489,200,50,0x8034C8A0,432,291808,202524},
    {0x050D,565,150,35,0x8032B7C0,432,320256,186900},
    {0x0501,554,300,70,0x8032B6A8,432,320256,186964},
    {0x0401,540,350,80,0x802F58D0,432,173120,212316},
    {0x0629,604,400,60,0x80365AC8,432,355264,197300},
    {0x0621,599,420,150,0x80344920,864,438080,193912},
    {0x0600,575,500,140,0x8030A130,432,350016,180648},
}};
struct LedgeRoute {float x,y,z,edge;bool right;unsigned visits;};
constexpr std::array<LedgeRoute,3> ledge_thresholds{{
    {997.f,50.f,4100.f,826.01327f,false,80},
    {-3404.f,50.f,-3098.f,-3304.61885f,true,80},
    {-4050.f,70.f,-381.f,-3950.0029296875f,true,150},
}};
constexpr std::array<LedgeBody,2> ledge_seventy{ledge_cohort[3],ledge_cohort[5]};
constexpr auto ledge_p076=[]{
    std::array<LedgeBody,4> bodies{};
    for(unsigned i=0;i<bodies.size();++i){
        const auto& pilot=retail_live_b_stock::rifles[i];
        bodies[i]={pilot.model,pilot.member,pilot.hp,140,0x8030A130,pilot.spec_bytes,pilot.motion_bytes,pilot.view_bytes};
    }
    return bodies;
}();
constexpr LedgeRoute ledge_p076_high{-3000.f,185.f,-2800.f,-2884.899733f,true,100};
constexpr auto ledge_p125=[]{
    std::array<LedgeBody,4> bodies{};
    for(unsigned i=0;i<retail_live_b_stock::witches.size();++i){
        const auto& pilot=retail_live_b_stock::witches[i];
        bodies[i]={pilot.model,pilot.member,pilot.hp,40,0x802D6710,pilot.spec_bytes,pilot.motion_bytes,pilot.view_bytes};
    }
    bodies.back()=ledge_cohort[0]; // independently loaded normal Sasuke control
    return bodies;
}();
constexpr LedgeRoute ledge_p125_flat{993.f,50.f,4100.f,826.01327f,false,100};
constexpr std::array<LedgeBody,6> winged_dragons{{
    {0x0500,553,1000,0,0x802D5828,432,247392,213120},
    {0x0509,561,1000,0,0x802D5828,432,247392,198112},
    {0x050A,562,1000,0,0x802D5828,432,247392,199116},
    {0x050C,564,500,0,0x802D5940,432,247392,213120},
    {0x0515,572,500,0,0x802D5940,432,247392,198112},
    {0x0516,573,500,0,0x802D5940,432,247392,199116},
}};
constexpr std::array<LedgeBody,6> heavy_dragons{{
    {0x0503,556,2500,0,0x802FE360,432,314624,218504},
    {0x0504,557,1300,0,0x80325498,432,339744,179188},
    {0x0506,559,2000,0,0x802FE478,432,314624,169956},
    {0x050F,567,1250,0,0x802FE7C0,432,314624,218504},
    {0x0510,568,650,0,0x803255B0,432,339744,179188},
    {0x0512,570,1000,0,0x802FE8D8,432,314624,169956},
}};
constexpr std::array<LedgeBody,19> type2_pilots{{
    {0x0A00,647,150,0,0x802DB0F8,432,398528,214868},
    {0x0A01,648,160,0,0x80320180,432,363616,221228},
    {0x0A02,649,210,0,0x8033F9D8,432,332384,290032},
    {0x0A03,650,200,0,0x8031D4A0,432,422272,196080},
    {0x0A04,651,400,0,0x8031C7B0,432,413280,239484},
    {0x0A05,652,50,0,0x80373E50,432,398528,50940},
    {0x0A06,653,200,0,0x8031D4A0,432,422272,200392},
    {0x0A07,654,200,0,0x8033FAF0,432,332384,210804},
    {0x0A08,655,400,0,0x8031C7B0,432,413280,241436},
    {0x0A09,656,450,0,0x8031C7B0,432,413280,244652},
    {0x0A0A,657,50,0,0x80373E50,432,398528,59656},
    {0x0B00,658,120,0,0x803134C0,432,421440,231356},
    {0x0B01,659,120,0,0x80346A38,432,392512,177056},
    {0x0B02,660,130,0,0x80348D30,432,391616,184844},
    {0x0B03,661,130,0,0x80349110,432,422400,240820},
    {0x0B04,662,180,0,0x803494D8,432,394688,226424},
    {0x0B05,663,50,0,0x80375128,432,421440,47832},
    {0x0B06,664,120,0,0x80379448,432,421088,226016},
    {0x0B07,665,50,0,0x80375128,432,421440,59508},
}};
constexpr std::array<u32,3> st01_sizes{38260,108564,28332},st03_sizes{94812,52556,14356};
constexpr std::array<std::uint64_t,3> st01_signatures{0x460EF83682A9FC8EULL,0x605AFADBFEF403CFULL,0x0A0D20C9695B72F6ULL};
constexpr std::array<std::uint64_t,3> st03_signatures{0xC2AAF12C811B58C8ULL,0xC24ADEFD2121B3A4ULL,0xF08ED9A903413705ULL};
struct Assets {
    contact::ActorSpec spec;
    contact::HitBlock hit;
    std::vector<u8> motion,view;
    std::vector<u8> spec_tail; // archive members with more than one spec record
};
struct AreaAssets {std::array<u8,21504> collision;archive::Source view;};
enum class Run {entry,bomb,area,reaction,cascade,terminal,melee,sasuke_air,emperor,hover_floor,moving_receiver,world_ko,match_end,team_pair,allied_ko,force_unspent,funded_handoff,time_placement,remote_placement,time_context,remote_context,time_bones,remote_bones,time_b_sequence,remote_b_sequence,time_b_flight,remote_b_flight,remote_x_sequence,remote_area_policy,remote_area_cascade,remote_area_narrow,remote_area_geometry,remote_area_receivers,remote_launch_basis,remote_idle_pose,remote_ground_spring,remote_leg_pose,remote_terminal_pose,remote_post_hit,remote_landing,remote_recovery,remote_area_damage,remote_pose_stages,remote_look_carry,tau_idle_pose,remote_area_reaction,remote_broad_history,remote_look_inlets,remote_look_lifetime,remote_body_heading,ground_departure,aircraft_departure,natural_ledge,scaled_ledge,live_size,live_size_ledge,type60_flight,type60_ledge_flight,type60_turn_contact,type60_ledge_turn_contact,type60_selection,type60_ledge_selection,
                live_b_carrier,live_b_rifle,live_b_rifle_close,live_rifle_team,live_rifle_team_offset,p125_air,
                dragon_air,dragon_air_heavy,dragon_fall_near,dragon_fall_mirror,dragon_fall_offset,
                dragon_fall_wide_left,dragon_fall_air_right,dragon_fall_air_left,
                dragon_fall_air_right_grounded,dragon_fall_air_left_grounded,type2_glide,type2_fly,
                type2_fly_camera,type2_fly_camera_orbit,type2_fly_camera_pivot};
constexpr bool camera_world(Run mode){
    return mode==Run::type2_fly_camera||mode==Run::type2_fly_camera_orbit||mode==Run::type2_fly_camera_pivot;
}
constexpr bool dragon_receiver_control(Run mode){
    return mode==Run::dragon_fall_air_right||mode==Run::dragon_fall_air_left||
        mode==Run::dragon_fall_air_right_grounded||mode==Run::dragon_fall_air_left_grounded;
}
constexpr bool dragon_fall_world(Run mode){
    return mode==Run::dragon_fall_near||mode==Run::dragon_fall_mirror||mode==Run::dragon_fall_offset||
        mode==Run::dragon_fall_wide_left||dragon_receiver_control(mode);
}
constexpr bool dragon_air_world(Run mode){
    return mode==Run::dragon_air||mode==Run::dragon_air_heavy||dragon_fall_world(mode);
}
constexpr bool rifle_team_world(Run mode){return mode==Run::live_rifle_team||mode==Run::live_rifle_team_offset;}
constexpr bool live_size_ledge_world(Run mode){
    return mode==Run::live_size_ledge||mode==Run::type60_ledge_flight||mode==Run::type60_ledge_turn_contact||
        mode==Run::type60_ledge_selection;
}
constexpr bool live_size_world(Run mode){
    return mode==Run::live_size||mode==Run::type60_flight||mode==Run::type60_turn_contact||
        mode==Run::type60_selection||mode==Run::live_b_carrier||mode==Run::live_b_rifle||mode==Run::live_b_rifle_close||
        rifle_team_world(mode)||mode==Run::p125_air||mode==Run::type2_glide||mode==Run::type2_fly||camera_world(mode)||
        dragon_air_world(mode)||live_size_ledge_world(mode);
}
constexpr bool departure_world(Run mode){
    return mode==Run::ground_departure||mode==Run::aircraft_departure||mode==Run::natural_ledge||mode==Run::scaled_ledge;
}
constexpr bool bone_world(Run mode){return mode==Run::time_bones||mode==Run::remote_bones;}
constexpr bool context_world(Run mode){return mode==Run::time_context||mode==Run::remote_context||bone_world(mode);}
constexpr bool b_sequence_world(Run mode){return mode==Run::time_b_sequence||mode==Run::remote_b_sequence;}
constexpr bool b_flight_world(Run mode){return mode==Run::time_b_flight||mode==Run::remote_b_flight;}
constexpr bool spring_pose_world(Run mode){return mode==Run::remote_ground_spring||mode==Run::remote_leg_pose;}
constexpr bool idle_pose_world(Run mode){return mode==Run::remote_idle_pose||spring_pose_world(mode);}
constexpr bool landing_world(Run mode){return mode==Run::remote_landing||mode==Run::remote_recovery;}
constexpr bool look_world(Run mode){return mode==Run::remote_look_carry||mode==Run::remote_look_inlets;}
constexpr bool post_hit_world(Run mode){return mode==Run::remote_post_hit||look_world(mode)||mode==Run::remote_look_lifetime||
    mode==Run::remote_body_heading||
    mode==Run::remote_area_reaction||landing_world(mode);}
constexpr bool terminal_pose_world(Run mode){return mode==Run::remote_terminal_pose||mode==Run::remote_pose_stages||mode==Run::tau_idle_pose;}
constexpr bool area_geometry_world(Run mode){
    return mode==Run::remote_area_geometry||mode==Run::remote_area_receivers||mode==Run::remote_launch_basis||
         mode==Run::remote_broad_history||
        terminal_pose_world(mode)||mode==Run::remote_area_damage||post_hit_world(mode)||
        idle_pose_world(mode);
}
constexpr bool remote_team_world(Run mode){
    return mode==Run::remote_area_policy||mode==Run::remote_area_cascade||
        mode==Run::remote_area_narrow||area_geometry_world(mode);
}
constexpr bool remote_world(Run mode){
    return mode==Run::remote_placement||mode==Run::remote_context||mode==Run::remote_bones||
           mode==Run::remote_b_sequence||mode==Run::remote_b_flight||mode==Run::remote_x_sequence||remote_team_world(mode);
}
constexpr bool placement_world(Run mode){
    return mode==Run::time_placement||mode==Run::remote_placement||context_world(mode)||b_sequence_world(mode)||b_flight_world(mode);
}
constexpr bool queued_world(Run mode){return mode==Run::world_ko||mode==Run::funded_handoff;}
constexpr bool moving_world(Run mode){
    return mode==Run::moving_receiver||queued_world(mode)||mode==Run::match_end||
           mode==Run::team_pair||mode==Run::allied_ko||mode==Run::force_unspent;
}
constexpr u32 fighter(unsigned seat){return actors+seat*actor_stride;}
constexpr u32 battle_camera(unsigned seat){return 0x803C73B0u+996*seat;}
constexpr u32 one=0x3F800000,negative_rate=0xBD4CCCCD;
constexpr u32 parent_amount=0x80336418,child_amount=0x802C49D0;
const u8* sampled(const CPUState& cpu,u32 receiver,u32 offset){
    if(receiver!=fighter(0)&&receiver!=fighter(1)&&receiver!=bomb)
        fail("unexpected receiver in the second-placement fork");
    return cpu.ram+(receiver-GC_RAM_BASE)+offset;
}
u32 sample_hp(const CPUState& cpu){
    const auto p=sampled(cpu,cpu.gpr[3],0x1C6);
    return u32(p[0])*256+p[1];
}
u32 sample_tier(const CPUState& cpu){
    const auto receiver=cpu.gpr[5];
    const auto p=sampled(cpu,receiver,0x6CA);
    return receiver==bomb?255:*p;
}

class Replay {
    const Module& mod;
    std::vector<u8> ram;
    std::array<u32,8> gqr{};
    bool melee=false;
    bool emperor=false;
    bool hover=false;
    bool live_size=false;
    bool departure=false,alternate_departure=false,scaled_departure=false;
    bool remote=false;
    bool area_team=false;
    bool rifle_team=false;
    unsigned ally=0;
    bool near_context=false;
    const LedgeBody* ledge_pair=nullptr; // one of the four fixed two-seat comparisons
    const retail_live_type60::Route* size_sibling=nullptr;
    const retail_live_b_stock::Pilot* stock_pilot=nullptr;
    bool suppress_stock_retry=false;
    bool live_wire=false;
    bool live_camera=false;
    u8* at(u32 a){return contact::at(ram,a);}
    u32 word(u32 a){return be32(at(a));}
    u16 half(u32 a){return contact::half(ram,a);}
    unsigned byte(u32 a){return at(a)[0];}
    unsigned f(unsigned seat,u32 offset){return byte(fighter(seat)+offset);}
    void store(u32 a,u32 x){put32(at(a),x);}
    void store16(u32 a,u16 x){put16(at(a),x);}
    CPUState seeded_cpu()const{
        CPUState cpu{};std::copy(gqr.begin(),gqr.end(),std::begin(cpu.gqr));return cpu;
    }
    void call(u32 entry,u32 arg=0){
        auto cpu=seeded_cpu();cpu.gpr[3]=arg;
        mod.run(cpu,ram,entry,4096);
    }
    void stage_grid(){
        constexpr u32 grid=stage+0x100,refs=stage+0x200,empty=refs+64*4;
        store(0x8043B5A0-21316,stage);
        for(unsigned i=0;i<3;++i)store(stage+28+4*i,grid);
        constexpr std::array<u32,6> fields{500,500,8,8,u32(-1000),u32(-1000)};
        for(unsigned i=0;i<fields.size();++i)store(grid+4*i,fields[i]);
        store(grid+24,refs);store(empty,0xFFFFFFFF);
        for(unsigned i=0;i<64;++i)store(refs+4*i,empty);
        for(unsigned i=0;i<5;++i)put_float(at(stage+52+4*i),i==2||i==4?-3000.f:3000.f);
    }
    void offer_pools(bool area){
        constexpr u32 bases[]{0x81066000,0x81064000,0x81069000,0x81120000};
        const unsigned bytes[]{44*(rifle_team?128u:(area_team||live_size||ledge_pair)?96u:64u),
                               32*((area_team||rifle_team)?4u:(area||ally)?3u:2u),16*32,16*8};
        archive::Setup sdk(mod,ram);
        // The third Sasuke's exact motion role extends into the default
        // replay heap. Keep the original delivery address and move the heap.
        sdk.init_heap(archive::arena+0x100000,rifle_team?archive::arena+0x20000:archive::arena);
        store(0x8043B5A0-21352,basis);store(0x8043B5A0-21024,pools);
        for(unsigned kind=0;kind<((hover||departure||live_size)?4u:3u);++kind){
            const auto row=pools+28*kind;
            store(row,bases[kind]-basis);store(row+4,bytes[kind]);
            std::memcpy(at(row+16),at(0x8036F5B8+28*kind+16),12);
            call(0x80197950,kind);
        }
        // The exact area-team bodies reserve 16 + 16 + 3 cells at opening.
        const unsigned cells=(emperor||hover||departure||live_size)?64:melee?48:area_team?35:32;
        const u32 shapes=(emperor||hover||departure||live_size)?0x81110000:shape;
        for(unsigned i=0;i<cells;++i){
            const auto cell=shapes+shape_stride*i;
            at(cell+2)[0]=4;
            store(cell+4,i+1==cells?0:cell+shape_stride);
        }
        store(contact::free_head+16,shapes);store(contact::free_tail+16,shapes+(cells-1)*shape_stride);
        store16(contact::free_count+8,u16(cells));
    }
    void deliver(unsigned seat,const Assets& a){
        const auto outputs=0x803B07AC+56*seat,view_owner=0x803BB4C0+3120*seat+0x600;
        const auto data=basis+0x270000+0x800*seat-0x7400;
        const auto hit=basis+0x700000+0x2000*seat+0x3C00;
        const auto motion=basis+0x480000+0x6C000*seat-0x4400;
        const auto view=basis+0x270000+0x58000*seat-0x4400;
        if(rifle_team&&motion+a.motion.size()>archive::arena+0x20000)
            fail("third rifle receiver motion overlaps the declared archive heap");
        auto request=seeded_cpu();request.gpr[3]=seat;
        mod.run_to(request,ram,0x800410BC,{0x8000B07C});
        const auto& expected=departure?(alternate_departure?alt_drop_members:scaled_departure?scaled_drop_members:drop_members):
            live_size?live_size_members:hover?hover_members:emperor?emperor_members:melee?melee_members:remote?remote_members:members;
        const auto member=seat==2?(rifle_team?live_size_members[0]:melee_members[0]):ledge_pair?ledge_pair[seat].member:
            size_sibling&&seat==1?size_sibling->member:stock_pilot&&seat==1?stock_pilot->member:
            live_wire&&seat==1?retail_live_wire_stock::member:expected[seat];
        if(request.lr!=0x8004124C||request.gpr[3]!=member||request.gpr[4]!=outputs||
           word(outputs)!=data||word(outputs+4)!=0xF0000000||word(outputs+8)!=hit||
           word(outputs+12)!=motion||word(outputs+16)!=view||word(outputs+20)!=0xF0000000||
           word(view_owner))
            fail("dual scene initial archive request changed its exact seat or model roles");
        std::memcpy(at(data),a.spec.data(),a.spec.size());
        if(!a.spec_tail.empty())std::memcpy(at(data+a.spec.size()),a.spec_tail.data(),a.spec_tail.size());
        std::memcpy(at(hit),a.hit.data(),a.hit.size());
        if(!a.motion.empty())std::memcpy(at(motion),a.motion.data(),a.motion.size());
        std::memcpy(at(view),a.view.data(),a.view.size());
        auto ready=seeded_cpu();ready.gpr[3]=seat;ready.gpr[4]=0;
        mod.run(ready,ram,0x800412C4,4096);
        if(word(view_owner)!=0x81064000+32*seat||word(0x803C4D94+4*seat)!=data||
           word(scene+128+4*seat)!=hit||word(0x803C4D7C+4*seat)!=motion||word(0x803BB4A0+4*seat)!=view){
            std::fprintf(stderr,"dual delivery seat=%u owner=%08X spec=%08X hit=%08X motion=%08X view=%08X pool_free=%u\n",
                         seat,word(view_owner),word(0x803C4D94+4*seat),word(scene+128+4*seat),
                         word(0x803C4D7C+4*seat),word(0x803BB4A0+4*seat),half(pools+28+18));
            fail("dual scene completion crossed actor resource boundaries");
        }
    }
    void common_area_archive(const AreaAssets& area){
        constexpr u32 globals=archive::source_globals,bank=archive::source_bank;
        const u32 owner=common_view_owner+((area_team||rifle_team)?32:0);
        if(area.view.slot!=1||byte(mode+41)||word(globals))fail("world area needs the exact normal common archive");
        store(archive::source_bank_basis,bank-archive::source_bank_delta);
        CPUState open{};
        mod.run_to(open,ram,0x80042878,{0x8000B07C});
        if(open.lr!=0x80042904||open.gpr[3]!=697||open.gpr[4]!=0x803B0760||
           word(0x803B0764)!=bank||word(globals+4)!=bank)
            fail("world area selected the wrong normal common archive");
        store(archive::source_bank_basis,basis); // Preserve the cold actor owners and their pool.
        std::memcpy(at(bank),area.view.bytes.data(),area.view.bytes.size());
        call(0x80042954);
        if(word(globals)!=owner||byte(owner+8)!=1||byte(owner+9)!=1||byte(owner+10)!=1||
           half(owner+26)!=157||word(owner+20)!=bank||half(pools+28+18))
            fail("world area did not retain a separate relocated effect archive");
        std::memcpy(at(common_hits),area.collision.data(),area.collision.size());
        store(scene+152,common_hits);
    }
    void setup(const std::array<Assets,2>& assets,const AreaAssets* area,bool context,const Assets* third){
        store(0x8043B5A0-31852,scene);store(scheduler::mode_ptr,mode);
        store(0x8043B5A0-31824,0x81079000);
        const unsigned count=(ally||area_team||rifle_team)?3:2;
        at(mode+2)[0]=count==3?7:3;at(mode+12)[0]=1;
        at(0x803D3AE8+852)[0]=1;
        at(scene+0x1828)[0]=3;at(scene+5593)[0]=3;at(scene+5594)[0]=u8(count);
        if(live_camera){
            if(!area||!ledge_pair||count!=2)fail("camera replay needs both normal actors and the common archive");
            at(mode+3)[0]=2; // declared participant capacity
            // This producer also stages the default roster, so run it before
            // the fixture's declared model selections and their archive offers.
            call(0x8000685C,0);
            call(0x8000BB70);
            at(scene+0xC0)[0]=1; // the declared local controller selects seat 1
            for(unsigned i=1;i<4;++i)at(scene+0xC0+i)[0]=0xFF;
            if(byte(scene+5595)!=3||byte(scene+5596)!=2||byte(battle_camera(0)+0x2E5)!=0||
               byte(battle_camera(1)+0x2E5)!=1||byte(battle_camera(0))||byte(battle_camera(1)))
                fail("camera participants did not produce fresh original view records");
        }
        const auto& pair=departure?(alternate_departure?alt_drop_models:scaled_departure?scaled_drop_models:drop_models):
            live_size?live_size_models:hover?hover_models:emperor?emperor_models:melee?melee_models:remote?remote_models:models;
        for(unsigned i=0;i<6;++i)store16(scene+16+2*i,i<2?
            (ledge_pair?ledge_pair[i].model:size_sibling&&i==1?size_sibling->model:stock_pilot&&i==1?stock_pilot->model:
             live_wire&&i==1?retail_live_wire_stock::model:pair[i]):
            i<count?(rifle_team?live_size_models[0]:melee_models[0]):0xFFFF);
        for(unsigned i=0;i<2;++i){
            at(scene+203+i)[0]=i;
            store(scene+60*i+0x114,300);store(scene+60*i+0x118,300);
            if(context){
                at(scene+28)[0]=2; // original explicit start-placement path
                put_float(at(scene+5636+12*i),i?(near_context?178.f:450.f):150.f);
                put_float(at(scene+5644+12*i),300.f);
            }
        }
        if(ally){
            at(scene+204)[0]=u8(ally!=1);
            at(scene+205)[0]=u8(ally!=2);
        }
        if(rifle_team){
            if(!area)fail("loaded rifle team needs the original common archive");
            at(scene+205)[0]=0;
            store(scene+120+0x114,300);store(scene+120+0x118,300);
        }
        if(area_team){
            if(!third||!area)fail("loaded Remote area needs a separate Tau and common archive");
            at(scene+28)[0]=3;at(scene+204)[0]=at(scene+205)[0]=1;
            store(scene+120+0x114,300);store(scene+120+0x118,300);
            put_float(at(scene+5636+24),360.f);
            put_float(at(scene+5644+24),190.f);
        }
        call(0x800536B0,actors);
        for(unsigned i=0;i<6;++i){
            if(word(0x803C4E84+4*i)!=fighter(i)||f(i,0)!=unsigned(i<count)||f(i,0x18)||
               f(i,0x3E4)!=i||f(i,0x3E5)!=(1u<<i)||f(i,0x3E7)!=i||f(i,0x743))
                fail("original physical actor initialization changed");
            if(i<count){
                put_float(at(fighter(i)+0x20),i?(near_context?178.f:melee?226.f:450.f):150.f);
                put_float(at(fighter(i)+0x24),100.f);
                put_float(at(fighter(i)+0x28),i==2?retail_world_team_pair::receiver_z:300.f);
            }
        }
        stage_grid();offer_pools(area!=nullptr);
        for(unsigned i=0;i<count;++i)deliver(i,i==2&&area_team?*third:assets[i%2]);
        if(area)common_area_archive(*area);
        call(0x80254288);
        scheduler::prepare(ram);
    }
    std::array<unsigned,2> rebuild(){
        call(0x8008A28C);call(0x80089AEC);
        std::array<unsigned,2> out{};
        const auto count=half(contact::receiver_count);
        if(count>(melee?32u:18u))fail("dual scene receiver list extent");
        for(unsigned i=0;i<count;++i){
            const auto ptr=word(contact::receiver_registry+4*i);
            const auto owner=word(ptr+0x20);
            if(owner!=fighter(0)&&owner!=fighter(1))fail("dual scene published a foreign receiver");
            const auto seat=owner==fighter(1)?1:0;
            const auto descriptor=word(ptr+0x28);
            const auto bank=word(owner+0x3FC);
            if(descriptor<bank+32||descriptor>=bank+32+16*80||(descriptor-bank-32)%80)
                fail("dual scene receiving descriptor crossed its actor bank");
            const auto bit=1u<<((descriptor-bank-32)/80);
            if(out[seat]&bit)fail("dual scene duplicate receiving descriptor");
            out[seat]|=bit;
        }
        return out;
    }
    void pulse(unsigned delay,unsigned visit,bool accepted){
        auto fork=ram;
        put32(contact::at(fork,pad+32),0x200);
        CPUState cpu{};
        CallObservation poll{0x80056900};
        const auto frontier=mod.run_to_or_return(cpu,fork,scheduler::dispatch,{0x800E058C,body_pass_end},&poll,65536);
        const auto rd=[&](u32 a){return be32(contact::at(fork,a));};
        const auto paid=contact::half(fork,fighter(1)+0x774);
        if(frontier!=(accepted?0x800E058C:body_pass_end)||poll.count!=(accepted?2u:0u)||
           (accepted&&(poll.caller!=0x80054CD0||poll.first_arguments[0]!=fighter(0)||
              poll.first_arguments[1]!=fighter(1)||cpu.lr!=0x80130584||cpu.gpr[3]!=fighter(1)||cpu.gpr[4]!=2||cpu.gpr[5]!=10))||
           rd(fighter(0)+0x5B4)||rd(fighter(0)+0x5BC)||rd(fighter(0)+0x5D4)||
           contact::half(fork,fighter(0)+0x774)!=10||paid!=(accepted?9:10)||
           rd(fighter(1)+0x5B4)!=(accepted?0x200u:0)||rd(fighter(1)+0x5BC)!=(accepted?0x200u:0)||
           rd(fighter(1)+0x5D4)!=(accepted?0x60u:0))
            fail("dual scene processed pad leaked across seats or reached the wrong factory");
        std::printf("dual-pad: %u %u %u %u %u %08X\n",delay,visit,poll.count,unsigned(accepted),paid,cpu.lr);
    }
    void check_constructor(unsigned delay){
        constexpr std::array<unsigned,2> roots{19,4};
        std::array<u32,2> head{};
        for(unsigned seat=0;seat<2;++seat){
            const auto view=0x803BB4C0+3120*seat;
            const auto owner=word(view+1536);
            const auto node=word(view+1800);
            if(owner!=0x81064000+32*seat||half(owner+26)!=roots[seat]||!node||!word(node+12)||
               half(fighter(seat)+0x272)!=0xEF||half(fighter(seat)+0x20C)||
               half(fighter(seat)+0x784)!=(seat?3u:5u))
                fail("dual normal constructor crossed its rig, stock or collision reset scope");
            head[seat]=word(node+12);
        }
        if(head[0]==head[1]||half(contact::free_count+8)||half(pools+18)!=64-46)
            fail("dual scene did not bind separate SDK view ownership and all the body descriptors");
        std::printf("dual-cold: %u %u %u %u %u\n",delay,roots[0],roots[1],64-half(pools+18),32u);
    }
    void check_payment(unsigned delay,unsigned kind,bool report=true){
        auto fork=ram;
        CPUState cpu{};
        const auto cut=mod.run_to_or_return(cpu,fork,scheduler::dispatch,{factory},nullptr,65536);
        const auto stock=contact::half(fork,fighter(1)+0x774);
        if(cut!=factory||cpu.lr!=0x80130584||cpu.gpr[3]!=fighter(1)||cpu.gpr[4]!=2||cpu.gpr[5]!=10||stock!=9||
           contact::at(fork,bomb)[0]||contact::half(fork,fighter(0)+0x774)!=10)
            fail("world bomb did not pay before the original allocation");
        if(report)std::printf("dual-world-pay: %u %u %u\n",delay,kind,stock);
    }
    void check_bomb_world(unsigned kind,unsigned visit){
        const bool carrier=kind>=2&&visit<(kind==2?3u:183u);
        const bool published=kind==3&&visit<=180;
        const unsigned phase=kind<2?0:kind==2?(visit==1?2:3):published?1:visit==181?2:3;
        const unsigned expected_stock=(kind==2&&visit==1)||(kind==3&&visit<=181)?9:10;
        if(half(fighter(1)+0x774)!=expected_stock||byte(bomb)!=unsigned(carrier)||byte(bomb+0x18)!=phase||
           byte(bomb_shape)!=unsigned(published)||half(attack_count)!=unsigned(published)||
           half(contact::receiver_count)!=18+unsigned(published)||
           word(bomb_bucket)!=(carrier?bomb:0)||half(contact::free_count+6)!=unsigned(kind>=2&&!carrier)||
           half(contact::free_count+8)!=unsigned(kind==3&&!published)||half(pools+18)!=(carrier?17:18))
            fail("world bomb admission or returned resources changed");
        if(carrier){
            const auto visual=word(bomb+0xE0);
            if(byte(bomb+0x10)!=41||byte(bomb+0x11)!=2||byte(bomb+0x13)!=10||word(bomb+0xC)!=0x800E06C4||
               word(bomb+0x8C)!=fighter(1)||word(bomb+0x90)!=fighter(1)||half(bomb+0x1C6)!=1||
               visual<0x81066000||visual>=0x81066000+44*64||word(visual+20)!=3||!word(visual+12))
                fail("world bomb did not keep its exact Time Bomber credit and view ownership");
        }
        if(published){
            const auto descriptor=word(fighter(1)+0x3FC)+0xAA0+8*80;
            unsigned receiving=0;
            for(unsigned j=0;j<19;++j)receiving+=word(contact::receiver_registry+4*j)==bomb_shape;
            if(half(bomb+0x26C)!=1||word(attack_list)!=bomb_shape||receiving!=1||
               word(bomb_shape+0x20)!=bomb||word(bomb_shape+0x24)!=fighter(1)||
               word(bomb_shape+0x28)!=descriptor||(half(descriptor+2)&3)!=3||
               half(bomb+0x152)!=181-visit)
                fail("world bomb did not keep its exact two-role descriptor or natural lifetime");
        }
        for(unsigned i=0;i<2;++i){
            const auto body=fighter(i);
            if(f(i,0x18)!=1||half(body+0x1C6)!=hp[i]||word(body+0x418)||word(body+0x41C)||half(body+0x20C))
                fail("world bomb control changed a body HP, ledger or contact token");
        }
    }
    void world_placement(unsigned delay,unsigned opening){
        const auto owner=fighter(1),model=remote?0x0107u:0x0106u;
        const unsigned cap=remote?8:10,key=remote?3:2,pose=remote?12:10;
        const u32 site=remote?0x801305E8:0x80130580;
        const auto saved=ram;
        std::printf("placement-open: %04X %u %u %u %u\n",model,delay,opening,half(owner+0x774),half(contact::receiver_count));
        for(unsigned path=0;path<4;++path){
            ram=saved;
            at(stage)[0]=1;at(stage+8)[0]=1; // qualified empty grid, original no-op stage visit
            if(half(contact::free_count+6)||word(contact::free_head+12)||half(contact::free_count+8)||
               word(contact::free_head+16)||word(bomb_bucket)||half(owner+0x774)!=cap||
               word(owner+0x5BC)||half(contact::receiver_count)!=18)
                fail("placement needs fresh loaded input and empty carrier/shape pools");
            if(path!=1){
                at(bomb+2)[0]=3;
                store(contact::free_head+12,bomb);store(contact::free_tail+12,bomb);
                store16(contact::free_count+6,1);
            }
            if(path==0||path==3){
                at(bomb_shape+2)[0]=4;
                store(contact::free_head+16,bomb_shape);store(contact::free_tail+16,bomb_shape);
                store16(contact::free_count+8,1);
            }
            if(path){
                store(pad+32,0x200);
                auto fork=ram;
                CPUState cpu{};CallObservation polls{0x80056900};
                const auto cut=mod.run_to_or_return(cpu,fork,scheduler::dispatch,{factory},&polls,65536);
                const auto paid=contact::half(fork,owner+0x774);
                if(cut!=factory||cpu.lr!=site+4||cpu.gpr[3]!=owner||cpu.gpr[4]!=key||cpu.gpr[5]!=pose||
                   paid!=cap-1||polls.count!=2||polls.first_arguments[0]!=fighter(0)||
                   polls.first_arguments[1]!=owner||be32(contact::at(fork,owner+0x5BC))!=0x200||
                   contact::at(fork,bomb)[0]||contact::half(fork,fighter(0)+0x774)!=10){
                    std::fprintf(stderr,"placement pay %04X path=%u cut=%08X lr=%08X key=%u pose=%u stock=%u polls=%u\n",
                                 model,path,cut,cpu.lr,cpu.gpr[4],cpu.gpr[5],paid,polls.count);
                    fail("first fresh B did not pay at the expected factory inlet");
                }
                std::printf("placement-debit: %04X %u %u %u %u %u %08X %u\n",model,delay,path,
                            polls.count,cap,paid,site,key);
            }
            for(unsigned visit=1;visit<=3;++visit){
                const bool fresh=path&&visit==1,held=fresh||(path==3&&visit==2);
                store(pad+32,held?0x200:0);
                if((path==1&&visit==1)||(path==2&&visit==2)){
                    // Audit the return separately from factory observation.
                    // Start from the same visit, not from an edited carrier.
                    auto fork=ram;
                    CPUState return_cpu{};CallObservation returned{0x8006DE10};
                    returned.sample=[](const CPUState& cpu){
                        const auto* p=cpu.ram+(fighter(1)+0x774-GC_RAM_BASE);
                        return u32(p[0])*256+p[1];
                    };
                    const auto cut=mod.run_to_or_return(return_cpu,fork,scheduler::dispatch,{0x80264290},&returned,1u<<20);
                    if(cut||returned.count!=1||returned.caller!=0x800E0E7C||returned.arguments[0]!=owner||
                       returned.arguments[1]!=0||returned.samples[0]!=cap-1||contact::half(fork,owner+0x774)!=cap)
                        fail("placement refusal did not return its own paid channel");
                    std::printf("placement-return: %04X %u %u %u %08X %u %u %u\n",model,delay,path,visit,
                                returned.caller,returned.arguments[1],returned.samples[0],cap);
                }
                const std::array counters{word(scene+168),word(scene+172),word(scene+176)};
                CPUState cpu{};
                CallObservation calls{factory};
                const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&calls,1u<<20);
                const unsigned active=byte(bomb),published=byte(bomb_shape),phase=byte(bomb+0x18);
                const unsigned stock=half(owner+0x774),receivers=half(contact::receiver_count),attacks=half(attack_count);
                if(cut||calls.count!=unsigned(fresh)||(fresh&&(calls.caller!=site||calls.arguments[0]!=owner||
                   calls.arguments[1]!=key||calls.arguments[2]!=pose))||
                   word(scene+168)!=counters[0]+1||word(scene+172)!=counters[1]+1||word(scene+176)!=counters[2]+1||
                   word(owner+0x5BC)!=(fresh?0x200u:0)||word(owner+0x5B4)!=(held?0x200u:0)||
                   half(fighter(0)+0x774)!=10||word(fighter(0)+0x5BC)){
                    std::fprintf(stderr,"placement visit %04X path=%u visit=%u cut=%08X lr=%08X calls=%u held=%08X fresh=%08X\n",
                                 model,path,visit,cut,cpu.lr,calls.count,word(owner+0x5B4),word(owner+0x5BC));
                    fail("placement world did not complete the expected input and factory visit");
                }
                const bool carrier=path==3||(path==2&&visit<3),shape_bound=path==3;
                if(active!=unsigned(carrier)||published!=unsigned(shape_bound)||
                   stock!=(shape_bound||(path==2&&visit==1)?cap-1:cap)||
                   attacks!=published||receivers!=18+published||word(bomb_bucket)!=(carrier?bomb:0))
                    fail("placement did not keep stock return, carrier and shape admission distinct");
                unsigned view_record=0,descriptor_offset=0;
                if(carrier){
                    const auto visual=word(bomb+0xE0);
                    if(byte(bomb+0x10)!=41||byte(bomb+0x11)!=key||byte(bomb+0x13)!=pose||
                       word(bomb+0xC)!=0x800E06C4||word(bomb+0x8C)!=owner||word(bomb+0x90)!=owner||
                       visual<0x81066000||visual>=0x81066000+44*64||!word(visual+12))
                        fail("placement carrier lost exact type, credited owner or cloned view");
                    view_record=word(visual+20);
                }
                if(shape_bound){
                    const auto bank=word(owner+0x3FC),descriptor=word(bomb_shape+0x28);
                    unsigned listed=0;
                    for(unsigned j=0;j<receivers;++j)listed+=word(contact::receiver_registry+4*j)==bomb_shape;
                    if(word(attack_list)!=bomb_shape||listed!=1||word(bomb_shape+0x20)!=bomb||
                       word(bomb_shape+0x24)!=owner||descriptor<bank||descriptor>=bank+7840||
                       (half(descriptor+2)&3)!=3||!half(bomb+0x26C))
                        fail("placement did not link the same owned shape in both lists");
                    descriptor_offset=descriptor-bank;
                }
                for(unsigned seat=0;seat<2;++seat){
                    const auto body=fighter(seat);
                    if(half(body+0x1C6)!=hp[seat]||word(body+0x418)||word(body+0x41C)||half(body+0x20C))
                        fail("placement control changed body HP, credit or contact history");
                }
                std::printf("placement-visit: %04X %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u\n",
                    model,delay,path,visit,unsigned(held),calls.count,stock,active,phase,published,receivers,
                    byte(bomb+0x13),half(bomb+0x152),view_record,descriptor_offset,
                    half(contact::free_count+6),half(contact::free_count+8));
            }
        }
    }
    void source_b_pose_binding(unsigned model,unsigned path,unsigned origin_slot,const CPUState& inlet){
        constexpr u32 owner=fighter(1),bones=retail_loaded_rig_binding::bones;
        constexpr std::array<unsigned,3> focal{1,4,8};
        const auto rig=retail_loaded_rig_binding::observe(mod,ram,seeded_cpu(),owner,1);
        const auto outer=rig.outer;
        const auto& bound=rig.slots;
        if(outer>=0x81066000+44*64||word(owner+0x720)||byte(owner+0x59A))
            fail("Bomber pose bind needs the normal style-zero view of the paying actor");
        for(bool tag:{false,true}){
            auto fork=ram;
            if(tag)for(unsigned slot:focal)
                put_float(contact::at(fork,owner+0x8D4+48*slot+12),1000.f+slot);
            auto cpu=inlet;cpu.gpr[3]=owner;
            if(mod.run_to_or_return(cpu,fork,0x80056AA8,{0x800097B4,0x80264290},nullptr,65536)!=0x800097B4||
               cpu.lr!=0x80056CA8||cpu.gpr[3]!=outer||cpu.gpr[4]!=0x47)
                fail("Bomber joint matrix publication did not reach the body-only queue boundary");
            for(unsigned slot=0;slot<bones;++slot){
                const auto in=contact::at(fork,owner+0x8D4+48*slot),out=contact::at(fork,bound[slot].joint+0x44);
                if(std::memcmp(in,out,48))fail("Bomber publisher reached a different logical matrix or JObj");
                if(tag){
                    const auto old=contact::at(ram,owner+0x8D4+48*slot);
                    const bool marked=std::find(focal.begin(),focal.end(),slot)!=focal.end();
                    if((std::memcmp(old,out,48)!=0)!=marked)fail("Bomber tagged matrix published to an unrelated slot");
                }
            }
        }
        std::printf("b-pose-map: %04X %u %u %u %08X %u %u %u\n",model,unsigned(near_context),path,
                     origin_slot,rig.root_offset,bones,bones,unsigned(focal.size()));
        for(unsigned slot:focal){
            const auto table=owner+0x1994+4*slot;
            const auto bind=bound[slot];
            std::printf("b-pose-joint: %04X %u %u %u %u %08X %u %u %u\n",model,unsigned(near_context),path,
                        slot,bind.preorder,bind.offset,byte(table),byte(table+1),byte(table+2));
        }
    }
    void world_b_context(unsigned opening,bool bind_pose){
        constexpr u32 selector=0x80069DD0,owner_hook=0x801304B8,close=0x80131598;
        constexpr u32 initialize=0x800E075C,before_countdown_random=0x800055FC;
        const u32 owner=fighter(1),other=fighter(0),site=remote?0x801305E8:0x80130580;
        const unsigned model=remote?0x0107:0x0106,cap=remote?8:10,key=remote?3:2;
        const auto inlet=ram;
        const auto slot=[](unsigned j){return owner+0x8D4+j*48;};
        const auto bits=[](std::vector<u8>& state,u32 a){return be32(contact::at(state,a));};
        const auto value=[&](std::vector<u8>& state,u32 a){return std::bit_cast<float>(bits(state,a));};
        const auto config=word(owner+0x4B0),contexts=word(owner+0x4EC);
        if(opening!=174||config!=(remote?0x80336060u:0x80335F48u)||
           contexts!=(remote?0x80336310u:0x80336328u)||byte(config+0xB8)!=1||byte(config+0xB9)!=255||
           value(ram,owner+0x20)-value(ram,other+0x20)!=(near_context?28.f:300.f)||
           word(owner+0x28)!=word(other+0x28)||
           half(owner+0x774)!=cap||word(owner+0x694)||half(contact::receiver_count)!=18)
            fail("context trial did not enter a loaded ordinary Bomber with its installed B modes");
        std::printf("b-context-open: %04X %u %u %08X %08X %08X %08X %08X %08X %08X\n",
            model,unsigned(near_context),opening,config,contexts,word(other+0x20),word(owner+0x20),
            word(other+0x28),word(owner+0x28),gqr[5]);
        const unsigned paths=near_context?1:remote?5:4;
        for(unsigned path=0;path<paths;++path){
            ram=inlet;
            at(stage)[0]=1;at(stage+8)[0]=1;
            const unsigned count=path==3?0:cap-unsigned(path==4);
            if(path==3||path==4){
                store16(owner+0x774,u16(count));store16(owner+0x776,u16(count));
            }
            if(path==1||path==2)put_float(at(owner+0x694),float(path));
            store(pad+32,0x200);
            at(bomb+2)[0]=3;
            store(contact::free_head+12,bomb);store(contact::free_tail+12,bomb);store16(contact::free_count+6,1);
            const bool fired=path!=2&&path!=3;
            const unsigned pose=remote?(path==4?11:12):10;

            {
                auto fork=ram;
                auto cpu=seeded_cpu();CallObservation probes{selector};
                probes.sample=[](const CPUState& cpu){
                    return u32(cpu.ram[fighter(1)+0x585-GC_RAM_BASE]);
                };
                const auto cut=mod.run_to_or_return(cpu,fork,scheduler::dispatch,{body_pass_end,close},&probes,1u<<20);
                if(cut!=body_pass_end||cpu.lr!=0x80029490||probes.count>8||bits(fork,owner+0x5BC)!=0x200)
                    fail("fresh B left the scoped actor pass or executed the close callback");
                unsigned families=0,n=0;
                for(unsigned j=0;j<probes.count;++j)if(probes.first_arguments[j]==owner){
                    if(probes.samples[j]>7||n==2)fail("unexpected Bomber B selector group");
                    families=(families<<4)|(probes.samples[j]+1);++n;
                }
                std::printf("b-context-select: %04X %u %u %u %02X %u %u %u %08X\n",
                    model,unsigned(near_context),path,n,families,
                    contact::at(fork,owner+0x580)[0],contact::at(fork,owner+0x581)[0],
                    contact::half(fork,owner+0x774),bits(fork,owner+0x694));
            }
            {
                auto fork=ram;
                auto cpu=seeded_cpu();CallObservation hook{owner_hook};
                hook.sample=[](const CPUState& cpu){
                    return be32(cpu.ram+(fighter(1)+0x694-GC_RAM_BASE));
                };
                const auto cut=mod.run_to_or_return(cpu,fork,scheduler::dispatch,{factory,body_pass_end},&hook,1u<<20);
                if(cut!=(fired?factory:body_pass_end)||hook.count!=1||hook.arguments[0]!=owner||
                   contact::half(fork,owner+0x774)!=count-unsigned(fired)||
                   (fired&&(cpu.lr!=site+4||cpu.gpr[3]!=owner||cpu.gpr[4]!=key||cpu.gpr[5]!=pose)))
                    fail("loaded Bomber context selected an unexpected payment or placement");
                std::printf("b-context-gate: %04X %u %u %u %08X %u %u %u %u\n",
                    model,unsigned(near_context),path,count,hook.samples[0],unsigned(fired),
                    contact::half(fork,owner+0x774),fired?key:0,fired?pose:0);
            }
            if(!fired)continue;
            auto visit=seeded_cpu();
            const auto start=mod.run_to_or_return(visit,ram,scheduler::dispatch,{initialize,0x80036E24,0x80264290},nullptr,1u<<20);
            if(start!=initialize||visit.gpr[3]!=bomb||word(bomb_bucket)!=bomb||!byte(bomb)||byte(bomb+0x18))
                fail("placement did not reach the actual initialized-bucket inlet");
            std::array<u32,3> unset_origin{},unset_direction{};
            const bool angle_control=!remote&&!near_context&&!path;
            if(angle_control){
                auto fork=ram;
                auto zero=visit;zero.gqr[5]=0;
                if(mod.run_to_or_return(zero,fork,initialize,{before_countdown_random},nullptr,65536)!=before_countdown_random||
                   zero.lr!=0x800E096C)fail("zero GQR diagnostic left the initializer");
                for(unsigned i=0;i<3;++i){
                    unset_origin[i]=bits(fork,bomb+0x20+4*i);unset_direction[i]=bits(fork,bomb+0x38+4*i);
                }
            }
            // Isolate the initializer with the exact allocated owner and
            // pose bytes. Observe before its first RNG call and before any
            // flight or world collision, not a resumed caller stack.
            CPUState cpu=visit; // retain the inlet's quantization and FP state
            const auto cut=mod.run_to_or_return(cpu,ram,initialize,{before_countdown_random},nullptr,65536);
            const unsigned origin_slot=pose==12?4:8,velocity_slot=1;
            if(cut!=before_countdown_random||cpu.lr!=0x800E096C||cpu.gpr[28]!=bomb||cpu.gpr[31]!=owner||
               cpu.gqr[5]!=0x00070007||
               byte(bomb+0x13)!=pose||byte(bomb+0x89)!=origin_slot||word(bomb+0x90)!=owner||
               half(owner+0x774)!=count-1||half(bomb+0x152)!=(remote?600:180))
                fail("Bomber origin did not precede the carrier's terminal and contact state");
            float direction_norm=0,basis_norm=0,dot=0;
            for(unsigned i=0;i<3;++i){
                const auto row=slot(origin_slot)+16*i;
                double evaluated=value(ram,row+12);
                for(unsigned j=0;j<3;++j)evaluated+=double(value(ram,row+4*j))*value(ram,bomb+0x64+4*j);
                if(std::abs(evaluated-value(ram,bomb+0x20+4*i))>.0001)
                    fail("placed carrier did not use the live owner matrix and its declared local point");
                const auto expected=value(ram,slot(velocity_slot)+16*i)*(pose==12?-1.f:1.f);
                const auto direction=value(ram,bomb+0x38+4*i);
                direction_norm+=direction*direction;basis_norm+=expected*expected;dot+=expected*direction;
            }
            if(std::abs(direction_norm-1.f)>.0001f||dot<=0||std::abs(dot*dot-basis_norm)>.0001f){
                std::fprintf(stderr,"direction model=%04X pose=%u norm=%g basis=%g dot=%g vector=%g,%g,%g\n",model,pose,
                    double(direction_norm),double(basis_norm),double(dot),double(value(ram,bomb+0x38)),
                    double(value(ram,bomb+0x3C)),double(value(ram,bomb+0x40)));
                fail("placed carrier direction did not follow the separate yaw-adjusted basis");
            }
            std::printf("b-context-origin: %04X %u %u %u %u %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X\n",
                model,unsigned(near_context),path,origin_slot,velocity_slot,word(bomb+0x64),word(bomb+0x68),word(bomb+0x6C),
                word(bomb+0x20),word(bomb+0x24),word(bomb+0x28),word(bomb+0x38),word(bomb+0x3C),word(bomb+0x40),word(bomb+0x44));
            if(angle_control){
                if(unset_origin!=std::array{word(bomb+0x20),word(bomb+0x24),word(bomb+0x28)}||
                   unset_direction==std::array{word(bomb+0x38),word(bomb+0x3C),word(bomb+0x40)})
                    fail("unset angle format control did not separate origin and direction");
                std::printf("b-context-unset-gqr: %08X %08X %08X\n",unset_direction[0],unset_direction[1],unset_direction[2]);
            }
            if(bind_pose)source_b_pose_binding(model,path,origin_slot,visit);
        }
    }
    void world_b_sequence(unsigned opening){
        constexpr u32 owner=fighter(1),owner_hook=0x801304B8,close=0x80131598;
        constexpr std::array<u32,2> carriers{bomb,child},shapes{bomb_shape,child_shape};
        constexpr std::array<std::string_view,4> input{"11001101","100001","100001","100001"};
        const unsigned cap=remote?8:10,model=remote?0x0107:0x0106,key=remote?3:2;
        const u32 site=remote?0x801305E8:0x80130580,config=word(owner+0x4B0);
        if(opening!=174||config!=(remote?0x80336060u:0x80335F48u)||byte(config+0xB8)!=1||byte(config+0xB9)!=255||
           word(fighter(0)+0x20)!=0x43160000||word(owner+0x20)!=0x43E10000||
           word(fighter(0)+0x28)!=word(owner+0x28)||gqr[5]!=0x00070007||
           half(owner+0x774)!=cap||word(owner+0x694)||word(owner+0x5B4)||word(owner+0x5BC)||
           half(contact::receiver_count)!=18||word(bomb_bucket))
            fail("B sequence needs a fresh loaded far Bomber with unseeded stock and counter");
        std::printf("b-sequence-open: %04X %u %08X %u %u %08X\n",model,opening,config,cap,
                    half(contact::receiver_count),gqr[5]);
        const auto saved=ram;
        const auto offer=[&](const std::array<u32,2>& cells,unsigned pool){
            const auto head=contact::free_head+4*pool,tail=contact::free_tail+4*pool,count=contact::free_count+2*pool;
            if(word(head)||word(tail)||half(count)||byte(cells[0])||byte(cells[1]))
                fail("cannot offer B sequence cells to a nonempty pool");
            for(auto cell:cells)at(cell+2)[0]=u8(pool);
            store(cells[0]+4,cells[1]);store(head,cells[0]);store(tail,cells[1]);store16(count,2);
        };
        for(unsigned path=0;path<input.size();++path){
            ram=saved;
            at(stage)[0]=at(stage+8)[0]=1;
            if(path!=2)offer(carriers,3);
            if(path!=3)offer(shapes,4);
            bool prior_held=false;
            for(unsigned i=0;i<input[path].size();++i){
                const bool held=input[path][i]=='1',fresh=held&&!prior_held;
                prior_held=held;
                // Restore only availability after the refusal completed; do
                // not edit a live carrier, stock, pad history, or the clock.
                if(path==2&&i==1)offer(carriers,3);
                if(path==3&&i==3)offer(shapes,4);
                store(pad+32,held?0x200:0);
                const unsigned before_stock=half(owner+0x774);
                const u32 before_clock=word(owner+0x694),incoming_rate=word(owner+0x1DC8);
                const std::array counters{word(scene+168),word(scene+172),word(scene+176)};
                auto fork=ram;
                auto inlet=seeded_cpu();
                CallObservation hook{owner_hook};
                hook.sample=[](const CPUState& cpu){
                    return be32(cpu.ram+(fighter(1)+0x694-GC_RAM_BASE));
                };
                const auto boundary=mod.run_to_or_return(inlet,fork,scheduler::dispatch,{factory,body_pass_end,close,0x80264290},
                                                         &hook,1u<<20);
                const bool paid=boundary==factory;
                const auto inlet_stock=contact::half(fork,owner+0x774);
                if((!paid&&boundary!=body_pass_end)||hook.count!=1||hook.arguments[0]!=owner||
                   be32(contact::at(fork,owner+0x5BC))!=(fresh?0x200u:0)||
                   inlet_stock!=before_stock-unsigned(paid)||
                   (paid&&(!fresh||inlet.lr!=site+4||inlet.gpr[3]!=owner||inlet.gpr[4]!=key)))
                    fail("B sequence missed the ordinary actor hook, debit, or factory boundary");
                auto cpu=seeded_cpu();
                CallObservation calls{factory};
                const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{close,0x80264290},&calls,1u<<20);
                if(cut||calls.count!=unsigned(paid)||(paid&&(calls.caller!=site||calls.arguments[0]!=owner||
                   calls.arguments[1]!=key||calls.arguments[2]!=inlet.gpr[5]))||
                   word(scene+168)!=counters[0]+1||word(scene+172)!=counters[1]+1||word(scene+176)!=counters[2]+1||
                   word(owner+0x5B4)!=(held?0x200u:0)||word(owner+0x5BC)!=(fresh?0x200u:0)||
                   word(fighter(0)+0x5B4)||word(fighter(0)+0x5BC)||half(fighter(0)+0x774)!=10)
                    fail("B sequence did not complete the joined actor and world passes");
                const unsigned attacks=half(attack_count),receivers=half(contact::receiver_count);
                if(attacks>shapes.size()||receivers!=18+attacks)fail("B sequence left the two-shape bound");
                unsigned active=0,published=0,pose_mask=0,parent_mask=0;
                for(auto cell:carriers)if(byte(cell)){
                    const auto pose=byte(cell+0x13),visual=word(cell+0xE0);
                    if(byte(cell+0x10)!=41||byte(cell+0x11)!=key||word(cell+0x8C)!=owner||
                       word(cell+0x90)!=owner||half(cell+0x1C6)!=1||(remote?(pose!=11&&pose!=12):pose!=10)||
                       visual<0x81066000||visual>=0x81066000+44*64||word(visual+20)!=(remote?5:3))
                        fail("B sequence carrier lost type, pose, owner, record, or its own HP");
                    ++active;
                    pose_mask|=1u<<(pose-10);
                }
                for(auto cell:shapes)if(byte(cell)){
                    const auto object=word(cell+0x20),bank=word(owner+0x3FC);
                    const auto descriptor=word(cell+0x28);
                    const unsigned parent_bit=object==carriers[0]?1:object==carriers[1]?2:0;
                    if(!parent_bit||(parent_mask&parent_bit)||!byte(object)||
                       word(cell+0x24)!=owner||descriptor!=bank+(remote?3440:3360)||(half(descriptor+2)&3)!=3)
                        fail("B sequence shape left its original parent or owner bank");
                    parent_mask|=parent_bit;
                    unsigned out=0,in=0;
                    for(unsigned j=0;j<attacks;++j)out+=word(attack_list+4*j)==cell;
                    for(unsigned j=0;j<receivers;++j)in+=word(contact::receiver_registry+4*j)==cell;
                    if(out!=1||in!=1)fail("B sequence shape was not shared exactly once in both lists");
                    ++published;
                }
                if(published!=attacks||published>active)fail("B sequence publication did not match the carrier and shape counts");
                for(unsigned seat=0;seat<2;++seat){
                    const auto body=fighter(seat);
                    if(half(body+0x1C6)!=hp[seat]||word(body+0x418)||word(body+0x41C)||half(body+0x20C))
                        fail("B sequence changed body HP, credit, or contact history");
                }
                std::printf("b-sequence-visit: %04X %u %u %u %u %08X %08X %08X %08X %u %u %u %u %u %u %u %u %u %u\n",
                            model,path,i+1,unsigned(held),unsigned(fresh),incoming_rate,before_clock,hook.samples[0],word(owner+0x694),
                            before_stock,inlet_stock,half(owner+0x774),calls.count,paid?calls.arguments[2]:0,
                            active,published,pose_mask,half(contact::free_count+6),half(contact::free_count+8));
            }
        }
    }
    void world_b_flight(unsigned opening){
        constexpr u32 owner=fighter(1),stock=owner+0x774;
        const unsigned model=remote?0x0107:0x0106,cap=remote?8:10,key=remote?3:2;
        const unsigned pose=remote?12:10,countdown=remote?600:180;
        if(opening!=174||half(stock)!=cap||half(contact::receiver_count)!=18||word(bomb_bucket)||
           word(contact::free_head+12)||word(contact::free_head+16)||gqr[5]!=0x00070007)
            fail("Bomber flight needs the exact open normal bodies and empty effect pools");
        at(stage)[0]=at(stage+8)[0]=1;
        at(bomb+2)[0]=3;at(bomb_shape+2)[0]=4;
        store(contact::free_head+12,bomb);store(contact::free_tail+12,bomb);store16(contact::free_count+6,1);
        store(contact::free_head+16,bomb_shape);store(contact::free_tail+16,bomb_shape);store16(contact::free_count+8,1);
        std::printf("bomber-flight-open: %04X %u %u %u %08X\n",model,opening,cap,half(contact::receiver_count),gqr[5]);
        for(unsigned n=1;n<=160;++n){
            store(pad+32,n==1?0x200:0);
            const auto stop=n==52?retail_bomber_flight::controls(mod,ram,seeded_cpu(),model,bomb,stage):
                                  retail_bomber_flight::StopState{};
            const std::array counters{word(scene+168),word(scene+172),word(scene+176)};
            auto cpu=seeded_cpu();CallObservation placement{factory};
            const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&placement,1u<<20);
            if(cut||word(scene+168)!=counters[0]+1||word(scene+172)!=counters[1]+1||word(scene+176)!=counters[2]+1||
               placement.count!=unsigned(n==1)||(n==1&&(placement.caller!=(remote?0x801305E8u:0x80130580u)||
                  placement.arguments[0]!=owner||placement.arguments[1]!=key||placement.arguments[2]!=pose)))
                fail("Bomber flight did not return through the original paid-input and world schedule");
            if(word(bomb_bucket)!=bomb||!byte(bomb)||byte(bomb+0x10)!=41||byte(bomb+0x11)!=key||byte(bomb+0x13)!=pose||
               byte(bomb+0x18)!=1||byte(bomb+0x19)>1||word(bomb+0x90)!=owner||half(bomb+0x1C6)!=1||
               half(bomb+0x152)!=countdown-n+1||word(owner+0x5BC)!=(n==1?0x200u:0u)||half(stock)!=cap-1||
               half(fighter(0)+0x1C6)!=180||half(owner+0x1C6)!=220||word(owner+0x418)||word(owner+0x41C)||word(owner+0x42C)||
               half(contact::free_count+6)||half(contact::free_count+8)||
               !byte(bomb_shape)||word(bomb_shape+0x20)!=bomb||word(bomb_shape+0x24)!=owner||
               word(bomb_shape+0x28)!=word(owner+0x3FC)+(remote?3440u:3360u)||
               half(attack_count)!=1||word(attack_list)!=bomb_shape||half(contact::receiver_count)!=19)
                fail("Bomber flight lost its clock, carrier, body, shape or stock ownership");
            unsigned receiving=0;
            for(unsigned i=0;i<half(contact::receiver_count);++i)
                receiving+=word(contact::receiver_registry+4*i)==bomb_shape;
            if(receiving!=1)fail("Bomber flight parent did not keep its ordinary receiving publication");
            if(n==52&&(stop.y!=word(bomb+0x24)||stop.anchor_y!=word(bomb+0x148)||
                       stop.min_y!=word(bomb+0x154)||stop.angle!=half(bomb+0x150)))
                fail("Bomber stop callback does not match the retained coordinator");
            const auto kind=word(bomb_shape+0x58);
            if(kind!=0&&kind!=2)fail("Bomber flight published an unsupported effective kind");
            std::printf("bomber-flight-visit: %04X %u %u %u %04X %08X",model,n,half(bomb+0x152),byte(bomb+0x19),
                        half(bomb+0x150),word(bomb+0x44));
            for(u32 field:{0x20u,0x38u,0x144u})
                for(unsigned k=0;k<3;++k)std::printf(" %08X",word(bomb+field+4*k));
            std::printf(" %08X",word(bomb+0x154));
            for(unsigned k=0;k<3;++k)std::printf(" %08X",word(bomb_shape+0x64+4*k));
            std::printf(" %08X %08X %u",word(bomb_shape+0x88),word(bomb_shape+0x7C),kind);
            if(kind==2)for(u32 field:{0x8Cu,0x98u})
                for(unsigned k=0;k<3;++k)std::printf(" %08X",word(bomb_shape+field+4*k));
            std::putchar('\n');
        }
    }

    void world_remote_x(unsigned opening){
        constexpr u32 owner=fighter(1),stock=owner+0x774,latch=owner+0x6F7,clock=owner+0x694;
        constexpr u32 cap=8,b_button=0x200,x_button=0x400;
        constexpr u32 debit=0x8006DBE0,return_stock=0x8006DE10;
        constexpr std::array<u32,3> cells{bomb,child,next_area},shapes{bomb_shape,child_shape,next_shape};
        constexpr u32 command_site=0x800E0AAC;
        const auto initial=ram;
        if(opening!=174||word(owner+0x4B0)!=0x80336060||half(stock)!=cap||word(clock)||byte(latch)||
           word(owner+0x5B4)||word(owner+0x5BC)||word(archive::source_globals)!=common_view_owner||
           word(scene+152)!=common_hits||word(bomb_bucket)||half(contact::receiver_count)!=18||
           word(fighter(0)+0x20)!=0x43160000||word(owner+0x20)!=0x43E10000||
           word(fighter(0)+0x28)!=word(owner+0x28)||gqr[5]!=0x00070007)
            fail("Remote X needs the exact open normal actors and relocated common bank");
        std::printf("remote-x-open: %u %08X %u %u %08X\n",opening,word(owner+0x4B0),half(stock),
                    half(contact::receiver_count),gqr[5]);
        const auto offer=[&](const std::array<u32,3>& order,unsigned count,unsigned kind){
            if(count>order.size()||half(contact::free_count+2*kind)||word(contact::free_head+4*kind))
                fail("Remote X test pool is not empty or bounded");
            for(unsigned i=0;i<count;++i){
                at(order[i]+2)[0]=u8(kind);
                store(order[i]+4,i+1<count?order[i+1]:0);
            }
            if(count){
                store(contact::free_head+4*kind,order[0]);store(contact::free_tail+4*kind,order[count-1]);
                store16(contact::free_count+2*kind,u16(count));
            }
        };
        const auto world=[&](CallObservation& seen){
            const std::array counters{word(scene+168),word(scene+172),word(scene+176)};
            auto cpu=seeded_cpu();
            const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&seen,1u<<20);
            if(cut||word(scene+168)!=counters[0]+1||word(scene+172)!=counters[1]+1||word(scene+176)!=counters[2]+1)
                fail("Remote X did not complete the original coordinator");
        };
        const auto listed=[&](u32 address,unsigned count,u32 shape_id){
            unsigned n=0;for(unsigned i=0;i<count;++i)n+=word(address+4*i)==shape_id;return n;
        };
        for(unsigned path=0;path<6;++path){
            ram=initial;
            at(stage)[0]=at(stage+8)[0]=1;
            const bool reverse=path==2||path==4||path==5;
            const std::array order{cells[reverse?1:0],cells[reverse?0:1],cells[2]};
            const unsigned carrier_budget=path==0?0:2+unsigned(path!=2),shape_budget=path==0?0:2+unsigned(path!=4);
            offer(order,carrier_budget,3);offer(shapes,shape_budget,4);
            const auto first=order[0],second=order[1];
            if(path)for(unsigned n=1;n<=6;++n){
                const bool fresh=n==1||n==6;
                store(pad+32,fresh?b_button:0);
                CallObservation paid{factory};
                paid.sample=[](const CPUState& cpu){
                    const auto* p=cpu.ram+(stock-GC_RAM_BASE);
                    return u32(p[0])*256+p[1];
                };
                world(paid);
                const unsigned count=n==6?2:1;
                if(paid.count!=unsigned(fresh)||(fresh&&(paid.caller!=0x801305E8||paid.arguments[0]!=owner||
                   paid.arguments[1]!=3||paid.arguments[2]!=13-count||paid.samples[0]!=cap-count))||
                   half(stock)!=cap-count||byte(latch)||word(owner+0x5BC)!=(fresh?b_button:0)||
                   half(attack_count)!=count||half(contact::receiver_count)!=18+count)
                    fail("Remote X did not retain the two ordinary placements that fund its command");
                for(unsigned i=0;i<count;++i){
                    const auto parent=order[i],cell=shapes[i];
                    if(byte(parent)!=1||byte(parent+0x18)!=1||byte(parent+0x10)!=41||byte(parent+0x11)!=3||
                       byte(parent+0x13)!=12-i||word(parent+0x90)!=owner||half(parent+0x1C6)!=1||
                       word(cell+0x20)!=parent||word(cell+0x24)!=owner||word(cell+0x28)!=word(owner+0x3FC)+3440||
                       listed(attack_list,count,cell)!=1||listed(contact::receiver_registry,18+count,cell)!=1)
                        fail("Remote X prelude lost an original paid carrier's two-role shape or pose");
                }
            }
            if(path&&(word(bomb_bucket)!=first||word(first+8)!=second||word(second+4)!=first||
                      word(clock)!=0x40A00000||byte(latch)))
                fail("two naturally paid Remote carriers did not retain their insertion order or clock");
            if(path==3){
                // Offer just the first free descriptor (a child needs two).
                // This touches only the unowned pool, never actor or parent state.
                const auto head=word(pools+12);
                if(half(pools+18)<2||head<0x81066000||head>=0x81066000+44*64||!word(head))
                    fail("Remote descriptor refusal needs a real non-empty free chain");
                store(head,0);store16(pools+18,1);
            }
            std::printf("remote-x-ready: %u %u %u %u %u %u %u %u %u\n",path,unsigned(reverse),carrier_budget,shape_budget,
                        half(stock),path?half(first+0x152):0,path?half(second+0x152):0,half(pools+18),half(attack_count));
            const unsigned visits=path==0?2:path==2?7:3;
            for(unsigned n=1;n<=visits;++n){
                const bool held=n!=4,fresh=n==1||n==5;
                const unsigned before=half(stock);
                store(pad+32,held?x_button:0);
                auto fork=ram;
                auto cpu=seeded_cpu();
                CallObservation spent{debit};
                const auto actor_cut=mod.run_to_or_return(cpu,fork,scheduler::dispatch,{body_pass_end,factory,0x80264290},
                                                          &spent,1u<<20);
                const unsigned latched=contact::at(fork,latch)[0],tail_stock=contact::half(fork,stock);
                const auto tail_clock=be32(contact::at(fork,clock));
                if(actor_cut!=body_pass_end||cpu.lr!=0x80029490||spent.count||tail_stock!=before||
                   be32(contact::at(fork,owner+0x5BC))!=(fresh?x_button:0))
                    fail("Remote X actor pass attempted a debit, a B factory, or left the normal input edge");
                // Audit the writer using the same inlet as the retained world visit.
                fork=ram;cpu=seeded_cpu();
                CallObservation returned{return_stock};
                returned.sample=[](const CPUState& state){
                    const auto* p=state.ram+(stock-GC_RAM_BASE);
                    return u32(p[0])*256+p[1];
                };
                const auto return_cut=mod.run_to_or_return(cpu,fork,scheduler::dispatch,{0x80264290},&returned,1u<<20);
                if(return_cut||returned.count>1||(returned.count&&(returned.caller!=0x800E0E7C||
                   returned.arguments[0]!=owner||returned.arguments[1]||returned.samples[0]!=before)))
                    fail("Remote X did not return exactly to the original owner's channel 0");
                const auto returned_stock=contact::half(fork,stock);
                fork=ram;cpu=seeded_cpu();
                CallObservation hp_writes{contact::hp_write};
                hp_writes.sample=sample_hp;
                const auto hp_cut=mod.run_to_or_return(cpu,fork,scheduler::dispatch,{0x80264290},&hp_writes,1u<<20);
                if(hp_cut||hp_writes.count>1||(hp_writes.count&&(hp_writes.caller!=0x8002F1D8||hp_writes.arguments[0]!=owner)))
                    fail("Remote X exceeded the bounded self-contact observation");
                CallObservation request{area_factory};
                request.sample=[](const CPUState& state){
                    const auto u8at=[&](u32 a){return u32(state.ram[a-GC_RAM_BASE]);};
                    return (u8at(latch)<<24)|(u8at(contact::free_count+7)<<16)|(u8at(pools+19)<<8)|u8at(contact::free_count+9);
                };
                world(request);
                const auto parent=request.count?request.arguments[0]:0;
                const unsigned selected=parent==first?1:parent==second?2:0;
                if(word(owner+0x5B4)!=(held?x_button:0)||word(owner+0x5BC)!=(fresh?x_button:0)||
                   word(fighter(0)+0x5B4)||word(fighter(0)+0x5BC)||half(fighter(0)+0x774)!=10||
                   half(stock)!=before+returned.count||half(stock)!=returned_stock||byte(latch)||word(clock)!=tail_clock||
                   request.count>1||(request.count&&(!selected||request.caller!=command_site||request.arguments[1]!=parent+0x20||
                   request.arguments[2]!=20||request.samples[0]>>24||byte(parent+0x18)!=2)))
                    fail("Remote X did not consume a single command before the selected parent's key-20 request");
                if(half(attack_count)>3||half(contact::receiver_count)>20)
                    fail("Remote X exceeded the declared shape/list scope");
                unsigned area_cell=0,area_phase=0,bound=0,published=0;
                for(unsigned i=0;i<cells.size();++i)if(byte(cells[i])&&byte(cells[i]+0x10)==5){
                    const auto child_cell=cells[i];
                    if(area_cell||byte(child_cell+0x11)!=20||word(child_cell+0x90)!=owner||
                       word(child_cell+0x8C)!=(path==2?second:first))
                        fail("Remote area did not retain an exact parent and paying owner");
                    area_cell=i+1;area_phase=byte(child_cell+0x18);
                    for(auto cell:shapes)if(byte(cell)&&word(cell+0x20)==child_cell){
                        if(bound++||word(cell+0x24)!=owner||word(cell+0x28)!=common_hits+0x400+247*80||
                           word(cell+0x2C)!=0x802C4760||byte(cell+0x14)!=180||
                           listed(contact::receiver_registry,half(contact::receiver_count),cell))
                            fail("Remote child shape left the exact common attack-only group 180");
                        published=listed(attack_list,half(attack_count),cell);
                    }
                }
                const auto live_phase=[&](u32 pos){return byte(pos)&&byte(pos+0x10)==41?unsigned(byte(pos+0x18)):0u;};
                for(unsigned i=0;i<2;++i){
                    const auto cell=shapes[i],parent=order[i];
                    const bool live=live_phase(parent)==1,bound_to_parent=byte(cell)&&word(cell+0x20)==parent&&
                        word(cell+0x28)==word(owner+0x3FC)+3440;
                    if(live!=bound_to_parent||(live&&(word(cell+0x24)!=owner||
                       listed(attack_list,half(attack_count),cell)!=1||listed(contact::receiver_registry,half(contact::receiver_count),cell)!=1)))
                        fail("Remote X removed the wrong parent shape or changed its two-role publication");
                }
                const unsigned loss=unsigned(hp[1])-half(owner+0x1C6);
                if(loss>hp[1]||half(owner+0x1C6)!=contact::half(fork,owner+0x1C6)||half(fighter(0)+0x1C6)!=hp[0]||
                   word(owner+0x418)||word(owner+0x42C)||word(owner+0x41C)!=loss||word(fighter(0)+0x41C))
                    fail("Remote X contact crossed the observed self-HP and received ledger");
                std::printf("remote-x-visit: %u %u %u %u %08X %u %u %u %u %u %08X %u %u %u %u %u %u %u %u %u %u\n",
                            path,n,unsigned(held),unsigned(fresh),tail_clock,latched,before,half(stock),
                            returned.count,selected,request.samples[0],live_phase(first),live_phase(second),area_cell,area_phase,
                            bound,published,half(attack_count),half(contact::receiver_count),half(fighter(0)+0x1C6),half(owner+0x1C6));
                if(hp_writes.count){
                    if(!published||!area_cell||hp_writes.samples[0]!=hp[1]||hp_writes.arguments[1]!=loss||
                       half(owner+0x20C)!=half(cells[area_cell-1]+0x26C))
                        fail("Remote X self request did not name the published key-20 area's accepted token");
                    std::printf("remote-x-self: %u %u %08X %u %u %u %u\n",path,n,hp_writes.caller,hp_writes.arguments[1],
                                hp_writes.samples[0],half(owner+0x1C6),half(owner+0x20C));
                }
            }
        }
    }
    void world_remote_area_policy(Run mode){
        constexpr std::array<u16,3> expected_models{0x000A,0x0107,0x0807},health{180,220,60};
        constexpr std::array<u8,3> teams{0,1,1};
        constexpr u32 owner=fighter(1),stock=owner+0x774,common=common_view_owner+32;
        unsigned opening=0;
        for(unsigned n=1;n<=210;++n){
            auto cpu=seeded_cpu();CallObservation bodies{present_body};
            const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{body_pass_end,0x80264290},&bodies,1u<<20);
            if(cut!=body_pass_end||cpu.lr!=0x80029490||bodies.count!=3)
                fail("Remote area team did not complete all three source actor prefixes");
            call(0x8008A28C);call(0x80089AEC);
            if(byte(scene+69)==4){opening=n;break;}
        }
        const auto receivers=half(contact::receiver_count),free_views=half(pools+18);
        if(opening!=174||word(archive::source_globals)!=common||word(scene+152)!=common_hits||half(stock)!=8||
           !receivers||receivers>32||half(contact::free_count+6)||half(contact::free_count+8)||word(bomb_bucket)){
            std::fprintf(stderr,"area open=%u common=%08X bank=%08X stock=%u receiving=%u free=%u/%u bucket=%08X\n",
                         opening,word(archive::source_globals),word(scene+152),half(stock),receivers,
                         half(contact::free_count+6),half(contact::free_count+8),word(bomb_bucket));
            fail("Remote team fixture needs a clean open source scene and empty effect pools");
        }
        std::printf("remote-area-open: %u %u %u %08X\n",opening,receivers,free_views,gqr[5]);
        for(unsigned i=0;i<3;++i){
            const auto body=fighter(i);
            if(half(body+0x3E8)!=expected_models[i]||half(body+0x1C6)!=health[i]||f(i,0x88)!=teams[i]||
               f(i,0x18)!=1||f(i,0x3E6)||f(i,0x3F0)!=1||word(body+0x3FC)!=word(scene+128+4*i)||
               word(body+0x5BC)||word(body+0x5B4)||word(body+0x418)||word(body+0x41C)||word(body+0x42C))
                fail("Remote team fixture did not retain the declared normal bodies, teams and stock");
            std::printf("remote-area-body: %u %04X %u %u %08X %08X %08X\n",i,half(body+0x3E8),f(i,0x88),half(body+0x1C6),
                        word(body+0x20),word(body+0x24),word(body+0x28));
        }
        if(idle_pose_world(mode)){
            at(stage)[0]=at(stage+8)[0]=1;
            retail_remote_idle_pose::neutral_series(mod,ram,seeded_cpu(),owner,scene);
        }
        if(mode!=Run::remote_area_policy){remote_area_policy_arm(receivers,free_views,true,mode);return;}
        const auto saved=ram;
        remote_area_policy_arm(receivers,free_views,false);
        ram=saved;
        remote_area_policy_arm(receivers,free_views,true);
    }
    void remote_area_policy_arm(unsigned receivers,unsigned free_views,bool sibling,Run mode=Run::remote_area_policy){
        constexpr std::array<u16,3> health{180,220,60};
        constexpr u32 owner=fighter(1),stock=owner+0x774,common=common_view_owner+32;
        constexpr std::array<u32,3> cells{bomb,child,next_area},shapes{bomb_shape,child_shape,next_shape};
        constexpr u32 amount=0x802C49E8,descriptor=common_hits+0x400+247*80;
        const u32 area=sibling?next_area:child,area_shape=sibling?next_shape:child_shape;
        const unsigned area_token=sibling?3:2;
        const auto seat=[](u32 body){
            for(unsigned i=0;i<3;++i)if(body==fighter(i))return i;
            fail("Remote area effect crossed the loaded actor and single sibling scope");
        };
        at(stage)[0]=at(stage+8)[0]=1;
        for(unsigned i=0;i<3;++i){
            at(cells[i]+2)[0]=3;at(shapes[i]+2)[0]=4;
            store(cells[i]+4,i+1<3?cells[i+1]:0);store(shapes[i]+4,i+1<3?shapes[i+1]:0);
        }
        store(contact::free_head+12,cells[0]);store(contact::free_tail+12,cells[2]);store16(contact::free_count+6,3);
        store(contact::free_head+16,shapes[0]);store(contact::free_tail+16,shapes[2]);store16(contact::free_count+8,3);
        const auto step=[&](CallObservation& seen){
            const std::array before{word(scene+168),word(scene+172),word(scene+176)};
            auto cpu=seeded_cpu();
            const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&seen,1u<<20);
            if(cut||word(scene+168)!=before[0]+1||word(scene+172)!=before[1]+1||word(scene+176)!=before[2]+1)
                fail("Remote team area left the original coordinator before returning");
        };
        for(unsigned n=1;n<=6;++n){
            const bool later=sibling&&n==6,fresh=n==1||later;
            store(pad+32,fresh?0x200:0);
            if(area_geometry_world(mode)&&fresh)
                retail_remote_area_geometry::launch(mod,ram,seeded_cpu(),owner,later?child:bomb,n,
                    mode==Run::remote_launch_basis||idle_pose_world(mode),idle_pose_world(mode),
                    spring_pose_world(mode),mode==Run::remote_leg_pose);
            CallObservation placement{factory};
            step(placement);
            if(placement.count!=unsigned(fresh)||(fresh&&(placement.caller!=0x801305E8||placement.arguments[0]!=owner||
               placement.arguments[1]!=3||placement.arguments[2]!=(later?11:12)))||
               half(stock)!=7-unsigned(later)||half(attack_count)!=1+unsigned(later))
                fail("Remote area team changed the natural paid placement prelude");
            for(unsigned i=0;i<3;++i)if(half(fighter(i)+0x1C6)!=health[i]||half(fighter(i)+0x20C))
                fail("Remote team area had an unrelated parent hit before X");
            if(area_geometry_world(mode)){
                retail_remote_area_geometry::parent(ram,bomb,n,1);
                if(later)retail_remote_area_geometry::parent(ram,child,n,2);
            }
        }
        if(word(bomb_bucket)!=bomb||word(bomb+8)!=(sibling?child:0)||
           half(contact::receiver_count)!=receivers+1+unsigned(sibling))
            fail("Remote team area did not retain the selected paid parent shapes");
        std::printf("remote-area-ready: %u %u %u %u %u\n",unsigned(sibling),half(stock),half(bomb+0x152),
                    sibling?half(child+0x152):0,half(pools+18));
        if(mode==Run::tau_idle_pose)retail_tau_idle_pose::series(mod,ram,seeded_cpu(),scene);
        bool relabelled=false,retired=false;
        unsigned accepted_seats=0;
        for(unsigned n=1;n<=60;++n){
            store(pad+32,n==1?0x400:0);
            const bool look_lifetime=mode==Run::remote_look_lifetime;
            const bool body_heading=mode==Run::remote_body_heading&&retail_remote_body_heading::watched(n);
            const auto previous=n<=18||look_lifetime||body_heading?ram:std::vector<u8>{};
            CallObservation hits{contact::hp_write};
            hits.sample=[](const CPUState& state){
                const auto target=state.gpr[3];
                if(target!=fighter(0)&&target!=fighter(1)&&target!=fighter(2)&&target!=child)
                    fail("Remote area HP writer reached an unpublished recipient");
                const auto* p=state.ram+(target+0x1C6-GC_RAM_BASE);
                return u32(p[0])*256+p[1];
            };
            step(hits);
            if(post_hit_world(mode))retail_remote_post_hit::after_visit(ram,n);
            if(look_world(mode)&&retail_remote_look_carry::watched(n))
                retail_remote_look_carry::observe(mod,previous,ram,seeded_cpu(),n,mode==Run::remote_look_inlets);
            if(look_lifetime)retail_remote_look_lifetime::observe(mod,previous,ram,seeded_cpu(),n);
            if(body_heading)retail_remote_body_heading::observe(mod,previous,ram,seeded_cpu(),n);
            const bool bound=byte(area_shape);
            unsigned published=0;
            if(half(attack_count)>1+unsigned(sibling)||half(contact::receiver_count)!=receivers+unsigned(sibling))
                fail("Remote key-20 area exceeded its attack/receiver publication scope");
            for(unsigned i=0;i<half(attack_count);++i)published+=word(attack_list+4*i)==area_shape;
            for(unsigned i=0;i<half(contact::receiver_count);++i)if(word(contact::receiver_registry+4*i)==area_shape)
                fail("key-20 area appeared as an ordinary receiver");
            const auto phase=byte(area)?byte(area+0x18):0;
            const auto token=half(area+0x26C);
            if(published>1||(published&&!bound)||(bound&&(word(area_shape+0x20)!=area||
               word(area_shape+0x24)!=owner||word(area_shape+0x28)!=descriptor||word(area_shape+0x2C)!=0x802C4760||
               byte(area_shape+0x14)!=180||byte(area_shape+0x11)!=27))||
               (phase&&(byte(area+0x10)!=5||byte(area+0x11)!=20||word(area+0x8C)!=bomb||
                        word(area+0x90)!=owner||token!=area_token))||
               (sibling&&(!byte(child)||byte(child+0x18)!=1||!byte(child_shape)))||byte(owner+0x6F7)||
               word(owner+0x5BC)!=(n==1?0x400u:0u)||
               half(stock)!=8-unsigned(n==1)-unsigned(sibling)||hits.count>4||(hits.count&&(hits.caller!=0x8002F1D8||!published)))
                fail("Remote key-20 observation crossed its parent, sibling, stock or hit boundary");
            std::printf("remote-area-visit: %u %u %u %u %u %08X %u %u %u\n",n,half(stock),
                        byte(bomb)?byte(bomb+0x18):0,phase,published,bound?word(area_shape+0x7C):0,
                        half(contact::free_count+6),half(contact::free_count+8),half(pools+18));
            if(n==1){
                const auto visual=word(area+0xE0);
                if(phase!=1||!bound||published||visual<0x81066000||visual>=0x81066000+44*96||word(visual+20)!=22||
                   std::memcmp(at(area+0x20),at(bomb+0x20),12))
                    fail("Remote X did not open its attack-only child at the real parent root and view record");
                std::printf("remote-area-root: %08X %08X %08X %u %u\n",
                            word(area+0x20),word(area+0x24),word(area+0x28),word(visual+20),token);
            }
            if(hits.count){
                auto pair=previous;
                auto inlet=seeded_cpu();
                if(pair.empty()||mod.run_to_or_return(inlet,pair,scheduler::dispatch,{contact::pair_pass,0x80264290},nullptr,1u<<20)!=contact::pair_pass)
                    fail("Remote area hit did not come from the source pair pass");
                if(area_geometry_world(mode)&&(n==2||n==3))
                    retail_remote_area_geometry::probe(mod,pair,inlet,n,area_shape,child_shape,mode==Run::remote_area_receivers,
                                                        terminal_pose_world(mode),mode==Run::remote_broad_history);
                if(mode==Run::remote_pose_stages&&(n==2||n==3))
                    retail_remote_pose_stages::observe(mod,previous,pair,seeded_cpu(),n);
                if(mode==Run::tau_idle_pose&&(n==2||n==3))
                    retail_tau_idle_pose::observe(mod,previous,pair,seeded_cpu(),n);
                 if(post_hit_world(mode)&&(n==2||n==3))
                     retail_remote_post_hit::pair(mod,previous,pair,inlet,ram,n,n==2?1:2);
                 if(mode==Run::remote_area_reaction&&(n==2||n==3))
                     retail_remote_area_reaction::probe(mod,pair,inlet,ram,n,n==2?1:2,area_shape);
                if(mode==Run::remote_area_damage&&hits.count==1&&(n==2||n==3||(n==5&&sibling)))
                    retail_remote_area_damage::probe(mod,pair,inlet,ram,n,area_shape,hits.first_arguments[0],hits.second_arguments[0]);
                bool struck_sibling=false;
                for(unsigned j=0;j<hits.count;++j){
                    const auto body=hits.first_arguments[j],loss=hits.second_arguments[j];
                    if(sibling&&body==child){
                        if(struck_sibling||hits.samples[j]!=1||half(child+0x1C6)||!loss)
                            fail("key-20 sibling contact did not consume the original parent HP");
                        struck_sibling=true;
                        std::printf("remote-area-sibling-hit: %u %u %u %u %u %u\n",n,loss,half(child+0x1C6),byte(child+0x1DA),
                                    word(owner+0x418),word(owner+0x42C));
                        continue;
                    }
                    const auto i=seat(body);
                    if((accepted_seats&(1u<<i))||!loss||hits.samples[j]!=health[i]||half(body+0x20C)!=token||
                       half(body+0x1C6)+loss!=health[i]||
                       word(body+0x41C)!=loss||word(body+0x420)||word(body+0x424))
                        fail("Remote key-20 hit did not keep independent token, HP and receiver credit");
                    accepted_seats|=1u<<i;
                    std::printf("remote-area-hit: %u %u %u %u %u %u\n",n,i,loss,half(body+0x1C6),word(owner+0x418),word(owner+0x42C));
                }
                // Observe the exact amount attached to every retained HP writer.
                {
                    auto fork=pair;auto sample=inlet;
                    CallObservation amounts{contact::amount_entry};
                    mod.run_observed(sample,fork,contact::pair_pass,amounts,1u<<20);
                    if(amounts.count!=hits.count||amounts.caller!=0x8002F108)
                        fail("Remote key-20 amount fork did not retain the same accepted hits");
                    for(unsigned i=0;i<hits.count;++i)
                        if(amounts.first_arguments[i]!=amount||amounts.second_arguments[i]!=area||
                           amounts.third_arguments[i]!=hits.first_arguments[i])
                            fail("Remote key-20 HP writer used a different collision row or owner");
                }
                if(struck_sibling){
                    if(area_geometry_world(mode))retail_remote_area_geometry::parent(ram,child,6+n,2);
                    if(mode!=Run::remote_area_policy)probe_remote_area_cascade(n,receivers,free_views,mode);
                    return;
                }
                if(!sibling&&!relabelled&&(accepted_seats&4)){
                    // Same exact published geometry and pair inlet; only the
                    // Tau receiver's relation changes in this discarded fork.
                    contact::at(pair,fighter(2)+0x88)[0]=0;
                    auto sample=inlet;CallObservation changed{contact::hp_write};
                    mod.run_observed(sample,pair,contact::pair_pass,changed,1u<<20);
                    if(changed.count!=hits.count||changed.caller!=hits.caller)
                        fail("Remote area relation probe changed the set of visible recipients");
                    for(unsigned i=0;i<hits.count;++i){
                        if(changed.first_arguments[i]!=hits.first_arguments[i]||
                           (changed.first_arguments[i]!=fighter(2)&&changed.second_arguments[i]!=hits.second_arguments[i]))
                            fail("Remote area relation probe changed an unrelated hit");
                        if(changed.first_arguments[i]==fighter(2))
                            std::printf("remote-area-opponent-fork: %u %u %u %u %u %u\n",n,2,changed.second_arguments[i],
                                        contact::half(pair,fighter(2)+0x1C6),
                                        be32(contact::at(pair,owner+0x418)),be32(contact::at(pair,owner+0x42C)));
                    }
                    relabelled=true;
                }
            }
            if(n>3&&!phase){
                if(sibling||bound||published||half(contact::free_count+6)!=3||half(contact::free_count+8)!=3||
                   half(pools+18)!=free_views||word(archive::source_globals)!=common||byte(bomb))
                    fail("Remote area did not return its own resources after the single-parent replay");
                retired=true;
                break;
            }
        }
        if(!retired||!relabelled||accepted_seats!=7)fail("Remote area did not reach all three contacts and return boundary");
    }
    void probe_remote_area_cascade(unsigned struck,unsigned receivers,unsigned free_views,Run mode){
        constexpr u32 owner=fighter(1),stock=owner+0x774,common=common_view_owner+32,latch=owner+0x6F7;
        constexpr u32 descriptor=common_hits+0x400+247*80,amount=0x802C49E8;
        constexpr std::array<u32,3> bodies{fighter(0),fighter(1),fighter(2)};
        if(struck!=5||half(stock)!=7||byte(child+0x18)!=1||half(child+0x1C6)||byte(child+0x1DA)!=1||
           half(child+0x20C)!=3||half(child+0x26C)!=2||half(next_area+0x26C)!=3||
           !byte(child_shape)||!byte(next_shape)||byte(bomb)||byte(bomb_shape)||
           word(contact::free_head+12)!=bomb||word(contact::free_head+16)!=bomb_shape||
           word(contact::free_tail+12)!=bomb||word(contact::free_tail+16)!=bomb_shape||
           word(bomb+4)||word(bomb_shape+4)||half(contact::free_count+6)!=1||half(contact::free_count+8)!=1||
           half(pools+18)!=free_views-3||word(owner+0x418)||word(owner+0x42C)!=4)
            fail("Remote cascade needs the exact completed zero-HP sibling inlet");
        std::printf("remote-cascade-inlet: %u %u %u %u %u %u %u\n",struck,half(stock),half(child+0x152),
                    half(child+0x20C),half(child+0x26C),byte(child+0x1DA),half(pools+18));
        const auto saved=ram;
        for(unsigned arm=0;arm<5;++arm){
            ram=saved;
            const bool without_cell=arm==1,without_views=arm==2,without_shape=arm==3,fresh_x=arm==4;
            const bool allocated=!without_cell&&!without_views,bound=allocated&&!without_shape;
            if(without_cell){
                store(contact::free_head+12,0);store(contact::free_tail+12,0);store16(contact::free_count+6,0);
            }
            if(without_views){
                const auto free=word(pools+12);
                if(free<0x81066000||free>=0x81066000+44*96||!word(free))fail("no spare view descriptor to retain");
                store(free,0);store16(pools+18,1);
            }
            if(without_shape){
                store(contact::free_head+16,0);store(contact::free_tail+16,0);store16(contact::free_count+8,0);
            }
            std::array before_hp{180u,216u,56u};
            std::array credited{0u,4u};
            std::array tokens_seen{6u,0u}; // the first area already hit self and the allied body
            for(unsigned n=struck+1;n<=(bound?56u:51u);++n){
                store(pad+32,fresh_x&&n==6?0x400:0);
                const bool watch_landing=landing_world(mode)&&arm==0&&retail_remote_landing::watched(n);
                const bool look_lifetime=mode==Run::remote_look_lifetime&&arm==0;
                const bool body_heading=mode==Run::remote_body_heading&&arm==0&&retail_remote_body_heading::watched(n);
                const auto previous=n<=23||watch_landing||look_lifetime||body_heading?ram:std::vector<u8>{};
                if(n==6){
                    auto fork=ram;
                    auto edge=seeded_cpu();
                    const auto body=mod.run_to_or_return(edge,fork,scheduler::dispatch,{body_pass_end,0x80264290},nullptr,1u<<20);
                    const unsigned armed=contact::at(fork,latch)[0];
                    if(body!=body_pass_end||edge.lr!=0x80029490||contact::half(fork,stock)!=7||
                       be32(contact::at(fork,owner+0x5BC))!=(fresh_x?0x400u:0u)||armed>1)
                        fail("Remote cascade actor input did not reach its terminal-ready pass");
                    fork=ram;auto request=seeded_cpu();
                    const auto where=mod.run_to_or_return(request,fork,scheduler::dispatch,{area_factory,0x80264290},nullptr,1u<<20);
                    if(where!=area_factory||(request.lr!=0x800E0B1C&&request.lr!=0x800E0AB0)||request.gpr[3]!=child||
                       request.gpr[4]!=child+0x20||request.gpr[5]!=20||contact::half(fork,child+0x1C6)||
                       !contact::half(fork,child+0x152)||contact::half(fork,stock)!=7||!contact::at(fork,child_shape)[0])
                        fail("Remote sibling did not request its exact key-20 child before releasing its shape");
                    std::printf("remote-cascade-request: %u %u %08X %u %u %u %u %u %u %u\n",arm,n,request.lr-4,request.gpr[5],
                                contact::half(fork,child+0x152),armed,unsigned(contact::at(fork,latch)[0]),
                                contact::half(fork,contact::free_count+6),contact::half(fork,pools+18),contact::half(fork,contact::free_count+8));
                    if(allocated){
                        fork=ram;auto init=seeded_cpu();
                        const auto cut=mod.run_to_or_return(init,fork,scheduler::dispatch,{0x80086084,0x80264290},nullptr,1u<<20);
                        if(cut!=0x80086084||init.gpr[3]!=bomb||!contact::at(fork,child_shape)[0]||!contact::at(fork,next_shape)[0]||
                           !contact::at(fork,child+0x1D8)[0]||contact::half(fork,contact::free_count+8)!=unsigned(bound))
                            fail("Remote cascade child initializer did not retain the sibling and first area shapes");
                        std::printf("remote-cascade-init: %u %u %u\n",arm,n,contact::half(fork,contact::free_count+8));
                    }
                }
                if(n<=8){
                    auto fork=ram;auto cpu=seeded_cpu();CallObservation writer{0x8006DE10};
                    writer.sample=[](const CPUState& state){
                        const auto p=state.ram+(stock-GC_RAM_BASE);return u32(p[0])*256+p[1];
                    };
                    if(mod.run_to_or_return(cpu,fork,scheduler::dispatch,{0x80264290},&writer,1u<<20)||
                       writer.count!=unsigned(n==7)||(writer.count&&(writer.caller!=0x800E0E7C||writer.arguments[0]!=owner||
                       writer.arguments[1]||writer.samples[0]!=7||contact::half(fork,stock)!=8)))
                        fail("Remote cascade did not return the sibling stock at the exact original writer");
                    if(writer.count)std::printf("remote-cascade-stock: %u %u %08X 0 7 8\n",arm,n,writer.caller);
                }
                auto cpu=seeded_cpu();CallObservation hits{contact::hp_write};
                hits.sample=[](const CPUState& state){
                    const auto body=state.gpr[3];
                    if(body!=fighter(0)&&body!=fighter(1)&&body!=fighter(2))fail("Remote cascade hit outside its three bodies");
                    const auto p=state.ram+(body+0x1C6-GC_RAM_BASE);return u32(p[0])*256+p[1];
                };
                const std::array counters{word(scene+168),word(scene+172),word(scene+176)};
                if(mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&hits,1u<<20)||
                   word(scene+168)!=counters[0]+1||word(scene+172)!=counters[1]+1||word(scene+176)!=counters[2]+1||
                   hits.count>6||half(attack_count)>2||half(contact::receiver_count)!=receivers||half(stock)!=(n==6?7:8)||
                   byte(child_shape)||byte(child)!=unsigned(n<=7)||(n<=7&&(half(child+0x1C6)||half(child+0x26C)!=2))||byte(latch))
                    fail("Remote cascade crossed a coordinator, stock, or recipient boundary");
                const auto phase=[&](u32 cell){return byte(cell)?byte(cell+0x18):0;};
                if(post_hit_world(mode)&&arm==0)retail_remote_post_hit::after_visit(ram,n);
                if(look_world(mode)&&arm==0&&retail_remote_look_carry::watched(n))
                    retail_remote_look_carry::observe(mod,previous,ram,seeded_cpu(),n,mode==Run::remote_look_inlets);
                if(watch_landing)retail_remote_landing::observe(mod,previous,ram,seeded_cpu(),n,mode==Run::remote_recovery);
                if(look_lifetime)retail_remote_look_lifetime::observe(mod,previous,ram,seeded_cpu(),n);
                if(body_heading)retail_remote_body_heading::observe(mod,previous,ram,seeded_cpu(),n);
                const auto check_area=[&](u32 cell,u32 shape_id,u32 parent,unsigned token){
                    if(byte(cell)&&(byte(cell+0x10)!=5||byte(cell+0x11)!=20||word(cell+0x8C)!=parent||
                       word(cell+0x90)!=owner||half(cell+0x26C)!=token))
                        fail("Remote cascade area lost distinct caster, parent address or token");
                    if(byte(shape_id)&&(word(shape_id+0x20)!=cell||word(shape_id+0x24)!=owner||word(shape_id+0x28)!=descriptor||
                       word(shape_id+0x2C)!=0x802C4760||byte(shape_id+0x11)!=27||byte(shape_id+0x14)!=180))
                        fail("Remote cascade area lost common descriptor 247 and group 180");
                    unsigned published=0;
                    for(unsigned i=0;i<half(attack_count);++i)published+=word(attack_list+4*i)==shape_id;
                    for(unsigned i=0;i<half(contact::receiver_count);++i)if(word(contact::receiver_registry+4*i)==shape_id)
                        fail("Remote cascade area became an ordinary receiver");
                    if(published>1||(published&&!byte(shape_id)))fail("Remote cascade has a stale or double attack publication");
                    return published;
                };
                const auto first=check_area(next_area,next_shape,bomb,3);
                const auto second=check_area(bomb,bomb_shape,child,bound?4:0);
                if(n==6&&(byte(bomb)!=unsigned(allocated)||byte(bomb_shape)!=unsigned(bound)||second||
                   (allocated&&std::memcmp(at(bomb+0x20),at(child+0x20),12))))
                    fail("Remote cascade allocation or origin did not respect the offered independent resources");
                if(n==6&&bound){
                    const auto visual=word(bomb+0xE0);
                    if(visual<0x81066000||visual>=0x81066000+44*96||word(visual+20)!=22)
                        fail("Remote cascade child did not bind its own record-22 view");
                    std::printf("remote-cascade-root: %u %08X %08X %08X %u %u\n",arm,
                                word(bomb+0x20),word(bomb+0x24),word(bomb+0x28),word(visual+20),half(bomb+0x26C));
                }
                if(mode!=Run::remote_area_cascade&&second){
                    auto pair=previous;auto inlet=seeded_cpu();
                    if(n<7||n>22||mod.run_to_or_return(inlet,pair,scheduler::dispatch,{contact::pair_pass,0x80264290},
                                                        nullptr,1u<<20)!=contact::pair_pass)
                        fail("Remote narrow proof did not reach its scheduled ordinary pair inlet");
                    if(area_geometry_world(mode)&&arm==0&&(n==8||n==19))
                        retail_remote_area_geometry::probe(mod,pair,inlet,n,n==8?next_shape:bomb_shape,0,mode==Run::remote_area_receivers,
                                                            terminal_pose_world(mode),mode==Run::remote_broad_history);
                    if(mode==Run::remote_pose_stages&&arm==0&&(n==8||n==19))
                        retail_remote_pose_stages::observe(mod,previous,pair,seeded_cpu(),n);
                     if(post_hit_world(mode)&&arm==0&&n==8)
                         retail_remote_post_hit::pair(mod,previous,pair,inlet,ram,n,0);
                     if(mode==Run::remote_area_reaction&&arm==0&&n==8)
                         retail_remote_area_reaction::probe(mod,pair,inlet,ram,n,0,next_shape);
                    if(mode==Run::remote_area_damage&&arm==0&&n==8&&hits.count==1)
                        retail_remote_area_damage::probe(mod,pair,inlet,ram,n,next_shape,hits.first_arguments[0],hits.second_arguments[0]);
                    retail_remote_area_pair::probe(mod,std::move(pair),inlet,next_shape,bomb_shape,arm,n);
                }
                if(n==19&&bound){
                    auto pair=previous;auto inlet=seeded_cpu();
                    if(mod.run_to_or_return(inlet,pair,scheduler::dispatch,{contact::pair_pass,0x80264290},nullptr,1u<<20)!=contact::pair_pass||
                       contact::half(pair,attack_count)!=1||be32(contact::at(pair,attack_list))!=bomb_shape||
                       contact::half(pair,contact::receiver_count)!=receivers)
                        fail("Remote cascade pair probe needs the sole published second area");
                    std::array<unsigned,3> broad{},eligible{},both{};
                    for(unsigned j=0;j<receivers;++j){
                        const auto shape_id=be32(contact::at(pair,contact::receiver_registry+4*j));
                        const auto target=be32(contact::at(pair,shape_id+0x20));
                        const auto it=std::find(bodies.begin(),bodies.end(),target);
                        if(it==bodies.end())fail("Remote cascade pair probe reached a foreign receiver");
                        const auto seat=unsigned(it-bodies.begin());
                        auto relation=seeded_cpu();relation.gpr[3]=bomb_shape;relation.gpr[4]=shape_id;relation.gpr[5]=2;
                        mod.run(relation,pair,0x8002FD7C,4096);
                        auto geometry=seeded_cpu();geometry.gpr[3]=bomb_shape+0x58;geometry.gpr[4]=shape_id+0x58;
                        mod.run(geometry,pair,0x80039F6C,4096);
                        broad[seat]+=bool(geometry.gpr[3]);eligible[seat]+=bool(relation.gpr[3]);
                        both[seat]+=bool(geometry.gpr[3]&&relation.gpr[3]);
                    }
                    std::printf("remote-cascade-pair: %u %u %08X",arm,n,be32(contact::at(pair,bomb_shape+0x7C)));
                    for(unsigned i=0;i<3;++i)std::printf(" %u %u %u",broad[i],eligible[i],both[i]);
                    std::puts("");
                }
                if(n<=8||n==18||n==23||n>=49||hits.count){
                    std::printf("remote-cascade-visit: %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u\n",
                                arm,n,half(stock),phase(child),phase(next_area),phase(bomb),byte(bomb_shape),first,second,
                                half(fighter(0)+0x1C6),half(owner+0x1C6),half(fighter(2)+0x1C6),word(owner+0x418),word(owner+0x42C),
                                half(contact::free_count+6),half(contact::free_count+8),half(pools+18));
                }
                if(hits.count){
                    auto fork=previous;auto sample=seeded_cpu();
                    CallObservation calc{contact::amount_entry};
                    calc.sample=[](const CPUState& state){
                        const auto source=state.gpr[4];
                        if(source!=next_area&&source!=bomb)fail("Remote cascade HP amount did not come from either area");
                        const auto p=state.ram+(source+0x26C-GC_RAM_BASE);return u32(p[0])*256+p[1];
                    };
                    if(fork.empty()||mod.run_to_or_return(sample,fork,scheduler::dispatch,{0x80264290},&calc,1u<<20)||
                       calc.count!=hits.count||calc.caller!=0x8002F108||hits.caller!=0x8002F1D8)
                        fail("Remote cascade did not join the original amount and HP writer order");
                    for(unsigned i=0;i<hits.count;++i){
                        const auto target=std::find(bodies.begin(),bodies.end(),hits.first_arguments[i]);
                        if(target==bodies.end()||calc.third_arguments[i]!=*target||calc.first_arguments[i]!=amount)
                            fail("Remote cascade amount crossed its intended receiver and common row");
                        const unsigned seat=unsigned(target-bodies.begin()),source=calc.second_arguments[i]==bomb,bit=1u<<seat;
                        const unsigned request=hits.second_arguments[i],before=hits.samples[i];
                        if((tokens_seen[source]&bit)||calc.samples[i]!=3+source||before!=before_hp[seat]||!request||request>before)
                            fail("Remote cascade repeated a token or lost the exact receiver HP inlet");
                        tokens_seen[source]|=bit;
                        before_hp[seat]-=request;
                        if(seat!=1)credited[unsigned(seat==2)]+=request;
                        std::printf("remote-cascade-hit: %u %u %u %u %u %u\n",arm,n,calc.samples[i],seat,before,request);
                    }
                }
                for(unsigned i=0;i<3;++i){
                    const auto body=bodies[i];
                    if(half(body+0x1C6)!=before_hp[i]||word(body+0x41C)!=std::array{180u,220u,60u}[i]-before_hp[i]||
                       word(body+0x420)||word(body+0x424))
                        fail("Remote cascade changed a body HP, received ledger or knockout path out of scope");
                }
                if(word(owner+0x418)!=credited[0]||word(owner+0x42C)!=credited[1])
                    fail("Remote cascade body subtype credit did not match the joined receivers");
            }
            if(byte(bomb)||byte(child)||byte(next_area)||byte(bomb_shape)||byte(child_shape)||byte(next_shape)||
               half(contact::free_count+6)!=3-unsigned(without_cell)||half(contact::free_count+8)!=3-unsigned(without_shape)||
               half(pools+18)!=(without_views?4:free_views)||word(archive::source_globals)!=common)
                fail("Remote cascade did not reach its separately returned carrier, shape and view cells");
            if(post_hit_world(mode)&&arm==0)
                 retail_remote_post_hit::neutral_tail(mod,ram,seeded_cpu(),scene,landing_world(mode),mode==Run::remote_recovery,
                                                       mode==Run::remote_look_lifetime,mode==Run::remote_body_heading);
        }
    }
    void world_bomb(unsigned delay){
        const auto saved=ram;
        for(unsigned i=0;i<4;++i){
            std::memcpy(ram.data(),saved.data(),ram.size());
            // The provided empty collision grid is an already initialized
            // stage inlet; original stage state 1 dispatches a no-op.
            at(stage)[0]=1;at(stage+8)[0]=1;
            const bool press=i!=0,offer_carrier=i>=2,offer_shape=i==3;
            if(half(contact::free_count+6)||word(contact::free_head+12)||half(contact::free_count+8)||
               word(contact::free_head+16)||word(bomb_bucket)||half(fighter(1)+0x774)!=10)
                fail("dual world bomb requires an unconsumed active input and empty carrier pools");
            if(offer_carrier){
                at(bomb+2)[0]=3;
                store(contact::free_head+12,bomb);store(contact::free_tail+12,bomb);
                store16(contact::free_count+6,1);
            }
            if(offer_shape){
                at(bomb_shape+2)[0]=4;
                store(contact::free_head+16,bomb_shape);store(contact::free_tail+16,bomb_shape);
                store16(contact::free_count+8,1);
            }
            store(pad+32,press?0x200:0);
            if(press)check_payment(delay,i);
            unsigned last_phase=0;
            for(unsigned visit=1;visit<=(offer_shape?184u:3u);++visit){
                const auto scene_before=word(scene+176);
                const auto turn_before=word(scene+168),combat_before=word(scene+172);
                CPUState cpu{};
                CallObservation seen{visit==1?factory:area_factory};
                const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&seen,1u<<20);
                if(cut==0x80264290)
                    std::fprintf(stderr,"dual world SDK assertion case=%u visit=%u from=%08X line=%u\n",
                                 i,visit,cpu.lr-4,cpu.gpr[4]);
                if(cut||(visit==1&&(seen.count!=unsigned(press)||(seen.count&&
                     (seen.caller!=0x80130580||seen.arguments[0]!=fighter(1)||seen.arguments[1]!=2||seen.arguments[2]!=10))))||
                   word(scene+176)!=scene_before+1||word(scene+168)!=turn_before+1||word(scene+172)!=combat_before+1||
                   half(fighter(0)+0x774)!=10||word(fighter(0)+0x5BC)||
                   word(fighter(1)+0x5BC)!=(press&&visit==1?0x200u:0))
                    fail("dual world did not finish the original actor, bucket and collision sequence");
                const bool terminal=offer_shape&&visit==181;
                if(visit>1&&(seen.count!=unsigned(terminal)||(terminal&&(seen.caller!=0x800E0B4C||
                   seen.arguments[0]!=bomb||seen.arguments[1]!=bomb+0x20||seen.arguments[2]!=19))))
                    fail("world bomb scheduled its natural terminal request at the wrong boundary");
                if(terminal)
                    std::printf("dual-world-terminal: %u %u %u %u %08X %u %u\n",delay,i,visit,seen.count,
                                seen.caller,seen.arguments[2],unsigned(seen.arguments[0]==bomb));
                check_bomb_world(i,visit);
                const unsigned phase=byte(bomb+0x18);
                if(visit<=3||visit>=178||phase!=last_phase||!byte(bomb))
                    std::printf("dual-world-bomb: %u %u %u %u %u %u %u %u %u %u %u %u %u %u %08X %08X %08X\n",
                            delay,i,visit,seen.count,half(fighter(1)+0x774),byte(bomb),byte(bomb+0x18),
                            byte(bomb_shape),half(attack_count),half(contact::receiver_count),
                            half(bomb+0x26C),half(fighter(0)+0x1C6),half(fighter(1)+0x1C6),half(bomb+0x152),
                            word(bomb+0x20),word(bomb+0x24),word(bomb+0x28));
                store(pad+32,0);
                last_phase=phase;
                if(offer_shape&&!byte(bomb))break;
            }
        }
    }
    void check_area_timeout(unsigned delay,unsigned shapes,bool report=true){
        auto fork=ram;
        CPUState terminal{};
        const auto cut=mod.run_to_or_return(terminal,fork,scheduler::dispatch,{area_factory},nullptr,65536);
        if(cut!=area_factory||terminal.lr!=0x800E0B50||terminal.gpr[3]!=bomb||
           terminal.gpr[4]!=bomb+0x20||terminal.gpr[5]!=19||contact::half(fork,bomb+0x152))
            fail("world area did not follow the natural Time Bomber timeout");
        std::memcpy(fork.data(),ram.data(),ram.size());
        CPUState bind{};
        const auto inlet=mod.run_to_or_return(bind,fork,scheduler::dispatch,{0x80086084},nullptr,65536);
        if(inlet!=0x80086084||bind.gpr[3]!=child||!contact::at(fork,bomb_shape)[0]||
           !contact::at(fork,bomb+0x1D8)[0]||contact::half(fork,contact::free_count+8)!=shapes-1||
           be32(contact::at(fork,contact::free_head+16))!=(shapes==2?child_shape:0))
            fail("world area initializer did not see the old marked shape still occupying its cell");
        if(report)std::printf("dual-area-bind: %u %u %u %u %u\n",delay,shapes,181u,shapes-1,1u);
    }
    void check_area_amount(){
        auto fork=ram;
        CPUState cpu{};CallObservation amounts{contact::amount_entry};
        mod.run_observed(cpu,fork,scheduler::dispatch,amounts,65536);
        if(amounts.count!=2||amounts.caller!=0x8002F108||amounts.arguments[2]!=fighter(0))
            fail("world area did not reach both receiving amount inlets in source order");
        for(unsigned j=0;j<2;++j)
            if(amounts.first_arguments[j]!=0x802C49D0||amounts.second_arguments[j]!=child)
                fail("world area HP requests did not use one exact child amount row");
    }
    void check_area_world(unsigned shapes,unsigned visit,const CallObservation& hits,bool published){
        const bool live_parent=visit<=182;
        const bool admitted=shapes==2;
        const bool live_child=visit>=181&&visit<=(admitted?230u:182u);
        const bool landed=admitted&&visit>=185;
        const bool wants_shape=admitted&&visit>=182&&visit<=197;
        const bool bound=admitted&&visit>=181&&visit<=197;
        const unsigned parent_phase=visit<=180?1:visit==181?2:3;
        const unsigned expected_phase=visit<181?0:!admitted?(visit==181?2:3):visit<=228?1:visit==229?2:3;
        if(byte(bomb)!=unsigned(live_parent)||byte(bomb+0x18)!=parent_phase||
           byte(child)!=unsigned(live_child)||byte(child+0x18)!=expected_phase||
           published!=wants_shape||half(fighter(1)+0x774)!=(visit<182?9:10)||half(fighter(0)+0x774)!=10||
           half(attack_count)!=unsigned(visit<181||wants_shape)||half(contact::receiver_count)!=(visit<181?19:18)||
           byte(bomb_shape)!=unsigned(visit<181)||byte(child_shape)!=unsigned(bound)||
           half(contact::free_count+8)!=shapes-unsigned(visit<181)-unsigned(bound)||
           half(fighter(0)+0x1C6)!=(landed?163:180)||half(fighter(1)+0x1C6)!=(landed?216:220)||
           word(fighter(1)+0x418)!=(landed?17:0)||word(fighter(1)+0x42C)||word(fighter(0)+0x418)||
           word(fighter(0)+0x41C)!=(landed?17:0)||word(fighter(1)+0x41C)!=(landed?4:0))
            fail("world area allocation, retirement, HP or self-credit boundary changed");
        for(unsigned i=0;i<2;++i){
            if(half(fighter(i)+0x20C)!=(landed?2:0)||half(fighter(i)+0x20E)||
               f(i,0x26E)!=unsigned(landed)||f(i,0x18)!=1||word(fighter(i)+0x420)||word(fighter(i)+0x424))
                fail("world area changed actor phase or did not preserve a distinct receiving token");
        }
        if(visit<181&&(word(attack_list)!=bomb_shape||half(bomb+0x26C)!=1||half(bomb+0x152)!=181-visit))
            fail("world area changed the original parent's attack or lifetime");
        if(hits.count!=(admitted&&visit==185?2u:0u)||(hits.count&&(hits.caller!=0x8002F1D8||
           hits.first_arguments[0]!=fighter(0)||hits.first_arguments[1]!=fighter(1)||
           hits.second_arguments[0]!=17||hits.second_arguments[1]!=4)))
            fail("world area changed the two HP writer sites or recipient order");
        if(live_child&&(byte(child+0x10)!=5||byte(child+0x11)!=19||word(child+0x8C)!=bomb||
           word(child+0x90)!=fighter(1)||half(child+0x26C)!=(admitted?2:0)||
           (admitted&&visit==181&&word(word(child+0xE0)+20)!=22)))
            fail("world area did not preserve original child identity, credit or opening view");
        if(bound&&(word(child_shape+0x20)!=child||word(child_shape+0x24)!=fighter(1)||
           word(child_shape+0x28)!=common_hits+0x400+246*80||word(child_shape+0x2C)!=0x802C4760||
           byte(child_shape+0x11)!=26||byte(child_shape+0x14)!=179||(published&&word(attack_list)!=child_shape)))
            fail("world area bound or published the wrong common collision descriptor");
        if(visit>=183&&!live_child&&(half(contact::free_count+6)!=2||half(contact::free_count+8)!=shapes||
           half(pools+18)!=18||half(pools+28+18)||word(archive::source_globals)!=common_view_owner))
            fail("world area leaked a carrier, shape, view cell or shared archive");
    }
    void probe_reaction_b(unsigned delay,unsigned shapes,unsigned visit){
        auto fork=ram;
        put32(contact::at(fork,pad+32),0x200);
        CPUState cpu{};CallObservation poll{0x80056900};
        const auto cut=mod.run_to_or_return(cpu,fork,scheduler::dispatch,{factory,body_pass_end,0x80264290},&poll,65536);
        const auto body=fighter(1);
        const auto w=[&](u32 offset){return be32(contact::at(fork,body+offset));};
        const auto at=[&](u32 offset){return contact::at(fork,body+offset)[0];};
        const bool reacted=shapes==2&&visit>185;
        if(cut!=factory||cpu.lr!=0x80130584||cpu.gpr[3]!=body||cpu.gpr[4]!=2||cpu.gpr[5]!=10||
           poll.count!=2||poll.caller!=0x80054CD0||poll.first_arguments[0]!=fighter(0)||poll.first_arguments[1]!=body||
           w(0x5BC)!=0x200||contact::half(fork,body+0x774)!=9||w(0x5D4)!=0x60||
           at(0x71A)!=(reacted?10u:0u)||at(0x71C)||w(0x5A0)||w(0x5F4)!=one||
           w(0x1DC8)!=(reacted?negative_rate:one)||contact::at(fork,bomb)[0])
            fail("original pad ingest or second-B debit after the area changed");
        if(visit==184||visit==185||visit==186||visit==189||visit==198||visit==235)
            std::printf("area-reaction-b: %u %u %u %u %u %u %08X\n",delay,shapes,visit,
                        poll.count,w(0x5BC),contact::half(fork,body+0x774),w(0x1DC8));
        if(visit==185||visit==186){
            std::memcpy(fork.data(),ram.data(),ram.size());
            put32(contact::at(fork,pad+32),0x200);
            CPUState full{};CallObservation seen{contact::hp_write};
            seen.sample=sample_hp;
            const auto stop=mod.run_to_or_return(full,fork,scheduler::dispatch,{0x80264290},&seen,1u<<20);
            const auto read=[&](u32 address){return be32(contact::at(fork,address));};
            const bool area=shapes==2;
            const auto h=[&](u32 address){return contact::half(fork,address);};
            if(stop||seen.count>4||(seen.count&&seen.caller!=0x8002F1D8)||
               read(scene+176)!=word(scene+176)+1||h(body+0x774)!=9||!contact::at(fork,bomb)[0]||
               h(bomb+0x26C)!=(area?3:2)||read(bomb+0x90)!=body||read(bomb+0x8C)!=body||
               read(attack_list)!=bomb_shape||read(bomb_shape+0x20)!=bomb||read(bomb_shape+0x24)!=body||
               h(attack_count)!=(area?2:1)||h(contact::receiver_count)!=19||
               (area&&(read(attack_list+4)!=child_shape||read(child_shape+0x20)!=child||
                       read(child_shape+0x24)!=body||h(child+0x26C)!=2))||
               read(body+0x42C)||read(bomb+0x41C)||read(body+0x420)||read(body+0x424))
                fail("second-B fork did not publish the two exact shapes or preserve separate credits");
            std::printf("area-reaction-placement: %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u\n",delay,shapes,visit,
                        seen.count,h(bomb+0x26C),h(bomb+0x1C6),h(attack_count),
                        contact::half(fork,fighter(0)+0x1C6),contact::half(fork,body+0x1C6),
                        h(fighter(0)+0x20C),h(fighter(0)+0x20E),
                        read(body+0x418),read(fighter(0)+0x41C),read(body+0x41C),contact::at(fork,fighter(0)+0x6CA)[0]);
            std::memcpy(fork.data(),ram.data(),ram.size());
            put32(contact::at(fork,pad+32),0x200);
            CPUState amount_cpu{};CallObservation amounts{contact::amount_entry};
            amounts.sample=sample_tier;
            mod.run_observed(amount_cpu,fork,scheduler::dispatch,amounts,65536);
            if(amounts.count!=seen.count||(amounts.count&&amounts.caller!=0x8002F108))
                fail("second-B amount and HP writers diverged");
            for(unsigned i=0;i<seen.count;++i){
                const auto record=amounts.first_arguments[i],attack=amounts.second_arguments[i];
                if(amounts.third_arguments[i]!=seen.first_arguments[i]||
                   !((record==parent_amount&&attack==bomb)||(record==child_amount&&attack==child)))
                    fail("second-B HP writer did not use its exact amount and receiver");
                std::printf("area-reaction-contact: %u %u %u %u %08X %08X %u %u %u\n",delay,shapes,visit,i,
                            record,seen.first_arguments[i],seen.second_arguments[i],seen.samples[i],amounts.samples[i]);
            }
        }
    }
    void report_reaction(unsigned delay,unsigned shapes,unsigned visit){
        for(unsigned i=0;i<2;++i){
            const auto body=fighter(i);
            const bool reacted=shapes==2&&visit>=185;
            const unsigned gate=reacted&&visit<189?189-visit:0;
            if(byte(body+0x19)!=2||byte(body+0x2AE)!=gate||byte(body+0x2AF)!=gate||
               byte(body+0x71A)!=(reacted?10u:0u)||byte(body+0x71C)||word(body+0x5A0)||
               word(body+0x5F4)!=one||word(body+0x1DC8)!=(reacted&&visit>185?negative_rate:one)||
               word(body+0x1DCC)!=(reacted?negative_rate:one)||word(body+0x1DD0)!=one)
                fail("area reaction changed the source input phase, contact gates or rates");
            if(visit<=189||visit==198||visit==231||visit==235)
                std::printf("area-reaction-body: %u %u %u %u %u %u %u %u %u %08X %08X %08X\n",
                            delay,shapes,visit,i,byte(body+0x19),byte(body+0x2AE),byte(body+0x2AF),
                            byte(body+0x71A),byte(body+0x71C),word(body+0x5F4),word(body+0x1DC8),word(body+0x1DCC));
        }
    }
    void check_cascade_amount(unsigned visit,u32 source,u32 receiver){
        auto fork=ram;
        CPUState cpu{};CallObservation amounts{contact::amount_entry};
        amounts.sample=sample_tier;
        mod.run_observed(cpu,fork,scheduler::dispatch,amounts,65536);
        if(amounts.count!=1||amounts.caller!=0x8002F108||amounts.arguments[0]!=child_amount||
           amounts.arguments[1]!=source||amounts.arguments[2]!=receiver||amounts.samples[0]!=(visit==186?255u:0u))
            fail("cascade contact did not use its exact carrier, amount record and receiver");
    }
    void check_cascade_world(unsigned capacity,unsigned visit,unsigned opponent_visit){
        const bool admitted=capacity==2,live_bomb=visit<=188,live_old=visit<=230;
        const bool live_next=visit>=187&&((admitted&&visit<=236)||(capacity==1&&visit<=188));
        const bool bound_next=admitted&&visit>=187&&visit<=203;
        const bool published_next=bound_next&&visit>=188;
        const bool bound_old=visit<=197,bound_bomb=visit==186;
        const unsigned next_phase=!capacity||visit==186?0:!admitted?(visit==187?2:3):visit<=234?1:visit==235?2:3;
        const bool opponent_hit=admitted&&visit>=opponent_visit,self_hit=admitted&&visit>=188;
        const unsigned opponent=opponent_hit?34:17,self=self_hit?8:4;
        if(byte(bomb)!=unsigned(live_bomb)||byte(bomb+0x18)!=(visit==186?1u:visit==187?2u:3u)||
           byte(child)!=unsigned(live_old)||byte(child+0x18)!=(visit<=228?1u:visit==229?2u:3u)||
           byte(next_area)!=unsigned(live_next)||byte(next_area+0x18)!=next_phase||
           byte(bomb_shape)!=unsigned(bound_bomb)||byte(child_shape)!=unsigned(bound_old)||
           byte(next_shape)!=unsigned(bound_next)||half(attack_count)!=bound_bomb+bound_old+published_next||
           half(contact::receiver_count)!=18+unsigned(bound_bomb)||half(fighter(1)+0x774)!=(visit<=187?9:10)||
           half(fighter(0)+0x774)!=10||word(fighter(1)+0x418)!=opponent||word(fighter(0)+0x41C)!=opponent||
           word(fighter(1)+0x41C)!=self||word(fighter(1)+0x42C)||word(fighter(0)+0x418)||
           half(fighter(0)+0x1C6)!=180-opponent||half(fighter(1)+0x1C6)!=220-self||
           half(fighter(0)+0x20C)!=2||half(fighter(1)+0x20C)!=2||
           half(fighter(0)+0x20E)!=(opponent_hit?4:0)||half(fighter(1)+0x20E)!=(self_hit?4:0)||
           half(contact::free_count+6)!=2+unsigned(capacity!=0)-live_bomb-live_old-live_next||
           half(contact::free_count+8)!=2+unsigned(admitted)-bound_bomb-bound_old-bound_next||
           half(pools+18)!=18-2*live_old-2*live_next-live_bomb)
            fail("cascade ownership, shape publication, HP, ledgers or stock changed");
        for(unsigned i=0;i<2;++i)
            if(f(i,0x18)!=1||word(fighter(i)+0x420)||word(fighter(i)+0x424))
                fail("cascade unexpectedly affected a fighter's phase or knockout ledgers");
        if(live_bomb&&(half(bomb+0x1C6)||half(bomb+0x26C)!=3||word(bomb+0x90)!=fighter(1)))
            fail("cascade did not retain the second paid parent with zero HP");
        if(bound_bomb&&(half(bomb+0x20C)!=2||word(bomb_shape+0x20)!=bomb||word(attack_list)!=bomb_shape))
            fail("cascade did not record the old area's token against the second bomb");
        const auto area_identity=[&](u32 carrier,u32 cell,unsigned token,bool live,bool bound){
            if(live&&(byte(carrier+0x10)!=5||byte(carrier+0x11)!=19||word(carrier+0x8C)!=bomb||
               word(carrier+0x90)!=fighter(1)||half(carrier+0x26C)!=token))
                fail("cascade area lost its own token, type, key or actor credit");
            if(bound&&(word(cell+0x20)!=carrier||word(cell+0x24)!=fighter(1)||
               word(cell+0x28)!=common_hits+0x400+246*80||word(cell+0x2C)!=0x802C4760||
               byte(cell+0x11)!=26||byte(cell+0x14)!=179))
                fail("cascade bound the wrong shared area descriptor");
        };
        area_identity(child,child_shape,2,live_old,bound_old);
        area_identity(next_area,next_shape,admitted?4:0,live_next,bound_next);
        if(bound_next&&visit==187&&(word(word(next_area+0xE0)+20)!=22||
           word(next_area+0x20)!=word(bomb+0x20)||word(next_area+0x24)!=word(bomb+0x24)||
           word(next_area+0x28)!=word(bomb+0x28)))
            fail("cascade initializer did not keep its source origin and opening view");
        unsigned old_entries=0,next_entries=0;
        for(unsigned j=0;j<half(attack_count);++j){
            old_entries+=word(attack_list+j*4)==child_shape;
            next_entries+=word(attack_list+j*4)==next_shape;
        }
        if(old_entries!=unsigned(bound_old)||next_entries!=unsigned(published_next))
            fail("cascade did not publish each distinct shape exactly once");
        if(!live_old&&!live_next&&(half(pools+18)!=18||half(pools+28+18)||word(archive::source_globals)!=common_view_owner))
            fail("cascade leaked view cells or retired the common archive");
    }
    void offer_cascade_cells(unsigned capacity){
        if(half(contact::free_count+6)!=1||word(contact::free_head+12)!=bomb||
           word(contact::free_tail+12)!=bomb||word(bomb+4)||byte(bomb)||
           half(contact::free_count+8)!=1||word(contact::free_head+16)!=bomb_shape||
           word(contact::free_tail+16)!=bomb_shape||word(bomb_shape+4)||byte(bomb_shape)||
           !byte(child)||!byte(child_shape)||half(child+0x26C)!=2||half(fighter(1)+0x774)!=10)
            fail("cascade fork must start from the first area's published shape");
        if(capacity>=1){
            at(next_area+2)[0]=3;
            store(bomb+4,next_area);store(contact::free_tail+12,next_area);
            store16(contact::free_count+6,2);
        }
        if(capacity==2){
            at(next_shape+2)[0]=4;
            store(bomb_shape+4,next_shape);store(contact::free_tail+16,next_shape);
            store16(contact::free_count+8,2);
        }
    }
    void probe_cascade(unsigned delay){
        const auto saved=ram;
        for(unsigned capacity=0;capacity<3;++capacity){
            std::memcpy(ram.data(),saved.data(),ram.size());
            offer_cascade_cells(capacity);
            store(pad+32,0x200);
            check_payment(delay,capacity,false);
            const unsigned opponent_visit=190+unsigned(delay!=0);
            for(unsigned visit=186;visit<=(capacity==2?237u:231u);++visit){
                if(visit==187){
                    auto fork=ram;
                    CPUState request{};
                    const auto inlet=mod.run_to_or_return(request,fork,scheduler::dispatch,{area_factory},nullptr,65536);
                    if(inlet!=area_factory||request.lr!=0x800E0B1C||request.gpr[3]!=bomb||
                       request.gpr[4]!=bomb+0x20||request.gpr[5]!=19||contact::half(fork,bomb+0x1C6)||
                       contact::half(fork,bomb+0x152)!=180||contact::half(fork,contact::free_count+6)!=unsigned(capacity!=0))
                        fail("cascade fork did not follow the zero-HP terminal request");
                    std::printf("cascade-request: %u %u %u %08X %u %u %u\n",delay,capacity,visit,request.lr-4,
                                request.gpr[5],contact::half(fork,bomb+0x152),contact::half(fork,contact::free_count+6));
                    if(capacity){
                        std::memcpy(fork.data(),ram.data(),ram.size());
                        CPUState init{};
                        const auto cut=mod.run_to_or_return(init,fork,scheduler::dispatch,{0x80086084},nullptr,65536);
                        if(cut!=0x80086084||init.gpr[3]!=next_area||!contact::at(fork,bomb_shape)[0]||
                           !contact::at(fork,child_shape)[0]||!contact::at(fork,bomb+0x1D8)[0]||
                           contact::half(fork,contact::free_count+8)!=unsigned(capacity==2)||
                           be32(contact::at(fork,contact::free_head+16))!=(capacity==2?next_shape:0))
                            fail("cascade initializer did not run while both earlier shapes were active");
                        std::printf("cascade-init: %u %u %u %u\n",delay,capacity,visit,
                                    contact::half(fork,contact::free_count+8));
                    }
                }
                const auto receiver=visit==186?bomb:capacity==2&&visit==188?fighter(1):
                                    capacity==2&&visit==opponent_visit?fighter(0):0;
                if(receiver)check_cascade_amount(visit,visit==186?child:next_area,receiver);
                const auto before=word(scene+176),turn_before=word(scene+168),combat_before=word(scene+172);
                CPUState cpu{};CallObservation hits{contact::hp_write};
                hits.sample=sample_hp;
                const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&hits,1u<<20);
                if(cut||word(scene+176)!=before+1||word(scene+168)!=turn_before+1||
                   word(scene+172)!=combat_before+1||hits.count!=unsigned(receiver!=0)||
                   (receiver&&(hits.caller!=0x8002F1D8||hits.first_arguments[0]!=receiver||
                              hits.second_arguments[0]!=(receiver==fighter(0)?17:4)||
                              hits.samples[0]!=(receiver==bomb?1:receiver==fighter(0)?163:216))))
                    fail("cascade did not complete its original world call");
                check_cascade_world(capacity,visit,opponent_visit);
                if(visit<=189||visit==198||visit==231||(capacity==2&&(visit==opponent_visit||
                   visit==204||visit>=235))){
                    std::printf("cascade: %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u\n",
                                delay,capacity,visit,half(fighter(1)+0x774),byte(bomb),byte(bomb+0x18),byte(child),
                                byte(child+0x18),byte(next_area),byte(next_area+0x18),byte(next_shape),
                                half(next_area+0x26C),half(attack_count),half(contact::receiver_count),
                                half(fighter(0)+0x1C6),half(fighter(1)+0x1C6),word(fighter(1)+0x418),
                                half(fighter(0)+0x20E),half(fighter(1)+0x20E),half(contact::free_count+6),
                                half(contact::free_count+8),half(pools+18));
                }
                if(receiver)
                    std::printf("cascade-hp: %u %u %u %08X %u %u\n",delay,capacity,visit,
                                hits.first_arguments[0],hits.second_arguments[0],hits.samples[0]);
                store(pad+32,0);
            }
        }
    }
    void probe_terminal(unsigned delay){
        offer_cascade_cells(2);
        store(pad+32,0x200);
        check_payment(delay,2,false);
        const auto step=[&](CallObservation& hits){
            const auto before=word(scene+176),turn_before=word(scene+168),combat_before=word(scene+172);
            CPUState cpu{};
            const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&hits,1u<<20);
            if(cut||word(scene+176)!=before+1||word(scene+168)!=turn_before+1||word(scene+172)!=combat_before+1)
                fail("terminal fork did not complete its original coordinator call");
        };
        CallObservation opening{contact::hp_write};opening.sample=sample_hp;
        step(opening);
        store(pad+32,0);
        const bool landed=delay!=0;
        const unsigned opening_count=landed?4:3,initial_credit=landed?40:17,initial_hp=180-initial_credit;
        if(opening.count!=opening_count||opening.caller!=0x8002F1D8||byte(bomb+0x1D9)!=(landed?16:0)||
           byte(bomb+0x1DA)!=1||half(bomb+0x1C6)||half(bomb+0x152)!=180||half(bomb+0x26C)!=3||
           half(fighter(0)+0x1C6)!=initial_hp||half(fighter(1)+0x1C6)!=216||half(fighter(1)+0x774)!=9||
           word(fighter(1)+0x418)!=initial_credit||word(fighter(0)+0x41C)!=initial_credit||
           word(fighter(1)+0x41C)!=4||word(fighter(1)+0x42C)||half(bomb+0x20C)!=2||
           half(fighter(0)+0x20C)!=(landed?3:2)||half(fighter(0)+0x20E)!=(landed?2:0)||
           half(fighter(1)+0x20C)!=2||half(attack_count)!=2||word(attack_list)!=bomb_shape||
           word(attack_list+4)!=child_shape||!byte(bomb)||byte(bomb+0x18)!=1)
            fail("terminal priority inlet lost its exact same-visit second placement or contacts");
        std::printf("terminal-inlet: %u %u %u %u %u %u %u %u %u %u\n",delay,opening.count,
                    byte(bomb+0x1D9),byte(bomb+0x1DA),half(bomb+0x1C6),half(bomb+0x152),
                    half(bomb+0x26C),half(fighter(0)+0x1C6),half(fighter(1)+0x1C6),word(fighter(1)+0x418));
        for(unsigned i=0;i<opening.count;++i){
            const auto recipient=i<opening_count-2?fighter(0):i==opening_count-2?bomb:fighter(1);
            const unsigned requested=i<opening_count-2?(i?14:landed?26:17):4;
            const unsigned before=i<opening_count-2?(i?154:180):recipient==bomb?1:220;
            if(opening.first_arguments[i]!=recipient||opening.second_arguments[i]!=requested||opening.samples[i]!=before)
                fail("terminal priority inlet changed its ordered HP writers");
            std::printf("terminal-inlet-hp: %u %u %08X %u %u\n",delay,i,opening.first_arguments[i],
                        opening.second_arguments[i],opening.samples[i]);
        }
        const auto saved=ram;
        for(unsigned rule=0;rule<(delay?4u:1u);++rule){
            std::memcpy(ram.data(),saved.data(),ram.size());
            // Declared controls use the exact retained state and change only these two operands.
            if(rule&1)at(bomb+0x1D9)[0]=0;
            if(rule&2)store16(bomb+0x1C6,1);
            auto fork=ram;
            CPUState request{};CallObservation seen{area_factory};
            const auto inlet=mod.run_to_or_return(request,fork,scheduler::dispatch,{area_factory,0x80264290},&seen,65536);
            const bool exits=rule!=3;
            const u32 expected_site=exits?(landed&&!(rule&1)?0x800E0AD4:0x800E0B18):0;
            if(inlet!=(exits?area_factory:0)||seen.count!=unsigned(exits)||seen.caller!=expected_site||
               (exits&&(request.lr!=expected_site+4||request.gpr[3]!=bomb||request.gpr[4]!=bomb+0x20||
                         request.gpr[5]!=19||contact::half(fork,bomb+0x152)!=180||
                         contact::half(fork,contact::free_count+6)!=1||!contact::at(fork,bomb+0x1D8)[0])))
                fail("terminal arbitration changed the original request branch or boundary");
            std::printf("terminal-choice: %u %u %08X %u %08X %u %u %u\n",delay,rule,inlet,seen.count,seen.caller,
                        seen.arguments[2],half(bomb+0x1C6),byte(bomb+0x1D9));
            for(unsigned visit=186;visit<=(exits?190u:186u);++visit){
                const unsigned damage=landed?14:17;
                if(visit==187){
                    std::memcpy(fork.data(),ram.data(),ram.size());
                    CallObservation amount{contact::amount_entry};amount.sample=sample_tier;
                    CPUState cpu{};mod.run_observed(cpu,fork,scheduler::dispatch,amount,65536);
                    if(amount.count!=2||amount.caller!=0x8002F108)
                        fail("terminal follow-up used the wrong amount entry");
                    for(unsigned i=0;i<2;++i)
                        if(amount.first_arguments[i]!=child_amount||amount.second_arguments[i]!=next_area||
                           amount.third_arguments[i]!=fighter(i)||amount.samples[i]!=unsigned(landed&&i==0))
                            fail("terminal follow-up contacts lost their new area, tier or recipient");
                }
                CallObservation hits{contact::hp_write};hits.sample=sample_hp;
                step(hits);
                const bool landed_again=visit>=187;
                const unsigned credit=initial_credit+(landed_again?damage:0);
                const unsigned expected_bomb_phase=!exits?1:visit==186?2:3;
                if(half(fighter(1)+0x774)!=(landed_again?10:9)||half(fighter(0)+0x774)!=10||
                   byte(bomb)!=unsigned(visit<=187)||byte(bomb+0x18)!=expected_bomb_phase||
                   byte(bomb_shape)!=unsigned(!exits)||half(bomb+0x152)!=(exits?180:179)||
                   !byte(child)||!byte(child_shape)||half(child+0x26C)!=2||
                   byte(next_area)!=unsigned(exits)||byte(next_shape)!=unsigned(exits)||
                   half(next_area+0x26C)!=(exits?4:0)||half(attack_count)!=(exits&&visit==186?1:2)||
                   half(contact::receiver_count)!=(exits?18:19)||
                   half(fighter(0)+0x1C6)!=180-credit||half(fighter(1)+0x1C6)!=(landed_again?212:216)||
                   word(fighter(1)+0x418)!=credit||word(fighter(0)+0x41C)!=credit||word(fighter(1)+0x42C)||
                   word(fighter(1)+0x41C)!=(landed_again?8:4)||half(fighter(0)+(landed?0x210:0x20E))!=(landed_again?4:0)||
                   half(fighter(1)+0x20E)!=(landed_again?4:0)||hits.count!=(visit==187?2u:0u))
                    fail("terminal follow-up changed its actual stock, lists, HP or tokens");
                if(exits&&(byte(next_area+0x18)!=1||byte(next_area+0x10)!=5||byte(next_area+0x11)!=19||
                   word(next_area+0x8C)!=bomb||word(next_area+0x90)!=fighter(1)||word(next_shape+0x20)!=next_area||
                   word(next_shape+0x24)!=fighter(1)||word(next_shape+0x28)!=common_hits+0x400+246*80||
                   word(next_shape+0x2C)!=0x802C4760||byte(next_shape+0x11)!=26||byte(next_shape+0x14)!=179||
                   (visit==186&&word(attack_list)!=child_shape)))
                    fail("terminal follow-up changed the new area's descriptor or ownership");
                if(!exits&&(half(bomb+0x1C6)!=1||word(attack_list)!=bomb_shape||word(attack_list+4)!=child_shape))
                    fail("terminal control did not retain both original published shapes");
                if(landed_again){
                    const auto first=word(attack_list),second=word(attack_list+4);
                    if(!((first==child_shape&&second==next_shape)||(first==next_shape&&second==child_shape)))
                        fail("terminal follow-up did not publish both distinct key-19 shapes");
                }
                if(hits.count&&(hits.caller!=0x8002F1D8||hits.first_arguments[0]!=fighter(0)||
                   hits.first_arguments[1]!=fighter(1)||hits.second_arguments[0]!=damage||
                   hits.second_arguments[1]!=4||hits.samples[0]!=initial_hp||hits.samples[1]!=216))
                    fail("terminal follow-up HP writer changed its ordered requests");
                std::printf("terminal-world: %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u\n",
                            delay,rule,visit,half(fighter(1)+0x774),byte(bomb),byte(bomb+0x18),half(bomb+0x152),
                            byte(next_area),byte(next_area+0x18),byte(next_shape),half(next_area+0x26C),
                            half(attack_count),half(fighter(0)+0x1C6),half(fighter(1)+0x1C6),hits.count);
                for(unsigned i=0;i<hits.count;++i)
                    std::printf("terminal-world-hp: %u %u %u %u %08X %u %u\n",delay,rule,visit,i,
                                hits.first_arguments[i],hits.second_arguments[i],hits.samples[i]);
            }
        }
    }
    void world_area(unsigned delay,Run mode){
        const bool reaction=mode==Run::reaction,cascade=mode==Run::cascade,terminal=mode==Run::terminal;
        const bool area_report=!reaction&&!cascade&&!terminal;
        const auto saved=ram;
        for(unsigned shapes:{1u,2u}){
            if((cascade||terminal)&&shapes!=2)continue;
            std::memcpy(ram.data(),saved.data(),ram.size());
            at(stage)[0]=1;at(stage+8)[0]=1;
            if(half(contact::free_count+6)||word(contact::free_head+12)||half(contact::free_count+8)||
               word(contact::free_head+16)||word(bomb_bucket)||half(fighter(1)+0x774)!=10)
                fail("dual world area requires an unconsumed active input and empty carrier pools");
            at(bomb+2)[0]=at(child+2)[0]=3;
            store(bomb+4,child);
            store(contact::free_head+12,bomb);store(contact::free_tail+12,child);
            store16(contact::free_count+6,2);
            at(bomb_shape+2)[0]=at(child_shape+2)[0]=4;
            store(bomb_shape+4,shapes==2?child_shape:0);
            store(contact::free_head+16,bomb_shape);store(contact::free_tail+16,shapes==2?child_shape:bomb_shape);
            store16(contact::free_count+8,u16(shapes));
            store(pad+32,0x200);
            check_payment(delay,shapes,area_report);
            unsigned previous_phase=0,previous_shape=0;
            for(unsigned visit=1;visit<=(reaction?235u:240u);++visit){
                if(cascade&&visit==186){probe_cascade(delay);break;}
                if(terminal&&visit==185){probe_terminal(delay);break;}
                if(visit==181)check_area_timeout(delay,shapes,area_report);
                if(visit==185&&shapes==2)check_area_amount();
                if(reaction&&visit>=184)probe_reaction_b(delay,shapes,visit);
                const auto before=word(scene+176);
                const auto turn_before=word(scene+168),combat_before=word(scene+172);
                CPUState cpu{};CallObservation hits{contact::hp_write};
                const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&hits,1u<<20);
                if(cut)
                    std::fprintf(stderr,"world area SDK assertion shapes=%u visit=%u from=%08X line=%u\n",
                                 shapes,visit,cpu.lr-4,cpu.gpr[4]);
                if(cut||word(scene+176)!=before+1||word(scene+168)!=turn_before+1||
                   word(scene+172)!=combat_before+1||hits.count>2||word(fighter(0)+0x5BC)||
                   word(fighter(1)+0x5BC)!=(visit==1?0x200u:0))
                    fail("world area did not finish its original coordinator call");
                const unsigned phase=byte(child+0x18);
                const auto attack=half(attack_count)?word(attack_list):0;
                const bool child_published=attack&&word(attack+0x20)==child;
                check_area_world(shapes,visit,hits,child_published);
                if(reaction&&visit>=183)report_reaction(delay,shapes,visit);
                if(area_report&&(visit<=2||visit==180||visit==181||visit==182||visit==183||hits.count||
                   phase!=previous_phase||child_published!=bool(previous_shape)||(visit>181&&!byte(child))||visit==240))
                    std::printf("dual-area: %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %08X\n",
                                delay,shapes,visit,half(fighter(1)+0x774),byte(bomb),byte(bomb+0x18),byte(child),
                                phase,unsigned(child_published),half(attack_count),half(contact::receiver_count),
                                half(child+0x26C),half(fighter(0)+0x1C6),half(fighter(1)+0x1C6),hits.count,
                                word(fighter(1)+0x418),word(fighter(1)+0x42C),word(fighter(0)+0x41C),
                                word(fighter(1)+0x41C),half(fighter(0)+0x20C),half(fighter(1)+0x20C),
                                child_published?word(attack+0x7C):0);
                for(unsigned j=0;area_report&&j<hits.count;++j)
                    std::printf("dual-area-hp: %u %u %u %u %08X %u\n",
                                delay,shapes,visit,j,hits.first_arguments[j],hits.second_arguments[j]);
                previous_phase=phase;previous_shape=unsigned(child_published);
                store(pad+32,0);
                if(!reaction&&visit>181&&!byte(bomb)&&!byte(child))break;
            }
        }
    }
    void opened_actor_visit(){
        CPUState cpu{};
        const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{body_pass_end,0x80264290},nullptr,1u<<20);
        if(cut!=body_pass_end||cpu.lr!=0x80029490){
            std::fprintf(stderr,"scoped actor cutoff=%08X lr=%08X info=%08X\n",cut,cpu.lr,cpu.gpr[4]);
            fail("original actor dispatch left the supported prefix");
        }
        if(ally){call(0x8008A28C);call(0x80089AEC);}
        else rebuild();
    }
    void observe_melee(){
        unsigned opening=0;
        for(unsigned n=1;n<=224;++n){
            opened_actor_visit();
            if(byte(scene+69)==4){opening=n;break;}
        }
        if(!opening||half(fighter(0)+0x1C6)!=60||half(fighter(1)+0x1C6)!=60)
            fail("melee original actors did not reach the normal opening");
        std::printf("melee-start: %u %u %u\n",opening,half(contact::receiver_count),half(contact::free_count+8));
        const auto opened=ram;
        for(unsigned scenario:{0u,1u}){
            ram=opened;
            std::array<unsigned,2> first_cells{255,255};
            for(unsigned i=1;i<=40;++i){
                store(pad,i==8?0x200:0);
                store(pad+32,scenario&&i==1?0x200:0);
                opened_actor_visit();
                std::array<unsigned,2> attacks{},allocated{255,255};
                const auto owns_strike=[&](u32 cell,u32 owner){
                    return word(cell+0x28)==word(owner+0x3FC)+0xAA0+2*80;
                };
                if(half(attack_count)>16)fail("melee attack list extent");
                for(unsigned j=0;j<half(attack_count);++j){
                    const auto c=word(attack_list+4*j),o=word(c+0x20);
                    if((o!=fighter(0)&&o!=fighter(1))||word(c+0x24)!=o||!owns_strike(c,o))
                        fail("melee publication crossed the exact group-1 owners");
                    ++attacks[o==fighter(1)];
                }
                for(unsigned j=0;j<48;++j){
                    const auto c=shape+shape_stride*j;
                    if(!byte(c))continue;
                    const auto o=word(c+0x20);
                    if((o!=fighter(0)&&o!=fighter(1))||!owns_strike(c,o))continue;
                    auto& slot=allocated[o==fighter(1)];
                    if(slot!=255||word(c+0x24)!=o){
                        std::fprintf(stderr,"melee cell scenario=%u visit=%u slot=%u earlier=%u owner=%08X sponsor=%08X token=%u\n",
                                     scenario,i,j,slot,o,word(c+0x24),half(o+0x26C));
                        fail("duplicate or ownerless group-1 strike");
                    }
                    slot=j;
                }
                for(unsigned seat=0;seat<2;++seat)
                    if(attacks[seat]>1||(attacks[seat]&&allocated[seat]==255))
                        fail("published group-1 strike had no unique allocated cell");
                std::array<unsigned,2> returned{};
                for(unsigned seat=0;seat<2;++seat){
                    auto& first=first_cells[seat];
                    if(allocated[seat]!=255){
                        if(first==255)first=allocated[seat];
                        else if(first!=allocated[seat])fail("retained group-1 strike changed its cell");
                    }else if(first!=255){
                        const u32 released=shape+first*shape_stride;
                        auto free=word(contact::free_head+16);
                        for(unsigned hops=0;free;++hops){
                            if(hops>=48||free<shape||free>=shape+48*shape_stride||(free-shape)%shape_stride)
                                fail("group-1 return list crossed the original pool");
                            if(free==released){
                                if(byte(free))fail("returned melee cell still active");
                                returned[seat]=1;break;
                            }
                            free=word(free+4);
                        }
                        if(!returned[seat])fail("closed melee cell did not return to its pool");
                    }
                }
                const auto pose=word(fighter(0)+0x1CDC),lower=f(0,0x5DA);
                const bool hit=i==(scenario?19:27);
                if(hit){
                    auto fork=ram;
                    CPUState pair{};
                    CallObservation amount{contact::amount_entry};
                    const auto cut=mod.run_to_or_return(pair,fork,0x8002BB14,{contact::hp_write,0x80264290},&amount,65536);
                    if(cut!=contact::hp_write||pair.lr!=0x8002F1DC||pair.gpr[3]!=fighter(!scenario)||pair.gpr[4]!=17||
                       amount.count!=1||amount.caller!=0x8002F108||amount.arguments[0]!=0x80377AD8||
                       amount.arguments[1]!=fighter(scenario)||amount.arguments[2]!=fighter(!scenario)||
                       contact::half(fork,fighter(!scenario)+0x1C6)!=60)
                        fail("melee incoming amount and HP writer lost their exact original inputs");
                }
                CPUState collision{};
                CallObservation writer{contact::hp_write};
                const auto cut=mod.run_to_or_return(collision,ram,0x8002BB14,{present_body,0x80264290},&writer,65536);
                if(cut!=present_body||collision.lr!=0x8002C870||collision.gpr[3]!=fighter(0)||
                   writer.count!=unsigned(hit)||(hit&&(writer.caller!=0x8002F1D8||writer.arguments[0]!=fighter(!scenario)||
                   writer.arguments[1]!=17))||half(fighter(0)+0x1C6)!=(scenario&&i>=19?43:60)||
                   half(fighter(1)+0x1C6)!=(!scenario&&i>=27?43:60))
                    fail("melee original collision escaped the first actor presentation cut");
                std::printf("melee-visit: %u %u %u %u %u %u %u %u %u %08X %08X %u %u %u %u %u %u\n",
                            scenario,i,allocated[0],allocated[1],attacks[0],attacks[1],
                            half(fighter(0)+0x26C),half(fighter(1)+0x26C),writer.count,pose,word(fighter(0)+0x1CDC),
                            half(fighter(0)+0x1C6),half(fighter(1)+0x1C6),lower,f(0,0x5DA),returned[0],returned[1]);
            }
        }
    }
    void observe_air_points(const retail_stage_grid_replay::Grids* grids=nullptr){
        const bool p125=grids!=nullptr;
        const unsigned seat=p125?1:0;
        const u32 a=fighter(seat);
        constexpr u32 cache=0x87,count=0x747,policy=0x7CD,meter=0x736;
        constexpr u32 selector=0x5E4,pulse=0x5D4,ready=0x588,flags=0x5E0,local_gate=0x544;
        const char* tag=p125?"p125-air":"sasuke-air";
        const auto actor_visit=[&]{
            auto cpu=seeded_cpu();
            if(mod.run_to_or_return(cpu,ram,scheduler::dispatch,{body_pass_end,0x80264290},nullptr,1u<<20)!=body_pass_end||
               cpu.lr!=0x80029490)fail("p125 original air-point opening left the actor pass");
        };
        if(p125){
            if(!stock_pilot)fail("p125 air points need an exact normal pilot");
            retail_stage_grid_replay::bind(mod,ram,stage,*grids,false);
            at(stage)[0]=1;at(stage+8)[0]=1;at(scene+28)[0]=2;
        }
        unsigned opening=0;
        for(unsigned n=1;n<=224;++n){
            if(p125)actor_visit();else opened_actor_visit();
            if(byte(scene+69)==4){opening=n;break;}
        }
        const auto spec=word(a+0x4AC);
        if(opening!=174||spec!=word(0x803C4D94+4*seat)||!spec||half(a+0x3E8)!=(p125?stock_pilot->model:10)||
           f(seat,0x661)||f(seat,policy)||byte(spec+0x9F)!=3||half(a+meter)!=10000||f(seat,count))
            fail("air-point probe needs the initialized normal count policy");
        if(p125){
            if(word(a+0x4B0)!=0x802D6710||half(a+0x1C6)!=stock_pilot->hp||half(fighter(0)+0x1C6)!=180||
               word(a+0x24)!=0x41200000||f(seat,selector)||f(seat,cache))
                fail("p125 air-point probe needs the selected class and flat floor");
            std::printf("p125-air-open: %04X %u %08X\n",stock_pilot->model,half(a+0x1C6),word(a+0x4B0));
        }
        std::printf("%s-start: %u %u %u %u %u\n",tag,opening,f(seat,0x661),f(seat,policy),byte(spec+0x9F),half(a+meter));
        const auto opened=ram;
        const auto run_lower=[&](unsigned select,u32 entry,u32 callee,u32 caller,bool already_selected=false){
            if(!already_selected){
                CPUState select_cpu{};select_cpu.gpr[3]=a;select_cpu.gpr[4]=select;
                mod.run(select_cpu,ram,0x8006A750,4096);
                if(select_cpu.gpr[3]!=1)fail("declared Sasuke lower state refused");
            }
            if(f(seat,selector)!=select||f(seat,local_gate)||
               word(0x802D37A8+4*f(seat,0x5DB))!=entry)
                fail("air-point selector no longer binds its exact lower handler");
            CPUState cpu{};cpu.gpr[3]=a;
            const auto cut=mod.run_to_or_return(cpu,ram,entry,{callee,0x80264290},nullptr,4096);
            if(cut!=callee||cpu.lr!=caller+4||cpu.gpr[3]!=a){
                std::fprintf(stderr,"air-point entry selector=%u cut=%08X lr=%08X\n",select,cut,cpu.lr);
                fail("Sasuke air-point entry escaped its original prefix");
            }
        };
        run_lower(4,0x8005F978,0x8004BEB8,0x8005FA1C);
        std::printf("%s-entry: 4 0 %u %u %u\n",tag,f(seat,count),half(a+meter),f(seat,cache));
        ram=opened;
        run_lower(5,0x8005FAF0,0x80066AC0,0x8005FB60);
        std::printf("%s-entry: 5 0 %u %u %u\n",tag,f(seat,count),half(a+meter),f(seat,cache));
        for(unsigned used=0;used<=3;++used){
            for(unsigned flick=0;flick<2;++flick){
                ram=opened;
                at(a+count)[0]=u8(used);at(a+cache)[0]=1;at(a+selector)[0]=6;
                store(a+flags,0x40);store16(a+0x5D8,u16(flick?0x21:0));
                CPUState dash{};dash.gpr[3]=a;
                mod.run(dash,ram,0x800693FC,4096);
                if(dash.gpr[3]!=flick||f(seat,selector)!=(flick?15:6)||f(seat,count)!=used||half(a+0x5D8)!=flick)
                    fail("Sasuke air dash selector spent points or changed the flick gate");
                std::printf("%s-dash-gate: %u %u %u %u %u\n",tag,used,flick,dash.gpr[3],f(seat,count),half(a+0x5D8));
                if(flick){
                    run_lower(15,0x80061338,0x80066AC0,0x800613A0,true);
                    std::printf("%s-entry: 15 %u %u %u %u\n",tag,used,f(seat,count),half(a+meter),f(seat,cache));
                }
            }
        }
        for(unsigned active=0;active<2;++active)for(unsigned used=0;used<=3;++used)
            for(unsigned admitted=0;admitted<2;++admitted)for(unsigned inhibit=0;inhibit<3;++inhibit){
                ram=opened;
                at(a+selector)[0]=u8(active?16:6);
                at(a+cache)[0]=1;
                at(a+count)[0]=u8(used);
                at(a+ready)[0]=u8(admitted);
                store(a+pulse,inhibit==1?0:2);
                store(a+flags,0x40|(inhibit==2?2:0));
                CPUState test{};test.gpr[3]=a;
                mod.run(test,ram,active?0x800692BC:0x80069210,4096);
                const unsigned accepted=unsigned((active||admitted)&&used<3&&!inhibit);
                 if(test.gpr[3]!=accepted||f(seat,selector)!=(accepted?8:active?16:6)||f(seat,count)!=used)
                    fail("Sasuke relaunch request changed its count, latch or priority boundary");
                 std::printf("%s-gate: %u %u %u %u %u %u\n",tag,active,used,admitted,inhibit,accepted,f(seat,count));
                if(accepted&&active&&admitted==0&&inhibit==0){
                    run_lower(8,0x80060454,0x8004BEB8,0x80060548,true);
                     std::printf("%s-entry: 8 %u %u %u %u\n",tag,used,f(seat,count),half(a+meter),f(seat,cache));
                }
            }
        for(unsigned used:{1u,3u}){
            ram=opened;
            at(a+count)[0]=u8(used);at(a+cache)[0]=1;
            store(a+flags,word(a+flags)|0x40);
            const auto resource=[&]{
                CPUState cpu{};cpu.gpr[3]=a;
                const auto cut=mod.run_to_or_return(cpu,ram,0x80055568,{0x80059068,0x80264290},nullptr,4096);
                if(cut!=0x80059068||cpu.lr!=0x8005559C||cpu.gpr[3]!=a)
                    fail("Sasuke resource branch left the wrapper before input");
            };
            resource();
            const auto airborne=f(seat,count);
            run_lower(7,0x80060228,0x8004BEB8,0x80060294);
            const auto landed=f(seat,count),cleared=f(seat,cache);
            resource();
            std::printf("%s-land: %u %u %u %u %u %u\n",tag,used,airborne,landed,cleared,f(seat,count),half(a+meter));
        }
        if(!p125)return;
        ram=opened;
        for(unsigned n=1;n<=108;++n){
            store(pad+32,n<=18?0x100:0);
            const std::array clocks{word(scene+168),word(scene+172),word(scene+176)};
            auto cpu=seeded_cpu();
            const auto stop=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},nullptr,1u<<20);
            if(stop||word(scene+168)!=clocks[0]+1||word(scene+172)!=clocks[1]+1||word(scene+176)!=clocks[2]+1||
               half(a+0x1C6)!=stock_pilot->hp||half(fighter(0)+0x1C6)!=180||half(attack_count)||
               word(a+0x1E0)||word(a+0x418)||word(a+0x41C))
                fail("p125 original jump left its returning world, support or contact boundary");
            std::printf("p125-air-world: %u %u %u %u %u %u %u %08X %08X\n",n,unsigned(n<=18),
                         f(seat,selector),f(seat,0x5DB),f(seat,cache),f(seat,count),half(a+meter),word(a+0x24),word(a+0x6D0));
        }
    }
    void observe_type2_camera(const retail_stage_grid_replay::Grids& grids,bool orbit,bool pivot){
        constexpr u32 pilot_body=fighter(1);
        const auto& pilot=ledge_pair[1];
        retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
        at(stage)[0]=1;at(stage+8)[0]=1;at(scene+28)[0]=2;
        put_float(at(scene+5636),-800.f);put_float(at(scene+5644),-300.f);
        put_float(at(scene+5648),450.f);put_float(at(scene+5656),300.f);
        const auto visit=[&](CallObservation* observed){
            auto cpu=seeded_cpu();
            const auto stop=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},observed,1u<<20);
            if(stop){
                std::fprintf(stderr,"camera-stop: %08X %08X\n",stop,cpu.lr);
                fail("camera scene left the returning world boundary");
            }
        };
        unsigned opening=0,followed=0;
        for(unsigned n=1;n<=200;++n){
            CallObservation initialize{0x8000BDA4},follow{0x8000C918};
            initialize.next=&follow;visit(&initialize);
            if(initialize.count!=1||follow.count!=(n==1?0u:2u))fail("camera opening lost actual scheduled callbacks");
            followed+=follow.count;
            if(byte(scene+69)==4){opening=n;break;}
        }
        if(opening!=174||byte(scene+5595)!=3||half(pilot_body+0x3E8)!=pilot.model||
           half(pilot_body+0x1C6)!=pilot.hp||half(fighter(0)+0x3E8)!=0xA||half(fighter(0)+0x1C6)!=180||
           word(pilot_body+0x4B0)!=pilot.config||word(pilot_body+0x4AC)!=word(0x803C4D98)||
           f(1,0x661)!=2||f(1,0x7CD)!=2)
            fail("camera opening escaped the declared normal roster");
        for(unsigned n=0;n<64;++n){
            CallObservation follow{0x8000C918};visit(&follow);
            if(follow.count!=2)fail("camera warming did not return both views");
        }
        if(f(1,0x5E4)||f(1,0x87)||word(pilot_body+0x24)!=0x41200000||half(pilot_body+0x736)!=10000)
            fail("camera replay did not warm to the declared idle pilot");
        std::printf("camera-open: %04X %u %u %u %u %u\n",pilot.model,opening,followed,64u,byte(scene+5595),byte(scene+5596));
        struct HeightRead {
            unsigned seen=0,actor_state=0,group=0,lock=0;
            u32 site=0,target=0;
            std::array<u32,6> inputs{};
        };
        struct OrbitRead {
            unsigned inlet=0,outlet=0;
            u32 flags=0;
            std::array<u32,10> inputs{};
            std::array<u32,6> outputs{};
        };
        struct PivotRead {
            unsigned seen=0,roll=0;
            u32 flags=0;
            std::array<u32,22> words{};
        };
        const auto opened=ram;
        for(unsigned arm=0;arm<2;++arm){
            ram=opened;
            for(unsigned n=1;n<=180;++n){
                const bool x=arm&&n<=60;
                store(pad,0);store(pad+32,x?0x400:0);
                const std::array clocks{word(scene+168),word(scene+172),word(scene+176)};
                std::array<HeightRead,2> sampled_height{};
                std::array<PivotRead,2> sampled_pivot{};
                CallObservation follow{pivot?0x800450E0u:0x8000C918u},height{0x8000FC2C};
                follow.next=&height;height.context=&sampled_height;
                if(pivot){
                    follow.context=&sampled_pivot;
                    follow.visit=[](const CPUState& cpu,void* context){
                        const auto seat=cpu.gpr[3]==battle_camera(1)+0x394?1u:0u;
                        const auto camera=battle_camera(seat),scratch=cpu.gpr[4]-GC_RAM_BASE;
                        if(cpu.lr!=0x8000FF94||cpu.gpr[3]!=camera+0x394||cpu.gpr[5]!=camera+0x324||
                           scratch>GC_MAIN_RAM_SIZE-12||scratch%4)
                            fail("camera unprojection escaped its original bound-target caller");
                        auto& read=(*static_cast<std::array<PivotRead,2>*>(context))[seat];
                        const auto* a=cpu.ram+fighter(seat)-GC_RAM_BASE;
                        const auto* c=cpu.ram+camera-GC_RAM_BASE;
                        if(++read.seen!=1||a[0x582]||be32(a+0x508)!=fighter(1-seat))
                            fail("camera pivot escaped its group-0 bound owner");
                        read.flags=be32(a+0x5E0);read.roll=c[0x360];
                        const unsigned band=0x8A4+(read.flags&0x40?16:0);
                        for(unsigned k=0;k<12;++k)read.words[k]=be32(c+0x394+4*k);
                        for(unsigned k=0;k<3;++k)read.words[12+k]=be32(a+0x50C+4*k);
                        read.words[15]=be32(a+band);read.words[16]=be32(a+band+4);
                        read.words[17]=std::bit_cast<u32>(float(cpu.fpr[1]));
                        read.words[18]=std::bit_cast<u32>(float(cpu.fpr[2]));
                        for(unsigned k=0;k<3;++k)read.words[19+k]=be32(cpu.ram+scratch+4*k);
                    };
                }
                height.visit=[](const CPUState& cpu,void* context){
                    const auto seat=cpu.gpr[4]==fighter(1)?1u:0u;
                    const auto actor=fighter(seat),view=battle_camera(seat);
                    if(cpu.gpr[3]!=view||cpu.gpr[4]!=actor)fail("camera height caller crossed its original view owner");
                    auto& sample=(*static_cast<std::array<HeightRead,2>*>(context))[seat];
                    if(++sample.seen!=1)fail("camera height lane ran twice for one view");
                    const auto* a=cpu.ram+actor-GC_RAM_BASE;
                    const auto* v=cpu.ram+view-GC_RAM_BASE;
                    sample.actor_state=a[0x3F1];sample.group=a[0x582];sample.lock=a[0x7C9];
                    sample.site=cpu.lr-4;sample.target=be32(a+0x508);
                    sample.inputs={be32(a+0x88C),be32(v+0x354),be32(v+0x350),be32(v+0x310),be32(a+0x24),be32(a+0x6D0)};
                };
                std::array<OrbitRead,2> sampled_orbit{};
                CallObservation projected{0x8020BA78},angles{0x800101C8};
                if(orbit){
                    height.next=&projected;projected.next=&angles;
                    projected.context=angles.context=&sampled_orbit;
                }
                projected.visit=[](const CPUState& cpu,void* context){
                    if(cpu.lr!=0x8000D178)return;
                    const auto seat=cpu.gpr[3]==battle_camera(1)+0x300?1u:0u;
                    const auto camera=battle_camera(seat);
                    if(cpu.gpr[3]!=camera+0x300||cpu.gpr[4]!=camera+0x324||cpu.gpr[5]!=camera+0x33C)
                        fail("mode-4 orbit lost the projected opponent inlet");
                    auto& sample=(*static_cast<std::array<OrbitRead,2>*>(context))[seat];
                    const auto* a=cpu.ram+fighter(seat)-GC_RAM_BASE;
                    const auto* c=cpu.ram+camera-GC_RAM_BASE;
                    if(++sample.inlet!=1||be32(a+0x508)!=fighter(1-seat))fail("mode-4 orbit target ownership changed");
                    sample.flags=be32(a+0x5E0);
                    for(unsigned k=0;k<3;++k){
                        sample.inputs[k]=be32(c+0x300+4*k);
                        sample.inputs[k+3]=be32(c+0x324+4*k);
                        sample.inputs[k+6]=be32(c+0x318+4*k);
                    }
                    sample.inputs[9]=be32(c+0x348);
                };
                angles.visit=[](const CPUState& cpu,void* context){
                    const auto seat=cpu.gpr[3]==battle_camera(1)?1u:0u;
                    const auto camera=battle_camera(seat);
                    if(cpu.lr!=0x8000D2E8||cpu.gpr[3]!=camera||cpu.gpr[4]!=fighter(seat))
                        fail("mode-4 orbit did not reach the original angle inlet");
                    auto& sample=(*static_cast<std::array<OrbitRead,2>*>(context))[seat];
                    if(sample.inlet!=1||++sample.outlet!=1)fail("mode-4 orbit publication is out of order");
                    const auto* c=cpu.ram+camera-GC_RAM_BASE;
                    for(unsigned k=0;k<3;++k){
                        sample.outputs[k]=be32(c+0x318+4*k);
                        sample.outputs[k+3]=be32(c+0x2E8+4*k);
                    }
                };
                visit(&follow);
                if(follow.count!=2||height.count!=2||word(scene+168)!=clocks[0]+1||word(scene+172)!=clocks[1]+1||
                   word(scene+176)!=clocks[2]+1||half(pilot_body+0x1C6)!=pilot.hp||half(fighter(0)+0x1C6)!=180||
                   half(attack_count)||word(pilot_body+0x418)||word(pilot_body+0x41C))
                    fail("camera replay left ordinary world ownership");
                std::printf("camera-visit: %u %u %u %u %u\n",arm,n,unsigned(x),f(1,0x5E4),half(pilot_body+0x736));
                for(unsigned seat=0;seat<2;++seat){
                    const auto c=battle_camera(seat);
                    const auto& r=sampled_height[seat];
                    const auto caller_view=c+(pivot?0x394u:0u);
                    if(!r.seen||!byte(c)||f(seat,0x3F1)!=r.actor_state||
                       std::find(follow.first_arguments,follow.first_arguments+2,caller_view)==follow.first_arguments+2)
                        fail("original camera update did not publish the sampled view");
                    std::printf("camera-height: %u %u %u %u %u %08X %08X",seat,byte(c+0x2E6),r.actor_state,r.group,r.lock,r.site,r.target);
                    for(const auto value:r.inputs)std::printf(" %08X",value);
                    for(const auto off:{0x350u,0x304u,0x2E8u,0x2ECu,0x2F0u,0x300u,0x308u,0x348u})
                        std::printf(" %08X",word(c+off));
                    std::putchar('\n');
                    if(orbit){
                        const auto& o=sampled_orbit[seat];
                        if(o.inlet!=1||o.outlet!=1)fail("missing original mode-4 orbit visit");
                        std::printf("camera-orbit: %u %08X",seat,o.flags);
                        for(const auto value:o.inputs)std::printf(" %08X",value);
                        for(const auto value:o.outputs)std::printf(" %08X",value);
                        std::putchar('\n');
                    }
                    if(pivot){
                        const auto& p=sampled_pivot[seat];
                        if(p.seen!=1||p.flags!=sampled_orbit[seat].flags)fail("camera pivot inputs escaped the same orbit visit");
                        std::printf("camera-pivot: %u %08X %u",seat,p.flags,p.roll);
                        for(const auto value:p.words)std::printf(" %08X",value);
                        std::putchar('\n');
                    }
                }
            }
        }
    }
    void observe_type2_glide(const retail_stage_grid_replay::Grids& grids,bool fly){
        constexpr u32 a=fighter(1),peer=fighter(0);
        const auto& pilot=ledge_pair[1];
        retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
        at(stage)[0]=1;at(stage+8)[0]=1;at(scene+28)[0]=2;
        put_float(at(scene+5636),-800.f);put_float(at(scene+5644),-300.f);
        put_float(at(scene+5648),450.f);put_float(at(scene+5656),300.f);
        unsigned opening=0;
        for(unsigned n=1;n<=200;++n){
            auto cpu=seeded_cpu();
            const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{body_pass_end,0x80264290},nullptr,1u<<20);
            if(cut!=body_pass_end||cpu.lr!=0x80029490){
                std::fprintf(stderr,"type2-opening: %04X %u %08X %08X\n",pilot.model,n,cut,cpu.lr);
                fail("type-2 opening left the scheduled actor pass");
            }
            if(byte(scene+69)==4){opening=n;break;}
        }
        const auto spec=word(a+0x4AC);
        if(opening!=174||half(a+0x3E8)!=pilot.model||half(a+0x1C6)!=pilot.hp||half(peer+0x1C6)!=180||
           word(a+0x4B0)!=pilot.config||spec!=word(0x803C4D98)||f(1,0x661)!=2||f(1,0x7CD)!=2||
           f(1,0x5E4)||f(1,0x87)||word(a+0x24)!=0x41200000||half(a+0x736)!=10000||f(1,0x747))
            fail("type-2 glide lost the exact normal start");
        std::printf("type2-open: %04X %u %u %08X %u %u %u\n",pilot.model,opening,pilot.hp,pilot.config,f(1,0x661),f(1,0x7CD),byte(spec+0x9F));
        const auto refill_controls=[&](unsigned n){
            const auto cache=f(1,0x87),points=f(1,0x747);
            for(unsigned inhibit=0;inhibit<2;++inhibit)for(unsigned delay=0;delay<2;++delay){
                auto fork=ram;
                const auto flags=(word(a+0x5E0)&~0x80u)|(inhibit?0x80u:0);
                put32(contact::at(fork,a+0x5E0),flags);
                put16(contact::at(fork,a+0x736),4000);
                put16(contact::at(fork,a+0x73A),delay);
                auto cpu=seeded_cpu();cpu.gpr[3]=a;
                mod.run(cpu,fork,0x8005568C,4096);
                const auto read_half=[&](u32 offset){
                    const auto* p=contact::at(fork,a+offset);
                    return (u32(p[0])<<8)|p[1];
                };
                std::printf("type2-refill: %u %u %08X 4000 %u %u %u %u %u\n",n,cache,flags,delay,points,
                    read_half(0x736),read_half(0x73A),*contact::at(fork,a+0x747));
            }
        };
        const auto opened=ram;
        for(unsigned arm=0;arm<(fly?7u:3u);++arm){
            ram=opened;
            unsigned fall=0,glide=0;
            for(unsigned n=1;n<=(fly?440u:300u);++n){
                const bool jump=fly?(2<=arm&&arm<=5&&(n<=18||(arm>=4&&51<=n&&n<=115))):
                    n<=18||(arm&&fall&&n>=fall+5&&n<=115);
                const bool x=fly&&(arm==1?n<=60:arm==3?20<=n&&n<=80:arm==5?72<=n&&n<=112:arm==6&&(n==1||n==30));
                const bool right=!fly&&arm==2&&glide&&glide+4<=n&&n<=glide+6;
                store(pad,0);store(pad+32,(jump?0x100:0)|(right?0x20000:0)|(x?0x400:0));
                at(pad+32+22)[0]=right?63:0;
                const std::array clocks{word(scene+168),word(scene+172),word(scene+176)};
                const auto before=half(a+0x736),delay=half(a+0x73A);
                const auto points=f(1,0x747),cached=f(1,0x87);
                CallObservation recover{0x8005568C},inlet{0x80059068},debit{0x800664A0},touch{0x80065E64},
                    request_selector{0x8006A750};
                recover.next=&inlet;inlet.next=&debit;debit.next=fly?&request_selector:&touch;
                recover.sample=[](const CPUState& cpu){return be32(cpu.ram+a-GC_RAM_BASE+0x5E0);};
                inlet.sample=[](const CPUState& cpu){
                    if(cpu.gpr[3]!=a)return 0xFFFFFFFFu;
                    const auto* p=cpu.ram+a-GC_RAM_BASE+0x736;
                    if(p[4])fail("type-2 recovery delay exceeded the report");
                    return (u32(p[0])<<24)|(u32(p[1])<<16)|(u32(p[5])<<8)|p[0x11];
                };
                debit.sample=[](const CPUState& cpu){return be32(cpu.ram+a-GC_RAM_BASE+0x5F4);};
                request_selector.sample=[](const CPUState& cpu){return cpu.lr-4;};
                touch.sample=[](const CPUState& cpu){return be32(cpu.ram+a-GC_RAM_BASE+0x24);};
                auto cpu=seeded_cpu();
                const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&recover,1u<<20);
                unsigned gates=0,flags=0,entries=0,after=0;
                for(unsigned j=0;j<std::min(recover.count,8u);++j)if(recover.first_arguments[j]==a){++gates;flags=recover.samples[j];}
                for(unsigned j=0;j<std::min(inlet.count,8u);++j)if(inlet.first_arguments[j]==a){++entries;after=inlet.samples[j];}
                const auto attacks=half(attack_count);
                if(cut||word(scene+168)!=clocks[0]+1||word(scene+172)!=clocks[1]+1||word(scene+176)!=clocks[2]+1||
                   gates!=1||entries!=1||debit.count>1||request_selector.count>8||
                   half(a+0x1C6)!=pilot.hp||half(peer+0x1C6)!=180||
                   word(a+0x418)||word(a+0x41C)||word(a+0x1E0)||attacks>(fly?8u:0u)){
                    std::fprintf(stderr,"type2-stop: %04X %u %u %08X %08X %u %u %u %u\n",pilot.model,arm,n,cut,cpu.lr,gates,entries,debit.count,attacks);
                    fail("type-2 glide left the returning movement scope");
                }
                if(debit.count){
                    if(debit.arguments[0]!=a||debit.arguments[1]>3)fail("type-2 charge lost its actor inlet");
                    if(fly)std::printf("type2-fly-cost: %u %u %08X %08X\n",n,debit.arguments[1],debit.caller,debit.samples[0]);
                    else std::printf("type2-cost: %u %u %08X\n",n,debit.arguments[1],debit.caller);
                }
                for(unsigned j=0;j<std::min(touch.count,8u);++j)if(touch.first_arguments[j]==a)
                    std::printf("type2-touch: %u %08X %08X\n",n,touch.caller,touch.samples[j]);
                const auto selected=f(1,0x5E4);
                if(!fall&&selected==6)fall=n;
                if(!glide&&selected==18)glide=n;
                if(fly){
                    for(unsigned j=0;j<attacks;++j)if(word(word(attack_list+4*j)+0x20)!=a)
                        fail("type-2 Fly published an attack outside its original owner");
                    for(unsigned j=0;j<std::min(request_selector.count,8u);++j)if(request_selector.first_arguments[j]==a)
                        std::printf("type2-x-select: %u %u %08X\n",n,request_selector.second_arguments[j],request_selector.samples[j]);
                    std::printf("type2-x: %u %u %u %08X %u %u\n",arm,n,unsigned(x),word(a+0x5D4),f(1,0x71D),attacks);
                }
                std::printf("type2-visit: %u %u %u %u %u %u %u %08X %08X %u %u %u %u %u %u %08X %08X %08X %08X %08X\n",
                    arm,n,unsigned(jump),unsigned(right),before,delay,points,flags,after,half(a+0x736),half(a+0x73A),f(1,0x747),
                    selected,f(1,0x5DB),f(1,0x87),word(a+0x5E0),word(a+0x24),word(a+0x6D0),word(a+0x754),word(a+0x20));
                if(!fly&&!arm&&(n==17||(cached&&!f(1,0x87))))refill_controls(n);
            }
        }
    }
    void observe_dragon_air(const retail_stage_grid_replay::Grids& grids,Run run){
        constexpr u32 a=fighter(1),peer=fighter(0);
        constexpr std::array<std::array<float,2>,6> receiver_xz{{{-800.f,-300.f},{640.f,300.f},{260.f,300.f},
                                                               {-160.f,100.f},{650.f,155.f},{-10.f,80.f}}};
        const bool fall_probe=dragon_fall_world(run);
        const bool receiver_control=dragon_receiver_control(run);
        const unsigned layout=run==Run::dragon_fall_near?1:run==Run::dragon_fall_mirror?2:
            run==Run::dragon_fall_wide_left?3:run==Run::dragon_fall_air_right?4:run==Run::dragon_fall_air_left?5:
            run==Run::dragon_fall_air_right_grounded?6:run==Run::dragon_fall_air_left_grounded?7:0;
        const auto& spawn=receiver_xz[layout>=6?layout-2:layout];
        const auto& dragon=ledge_pair[1];
        retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
        at(stage)[0]=1;at(stage+8)[0]=1;at(scene+28)[0]=2;
        put_float(at(scene+5636),spawn[0]);put_float(at(scene+5644),spawn[1]);
        put_float(at(scene+5648),450.f);put_float(at(scene+5656),300.f);
        unsigned opening=0;
        for(unsigned n=1;n<=200;++n){
            auto cpu=seeded_cpu();
            if(mod.run_to_or_return(cpu,ram,scheduler::dispatch,{body_pass_end,0x80264290},nullptr,1u<<20)!=body_pass_end||
               cpu.lr!=0x80029490)fail("type-4 Dragon opening left its supported actor pass");
            if(byte(scene+69)==4){opening=n;break;}
        }
        const auto spec=word(a+0x4AC);
        if(opening!=174||half(a+0x3E8)!=dragon.model||half(a+0x1C6)!=dragon.hp||half(fighter(0)+0x1C6)!=180||
           word(a+0x4B0)!=dragon.config||spec!=word(0x803C4D98)||f(1,0x661)!=4||f(1,0x7CD)!=1)
            fail("type-4 Dragon opening changed the exact normal actor or resource policy");
        std::printf("dragon-air-open: %04X %u %u %08X %u %u %u %08X %u %u\n",dragon.model,opening,dragon.hp,dragon.config,
                    f(1,0x661),f(1,0x7CD),byte(spec+0x9F),word(a+0x24),f(1,0x87),half(a+0x736));
        for(unsigned n=1;n<=64;++n){
            auto cpu=seeded_cpu();
            if(mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},nullptr,1u<<20))
                fail("type-4 Dragon opening landing did not return");
        }
        if(f(1,0x5E4)||f(1,0x87)||word(a+0x24)!=0x41200000||half(a+0x736)!=10000||f(1,0x747))
            fail("type-4 Dragon did not finish its opening landing at full meter");
        std::puts("dragon-air-warm: 64");
        if(fall_probe){
            std::printf("dragon-fall-layout: %u %08X %08X %08X %08X\n",layout,
                word(peer+0x20),word(peer+0x28),word(a+0x20),word(a+0x28));
        }
        const auto opened=ram;
        for(unsigned arm=fall_probe?1u:0u;arm<(fall_probe?2u:3u);++arm){
            ram=opened;
            unsigned ascent=0;
            for(unsigned n=1;n<=260;++n){
                const bool jump=arm&&n<=110;
                const bool right=arm==0?(8<=n&&n<=20):arm==2&&ascent&&(ascent+4<=n&&n<=ascent+21);
                const bool receiver_jump=(layout==4||layout==5)&&170<=n&&n<=201;
                store(pad,receiver_jump?0x100:0);
                store(pad+32,(jump?0x100:0)|(right?0x20000:0));
                at(pad+32+22)[0]=right?63:0;
                const std::array clocks{word(scene+168),word(scene+172),word(scene+176)};
                const auto before=half(a+0x736);
                const auto delay=half(a+0x73A);
                const auto cached=f(1,0x87);
                const auto points=f(1,0x747);
                CallObservation recover{0x8005568C},inlet{0x80059068},debit{0x800664A0},hit{contact::hp_write},
                                amount{contact::amount_entry};
                const bool falling_contact=fall_probe&&n>=140;
                recover.next=&inlet;
                inlet.next=falling_contact?&amount:&debit;
                if(fall_probe)debit.next=&hit;
                amount.next=&hit;
                recover.sample=[](const CPUState& cpu){return cpu.gpr[3]==a?cpu.ram[a-GC_RAM_BASE+0x87]:255u;};
                inlet.sample=[](const CPUState& cpu){
                    if(cpu.gpr[3]!=a)return 0xFFFFFFFFu;
                    const auto* p=cpu.ram+a-GC_RAM_BASE+0x736;
                    if(p[4])fail("Dragon recovery delay exceeded its bounded report");
                    return (u32(p[0])<<24)|(u32(p[1])<<16)|(u32(p[5])<<8)|p[0x11];
                };
                debit.sample=[](const CPUState& cpu){return cpu.gpr[3]==a?be32(cpu.ram+a-GC_RAM_BASE+0x5F4):0xFFFFFFFFu;};
                hit.visit=[](const CPUState& cpu,void*){
                    if(cpu.gpr[3]!=peer||cpu.lr!=0x8002F1DC||cpu.gpr[4]>180)
                        fail("Dragon fall HP escaped the exact original receiver");
                };
                hit.sample=[](const CPUState& cpu){
                    const auto* hp=cpu.ram+peer-GC_RAM_BASE+0x1C6;
                    return (u32(hp[0])<<8)|hp[1];
                };
                amount.sample=[](const CPUState& cpu){
                    if(cpu.lr!=0x8002F10C||cpu.gpr[4]!=a||cpu.gpr[5]!=peer)fail("Dragon fall amount escaped the original pair");
                    constexpr u32 pool=0x81110000;
                    const auto offset=[&](u32 cell,u32 owner){
                        if(cell<pool||cell>=pool+64*shape_stride||(cell-pool)%shape_stride)
                            fail("Dragon fall amount lost an exact pair shape");
                        const auto* q=cpu.ram+cell-GC_RAM_BASE;
                        const auto hit=be32(q+0x28),block=be32(cpu.ram+owner-GC_RAM_BASE+0x3FC);
                        if(be32(q+0x20)!=owner||hit<block||hit-block>=7840)
                            fail("Dragon fall amount shape escaped its actor hit block");
                        return hit-block;
                    };
                    // The original pair handler retains its attack and
                    // receiver shape in r20 and r21 at the amount call.
                    return (offset(cpu.gpr[20],a)<<16)|offset(cpu.gpr[21],peer);
                };
                auto cpu=seeded_cpu();
                const auto stop=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&recover,1u<<20);
                unsigned gates=0,resource_cache=255,owns=0,after_resource=0;
                for(unsigned j=0;j<std::min(recover.count,8u);++j)if(recover.first_arguments[j]==a){
                    ++gates;resource_cache=recover.samples[j];
                }
                for(unsigned j=0;j<std::min(inlet.count,8u);++j)if(inlet.first_arguments[j]==a){
                    ++owns;after_resource=inlet.samples[j];
                }
                const auto attacks=half(attack_count);
                if(stop||word(scene+168)!=clocks[0]+1||word(scene+172)!=clocks[1]+1||word(scene+176)!=clocks[2]+1||
                   gates!=1||resource_cache>1||owns!=1||debit.count>1||hit.count>2||amount.count>2||
                   (!falling_contact&&hit.count)||half(a+0x1C6)!=dragon.hp||
                   (!fall_probe&&(half(peer+0x1C6)!=180||word(a+0x418)))||attacks>4||word(a+0x1E0)||word(a+0x41C)){
                    std::fprintf(stderr,"Dragon %04X arm=%u visit=%u cut=%08X lr=%08X resource=%u/%u debit=%u clocks=%u/%u/%u hp=%u/%u attacks=%u support=%08X\n",
                                 dragon.model,arm,n,stop,cpu.lr,gates,owns,debit.count,word(scene+168)-clocks[0],
                                 word(scene+172)-clocks[1],word(scene+176)-clocks[2],half(a+0x1C6),half(fighter(0)+0x1C6),attacks,word(a+0x1E0));
                    fail("type-4 Dragon movement left its returning world or original resource boundary");
                }
                for(unsigned j=0;j<attacks;++j)
                    if(word(word(attack_list+4*j)+0x20)!=a)
                        fail("type-4 probe cannot publish an unowned attack");
                if(debit.count){
                    if(debit.arguments[0]!=a||debit.arguments[1]>3)fail("Dragon cost did not identify its exact actor and index");
                    std::printf("dragon-air-cost: %u %u %08X %08X\n",n,debit.arguments[1],debit.caller,debit.samples[0]);
                }
                const auto selected=f(1,0x5E4),airborne=f(1,0x87);
                if(!ascent&&selected==5&&airborne)ascent=n;
                std::printf("dragon-air-visit: %u %u %u %u %u %u %u %u %u %08X %u %u %u %u %u %u %u %04X %08X %08X %08X %08X\n",
                    arm,n,unsigned(jump),unsigned(right),cached,resource_cache,before,delay,points,after_resource,half(a+0x736),half(a+0x73A),
                    f(1,0x747),selected,f(1,0x5DB),airborne,attacks,half(a+0x5D8),word(a+0x5F4),word(a+0x20),word(a+0x24),word(a+0x6D0));
                if(fall_probe){
                    for(unsigned j=0;j<amount.count;++j)
                        std::printf("dragon-fall-amount: %u %08X %u %u\n",n,amount.first_arguments[j],
                                    amount.samples[j]>>16,amount.samples[j]&0xFFFF);
                    for(unsigned j=0;j<hit.count;++j)
                        std::printf("dragon-fall-hp: %u %u %u\n",n,hit.second_arguments[j],hit.samples[j]);
                    if((140<=n&&n<=(receiver_control?206u:201u))||hit.count||n==260){
                        std::printf("dragon-fall-peer: %u %u %u %u %u %u %08X %08X %08X\n",
                            n,half(peer+0x1C6),half(peer+0x20C),byte(peer+0x26E),word(peer+0x41C),word(a+0x418),
                            word(peer+0x20),word(peer+0x24),word(peer+0x28));
                        if(receiver_control)
                            std::printf("dragon-fall-air-peer: %u %u %u %u %u %u %u\n",n,unsigned(receiver_jump),
                                f(0,0x5E4),f(0,0x87),half(peer+0x20C),half(peer+0x20E),half(peer+0x210));
                    }
                    for(unsigned j=0;j<attacks;++j){
                        const auto q=word(attack_list+4*j);
                        const auto record=word(q+0x28),block=word(a+0x3FC);
                        if(record<block||record-block>=7840)fail("Dragon fall shape lost its original actor hit block");
                        std::printf("dragon-fall-shape: %u %u %u %u %08X %08X %08X %08X %08X %08X\n",
                            n,j,record-block,half(a+0x26C),word(q+0x58),word(q+0x64),word(q+0x68),word(q+0x6C),
                            word(q+0x7C),word(q+0x88));
                    }
                }
            }
        }
    }
    void observe_emperor(const retail_stage_grid_replay::Grids& grids){
        constexpr auto a=fighter(0);
        const auto initial=ram;
        unsigned route=0;
        const auto show=[&](const char* tag,unsigned visit,std::vector<u8>& bytes){
            auto* obj=contact::at(bytes,a);
            const auto read=[](const u8* ptr){return std::bit_cast<float>(be32(ptr));};
            std::printf("emperor-%s: %u %u %.5f %.5f %.5f %u %u %u %u %u %u %08X\n",tag,route,visit,
                read(obj+0x20),read(obj+0x24),read(obj+0x28),contact::half(bytes,a+0x72),
                obj[0x18],obj[0x493],obj[0x661],obj[0x43B],obj[0x43C],be32(obj+0x5E0));
        };
        const auto at_cut=[&](std::vector<u8>& in,u32 entry,u32 target,u32 ret,unsigned actor_reg){
            CPUState cpu{};
            if(entry==0x80056D28)cpu.gpr[3]=a;
            const auto cut=mod.run_to_or_return(cpu,in,entry,{target,body_pass_end,0x80264290},nullptr,1u<<20);
            if(cut!=target||cpu.lr!=ret||cpu.gpr[actor_reg]!=a){
                std::fprintf(stderr,"Emperor route=%u entry=%08X wanted=%08X cut=%08X lr=%08X arg=%08X\n",
                    route,entry,target,cut,cpu.lr,cpu.gpr[actor_reg]);
                fail("Emperor sample left its exact original owner/caller boundary");
            }
        };
        const auto actor_visit=[&](std::vector<u8>& in,unsigned visit,CallObservation* poll=nullptr){
            CPUState cpu{};
            const auto cut=mod.run_to_or_return(cpu,in,scheduler::dispatch,{body_pass_end,0x80264290},poll,1u<<20);
            if(cut!=body_pass_end||cpu.lr!=0x80029490){
                std::fprintf(stderr,"Emperor route=%u actor visit=%u cut=%08X lr=%08X info=%08X\n",route,visit,cut,cpu.lr,cpu.gpr[4]);
                fail("emperor actor dispatch left the supported prefix");
            }
        };
        const auto axis=[&](std::vector<u8>& in){contact::at(in,pad+22)[0]=63;};
        const auto same_pose=[&](std::vector<u8>& x,std::vector<u8>& y){
            return !std::memcmp(contact::at(x,a+0x20),contact::at(y,a+0x20),12)&&
                contact::half(x,a+0x72)==contact::half(y,a+0x72);
        };
        for(;route<2;++route){
            ram=initial;
            if(route){
                retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
                at(mode+50)[0]=1;at(scene+28)[0]=2; // declared st42 table route
            }
            {
                auto fork=ram;
                at_cut(fork,scheduler::dispatch,0x801D634C,0x80054460,3);
                show("class-inlet",0,fork);
            }
            {
                auto placed=ram;
                at_cut(placed,scheduler::dispatch,0x80056D28,0x800544D8,3);
                show("placement-inlet",0,placed);
                auto fork=placed;CPUState cpu{};cpu.gpr[3]=a;
                if(mod.run_to_or_return(cpu,fork,0x80056D28,{0x8003F044},nullptr,4096)!=0x8003F044||
                   cpu.lr!=0x8005755C||cpu.gpr[4]!=a+0x20)
                    fail("Emperor static placement projection lost the position owner");
                show("before-static",0,fork);
                fork=placed;
                at_cut(fork,0x80056D28,0x80037B98,0x800575AC,3);
                if(contact::half(fork,0x80436244)||contact::half(fork,0x8043624C))
                    fail("Emperor placement needs the declared empty dynamic lists");
                show("before-dynamic",0,fork);
                CPUState finish{};finish.gpr[3]=a;
                mod.run(finish,placed,0x80056D28,4096);
                show("placement-return",0,placed);
                actor_visit(ram,1);
                if(!same_pose(placed,ram)||half(a+0x1C6)!=2000||f(0,0x18)!=1||f(0,0x493)||f(0,0x661)!=8)
                    fail("constructor does not retain the qualified Emperor placement");
                show("constructed",1,ram);
            }
            unsigned first_pin=0,open=0;
            auto before=ram;
            for(unsigned visit=2;visit<=200&&!open;++visit){
                if(!first_pin)before=ram;
                actor_visit(ram,visit);
                if(!first_pin&&word(a+0x24)==0x44FA0000&&half(a+0x72)==8192){
                    first_pin=visit;
                    at_cut(before,scheduler::dispatch,0x801D6494,0x800555C4,3);
                    show("first-pre",visit,before);
                    show("first-pin",visit,ram);
                }
                if(first_pin&&(word(a+0x20)||word(a+0x24)!=0x44FA0000||word(a+0x28)||half(a+0x72)!=8192))
                    fail("Emperor pose did not retain the ordinary class pin");
                if(byte(scene+69)==4){
                    open=visit;show("open",visit,ram);
                }
            }
            if(!first_pin||!open)fail("Emperor did not reach a pinned and opened source actor");
            {
                auto fork=ram;axis(fork);
                at_cut(fork,scheduler::dispatch,0x801D6494,0x800555C4,3);
                show("active-pre",open+1,fork);
                fork=ram;axis(fork);
                at_cut(fork,scheduler::dispatch,0x801D6574,0x80055634,3);
                show("active-post-inlet",open+1,fork);
                fork=ram;axis(fork);
                at_cut(fork,scheduler::dispatch,0x8005B880,0x80055674,3);
                show("active-post-return",open+1,fork);
            }
            auto neutral=ram;
            actor_visit(neutral,open+1);
            axis(ram);
            CallObservation poll{0x80056900};
            actor_visit(ram,open+1,&poll);
            if(poll.count!=2||poll.first_arguments[0]!=a||f(0,0x5CA)!=63||
               !same_pose(neutral,ram)||word(a+0x24)!=0x44FA0000||half(a+0x72)!=8192)
                fail("steering packet missed the installed actor or moved the class pin");
            std::printf("emperor-input: %u %u %u %u %04X %u %u %u %u\n",route,open+1,poll.count,f(0,0x5CA),
                        half(a+0x5D8),f(0,0x5E4),f(0,0x5DA),f(0,0x5DB),f(0,0x87));
            show("active",open+1,ram);
            at(pad+22)[0]=0;
            actor_visit(ram,open+2);
            show("active",open+2,ram);

            auto saved=ram;
            call(0x8008A28C);call(0x80089AEC);
            const auto count=half(contact::receiver_count);
            if(count>64)fail("Emperor receiver registry extent");
            std::array<u32,2> ordinals{};
            for(unsigned i=0;i<count;++i){
                const auto cell=word(contact::receiver_registry+4*i);
                const auto owner=word(cell+0x20),desc=word(cell+0x28);
                if(owner!=a&&owner!=fighter(1))fail("Emperor rebuild published a foreign receiver");
                const auto bank=word(owner+0x3FC)+32;
                const unsigned seat=owner==a?0:1;
                if(desc<bank||desc>=bank+32*80||(desc-bank)%80)
                    fail("Emperor receiver crossed its actor's descriptor bank");
                const auto bit=u32(1)<<((desc-bank)/80);
                if(ordinals[seat]&bit)fail("Emperor rebuild duplicated a descriptor");
                ordinals[seat]|=bit;
            }
            if(!same_pose(saved,ram)||word(a+0x1E0))fail("receiver rebuild changed the pin or obtained a support owner");
            std::printf("emperor-receivers: %u %u %u %08X %08X %u\n",route,open+2,count,ordinals[0],ordinals[1],f(0,0x1DE));

            for(unsigned select:{1u,2u,3u,4u,7u,27u,28u,0u}){
                for(unsigned lane=0;lane<2;++lane){
                    ram=saved;CPUState gate{};gate.gpr[3]=a;gate.gpr[4]=select;
                    mod.run(gate,ram,lane?0x8006A750:0x8006A6FC,4096);
                    const auto s=f(0,lane?0x5DB:0x5DA);
                    if(gate.gpr[3]!=unsigned(!select)||s!=52||!same_pose(saved,ram)||
                       (select&&std::memcmp(at(a),contact::at(saved,a),actor_stride)))
                        fail("Emperor lane admitted an unqualified steering, ground or cruise selector");
                    std::printf("emperor-selector: %u %u %u %u %u\n",route,lane,select,gate.gpr[3],s);
                }
            }
        }
    }
    void observe_hover(const retail_stage_grid_replay::Grids& grids){
        retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
        at(scene+28)[0]=2;
        const auto visit=[&](CallObservation* marker=nullptr){
            CPUState cpu{};
            const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{body_pass_end,0x80264290},marker,1u<<20);
            if(cut!=body_pass_end||cpu.lr!=0x80029490){
                std::fprintf(stderr,"hover actor cutoff=%08X lr=%08X info=%08X\n",cut,cpu.lr,cpu.gpr[4]);
                fail("hover actor dispatch left the supported prefix");
            }
        };
        unsigned opens=0;
        for(unsigned n=1;n<=200;++n){
            visit();
            if(byte(scene+69)==4){opens=n;break;}
        }
        if(opens!=174)fail("hover controls did not enter opened normal scene");
        const auto opened=ram;
        for(unsigned seat=0;seat<2;++seat){
            ram=opened;
            const auto a=fighter(seat);
            const unsigned lift=seat?17:13,fall=seat?47:24,touch=seat?71:77,idle=seat?116:95;
            if(half(a+0x3E8)!=hover_models[seat]||half(a+0x1C6)!=150||f(seat,0x661)!=2*seat||
               f(seat,0x7CD)!=2*seat||f(seat,0x5E4)||word(a+0x24)!=0x41200000)
                fail("hover control needs its archive-loaded normal start and floor");
            const auto line=[&](const char* edge,unsigned n){
                std::printf("hover-%s: %u %u %u %u %u %08X %08X %08X %08X %u %u %u %08X\n",
                    edge,seat,n,f(seat,0x5E4),f(seat,0x87),f(seat,0x71D),word(a+0x5E0),
                    word(a+0x24),word(a+0x6D0),word(a+0x1DC0),
                    half(a+0x736),f(seat,0x747),f(seat,0x544),word(a+0x754));
            };
            line("start",0);
            for(unsigned n=1;n<=idle;++n){
                store(pad+32*seat,n<=18?0x100:0);
                if(n==lift+1){
                    if(f(seat,0x5E4)!=5||!f(seat,0x87)||f(seat,0x747)!=1||half(a+0x736)!=10000)
                        fail("hover meter sentinel must enter the accepted first ascent");
                    store16(a+0x736,4000);
                    line("seed",n);
                }
                auto snap=[&]{
                    auto fork=ram;
                    CPUState cpu{};
                    const auto cut=mod.run_to_or_return(cpu,fork,scheduler::dispatch,{0x80065E64,body_pass_end,0x80264290},nullptr,1u<<20);
                    if(cut!=0x80065E64||cpu.lr!=0x800679AC||cpu.gpr[3]!=a)fail("missing owned floor snap/landing continuation");
                    const auto rd=[&](u32 off){return be32(contact::at(fork,a+off));};
                    const auto y=rd(0x24),offset=rd(0x6D0);
                    CPUState query{};query.gpr[3]=a;query.gpr[4]=a+0x20;query.gpr[5]=0x81121000;
                    query.fpr[1]=std::bit_cast<float>(rd(0x668));
                    mod.run(query,fork,0x8003E0A8,4096);
                    const auto floor=std::bit_cast<u32>(float(query.fpr[1]));
                    if(floor!=0x41200000||be32(contact::at(fork,0x81121004))!=0x3F800000||
                       std::bit_cast<float>(y)+std::bit_cast<float>(offset)!=10.f||rd(0x1E0))
                        fail("floor contact does not use the original static plane and pose offset");
                    std::printf("hover-snap: %u %u %08X %08X %08X\n",seat,n,floor,y,offset);
                };
                if(n==touch)snap();
                if(n==touch+1){
                    // A same-actor fork lets us observe Wing Soldier's
                    // pre-landing refill even though its main trace is full.
                    auto unchanged=ram;store16(a+0x736,4000);
                    visit();line("landing-fork",n);
                    visit();line("refill-fork",n+1);
                    ram=std::move(unchanged);
                }
                CallObservation producer{0x8004D08C};
                producer.sample=[](const CPUState& cpu){return cpu.lr;};
                visit(n==touch?&producer:nullptr);
                if(n==touch){
                    bool original_prepass=false;
                    for(unsigned i=0;i<std::min(producer.count,8u);++i)
                        original_prepass|=producer.first_arguments[i]==a&&producer.samples[i]==0x80055ED4;
                    if(!original_prepass)fail("hover contact lost its original pose-offset producer");
                }
                if(n==1)line("takeoff",n);
                if(n==lift)line("lift",n);
                if(n==lift+1)line("in-air",n);
                if(n==fall)line("fall",n);
                if(n==touch-1)line("before-contact",n);
                if(n==touch)line("contact",n);
                if(n==touch+1)line("landing",n);
                if(n==touch+2)line("after-landing",n);
                if(n==idle)line("neutral",n);
            }
        }
    }
    void observe_moving_receiver(const retail_stage_grid_replay::Grids& grids,const retail_world_body_exit::Delivery* next,Run kind){
        retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
        at(stage)[0]=1;at(stage+8)[0]=1;at(scene+28)[0]=ally?3:2;
        for(unsigned seat=0;seat<(ally?3u:2u);++seat){
            put_float(at(scene+5636+12*seat),seat?226.f:150.f);
            put_float(at(scene+5644+12*seat),seat==2?retail_world_team_pair::receiver_z:300.f);
        }
        if(next)retail_world_body_exit::roster(ram,kind==Run::funded_handoff);
        if(kind==Run::match_end||kind==Run::force_unspent)
            retail_world_match_end::roster(ram,kind==Run::force_unspent?180:90);
        unsigned opening=0;
        for(unsigned n=1;n<=210;++n){
            opened_actor_visit();
            if(byte(scene+69)==4){opening=n;break;}
        }
        if(opening!=174||half(fighter(0)+0x1C6)!=60||half(fighter(1)+0x1C6)!=60)
            fail("moving receiver needs two loaded normal Tau actors");
        if(kind==Run::allied_ko)retail_world_allied_ko::observe(mod,ram,opening);
        else if(ally)retail_world_team_pair::observe(mod,ram,opening,ally);
        else if(kind==Run::match_end||kind==Run::force_unspent)
            retail_world_match_end::observe(mod,ram,opening,kind==Run::force_unspent);
        else if(next)retail_world_body_exit::observe(mod,ram,opening,*next,kind==Run::funded_handoff);
        else retail_world_moving_receiver::observe(mod,ram,opening);
    }
    void observe_departure(const retail_stage_grid_replay::Grids& grids){
        retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
        at(stage)[0]=1;at(stage+8)[0]=1;at(scene+28)[0]=2;
        const auto visit=[&](CallObservation* marker=nullptr){
            auto cpu=seeded_cpu();
            const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{body_pass_end,0x80264290},marker,1u<<20);
            if(cut!=body_pass_end||cpu.lr!=0x80029490){
                std::fprintf(stderr,"departure actor cut=%08X lr=%08X info=%08X\n",cut,cpu.lr,cpu.gpr[4]);
                fail("ground departure left the actor scheduler prefix");
            }
        };
        unsigned opens=0;
        for(unsigned n=1;n<=200;++n){
            visit();
            if(byte(scene+69)==4){opens=n;break;}
        }
        if(opens!=174)fail("ground departure did not open both exact bodies");
        const auto open=ram;
        if(alternate_departure){
            for(unsigned n=0;n<=12;++n){
                if(n)visit();
                for(unsigned seat=0;seat<2;++seat){
                    const auto a=fighter(seat);
                    std::printf("aircraft-open: %u %u %u %u %u %u %u %08X %08X %08X %08X\n",seat,n,
                                f(seat,0x661),f(seat,0x5E4),f(seat,0x5DA),f(seat,0x5DB),f(seat,0x87),
                                word(a+0x24),word(a+0x674),word(a+0x754),word(a+0x1E0));
                }
            }
            for(unsigned seat=0;seat<2;++seat){
                ram=open;
                const auto a=fighter(seat);
                put_float(at(a+0x24),151.f);
                bool fell=false,returned=false;
                unsigned renewed=0;
                for(unsigned n=0;n<=128;++n){
                    const bool direction=returned;
                    if(direction)at(pad+32*seat+22)[0]=63;
                    CallObservation correction{0x80068DF8};
                    retail_remote_landing::Inlet gate{};
                    gate.target=a;gate.caller=0x80059178;
                    if(n==1){correction.visit=retail_remote_landing::Inlet::capture;correction.context=&gate;}
                    if(n==(seat?70u:83u)){
                        auto detached=ram;auto cpu=seeded_cpu();
                        const auto cut=mod.run_to_or_return(cpu,detached,scheduler::dispatch,
                                                          {0x80065E64,body_pass_end,0x80264290},nullptr,1u<<20);
                        if(cut!=0x80065E64||cpu.lr!=0x800679AC||cpu.gpr[3]!=a)fail("aircraft lost its alternate contact continuation");
                        const auto rd=[&](u32 off){return be32(contact::at(detached,a+off));};
                        std::printf("aircraft-contact: %u %u %08X %08X %08X\n",seat,n,rd(0x24),rd(0x6D0),rd(0x1E0));
                    }
                    if(n)visit(&correction);
                    if(n==1){
                        if(gate.ram.empty())fail("aircraft alternate idle did not reach the correction's early guard");
                        auto cpu=gate.seed;
                        const auto flags=be32(contact::at(gate.ram,a+0x5E0));
                        const auto incoming=be32(contact::at(gate.ram,a+0x24));
                        const auto stop=mod.run_to_or_return(cpu,gate.ram,0x80068DF8,{0x8003D6E4},nullptr,4096);
                        if(stop||cpu.gpr[3]||!(flags&0x40)||be32(contact::at(gate.ram,a+0x24))!=incoming)
                            fail("aircraft correction is not the airborne early guard before any height query");
                        std::printf("aircraft-guard: %u %08X %08X\n",seat,flags,incoming);
                    }
                    bool corrected=false;
                    for(unsigned j=0;j<std::min(correction.count,8u);++j)corrected|=correction.first_arguments[j]==a;
                    std::printf("aircraft-drop: %u %u %u %u %u %u %u %u",seat,n,
                                f(seat,0x5E4),f(seat,0x5DA),f(seat,0x5DB),f(seat,0x87),
                                unsigned(corrected),unsigned(direction));
                    for(u32 off:{0x20u,0x24u,0x28u,0x48u,0x568u,0x674u,0x698u,0x754u,0x1E0u,0x6D0u})
                        std::printf(" %08X",word(a+off));
                    std::putchar('\n');
                    fell|=f(seat,0x5DB)==39;
                    returned|=fell&&f(seat,0x5E4)==0;
                    if(direction&&f(seat,0x5E4)!=0)++renewed;
                    if(renewed==2)break;
                }
                if(renewed!=2)fail("aircraft did not reach alternate return and renewed direction");
            }
            return;
        }
        for(unsigned seat=0;seat<2;++seat)for(unsigned arm=0;arm<3;++arm){
            ram=open;
            const auto a=fighter(seat);
            const auto type=f(seat,0x661);
            const auto threshold=std::bit_cast<float>(word(a+0x674));
            const auto floor=std::bit_cast<float>(word(a+0x24));
            if(f(seat,0x5E4)||f(seat,0x87)||word(a+0x1E0)||floor!=10.f||type!=0||
               threshold!=(seat?140.f:40.f)||half(a+0x3E8)!=drop_models[seat]||
               half(a+0x1C6)!=(seat?500u:250u))
                fail("ground departure needs a neutral placed normal actor over the static plane");
            // The fork supplies only an unsupported start height. The actor
            // wrapper owns the subsequent previous-root snapshot and gate.
            put_float(at(a+0x24),floor+threshold+(int(arm)-1));
            const auto line=[&](unsigned n,bool correction,bool input){
                std::printf("departure: %u %u %u %u %u %u %u %u %u %u %u",seat,arm,n,type,
                            f(seat,0x5E4),f(seat,0x5DA),f(seat,0x5DB),f(seat,0x87),f(seat,0x544),
                            unsigned(correction),unsigned(input));
                for(u32 off:{0x20u,0x24u,0x28u,0x30u,0x44u,0x48u,0x50u,0x674u,0x698u,0x754u,0x1E0u,0x6D0u})
                    std::printf(" %08X",word(a+off));
                std::printf(" %u %u\n",half(a+0x736),f(seat,0x747));
            };
            line(0,false,false);
            bool airborne=false,returned=false;
            unsigned renewed=0;
            for(unsigned n=1;n<=(arm==2?128u:3u);++n){
                const bool direction=returned;
                if(direction)at(pad+32*seat+22)[0]=63;
                CallObservation correction{0x80068DF8};
                retail_remote_landing::Inlet gate{};
                gate.target=a;gate.caller=0x80059178;
                if(n==1){correction.visit=retail_remote_landing::Inlet::capture;correction.context=&gate;}
                if(arm==2&&n==(seat?15u:13u)){
                    auto detached=ram;auto cpu=seeded_cpu();
                    const auto cut=mod.run_to_or_return(cpu,detached,scheduler::dispatch,
                                                      {0x80065E64,body_pass_end,0x80264290},nullptr,1u<<20);
                    if(cut!=0x80065E64||cpu.lr!=0x800679AC||cpu.gpr[3]!=a)fail("departure lost its owned static landing callback");
                    const auto rd=[&](u32 off){return be32(contact::at(detached,a+off));};
                    if(std::abs(std::bit_cast<float>(rd(0x24))+std::bit_cast<float>(rd(0x6D0))-floor)>.00001f||
                       rd(0x1E0)||rd(0x754)!=0x80065E64)
                        fail("departure callback did not use the static floor and current pose offset");
                    std::printf("departure-contact: %u %u %08X %08X\n",seat,n,rd(0x24),rd(0x6D0));
                }
                visit(&correction);
                if(n==1){
                    if(gate.ram.empty())fail("first departure did not pass through the normal neutral correction");
                    const auto rd=[&](u32 off){return be32(contact::at(gate.ram,a+off));};
                    const auto byte_at=[&](u32 off){return *contact::at(gate.ram,a+off);};
                    const auto incoming=rd(0x24),previous=rd(0x30);
                    if(previous!=incoming||byte_at(0x87)||byte_at(0x732)||rd(0x754)||rd(0x6D0))
                        fail("departure gate did not use a neutral, newly written source snapshot");
                    auto query=gate.ram;auto cpu=gate.seed;cpu.gpr[4]=a+0x20;cpu.fpr[1]=std::bit_cast<float>(rd(0x668));
                    mod.run(cpu,query,0x8003D6E4,4096);
                    const auto sampled_floor=float(cpu.fpr[1]);
                    if(arm==2){
                        auto history=gate.ram;auto fork=gate.seed;
                        put_float(contact::at(history,a+0x30),floor+threshold);
                        mod.run(fork,history,0x80068DF8,4096);
                        if(fork.gpr[3]||be32(contact::at(history,a+0x24))!=std::bit_cast<u32>(floor)||
                           be32(contact::at(history,a+0x30))!=std::bit_cast<u32>(floor+threshold))
                            fail("correction did not respect exact equality of the substituted previous height");
                        std::printf("departure-history: %u %08X %08X %08X %08X %u\n",seat,incoming,
                                    std::bit_cast<u32>(floor+threshold),std::bit_cast<u32>(floor),rd(0x674),fork.gpr[3]);
                    }
                    cpu=gate.seed;mod.run(cpu,gate.ram,0x80068DF8,4096);
                    if(sampled_floor!=floor||cpu.gpr[3]!=unsigned(arm==2)||byte_at(0x5E4)!=(arm==2?6:0)||
                       byte_at(0x87)||rd(0x754)||rd(0x48)||rd(0x24)!=(arm==2?incoming:std::bit_cast<u32>(floor)))
                        fail("correction is not the separate departure gate before the lower falling handler");
                    std::printf("departure-gate: %u %u %08X %08X %08X %08X %u %08X %u %08X\n",seat,arm,
                                incoming,previous,std::bit_cast<u32>(sampled_floor),rd(0x674),cpu.gpr[3],rd(0x24),
                                byte_at(0x590),rd(0x698));
                }
                bool called=false;
                for(unsigned j=0;j<std::min(correction.count,8u);++j)called|=correction.first_arguments[j]==a;
                line(n,called,direction);
                airborne|=f(seat,0x87)!=0;
                returned|=airborne&&!f(seat,0x87)&&!f(seat,0x5E4);
                if(direction&&f(seat,0x5E4)!=0)++renewed;
                if(renewed==2)break;
            }
            if(arm==2&&renewed!=2)fail("departure did not complete return and renewed direction");
        }
    }
    void observe_natural_ledge(const retail_stage_grid_replay::Grids& grids){
        retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
        at(stage)[0]=1;at(stage+8)[0]=1;at(scene+28)[0]=2;
        const auto stage_ready=ram;
        const auto visit=[&](bool full=false,CallObservation* marker=nullptr){
            auto cpu=seeded_cpu();
            const auto cut=full?mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},marker,1u<<20):
                mod.run_to_or_return(cpu,ram,scheduler::dispatch,{body_pass_end,0x80264290},marker,1u<<20);
            if((full&&cut)||(!full&&(cut!=body_pass_end||cpu.lr!=0x80029490))){
                std::fprintf(stderr,"natural ledge cut=%08X lr=%08X info=%08X\n",cut,cpu.lr,cpu.gpr[4]);
                fail("natural ledge actor scheduler left its qualified extent");
            }
        };
        const auto height=[&](auto& copy,u32 actor){
            auto cpu=seeded_cpu();cpu.gpr[3]=actor;cpu.gpr[4]=actor+0x20;
            cpu.fpr[1]=std::bit_cast<float>(be32(contact::at(copy,actor+0x668)));
            mod.run(cpu,copy,0x8003D6E4,4096);
            return std::bit_cast<u32>(float(cpu.fpr[1]));
        };
        for(unsigned seat=0;seat<2;++seat){
            ram=stage_ready;
            // Original explicit stage slots own placement. The subject is
            // declared above the upper floor before its constructor runs.
            const auto slot=scene+5636+12*seat;
            put_float(at(slot),3920.f);put_float(at(slot+4),110.f);put_float(at(slot+8),-950.f);
            unsigned opens=0;
            for(unsigned n=1;n<=200;++n){
                visit();
                if(byte(scene+69)==4){opens=n;break;}
            }
            const auto a=fighter(seat);
            if(opens!=174||word(a+0x24)!=std::bit_cast<u32>(110.f)||f(seat,0x5E4)||f(seat,0x87)){
                std::fprintf(stderr,"ledge opening seat=%u visit=%u root=%08X/%08X/%08X selector=%u cache=%u\n",
                             seat,opens,word(a+0x20),word(a+0x24),word(a+0x28),f(seat,0x5E4),f(seat,0x87));
                fail("natural ledge did not settle on the upper plane");
            }
            const auto opened=ram;
            const unsigned depart=seat?11u:21u,neutral=seat?22u:66u;
            const auto hp_before=half(a+0x1C6);
            // Same analog byte without the processed held-direction bit.
            at(pad+32*seat+22)[0]=u8(-32);
            visit(true);
            if(word(a+0x5B4)||f(seat,0x5CA)!=u8(-32)||f(seat,0x5E4)||word(a+0x20)!=std::bit_cast<u32>(3920.f))
                fail("analog-only contrast selected ordinary walking");
            std::printf("ledge-analog-only: %u %u %04X %u %08X\n",seat,f(seat,0x5CA),half(a+0x5D8),
                        f(seat,0x5E4),word(a+0x20));
            for(unsigned arm=0;arm<2;++arm){
                ram=opened;
                bool crossed=false;
                for(unsigned n=0;n<=neutral+2;++n){
                    const bool steer=arm&&n&&(!crossed||n>neutral);
                    at(pad+32*seat+22)[0]=steer?u8(-32):0;
                    store(pad+32*seat,steer?0x10000:0);
                    auto fork=arm&&(n==depart||n==depart+1)?ram:std::vector<u8>{};
                    if(!fork.empty()){
                        const auto before_floor=height(fork,a);
                        fork=ram;
                        auto cpu=seeded_cpu();
                        if(mod.run_to_or_return(cpu,fork,scheduler::dispatch,{body_pass_end,0x80264290},nullptr,1u<<20)!=body_pass_end||
                           cpu.lr!=0x80029490)fail("ledge fork did not reach the exact end of actor movement");
                        const auto rd=[&](u32 off){return be32(contact::at(fork,a+off));};
                        const std::array root{rd(0x20),rd(0x24),rd(0x28)};
                        const auto after_floor=height(fork,a);
                        std::printf("ledge-actor-pass: %u %u %08X %08X %08X %08X %08X\n",seat,n,
                                    before_floor,after_floor,root[0],root[1],root[2]);
                    }
                    if(arm&&!seat&&n==40){
                        auto landing=ram;auto cpu=seeded_cpu();
                        const auto cut=mod.run_to_or_return(cpu,landing,scheduler::dispatch,
                                                          {0x80065E64,body_pass_end,0x80264290},nullptr,1u<<20);
                        if(cut!=0x80065E64||cpu.lr!=0x800679AC||cpu.gpr[3]!=a)
                            fail("natural ledge lost the actual ordinary landing continuation");
                        const auto rd=[&](u32 off){return be32(contact::at(landing,a+off));};
                        std::printf("ledge-contact: %u %u %08X %08X %08X\n",seat,n,rd(0x24),rd(0x6D0),rd(0x1E0));
                    }
                    CallObservation travel{0x800670DC};
                    const std::array counters{word(scene+168),word(scene+172),word(scene+176)};
                    if(n)visit(true,&travel);
                    if(n&&(word(scene+168)!=counters[0]+1||word(scene+172)!=counters[1]+1||word(scene+176)!=counters[2]+1||
                          half(a+0x1C6)!=hp_before||half(fighter(1-seat)+0x1C6)!=(seat?250u:500u)))
                        fail("natural ledge left the returning world or changed HP");
                    bool called=false;
                    for(unsigned j=0;j<std::min(travel.count,8u);++j)called|=travel.first_arguments[j]==a;
                    crossed|=std::bit_cast<float>(word(a+0x20))<3802.6435546875f;
                    if(crossed!=bool(arm&&n>=depart))fail("natural walk did not cross the original ledge on its selected visit");
                    std::printf("natural-ledge: %u %u %u %u %u %u %u %u %u",seat,arm,n,
                                unsigned(steer),unsigned(called),f(seat,0x5E4),f(seat,0x5DB),f(seat,0x87),unsigned(crossed));
                    for(u32 off:{0x20u,0x24u,0x28u,0x2Cu,0x30u,0x34u,0x44u,0x48u,0x674u,0x698u,0x754u,0x1E0u})
                        std::printf(" %08X",word(a+off));
                    std::putchar('\n');
                }
            }
        }
    }
    void observe_ledge_cohort(const retail_stage_grid_replay::Grids& grids,const LedgeRoute& route){
        const u32 upper=std::bit_cast<u32>(route.y);
        const auto stick=u8(route.right?32:-32);
        retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
        at(stage)[0]=1;at(stage+8)[0]=1;at(scene+28)[0]=2;
        const auto staged=ram;
        const auto visit=[&](auto& memory,bool world,CallObservation* marker=nullptr){
            auto cpu=seeded_cpu();
            const auto cut=world?mod.run_to_or_return(cpu,memory,scheduler::dispatch,{0x80264290},marker,1u<<20):
                mod.run_to_or_return(cpu,memory,scheduler::dispatch,{body_pass_end,0x80264290},marker,1u<<20);
            if(world?cut!=0:(cut!=body_pass_end||cpu.lr!=0x80029490)){
                std::fprintf(stderr,"cohort world=%u cut=%08X lr=%08X info=%08X\n",unsigned(world),cut,cpu.lr,cpu.gpr[4]);
                fail("ledge cohort did not reach its original actor/world boundary");
            }
        };
        for(unsigned seat=0;seat<2;++seat){
            ram=staged;
            const auto a=fighter(seat),slot=scene+5636+12*seat;
            put_float(at(slot),route.x);put_float(at(slot+4),route.y);put_float(at(slot+8),route.z);
            unsigned opened=0;
            for(unsigned n=1;n<=200;++n){visit(ram,false);if(byte(scene+69)==4){opened=n;break;}}
            const auto& set=ledge_pair[seat];
            const auto limit=std::bit_cast<u32>(float(set.limit));
            const auto ready=[&]{
                for(unsigned i=0;i<2;++i)if(!f(i,0)||f(i,0x18)!=1||half(fighter(i)+0x3E8)!=ledge_pair[i].model||
                    word(fighter(i)+0x4AC)!=word(0x803C4D94+4*i)||half(fighter(i)+0x1C6)!=ledge_pair[i].hp||
                    word(fighter(i)+0x41C)||word(fighter(i)+0x418))
                    fail("ledge cohort lost an exact normal actor or changed its HP/credit");
                if(word(a+0x4B0)!=set.config||byte(set.config+1)||f(seat,0x661)||word(a+0xB4)!=one||word(a+0xB8)!=one||
                   word(a+0xC0)!=one||word(a+0x674)!=limit||half(a+0x750)||word(a+0x1E0))
                    fail("ledge cohort left its unscaled ordinary static-support route");
            };
            ready();
            const std::array start{word(a+0x20),word(a+0x24),word(a+0x28)};
            if(opened!=174||start!=std::array{std::bit_cast<u32>(route.x),upper,std::bit_cast<u32>(route.z)}||
               f(seat,0x5E4)||f(seat,0x87)){
                std::fprintf(stderr,"ledge opening %04X n=%u root=%08X/%08X/%08X selector=%u cache=%u\n",
                             set.model,opened,start[0],start[1],start[2],f(seat,0x5E4),f(seat,0x87));
                fail("ledge cohort did not open on the untouched upper plane");
            }
            std::printf("cohort-open: %04X %u %u %u %08X %08X\n",set.model,seat,opened,set.hp,set.config,limit);
            const auto open=ram;
            const auto world=[&]{
                const std::array clocks{word(scene+168),word(scene+172),word(scene+176)};
                visit(ram,true);ready();
                if(word(scene+168)!=clocks[0]+1||word(scene+172)!=clocks[1]+1||word(scene+176)!=clocks[2]+1)
                    fail("ledge cohort did not complete a returning world visit");
            };
            for(unsigned control=0;control<2;++control){
                ram=open;
                at(pad+32*seat+22)[0]=control?stick:0;
                for(unsigned n=0;n<4;++n){
                    world();
                    if(word(a+0x20)!=start[0]||word(a+0x24)!=start[1]||word(a+0x28)!=start[2]||
                       word(a+0x5B4)||f(seat,0x5E4)||f(seat,0x87)||f(seat,0x5CA)!=(control?stick:0)){
                        std::fprintf(stderr,"ledge control %04X arm=%u visit=%u root=%08X/%08X/%08X selector=%u cache=%u\n",
                                     set.model,control,n+1,word(a+0x20),word(a+0x24),word(a+0x28),f(seat,0x5E4),f(seat,0x87));
                        fail("ledge cohort control moved or accepted an unheld direction");
                    }
                }
                std::printf("cohort-control: %04X %u 4 %u %08X %08X %08X\n",set.model,control,
                            f(seat,0x5CA),word(a+0x20),word(a+0x24),word(a+0x28));
            }
            ram=open;
            unsigned crossed=0;
            for(unsigned n=1;n<=route.visits;++n){
                const bool held=!crossed;
                at(pad+32*seat+22)[0]=held?stick:0;
                store(pad+32*seat,held?(route.right?0x20000:0x10000):0);
                if(held||n==crossed+1){
                    auto actor=ram;
                    const auto rd=[&](u32 off){return be32(contact::at(actor,a+off));};
                    const auto b=[&](u32 off){return unsigned(*contact::at(actor,a+off));};
                    CallObservation travel{0x800670DC};
                    travel.sample=[](const CPUState& cpu){return be32(cpu.ram+cpu.gpr[3]-GC_RAM_BASE+0x674);};
                    visit(actor,false,&travel);
                    const auto actor_x=std::bit_cast<float>(rd(0x20));
                    if(held&&(route.right?actor_x>route.edge:actor_x<route.edge)){
                        crossed=n;
                        unsigned owned=0;u32 step=0;
                        for(unsigned j=0;j<std::min(travel.count,8u);++j)if(travel.first_arguments[j]==a){
                            ++owned;step=travel.samples[j];
                        }
                        const auto floor=[&](auto copy){
                            auto cpu=seeded_cpu();cpu.gpr[3]=a;cpu.gpr[4]=a+0x20;
                            cpu.fpr[1]=std::bit_cast<float>(be32(contact::at(copy,a+0x668)));
                            mod.run(cpu,copy,0x8003D6E4,4096);
                            return std::bit_cast<u32>(float(cpu.fpr[1]));
                        };
                        if(owned!=1||step!=rd(0x674)||step!=limit||rd(0xB4)!=one||b(0x87))
                            fail("ledge cohort crossing did not use the exact unit-scale walk step");
                        std::printf("cohort-edge: %04X %u %08X %08X %08X %08X %08X %08X %08X %08X %08X\n",
                                    set.model,n,floor(ram),floor(actor),step,word(a+0x20),word(a+0x24),word(a+0x28),
                                    rd(0x20),rd(0x24),rd(0x28));
                    }else if(!held){
                        std::printf("cohort-next: %04X %u %08X %08X %08X %u %u %u\n",
                                    set.model,n,rd(0x20),rd(0x24),rd(0x28),b(0x5E4),b(0x5DB),b(0x87));
                    }
                }
                world();
                std::printf("cohort-world: %04X %u %u %08X %08X %08X %u %u %u %08X\n",set.model,n,unsigned(held),
                            word(a+0x20),word(a+0x24),word(a+0x28),f(seat,0x5E4),f(seat,0x5DB),f(seat,0x87),word(a+0x6D0));
            }
            if(!crossed||crossed==route.visits)fail("ledge cohort did not cross with a next world visit inside the bound");
        }
    }
    void observe_scaled_ledge(const retail_stage_grid_replay::Grids& grids){
        retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
        at(stage)[0]=1;at(stage+8)[0]=1;at(scene+28)[0]=2;
        const auto stage_ready=ram;
        const auto visit=[&](auto& memory,bool full,CallObservation* marker=nullptr){
            auto cpu=seeded_cpu();
            const auto cut=full?mod.run_to_or_return(cpu,memory,scheduler::dispatch,{0x80264290},marker,1u<<20):
                mod.run_to_or_return(cpu,memory,scheduler::dispatch,{body_pass_end,0x80264290},marker,1u<<20);
            if((full&&cut)||(!full&&(cut!=body_pass_end||cpu.lr!=0x80029490))){
                std::fprintf(stderr,"scaled ledge cut=%08X lr=%08X info=%08X\n",cut,cpu.lr,cpu.gpr[4]);
                fail("scaled ledge did not return through the scoped actor/world visit");
            }
        };
        const auto height=[&](auto copy,u32 actor){
            auto cpu=seeded_cpu();cpu.gpr[3]=actor;cpu.gpr[4]=actor+0x20;
            cpu.fpr[1]=std::bit_cast<float>(be32(contact::at(copy,actor+0x668)));
            mod.run(cpu,copy,0x8003D6E4,4096);
            return std::bit_cast<u32>(float(cpu.fpr[1]));
        };
        for(unsigned seat=0;seat<2;++seat){
            ram=stage_ready;
            const auto slot=scene+5636+12*seat,a=fighter(seat);
            put_float(at(slot),3920.f);put_float(at(slot+4),110.f);put_float(at(slot+8),-950.f);
            unsigned opens=0;
            for(unsigned n=1;n<=200;++n){visit(ram,false);if(byte(scene+69)==4){opens=n;break;}}
            const auto hp=half(a+0x1C6);
            if(opens!=174||half(a+0x3E8)!=scaled_drop_models[seat]||hp!=(seat?500u:300u)||
               word(a+0xB4)!=one||word(a+0xB8)!=one||f(seat,0x74A)!=16||f(seat,0x661)!=0||
               word(a+0x674)!=std::bit_cast<u32>(seat?140.f:80.f)||word(a+0x1E0)||f(seat,0x5E4))
                fail("scaled ledge needs a normally opened, unit-scale walking actor");
            const auto opened=ram;
            unsigned baseline=0;
            for(unsigned arm=0;arm<4;++arm){
                ram=opened;
                const auto apply=[&](unsigned when){
                    if(half(a+0x59C)&(seat?8u:4u))fail("the declared size request is masked on this actor");
                    const auto before=word(a+0xB4);
                    auto cpu=seeded_cpu();cpu.gpr[3]=a;cpu.gpr[4]=u32(seat?-2:1);
                    mod.run(cpu,ram,0x800681E4,4096);
                    if(word(a+0xB4)!=before||f(seat,0x74A)!=(seat?14u:17u)||half(a+0x750)!=900)
                        fail("size consumer did not arm a target while leaving the applied scale untouched");
                    std::printf("scaled-ledge-request: %u %u %u %08X %08X %u\n",
                                seat,arm,when,before,word(a+0xB8),half(a+0x750));
                };
                if(arm==1)apply(0);
                for(unsigned n=1;n<=12;++n){
                    visit(ram,true);
                    std::printf("scaled-ledge-warm: %u %u %u %08X %08X %08X %04X\n",seat,arm,n,
                                word(a+0xB4),word(a+0x674),word(a+0x24),half(a+0x750));
                }
                unsigned cross=0;
                for(unsigned n=1;n<=100;++n){
                    if((arm==2&&n==baseline)||(arm==3&&n==baseline-(seat?3u:6u)))apply(n);
                    at(pad+32*seat+22)[0]=cross?0:u8(-32);
                    store(pad+32*seat,cross?0:0x10000);
                    auto actor_pass=ram;
                    CallObservation travel{0x800670DC};
                    travel.sample=[](const CPUState& cpu){
                        return be32(cpu.ram+cpu.gpr[3]-GC_RAM_BASE+0x674);
                    };
                    visit(actor_pass,false,&travel);
                    const auto rd=[&](u32 off){return be32(contact::at(actor_pass,a+off));};
                    if(!cross&&std::bit_cast<float>(rd(0x20))<3802.6435546875f){
                        cross=n;
                        if(arm==0)baseline=n;
                        u32 at_travel=0;unsigned owned=0;
                        for(unsigned j=0;j<std::min(travel.count,8u);++j)if(travel.first_arguments[j]==a){
                            at_travel=travel.samples[j];++owned;
                        }
                        if(owned!=1||height(ram,a)!=std::bit_cast<u32>(110.f)||height(actor_pass,a)!=std::bit_cast<u32>(10.f))
                            fail("scaled ledge left the same actual walking step or two static planes");
                        auto dimensions_pass=ram;
                        CallObservation dimensions{0x80055DCC};
                        dimensions.sample=[](const CPUState& cpu){
                            return be32(cpu.ram+cpu.gpr[3]-GC_RAM_BASE+0xB4);
                        };
                        visit(dimensions_pass,false,&dimensions);
                        owned=0;
                        u32 refresh_scale=0;
                        for(unsigned j=0;j<std::min(dimensions.count,8u);++j)if(dimensions.first_arguments[j]==a){
                            refresh_scale=dimensions.samples[j];++owned;
                        }
                        if(dimensions.caller!=0x80055588||owned!=1||refresh_scale!=word(a+0xB4)||
                           be32(contact::at(dimensions_pass,a+0x674))!=at_travel||
                           be32(contact::at(dimensions_pass,a+0x24))!=rd(0x24)){
                            std::fprintf(stderr,"scaled dimensions seat=%u arm=%u pc=%08X calls=%u own=%u B4=%08X/%08X 674=%08X/%08X\n",
                                         seat,arm,dimensions.caller,dimensions.count,owned,refresh_scale,word(a+0xB4),
                                         be32(contact::at(dimensions_pass,a+0x674)),at_travel);
                            fail("crossing did not use the actual pre-input dimension refresh");
                        }
                        std::printf("scaled-ledge-cross: %u %u %u %08X %08X %08X %08X %08X %08X %08X %08X %u\n",
                                    seat,arm,n,refresh_scale,rd(0xB4),rd(0xB8),at_travel,rd(0x674),rd(0x20),rd(0x24),rd(0x30),
                                    unsigned(*contact::at(actor_pass,a+0x87)));
                    }
                    visit(ram,true);
                    if(half(a+0x1C6)!=hp||word(a+0x1E0))fail("scaled ledge acquired a different health or saved support owner");
                    if(cross){
                        std::printf("scaled-ledge-settled: %u %u %u %08X %08X %08X %08X %u %u %u\n",
                                    seat,arm,n,word(a+0x20),word(a+0x24),word(a+0xB4),word(a+0x674),
                                    f(seat,0x5E4),f(seat,0x5DB),f(seat,0x87));
                        if(n==cross+1)break;
                    }
                }
                if(!cross)fail("scaled ledge never crossed via original directional input");
            }
        }
    }
    void observe_live_wire(const retail_stage_grid_replay::Grids& grids){
        namespace live=retail_live_wire_stock;
        constexpr auto caster=live::caster,target=live::victim;
        retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
        at(stage)[0]=1;at(stage+8)[0]=1;at(scene+28)[0]=2;
        put_float(at(scene+5636),900.f);put_float(at(scene+5644),1100.f);
        put_float(at(scene+5648),280.f);put_float(at(scene+5656),300.f);
        unsigned opened=0;
        for(unsigned n=1;n<=200;++n){
            auto cpu=seeded_cpu();
            if(mod.run_to_or_return(cpu,ram,scheduler::dispatch,{body_pass_end,0x80264290},nullptr,1u<<20)!=body_pass_end||
               cpu.lr!=0x80029490)fail("live wire opening left the ordinary actor pass");
            if(byte(scene+69)==4){opened=n;break;}
        }
        const auto first_shape=word(contact::free_head+16);
        const auto original_descriptors=half(pools+18);
        if(opened!=174||half(caster+0x3E8)!=live::model||half(caster+0x1C6)!=live::hp||
           half(target+0x3E8)!=0x000A||half(target+0x1C6)!=180||half(live::stock)!=1||
           half(live::stock+2)!=1||word(live::stock+4)||half(caster+0x79E)!=1||half(caster+0x7A0)!=3||
           half(caster+0x7A2)||!first_shape||half(contact::free_count+6)||word(contact::free_head+12)||!original_descriptors)
            fail("live wire requires its real opened stock and shape pools");
        std::printf("wire-open: %u %u %u %u %u %08X\n",opened,half(caster+0x774),half(live::stock),
                    half(caster+0x7A0),original_descriptors,word(caster+0x4B0));
        const auto ready=ram;
        for(unsigned arm=0;arm<live::visits.size();++arm){
            ram=ready;
            if(arm>=2){
                at(bomb+2)[0]=3;store(contact::free_head+12,bomb);store(contact::free_tail+12,bomb);store16(contact::free_count+6,1);
            }
            // Only spare cells vary; both bodies stay published and no
            // installed shape or descriptor is replaced by the harness.
            store(contact::free_head+16,arm==3?first_shape:0);
            store(contact::free_tail+16,arm==3?first_shape:0);
            store16(contact::free_count+8,u16(arm==3));
            if(arm==3)store(first_shape+4,0);
            for(unsigned n=1;n<=live::visits[arm];++n){
                const bool pressed=arm&&n==12;
                store(pad,0);store(pad+32,pressed?0x400:0);
                const std::array clocks{word(scene+168),word(scene+172),word(scene+176)};
                live::Calls reads;
                CallObservation pay{live::debit},request{live::factory},bind{live::bind_shape},grant{live::grant};
                pay.next=&request;request.next=&bind;bind.next=&grant;
                pay.visit=live::Calls::pay;request.visit=live::Calls::request;bind.visit=live::Calls::bind;grant.visit=live::Calls::returned;
                pay.context=request.context=bind.context=grant.context=&reads;
                auto cpu=seeded_cpu();
                const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&pay,1u<<20);
                const auto attacks=half(attack_count),carrier_free=half(contact::free_count+6),shape_free=half(contact::free_count+8);
                if(cut||word(scene+168)!=clocks[0]+1||word(scene+172)!=clocks[1]+1||word(scene+176)!=clocks[2]+1||
                   half(caster+0x774)!=4||half(caster+0x1C6)!=live::hp||half(target+0x1C6)!=180||
                   half(target+0x20C)||word(target+0x41C)||word(caster+0x418)||attacks>1||
                   (attacks&&word(attack_list)!=first_shape)||carrier_free>1||shape_free>1||
                   (carrier_free&&word(contact::free_head+12)!=bomb)||(shape_free&&word(contact::free_head+16)!=first_shape)){
                    std::fprintf(stderr,"wire world arm=%u visit=%u cut=%08X lr=%08X\n",arm,n,cut,cpu.lr);
                    fail("live wire reached an unsupported contact or world boundary");
                }
                reads.print(arm,n);
                std::printf("wire-visit: %u %u %u %u %u %08X %u %u %u %u %u %u %u %u\n",arm,n,unsigned(pressed),
                            half(live::stock),half(live::stock+2),word(live::stock+4),byte(bomb),byte(bomb+0x18),
                            byte(first_shape),attacks,half(pools+18),carrier_free,shape_free,f(1,0x540));
            }
        }
    }
    void live_b_carrier(){
        namespace live=retail_live_b_stock;
        constexpr auto caster=live::caster,target=live::victim;
        const auto shape=word(contact::free_head+16);
        if(!shape||!half(pools+18)||byte(bomb)||half(target+0x3E8)!=0x000A||!word(archive::source_globals))
            fail("ordinary B needs the opened Sasuke body, descriptor pool, spare shape and common archive");
        const auto ready=ram;
        const auto cue=stock_pilot->cue;
        if(!cue)fail("ordinary B carrier assay requires a qualified cue");
        for(unsigned arm=0;arm<3;++arm){
            ram=ready;
            if(arm){
                at(bomb+2)[0]=3;store(contact::free_head+12,bomb);store(contact::free_tail+12,bomb);store16(contact::free_count+6,1);
            }
            store(contact::free_head+16,arm==2?shape:0);
            store(contact::free_tail+16,arm==2?shape:0);
            store16(contact::free_count+8,u16(arm==2));
            if(arm==2)store(shape+4,0);
            std::printf("bullet-arm: %u %u\n",arm,half(pools+18));
            for(unsigned n=1;n<=live::carrier_visits;++n){
                store(pad,0);store(pad+32,n==12?0x200:0);
                const auto before=live::stock(ram);
                const std::array clocks{word(scene+168),word(scene+172),word(scene+176)};
                live::Calls calls{*stock_pilot};
                CallObservation refill{live::refill},pay{live::debit},request{live::factory};
                CallObservation boundary{n==cue?live::bind_shape:contact::hp_write};
                refill.next=&pay;pay.next=&request;request.next=&boundary;
                refill.visit=live::Calls::read_refill;pay.visit=live::Calls::read_debit;request.visit=live::Calls::read_factory;
                refill.context=pay.context=request.context=&calls;
                auto cpu=seeded_cpu();
                const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&refill,1u<<20);
                const auto attacks=half(attack_count),carrier_free=half(contact::free_count+6),shape_free=half(contact::free_count+8);
                if(cut||word(scene+168)!=clocks[0]+1||word(scene+172)!=clocks[1]+1||word(scene+176)!=clocks[2]+1||
                   half(caster+0x1C6)!=stock_pilot->hp||calls.refills!=1||calls.commits!=unsigned(n==cue)||calls.requests!=calls.commits||
                   boundary.count>1||attacks>1||(attacks&&(word(attack_list)!=shape||word(shape+0x20)!=bomb))||
                   carrier_free>1||shape_free>1||(carrier_free&&word(contact::free_head+12)!=bomb)||
                   (shape_free&&word(contact::free_head+16)!=shape)){
                    std::fprintf(stderr,"type-0 world arm=%u visit=%u cut=%08X lr=%08X\n",arm,n,cut,cpu.lr);
                    fail("ordinary B left its bounded world, stock or publication lane");
                }
                std::printf("stock-visit: %u %u %u %u",n,unsigned(n==12),calls.size,attacks);
                live::print(before);live::print(live::stock(ram));std::putchar('\n');
                calls.print();
                if(boundary.count)
                    std::printf("bullet-call: %u %08X %08X %u\n",unsigned(n!=cue),boundary.caller,boundary.arguments[0],boundary.arguments[1]);
                std::printf("bullet-visit: %u %u %u %u %u %u %u %u %u %u %u %u",byte(bomb),byte(bomb+0x18),
                            half(bomb+0x1C),byte(bomb+0x1D8),byte(bomb+0x1D9),carrier_free,shape_free,half(pools+18),
                            half(target+0x1C6),half(target+0x20C),byte(target+0x26E),word(caster+0x418));
                std::printf(" %u",word(target+0x41C));
                for(u32 loc:{bomb+0x20,bomb+0x24,bomb+0x28})std::printf(" %08X",word(loc));
                std::putchar('\n');
            }
        }
    }
    void live_rifle(bool close){
        namespace live=retail_live_b_stock;
        constexpr auto caster=live::caster,target=live::victim;
        const std::array cells{bomb,child};
        const auto first_shape=word(contact::free_head+16);
        const auto second_shape=first_shape?word(first_shape+4):0;
        const std::array shapes{first_shape,second_shape};
        if(!second_shape||half(pools+18)<2||byte(bomb)||byte(child)||half(target+0x3E8)!=0x000A||
           !word(archive::source_globals))
            fail("ordinary rifle needs two spare shape cells and the original common archive");
        const auto ready=ram;
        for(unsigned arm=rifle_team?2u:0u;arm<(close?1u:3u);++arm){
            ram=ready;
            if(arm){
                for(unsigned i=0;i<arm;++i){
                    at(cells[i]+2)[0]=3;
                    store(cells[i]+4,i+1<arm?cells[i+1]:0);
                }
                store(contact::free_head+12,cells[0]);store(contact::free_tail+12,cells[arm-1]);
                store(shapes[arm-1]+4,0);
            }
            store(contact::free_head+16,arm?shapes[0]:0);
            store(contact::free_tail+16,arm?shapes[arm-1]:0);
            store16(contact::free_count+6,u16(arm));store16(contact::free_count+8,u16(arm));
            std::printf("rifle-arm: %u %u\n",arm,half(pools+18));
            for(unsigned n=1;n<=(close?live::rifle_close_visits:live::rifle_visits);++n){
                const bool held=n==12;
                store(pad,0);store(pad+32,held?0x200:0);
                if(rifle_team)store(pad+64,0);
                const auto before=live::stock(ram);
                const std::array clocks{word(scene+168),word(scene+172),word(scene+176)};
                live::Calls calls{*stock_pilot};
                CallObservation refill{live::refill},pay{live::debit},request{live::rifle_factory},hp{contact::hp_write};
                refill.next=&pay;pay.next=&request;request.next=&hp;
                refill.visit=live::Calls::read_refill;pay.visit=live::Calls::read_debit;request.visit=live::Calls::read_factory;
                refill.context=pay.context=request.context=&calls;
                hp.context=&rifle_team;
                hp.visit=[](const CPUState& guest,void* context){
                    const bool team=*static_cast<bool*>(context);
                    if(guest.lr!=0x8002F1DC||(guest.gpr[3]!=target&&(!team||guest.gpr[3]!=fighter(2)))||
                       (team?(guest.gpr[4]>180):guest.gpr[4]!=8))
                        fail("ordinary rifle HP call escaped the exact receiver lane");
                };
                hp.sample=[](const CPUState& guest){return be32(guest.ram+guest.gpr[3]-GC_RAM_BASE+0x290);};
                auto cpu=seeded_cpu();
                const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&refill,1u<<20);
                const auto attacks=half(attack_count),carrier_free=half(contact::free_count+6),shape_free=half(contact::free_count+8);
                if(cut||word(scene+168)!=clocks[0]+1||word(scene+172)!=clocks[1]+1||word(scene+176)!=clocks[2]+1||
                   half(caster+0x1C6)!=stock_pilot->hp||calls.refills!=1||calls.commits!=unsigned(!close&&n==stock_pilot->cue)||
                   calls.requests!=calls.commits*(stock_pilot->second_factory_site?2u:1u)||
                   hp.count>(rifle_team?4u:2u)||attacks>arm||carrier_free>arm||shape_free>arm){
                    std::fprintf(stderr,"rifle world model=%04X arm=%u visit=%u cut=%08X lr=%08X\n",stock_pilot->model,arm,n,cut,cpu.lr);
                    fail("ordinary rifle left its bounded world, stock or resource lane");
                }
                unsigned mask=0;
                for(unsigned i=0;i<attacks;++i){
                    const auto entry=word(attack_list+4*i);
                    if(entry!=shapes[0]&&entry!=shapes[1])fail("ordinary rifle attack registry contains a foreign shape");
                    const auto owner=word(entry+0x20);
                    const auto bit=owner==bomb?1u:owner==child?2u:0u;
                    if(!bit||(mask&bit))fail("ordinary rifle shape lost distinct carrier custody");
                    mask|=bit;
                }
                std::printf("stock-visit: %u %u %u %u",n,unsigned(held),calls.size,attacks);
                live::print(before);live::print(live::stock(ram));std::putchar('\n');
                calls.print();
                for(unsigned i=0;i<hp.count;++i)
                    std::printf("rifle-hp: %u %08X %08X %u %08X\n",i,hp.caller,hp.first_arguments[i],
                                hp.second_arguments[i],hp.samples[i]);
                std::printf("rifle-visit: %u %u %u %u %u %u %u %u %u",mask,carrier_free,shape_free,half(pools+18),
                            half(target+0x1C6),half(target+0x20C),byte(target+0x26E),word(caster+0x418),word(target+0x41C));
                for(const auto c:cells){
                    std::printf(" %u %u %u %u %u %u %u",byte(c),byte(c+0x18),byte(c+0x19),half(c+0x1C),
                                byte(c+0x1D9),half(c+0x26C),byte(c+0x11));
                    for(const auto off:{0x20u,0x24u,0x28u,0x44u})std::printf(" %08X",word(c+off));
                }
                std::putchar('\n');
                if(n<=40)std::printf("rifle-action: %u %u %u %u %u %u %08X %08X %08X %08X\n",
                    n,f(1,0x584),f(1,0x580),f(1,0x540),f(1,0x5DA),f(1,0x1CEF),word(caster+0x5B4),word(caster+0x5BC),
                    word(caster+0x5D4),word(caster+0x1CD4));
                if(rifle_team){
                    const auto second=fighter(2);
                    std::printf("rifle-team: %u %u %u %u %u %08X %08X %08X\n",n,half(second+0x1C6),half(second+0x20C),
                                byte(second+0x26E),word(second+0x41C),word(second+0x20),word(second+0x24),word(second+0x28));
                }
            }
        }
    }
    void observe_live_b_stock(const retail_stage_grid_replay::Grids& grids,Run run){
        namespace live=retail_live_b_stock;
        const auto pilot=*stock_pilot;
        constexpr auto caster=live::caster,target=live::victim;
        retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
        at(stage)[0]=1;at(stage+8)[0]=1;at(scene+28)[0]=rifle_team?3:2;
        put_float(at(scene+5636),900.f);put_float(at(scene+5644),run==Run::live_b_rifle||rifle_team?2800.f:1100.f);
        put_float(at(scene+5648),280.f);put_float(at(scene+5656),300.f);
        if(rifle_team){
            put_float(at(scene+5660),run==Run::live_rifle_team_offset?1400.f:960.f);
            put_float(at(scene+5668),3035.f);
        }
        unsigned opened=0;
        for(unsigned n=1;n<=200;++n){
            auto cpu=seeded_cpu();
            if(mod.run_to_or_return(cpu,ram,scheduler::dispatch,{body_pass_end,0x80264290},nullptr,1u<<20)!=body_pass_end||
               cpu.lr!=0x80029490)fail("live B stock opening left the ordinary actor pass");
            if(byte(scene+69)==4){opened=n;break;}
        }
        const auto initial=live::stock(ram);
        if(opened!=174||half(caster+0x3E8)!=pilot.model||half(caster+0x1C6)!=pilot.hp||half(target+0x1C6)!=180||
           initial.count!=pilot.capacity||initial.previous!=pilot.capacity||initial.clock||half(caster+0x78E)!=pilot.capacity||
           half(caster+0x790)!=pilot.mode||half(caster+0x792)!=300||
           (rifle_team&&(half(fighter(2)+0x3E8)!=0x000A||half(fighter(2)+0x1C6)!=180)))
            fail("live B stock original initialized owner or channel definition changed");
        for(unsigned i=0;i<4;++i)
            if(half(contact::free_count+2*i)||word(contact::free_head+4*i))fail("live B stock needs no admitted carrier/effect cells");
        std::printf("stock-open: %04X %u %u %u %u %08X %u\n",pilot.model,opened,pilot.mode,pilot.capacity,half(caster+0x792),
                    word(caster+0x4B0),unsigned(suppress_stock_retry));
        if(run==Run::live_b_carrier){live_b_carrier();return;}
        if(run==Run::live_b_rifle||run==Run::live_b_rifle_close||rifle_team){live_rifle(run==Run::live_b_rifle_close);return;}
        for(unsigned n=1;n<=live::visits;++n){
            const bool pressed=live::pressed(pilot,n)&&!(suppress_stock_retry&&n==831);
            store(pad,0);store(pad+32,pressed?0x200:0);
            const auto before=live::stock(ram);
            const std::array clocks{word(scene+168),word(scene+172),word(scene+176)};
            live::Calls cuts{pilot};
            CallObservation refill{live::refill},debit{live::debit},emit{live::factory};
            refill.next=&debit;debit.next=&emit;
            refill.visit=live::Calls::read_refill;debit.visit=live::Calls::read_debit;emit.visit=live::Calls::read_factory;
            refill.context=debit.context=emit.context=&cuts;
            auto cpu=seeded_cpu();
            const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&refill,1u<<20);
            const auto attacks=half(attack_count);
            if(cut||
               word(scene+168)!=clocks[0]+1||word(scene+172)!=clocks[1]+1||word(scene+176)!=clocks[2]+1||
               half(caster+0x1C6)!=pilot.hp||half(target+0x1C6)!=180||attacks>8||
               half(target+0x20C)||word(target+0x41C)||word(caster+0x418)||
               cuts.refills!=1||cuts.requests>cuts.commits){
                std::fprintf(stderr,"live B stock visit=%u refills=%u commits=%u requests=%u cut=%08X lr=%08X shapes=%u hp=%u/%u\n",
                             n,cuts.refills,cuts.commits,cuts.requests,cut,cpu.lr,attacks,half(target+0x1C6),half(caster+0x1C6));
                fail("stock world failed to return with separate paid requests and no published attack");
            }
            for(unsigned i=0;i<attacks;++i)
                if(word(word(attack_list+4*i)+0x20)!=caster)
                    fail("stock world published a projectile or foreign attack");
            std::printf("stock-visit: %u %u %u %u",n,unsigned(pressed),cuts.size,attacks);
            live::print(before);live::print(live::stock(ram));std::putchar('\n');
            cuts.print();
        }
    }
    void observe_live_size(const retail_stage_grid_replay::Grids& grids,bool trace_flight,bool trace_turn_contact,
                           bool trace_selection,bool geometry,bool trace_lock_loss,bool trace_norm,retail_live_type33::Run fx){
        namespace live=retail_live_type60;
        constexpr u32 victim=fighter(0),caster=fighter(1),stock=live::stock;
        const auto route=size_sibling?*size_sibling:live::routes[0];
        retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
        at(stage)[0]=1;at(stage+8)[0]=1;at(scene+28)[0]=2;
        const auto staged=ram;
        std::array<std::vector<u8>,2> ready;
        for(unsigned layout=0;layout<ready.size();++layout){
            ram=staged;
            put_float(at(scene+5636),layout?320.f:150.f);put_float(at(scene+5644),layout?550.f:300.f);
            put_float(at(scene+5648),280.f);
            unsigned opened=0;
            for(unsigned n=1;n<=200;++n){
                auto cpu=seeded_cpu();
                if(mod.run_to_or_return(cpu,ram,scheduler::dispatch,{body_pass_end,0x80264290},nullptr,1u<<20)!=body_pass_end||
                   cpu.lr!=0x80029490)fail("live size opening left the actor pass");
                if(byte(scene+69)==4){opened=n;break;}
            }
            if(opened!=174||half(victim+0x1C6)!=180||half(caster+0x1C6)!=route.hp||half(stock)!=2||
               half(caster+0x3E8)!=route.model||
               word(victim+0xB4)!=one||word(victim+0xB8)!=one||half(victim+0x750)||
               half(contact::free_count+6)||word(contact::free_head+12)||half(contact::free_count+4))
                fail("live size needs exact open bodies and empty carrier/effect pools");
            std::printf("live-size-open: %u %u %u %u %08X %08X %08X %08X\n",layout,opened,half(stock),
                        half(contact::free_count+8),word(victim+0x20),word(caster+0x20),word(caster+0x4B0),word(caster+0xCC));
            at(bomb+2)[0]=3;store(contact::free_head+12,bomb);store(contact::free_tail+12,bomb);store16(contact::free_count+6,1);
            ready[layout]=ram;
        }
        for(unsigned arm=0;arm<3;++arm){
            ram=ready[arm!=0];
            retail_live_type33::Observer effect;
            const bool funded=fx==retail_live_type33::Run::Funded&&arm;
            const auto hit_visit=std::array{0u,36u,41u}[arm];
            const unsigned cast_at=arm?12u:1u,release_visit=cast_at+18;
            unsigned observed_release=0,observed_hit=0;
            for(unsigned n=1;n<=(fx==retail_live_type33::Run::Off?63u:retail_live_type33::last);++n){
                store(pad,arm==2&&n<=32?0x100:0);
                store(pad+32,n==cast_at?0x400:0);
                bool birth=!size_sibling&&n==release_visit;
                const bool flight=trace_flight&&!size_sibling&&n>release_visit&&n<=(hit_visit?hit_visit:27);
                const bool anchor=funded&&n==hit_visit+1;
                const auto token=half(victim+0x20C);
                const bool sibling_flight=size_sibling&&observed_release&&byte(bomb)&&byte(bomb+0x18)==1&&!token&&
                    (arm||n<=observed_release+8);
                auto inlet=birth||flight||anchor||size_sibling?ram:std::vector<u8>{};
                if(birth)live::observe_release(mod,inlet,seeded_cpu(),arm);
                if(!size_sibling&&n==hit_visit)live::observe_hit(mod,ram,seeded_cpu(),arm,n,funded?retail_live_type33::cell:0);
                const std::array clocks{word(scene+168),word(scene+172),word(scene+176)};
                auto cpu=seeded_cpu();
                CallObservation factory{live::cast};
                const auto cut=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{0x80264290},&factory,1u<<20);
                if(cut||word(scene+168)!=clocks[0]+1||word(scene+172)!=clocks[1]+1||word(scene+176)!=clocks[2]+1||
                   (!size_sibling&&factory.count!=unsigned(n==release_visit))||half(victim+0x1C6)!=180||half(caster+0x1C6)!=route.hp||
                   word(victim+0x41C)||word(caster+0x418)||word(caster+0x42C)){
                    std::fprintf(stderr,"live size arm=%u visit=%u cut=%08X lr=%08X\n",arm,n,cut,cpu.lr);
                    fail("live size left the returning world or changed HP/credit");
                }
                if(size_sibling){
                    if(factory.count){
                        if(factory.count!=1||observed_release||factory.caller!=route.release_site||
                           factory.arguments[0]!=caster||factory.arguments[1]!=route.key)
                            fail("live sibling release left its exact factory lane");
                        observed_release=n;birth=true;
                        live::observe_release(mod,inlet,seeded_cpu(),arm,route);
                    }
                    if(half(victim+0x20C)!=token){
                        if(token||observed_hit||!observed_release||n<=observed_release||half(victim+0x20C)!=1)
                            fail("live sibling contact did not obtain exactly one fresh token after birth");
                        observed_hit=n;
                        live::observe_hit(mod,inlet,seeded_cpu(),arm,n,0,route);
                    }
                }
                if(birth){
                    live::observe_shape(mod,inlet,ram,seeded_cpu(),arm);
                    if(trace_flight)retail_type60_flight::launch(mod,inlet,ram,seeded_cpu(),arm,n,trace_norm,route.key);
                }
                if(anchor)retail_live_type33::anchor(mod,inlet,seeded_cpu(),ram,arm,n);
                if(flight){
                    retail_type60_flight::flight(mod,inlet,ram,seeded_cpu(),arm,n);
                    if(trace_turn_contact&&arm&&(n-release_visit)%2==0)
                        retail_type60_turn_contact::turn(mod,inlet,seeded_cpu(),arm,n);
                    if(trace_turn_contact&&n==hit_visit)
                        retail_type60_turn_contact::contact_root(mod,inlet,ram,seeded_cpu(),arm,n);
                    if(trace_selection&&(hit_visit?n+1>=hit_visit:n==27))
                        retail_type60_selection::probe(mod,inlet,seeded_cpu(),arm,n,n==hit_visit,geometry);
                    if(trace_lock_loss&&arm==1&&(n==31||n==32))
                        retail_type60_lock_loss::probe(mod,inlet,seeded_cpu(),n);
                }
                if(sibling_flight)retail_type60_flight::flight(mod,inlet,ram,seeded_cpu(),arm,n);
                if(size_sibling&&observed_hit==n)
                    retail_type60_turn_contact::contact_root(mod,inlet,ram,seeded_cpu(),arm,n);
                const auto sphere=live::sasuke_core_sphere(ram);
                std::printf("live-size-visit: %u %u %u %u %u %u %u %u %u %u %u",
                            arm,n,half(stock),f(1,0x5E4),f(1,0x540),byte(bomb),byte(bomb+0x18),
                            half(attack_count),half(victim+0x20C),byte(live::delta),half(victim+0x750));
                for(u32 loc:{victim+0xB4,victim+0xB8,victim+0xC0,victim+0x674,
                             sphere+0x88,sphere+0x7C,victim+0x24,sphere+0x64,sphere+0x68,sphere+0x6C,
                             bomb+0x20,bomb+0x24,bomb+0x28})
                    std::printf(" %08X",word(loc));
                std::putchar('\n');
                if(funded&&n+1==hit_visit)effect.offer(ram);
                if(funded&&n+1>=hit_visit)effect.sample(ram,arm,n);
            }
            if(funded&&!effect.returned)fail("type-33 did not retire within the bounded world");
            if(size_sibling){
                if(!observed_release)fail("live sibling world did not take the ordinary X route");
                std::printf("live-size-sibling: %u %u %u %u\n",route.key,arm,observed_release,observed_hit);
            }
        }
    }
    void observe_live_size_ledge(const retail_stage_grid_replay::Grids& grids,bool trace_flight,bool trace_turn_contact,
                                 bool trace_selection,bool geometry,bool trace_norm){
        namespace live=retail_live_type60;
        constexpr auto route=ledge_thresholds[0];
        constexpr float start_x=995.f;
        constexpr unsigned press=12,release=press+18,walk=55,visits=100;
        retail_stage_grid_replay::bind(mod,ram,stage,grids,false);
        at(stage)[0]=1;at(stage+8)[0]=1;at(scene+28)[0]=2;
        put_float(at(scene+5636),start_x);put_float(at(scene+5640),route.y);put_float(at(scene+5644),route.z);
        put_float(at(scene+5648),start_x+250.f);put_float(at(scene+5652),route.y);put_float(at(scene+5656),route.z+40.f);
        const auto visit=[&](auto& memory,bool world,CallObservation* marker=nullptr){
            auto cpu=seeded_cpu();
            const auto cut=world?mod.run_to_or_return(cpu,memory,scheduler::dispatch,{0x80264290},marker,1u<<20):
                mod.run_to_or_return(cpu,memory,scheduler::dispatch,{body_pass_end,0x80264290},marker,1u<<20);
            if(world?cut!=0:(cut!=body_pass_end||cpu.lr!=0x80029490))fail("live cast ledge lost its actor/world boundary");
        };
        unsigned opened=0;
        for(unsigned n=1;n<=200;++n){visit(ram,false);if(byte(scene+69)==4){opened=n;break;}}
        if(opened!=174||half(live::stock)!=2||half(contact::free_count+6)||half(contact::free_count+4)||
           word(live::victim+0x4AC)!=word(0x803C4D94)||word(live::caster+0x4AC)!=word(0x803C4D98)||
           word(live::victim+0x4B0)!=0x802D3EE0||word(live::caster+0x4B0)!=0x803486A8)
            fail("live cast ledge did not open the normal archive pair");
        std::printf("cast-ledge-open: %u %u %u",opened,half(live::stock),half(contact::free_count+8));
        for(const auto a:{live::victim,live::caster})
            for(const auto off:{0x20u,0x24u,0x28u})std::printf(" %08X",word(a+off));
        std::putchar('\n');
        at(bomb+2)[0]=3;store(contact::free_head+12,bomb);store(contact::free_tail+12,bomb);store16(contact::free_count+6,1);
        const auto ready=ram;
        const auto a=live::victim;
        const auto floor=[&](auto copy){
            auto cpu=seeded_cpu();cpu.gpr[3]=a;cpu.gpr[4]=a+0x20;
            cpu.fpr[1]=std::bit_cast<float>(be32(contact::at(copy,a+0x668)));
            mod.run(cpu,copy,0x8003D6E4,4096);
            return std::bit_cast<u32>(float(cpu.fpr[1]));
        };
        for(unsigned arm=0;arm<2;++arm){
            ram=ready;
            unsigned crossed=0,hit=0;
            for(unsigned n=1;n<=visits;++n){
                const bool held=n>=walk&&!crossed;
                store(pad,held?0x10000:0);
                at(pad+22)[0]=held?u8(-32):0;
                store(pad+32,arm&&n==press?0x400:0);
                const bool paying=arm&&n==release;
                const bool can_hit=arm&&!hit&&n>release&&n<walk&&byte(bomb)&&half(attack_count);
                const bool flight=trace_flight&&arm&&n>release&&n<=36;
                auto inlet=paying||can_hit||flight?ram:std::vector<u8>{};
                if(paying)live::observe_release(mod,inlet,seeded_cpu(),arm);
                if(held||(crossed&&n==crossed+1)){
                    auto actor=ram;
                    CallObservation travel{0x800670DC};
                    travel.sample=[](const CPUState& cpu){return be32(cpu.ram+cpu.gpr[3]-GC_RAM_BASE+0x674);};
                    visit(actor,false,&travel);
                    const auto rd=[&](u32 off){return be32(contact::at(actor,a+off));};
                    if(held&&std::bit_cast<float>(rd(0x20))<route.edge){
                        crossed=n;
                        unsigned count=0;u32 limit=0;
                        for(unsigned j=0;j<std::min(travel.count,8u);++j)if(travel.first_arguments[j]==a){
                            ++count;limit=travel.samples[j];
                        }
                        if(count!=1||limit!=rd(0x674))fail("the live cast ledge did not consume the observed walk limit");
                        std::printf("cast-ledge-edge: %u %u %u %08X %08X %08X",arm,n,count,floor(ram),floor(actor),limit);
                        for(auto off:{0x20u,0x24u,0x28u,0xB4u})std::printf(" %08X",word(a+off));
                        for(auto off:{0x20u,0x24u,0x28u,0xB4u})std::printf(" %08X",rd(off));
                        std::putchar('\n');
                    }else if(n==crossed+1){
                        std::printf("cast-ledge-next: %u %u %08X %08X %08X %u %u %u\n",arm,n,
                                    rd(0x20),rd(0x24),rd(0x28),unsigned(*contact::at(actor,a+0x5E4)),
                                    unsigned(*contact::at(actor,a+0x5DB)),unsigned(*contact::at(actor,a+0x87)));
                    }
                }
                const std::array clocks{word(scene+168),word(scene+172),word(scene+176)};
                CallObservation factory{live::cast};
                visit(ram,true,&factory);
                if(word(scene+168)!=clocks[0]+1||word(scene+172)!=clocks[1]+1||word(scene+176)!=clocks[2]+1||
                   factory.count!=unsigned(paying)||half(a+0x1C6)!=180||half(live::caster+0x1C6)!=150||
                   word(a+0x41C)||word(live::caster+0x418)||word(live::caster+0x42C)||word(a+0x1E0))
                    fail("live cast ledge changed HP/credit or failed to return");
                if(paying){
                    if(word(bomb+0xCC)!=a)fail("cast ledge carrier lost the normal target");
                    live::observe_shape(mod,inlet,ram,seeded_cpu(),arm);
                    if(trace_flight)retail_type60_flight::launch(mod,inlet,ram,seeded_cpu(),arm,n,trace_norm);
                }
                if(flight){
                    retail_type60_flight::flight(mod,inlet,ram,seeded_cpu(),arm,n);
                    if(trace_turn_contact&&(n-release)%2==0)
                        retail_type60_turn_contact::turn(mod,inlet,seeded_cpu(),arm,n);
                    if(trace_turn_contact&&n==36)
                        retail_type60_turn_contact::contact_root(mod,inlet,ram,seeded_cpu(),arm,n);
                    if(trace_selection&&n>=35)
                        retail_type60_selection::probe(mod,inlet,seeded_cpu(),arm,n,n==36,geometry);
                }
                if(!hit&&half(a+0x20C)){
                    if(!can_hit)fail("cast ledge live contact escaped its bounded release");
                    hit=n;live::observe_hit(mod,inlet,seeded_cpu(),arm,n);
                }
                const auto sphere=live::sasuke_core_sphere(ram);
                std::printf("cast-ledge-world: %u %u %u %u %u %u %u %u %u %u %u %u %u",arm,n,unsigned(held),half(live::stock),
                            half(a+0x20C),half(a+0x750),f(0,0x5E4),f(0,0x5DB),f(0,0x87),
                            byte(live::delta),byte(bomb),byte(bomb+0x18),half(attack_count));
                for(auto off:{0x20u,0x24u,0x28u,0xB4u,0xB8u,0xC0u,0x674u,0x6D0u})std::printf(" %08X",word(a+off));
                std::printf(" %08X %08X",word(sphere+0x88),word(sphere+0x7C));
                std::putchar('\n');
            }
            if(!crossed||crossed==visits||bool(hit)!=bool(arm))
                fail("cast ledge lost its required live contact or natural crossing");
        }
    }
public:
    Replay(const Module& m,const std::vector<u8>& original,const std::array<Assets,2>& assets,const AreaAssets* area,
           Run mode,unsigned team_ally=0,bool near=false,const Assets* third=nullptr,const LedgeBody* cohort=nullptr,
           const retail_live_type60::Route* sibling=nullptr,const retail_live_b_stock::Pilot* stock=nullptr,bool no_retry=false,
           bool wire=false):
        mod(m),ram(original),melee(mode==Run::melee||moving_world(mode)),
         emperor(mode==Run::emperor),hover(mode==Run::hover_floor),live_size(live_size_world(mode)),departure(departure_world(mode)),
        alternate_departure(mode==Run::aircraft_departure),scaled_departure(mode==Run::scaled_ledge),remote(remote_world(mode)),
          area_team(remote_team_world(mode)),rifle_team(rifle_team_world(mode)),ally(team_ally),near_context(near),
          ledge_pair(cohort),size_sibling(sibling),
           stock_pilot(stock),suppress_stock_retry(no_retry),live_wire(wire),live_camera(camera_world(mode)){
        const bool explicit_layout=context_world(mode)||b_sequence_world(mode)||b_flight_world(mode)||mode==Run::remote_x_sequence||
                                   area_team||departure||live_size;
        if(explicit_layout){
            // The original boot initializes the signed-angle format.
            // Keep its registers, not its unrelated arena/console state.
            auto scratch=original;
            CPUState boot{};
            const auto cut=mod.run_to_or_return(boot,scratch,0x8002A3E4,{0x8002A51C,0x80200318},nullptr,4096);
            if((cut!=0x8002A51C&&cut!=0x80200318)||boot.gqr[5]!=0x00070007)
                fail("Bomber context source GQR setup");
            std::copy(std::begin(boot.gqr),std::end(boot.gqr),gqr.begin());
        }
        setup(assets,area,explicit_layout,third);
    }
    void observe(Run mode,const retail_stage_grid_replay::Grids* grids,const retail_world_body_exit::Delivery* next,
                 const LedgeRoute* route=nullptr,bool geometry=false,bool trace_lock_loss=false,bool trace_norm=false,
                 retail_live_type33::Run fx=retail_live_type33::Run::Off){
        if(dragon_air_world(mode)){
            if(!grids||!ledge_pair)fail("missing type-4 Dragon stage or actor inlet");
            observe_dragon_air(*grids,mode);return;
        }
        if(mode==Run::type2_glide||mode==Run::type2_fly){
            if(!grids||!ledge_pair)fail("missing type-2 glide stage or actor inlet");
            observe_type2_glide(*grids,mode==Run::type2_fly);return;
        }
        if(camera_world(mode)){
            if(!grids||!ledge_pair)fail("missing original camera stage or actor inlet");
            observe_type2_camera(*grids,mode!=Run::type2_fly_camera,mode==Run::type2_fly_camera_pivot);return;
        }
        if(ledge_pair){if(!grids||!route)fail("missing cohort stage inlet");observe_ledge_cohort(*grids,*route);return;}
        if(area_team){world_remote_area_policy(mode);return;}
        if(moving_world(mode)){
            if(!grids||queued_world(mode)!=bool(next))fail("missing moving receiver stage or queued delivery inlet");
            observe_moving_receiver(*grids,next,mode);return;
        }
        if(melee){observe_melee();return;}
        if(emperor){if(!grids)fail("missing Emperor stage inlet");observe_emperor(*grids);return;}
        if(hover){if(!grids)fail("missing hover stage inlet");observe_hover(*grids);return;}
        if(live_size){
            if(!grids)fail("missing live size stage inlet");
            if(mode==Run::p125_air){observe_air_points(grids);return;}
            if(live_wire){observe_live_wire(*grids);return;}
            if(stock_pilot){observe_live_b_stock(*grids,mode);return;}
            const bool select=mode==Run::type60_selection||mode==Run::type60_ledge_selection;
            const bool more=select||mode==Run::type60_turn_contact||mode==Run::type60_ledge_turn_contact;
            if(live_size_ledge_world(mode))observe_live_size_ledge(*grids,more||mode==Run::type60_ledge_flight,more,select,geometry,trace_norm);
            else observe_live_size(*grids,more||mode==Run::type60_flight,more,select,geometry,trace_lock_loss,trace_norm,fx);
            return;
        }
        if(departure){
            if(!grids)fail("missing departure stage inlet");
            if(mode==Run::natural_ledge)observe_natural_ledge(*grids);
            else if(mode==Run::scaled_ledge)observe_scaled_ledge(*grids);
            else observe_departure(*grids);
            return;
        }
        if(mode==Run::sasuke_air){observe_air_points();return;}
        const bool world=mode!=Run::entry;
        const auto start=ram;
        for(unsigned delay:{0u,10u}){
            std::memcpy(ram.data(),start.data(),ram.size());
            unsigned prior_stage=0,prior_ready=0,prior_mask=0;
            const unsigned opens=174+delay;
            for(unsigned visit=1;visit<=opens+1;++visit){
                at(scene+0xD2)[0]=u8(visit>=2&&visit<2+delay?2:0);
                const unsigned before=f(0,0x743)+2*f(1,0x743);
                if(world&&visit==opens+1){
                    if(mode==Run::remote_x_sequence){world_remote_x(opens);return;}
                    if(b_sequence_world(mode)){world_b_sequence(opens);return;}
                    if(b_flight_world(mode)){world_b_flight(opens);return;}
                    if(context_world(mode)){world_b_context(opens,bone_world(mode));return;}
                    if(placement_world(mode))world_placement(delay,opens);
                    else if(mode==Run::bomb)world_bomb(delay);
                    else world_area(delay,mode);
                    break;
                }
                if(!world&&visit>=opens)pulse(delay,visit,visit>opens);
                auto cpu=seeded_cpu();CallObservation actors_called{present_body};
                const auto stop=mod.run_to_or_return(cpu,ram,scheduler::dispatch,{body_pass_end,0x80264290},&actors_called,1u<<20);
                if(stop==0x80264290)
                    std::fprintf(stderr,"dual scene SDK assertion delay=%u visit=%u caller=%08X line=%u\n",
                                 delay,visit,cpu.lr-4,cpu.gpr[4]);
                const auto first=actors_called.first_arguments[0],second=actors_called.first_arguments[1];
                if(stop!=body_pass_end||cpu.lr!=0x80029490||actors_called.count!=2||actors_called.caller!=0x80054140||
                   first!=fighter(0)||second!=fighter(1)||
                   byte(0x8043B5A0-21312)!=2||word(0x803C4E6C)!=first||word(0x803C4E70)!=second){
                    std::fprintf(stderr,"dual actor visit=%u delay=%u cut=%08X lr=%08X calls=%u %08X %08X "
                        "list=%u %08X %08X phase=%u/%u HP=%u/%u\n",visit,delay,stop,cpu.lr,actors_called.count,
                        actors_called.first_arguments[0],actors_called.first_arguments[1],byte(0x8043B5A0-21312),
                        word(0x803C4E6C),word(0x803C4E70),f(0,0x18),f(1,0x18),half(fighter(0)+0x1C6),half(fighter(1)+0x1C6));
                    fail("dual scene did not visit two original actors before its world tail");
                }
                for(unsigned i=0;i<2;++i){
                    if(!f(i,0)||f(i,0x18)!=1||half(fighter(i)+0x3E8)!=(remote?remote_models:models)[i]||
                       half(fighter(i)+0x1C6)!=hp[i]||f(i,0x3F0)!=1||
                       word(fighter(i)+0x3FC)!=word(scene+128+4*i)||f(i,0x3E6)||
                        word(fighter(i)+0x5B4)||word(fighter(i)+0x5BC)||half(fighter(i)+0x774)!=(remote&&i?8:10)||
                       f(i,0x743)!=unsigned(visit>=81+(i?delay:0))||
                       f(i,0x19)!=(visit<81+(i?delay:0)?0u:visit<opens?1u:2u)||
                       half(fighter(i)+0x272)!=(visit<21+(i?delay:0)?0xEF:visit<opens?0xC3:0)||
                       word(fighter(i)+0x720)||(i&&visit<=11&&delay&&word(fighter(i)+0xD4)))
                        fail("dual scene original actor left its exact normal neutral setup");
                }
                if(visit==1&&!world)check_constructor(delay);
                const auto steps=rebuild();
                const unsigned status=byte(scene+69),stage=byte(scene+1),ready=f(0,0x743)+2*f(1,0x743);
                const unsigned mask=(steps[0]?1u:0u)+(steps[1]?2u:0u);
                const auto expected_stage=visit<82+delay?0u:visit==82+delay?1u:visit<opens-1?2u:3u;
                if(before!=unsigned(visit>81)+2*unsigned(visit>81+delay)||stage!=expected_stage||
                   status!=(visit<opens?3u:4u)||steps[0]!=(visit<opens?0u:0x3EF0)||steps[1]!=steps[0])
                    fail("dual readiness, scene release and receiving publication did not remain separate");
                if(!world&&(visit<=2||visit==11||visit==12||visit==21||(delay&&visit==31)||
                   stage!=prior_stage||ready!=prior_ready||mask!=prior_mask||visit==opens+1)){
                    std::printf("dual-scene: %u %u %u %u %u %u %u %u %u %u %04X %04X %04X %04X\n",
                                delay,visit,before,ready,status,stage,half(scene+8),f(0,0x19),f(1,0x19),
                                unsigned(actors_called.first_arguments[0]==fighter(1)),
                                half(fighter(0)+0x272),half(fighter(1)+0x272),steps[0],steps[1]);
                }
                prior_stage=stage;prior_ready=ready;prior_mask=mask;
            }
        }
    }
};
} // namespace

int main(int argc,char** argv){
    const auto read=[](auto& field){
        if(std::fread(field.data(),1,field.size(),stdin)!=field.size())fail("dual scene asset extent");
    };
    const std::string_view option=argc==5?argv[3]:"";
    const auto dragon_mode=option=="--dragon-air"?Run::dragon_air:
        option=="--dragon-air-heavy"?Run::dragon_air_heavy:
        option=="--dragon-fall-near"?Run::dragon_fall_near:
        option=="--dragon-fall-mirror"?Run::dragon_fall_mirror:
        option=="--dragon-fall-offset"?Run::dragon_fall_offset:
        option=="--dragon-fall-wide-left"?Run::dragon_fall_wide_left:
        option=="--dragon-fall-air-right"?Run::dragon_fall_air_right:
        option=="--dragon-fall-air-left"?Run::dragon_fall_air_left:
        option=="--dragon-fall-air-right-grounded"?Run::dragon_fall_air_right_grounded:
        option=="--dragon-fall-air-left-grounded"?Run::dragon_fall_air_left_grounded:Run::entry;
    const bool pivot=option=="--type2-fly-camera-pivot";
    const bool orbit=option=="--type2-fly-camera-orbit";
    const bool camera=option=="--type2-fly-camera"||orbit||pivot;
    const bool type2=option=="--type2-glide"||option=="--type2-fly"||camera;
    if(argc==5&&(type2||!std::strcmp(argv[3],"--ledge-cohort")||!std::strcmp(argv[3],"--ledge-threshold")||
                 !std::strcmp(argv[3],"--ledge-p076")||!std::strcmp(argv[3],"--ledge-p125")||dragon_air_world(dragon_mode))){
        const bool threshold=!std::strcmp(argv[3],"--ledge-threshold");
        const bool p076=!std::strcmp(argv[3],"--ledge-p076");
        const bool p125=!std::strcmp(argv[3],"--ledge-p125");
        const bool dragon=dragon_air_world(dragon_mode);
        const std::string_view selection=argv[4];
        const bool heavy_fall=dragon_fall_world(dragon_mode)&&
            selection.size()==2&&selection.front()=='h';
        if(!heavy_fall&&(dragon_mode==Run::dragon_fall_wide_left||dragon_receiver_control(dragon_mode)))
            fail("expected exact cohort actor for additional Dragon fall layout");
        const auto digit=heavy_fall?selection.substr(1):selection;
        if(type2?(digit.size()!=2||digit[0]<'0'||digit[0]>'1'||digit[1]<'0'||digit[1]>'9'||digit=="19"):
                 (digit.size()!=1||digit.front()<'0'||digit.front()>(dragon?'5':threshold?'2':'3')))
            fail("expected an exact two-body replay index");
        const auto index=type2?10u*unsigned(digit[0]-'0')+unsigned(digit[1]-'0'):unsigned(digit.front()-'0');
        if(camera&&index!=0&&index!=11)fail("expected one of the two qualified original camera pilots");
        const auto& dragon_bodies=dragon_mode==Run::dragon_air_heavy||heavy_fall?heavy_dragons:winged_dragons;
        const std::array dragon_pair{ledge_cohort[0],dragon_bodies[dragon?index:0]};
        const std::array glide_pair{ledge_cohort[0],type2_pilots[type2?index:0]};
        const auto* pair=type2?glide_pair.data():dragon?dragon_pair.data():p125?ledge_p125.data()+2*(index%2):p076?ledge_p076.data()+2*(index%2):threshold?
            (index==2?ledge_seventy.data():ledge_cohort.data()):ledge_cohort.data()+2*index;
        const LedgeRoute route=p125?(index<2?ledge_thresholds[0]:ledge_p125_flat):
            p076&&index>=2?ledge_p076_high:threshold?ledge_thresholds[index]:
            LedgeRoute{3920.f,110.f,-950.f,3802.6435546875f,false,!p076&&index==1?220u:80u};
        std::array<Assets,2> assets{};
        for(unsigned i=0;i<2;++i){
            auto& a=assets[i];
            read(a.spec);
            if(pair[i].spec>a.spec.size()){a.spec_tail.resize(pair[i].spec-a.spec.size());read(a.spec_tail);}
            read(a.hit);
            a.motion.resize(pair[i].motion);a.view.resize(pair[i].view);
            read(a.motion);read(a.view);
        }
        AreaAssets camera_common{};
        if(camera){read(camera_common.collision);camera_common.view=archive::read_source();}
        const auto stage_input=[&]{
            if((p076&&index>=2)||(threshold&&index==2))return retail_stage_grid_replay::input(st01_sizes,st01_signatures);
            if(p125||threshold)return retail_stage_grid_replay::input(st03_sizes,st03_signatures);
            return retail_stage_grid_replay::input();
        };
        const auto grids=stage_input();
        if(std::getc(stdin)!=EOF||std::ferror(stdin))fail("extra ledge cohort assets");
        const auto original=load_ram(argv[1]);const Module mod(argv[2],original);
        const auto mode=pivot?Run::type2_fly_camera_pivot:orbit?Run::type2_fly_camera_orbit:camera?Run::type2_fly_camera:type2?(option=="--type2-fly"?Run::type2_fly:Run::type2_glide):
            dragon?dragon_mode:Run::natural_ledge;
        Replay(mod,original,assets,camera?&camera_common:nullptr,mode,0,false,nullptr,pair).observe(mode,&grids,nullptr,&route);
        return 0;
    }
    Run mode=Run::entry;
    if(argc==4&&!std::strcmp(argv[3],"--world-bomb"))mode=Run::bomb;
    if(argc==4&&!std::strcmp(argv[3],"--world-area"))mode=Run::area;
    if(argc==4&&!std::strcmp(argv[3],"--world-reaction"))mode=Run::reaction;
    if(argc==4&&!std::strcmp(argv[3],"--world-cascade"))mode=Run::cascade;
    if(argc==4&&!std::strcmp(argv[3],"--world-terminal"))mode=Run::terminal;
    if(argc==4&&!std::strcmp(argv[3],"--melee-interrupt"))mode=Run::melee;
    if(argc==4&&!std::strcmp(argv[3],"--sasuke-air-points"))mode=Run::sasuke_air;
    if(argc==4&&!std::strcmp(argv[3],"--emperor-pin"))mode=Run::emperor;
    if(argc==4&&!std::strcmp(argv[3],"--hover-floor"))mode=Run::hover_floor;
    if(argc==4&&!std::strcmp(argv[3],"--ground-departure"))mode=Run::ground_departure;
    if(argc==4&&!std::strcmp(argv[3],"--aircraft-departure"))mode=Run::aircraft_departure;
    if(argc==4&&!std::strcmp(argv[3],"--natural-ledge"))mode=Run::natural_ledge;
    if(argc==4&&!std::strcmp(argv[3],"--scaled-ledge"))mode=Run::scaled_ledge;
    using Fx=retail_live_type33::Run;
    const auto fx=argc!=4?Fx::Off:!std::strcmp(argv[3],"--live-type33")?Fx::Funded:
        !std::strcmp(argv[3],"--live-type33-no-cell")?Fx::Dry:Fx::Off;
    if(fx!=Fx::Off||(argc==4&&!std::strcmp(argv[3],"--live-size")))mode=Run::live_size;
    if(argc==4&&!std::strcmp(argv[3],"--live-size-ledge"))mode=Run::live_size_ledge;
    const bool trace_lock_loss=argc==4&&!std::strcmp(argv[3],"--type60-lock-loss");
    if(trace_lock_loss||(argc==4&&!std::strcmp(argv[3],"--type60-flight")))mode=Run::type60_flight;
    if(argc==4&&!std::strcmp(argv[3],"--type60-ledge-flight"))mode=Run::type60_ledge_flight;
    const retail_live_type60::Route* sibling=nullptr;
    const retail_live_b_stock::Pilot* stock=nullptr;
    const bool no_retry=argc==4&&!std::strcmp(argv[3],"--live-b-stock-retry-control");
    const bool wire=argc==4&&!std::strcmp(argv[3],"--live-wire-stock");
    if(argc==4){
        const std::string_view option=argv[3];
        constexpr std::string_view prefix="--type60-sibling-";
        if(option.starts_with(prefix)&&option.size()==prefix.size()+1&&option.back()>='0'&&option.back()<='3'){
            sibling=&retail_live_type60::routes[unsigned(option.back()-'0')];mode=Run::type60_flight;
        }
        constexpr std::string_view stock_prefix="--live-b-stock-";
        if(option.starts_with(stock_prefix)&&option.size()==stock_prefix.size()+1&&option.back()>='0'&&option.back()<='2'){
            stock=&retail_live_b_stock::pilots[unsigned(option.back()-'0')];mode=Run::live_size;
        }
        constexpr std::string_view carrier_prefix="--live-b-carrier-";
        if(option.starts_with(carrier_prefix)&&option.size()==carrier_prefix.size()+1&&(option.back()=='1'||option.back()=='2')){
            stock=&retail_live_b_stock::pilots[unsigned(option.back()-'0')];mode=Run::live_b_carrier;
        }
        constexpr std::string_view witch_prefix="--live-b-p125-";
        if(option.starts_with(witch_prefix)&&option.size()==witch_prefix.size()+1&&option.back()>='0'&&option.back()<='2'){
            stock=&retail_live_b_stock::witches[unsigned(option.back()-'0')];mode=Run::live_b_carrier;
        }
        constexpr std::string_view p125_air_prefix="--p125-air-";
        if(option.starts_with(p125_air_prefix)&&option.size()==p125_air_prefix.size()+1&&option.back()>='0'&&option.back()<='2'){
            stock=&retail_live_b_stock::witches[unsigned(option.back()-'0')];mode=Run::p125_air;
        }
        constexpr std::string_view rifle_prefix="--live-b-p076-";
        if(option.starts_with(rifle_prefix)&&option.size()==rifle_prefix.size()+1&&option.back()>='0'&&option.back()<='3'){
            stock=&retail_live_b_stock::rifles[unsigned(option.back()-'0')];mode=Run::live_b_rifle;
        }
        constexpr std::string_view rifle_close_prefix="--live-b-p076-close-";
        if(option.starts_with(rifle_close_prefix)&&option.size()==rifle_close_prefix.size()+1&&option.back()>='0'&&option.back()<='3'){
            stock=&retail_live_b_stock::rifles[unsigned(option.back()-'0')];mode=Run::live_b_rifle_close;
        }
        for(const auto& [tag,run]:std::array{
                std::pair{std::string_view("--live-rifle-team-"),Run::live_rifle_team},
                std::pair{std::string_view("--live-rifle-offset-"),Run::live_rifle_team_offset}}){
            if(option.starts_with(tag)&&option.size()==tag.size()+1&&option.back()>='0'&&option.back()<='3'){
                stock=&retail_live_b_stock::rifles[unsigned(option.back()-'0')];mode=run;
            }
        }
    }
    if(no_retry){stock=&retail_live_b_stock::pilots[2];mode=Run::live_size;}
    if(wire)mode=Run::live_size;
    const bool flat_norm=argc==4&&!std::strcmp(argv[3],"--type60-norm");
    const bool ledge_norm=argc==4&&!std::strcmp(argv[3],"--type60-ledge-norm");
    if(flat_norm||(argc==4&&!std::strcmp(argv[3],"--type60-turn-contact")))mode=Run::type60_turn_contact;
    if(ledge_norm||(argc==4&&!std::strcmp(argv[3],"--type60-ledge-turn-contact")))mode=Run::type60_ledge_turn_contact;
    const bool flat_geometry=argc==4&&!std::strcmp(argv[3],"--type60-narrow");
    const bool ledge_geometry=argc==4&&!std::strcmp(argv[3],"--type60-ledge-narrow");
    if(flat_geometry||(argc==4&&!std::strcmp(argv[3],"--type60-selection")))mode=Run::type60_selection;
    if(ledge_geometry||(argc==4&&!std::strcmp(argv[3],"--type60-ledge-selection")))mode=Run::type60_ledge_selection;
    if(argc==4&&!std::strcmp(argv[3],"--world-moving-receiver"))mode=Run::moving_receiver;
    if(argc==4&&!std::strcmp(argv[3],"--world-ko"))mode=Run::world_ko;
    if(argc==4&&!std::strcmp(argv[3],"--world-match-end"))mode=Run::match_end;
    if(argc==4&&!std::strcmp(argv[3],"--world-team-pair"))mode=Run::team_pair;
    if(argc==4&&!std::strcmp(argv[3],"--world-allied-ko"))mode=Run::allied_ko;
    if(argc==4&&!std::strcmp(argv[3],"--world-force-unspent"))mode=Run::force_unspent;
    if(argc==4&&!std::strcmp(argv[3],"--world-funded-handoff"))mode=Run::funded_handoff;
    if(argc==4&&!std::strcmp(argv[3],"--world-time-b-placement"))mode=Run::time_placement;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-b-placement"))mode=Run::remote_placement;
    if(argc==4&&!std::strcmp(argv[3],"--world-time-b-context"))mode=Run::time_context;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-b-context"))mode=Run::remote_context;
    if(argc==4&&!std::strcmp(argv[3],"--world-time-b-bones"))mode=Run::time_bones;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-b-bones"))mode=Run::remote_bones;
    if(argc==4&&!std::strcmp(argv[3],"--world-time-b-sequence"))mode=Run::time_b_sequence;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-b-sequence"))mode=Run::remote_b_sequence;
    if(argc==4&&!std::strcmp(argv[3],"--world-time-b-flight"))mode=Run::time_b_flight;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-b-flight"))mode=Run::remote_b_flight;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-x-sequence"))mode=Run::remote_x_sequence;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-area-policy"))mode=Run::remote_area_policy;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-area-cascade"))mode=Run::remote_area_cascade;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-area-narrow"))mode=Run::remote_area_narrow;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-area-geometry"))mode=Run::remote_area_geometry;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-area-receivers"))mode=Run::remote_area_receivers;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-launch-basis"))mode=Run::remote_launch_basis;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-idle-pose"))mode=Run::remote_idle_pose;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-ground-spring"))mode=Run::remote_ground_spring;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-leg-pose"))mode=Run::remote_leg_pose;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-terminal-pose"))mode=Run::remote_terminal_pose;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-post-hit"))mode=Run::remote_post_hit;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-landing"))mode=Run::remote_landing;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-recovery"))mode=Run::remote_recovery;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-area-damage"))mode=Run::remote_area_damage;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-pose-stages"))mode=Run::remote_pose_stages;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-look-carry"))mode=Run::remote_look_carry;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-look-inlets"))mode=Run::remote_look_inlets;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-look-lifetime"))mode=Run::remote_look_lifetime;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-body-heading"))mode=Run::remote_body_heading;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-area-reaction"))mode=Run::remote_area_reaction;
    if(argc==4&&!std::strcmp(argv[3],"--world-remote-broad-history"))mode=Run::remote_broad_history;
    if(argc==4&&!std::strcmp(argv[3],"--world-tau-idle-pose"))mode=Run::tau_idle_pose;
    if(argc!=3&&mode==Run::entry)
        fail("usage: dual-scene-entry-fixture qualified.dol unmodified-recomp.so [known replay mode] < qualified-roles");
    const bool moving=moving_world(mode);
    const bool melee=mode==Run::melee||moving;
    const bool emperor=mode==Run::emperor;
    const bool hover=mode==Run::hover_floor;
    const bool live_size=live_size_world(mode);
    const bool departure=departure_world(mode),alternate=mode==Run::aircraft_departure,scaled=mode==Run::scaled_ledge;
    const bool remote=remote_world(mode);
    const bool area=fx!=Fx::Off||mode==Run::live_b_carrier||mode==Run::live_b_rifle||mode==Run::live_b_rifle_close||rifle_team_world(mode)||
        (mode!=Run::entry&&mode!=Run::bomb&&mode!=Run::sasuke_air&&!melee&&!emperor&&!hover&&!departure&&
                            !live_size&&!placement_world(mode));
    std::array<Assets,2> assets{};
    for(unsigned i=0;i<2;++i){
        auto& a=assets[i];
        a.motion.resize(departure?(alternate?alt_drop_motion_sizes:scaled?scaled_drop_motion_sizes:drop_motion_sizes)[i]:
                        live_size?live_size_motion_sizes[i]:hover?hover_motion_sizes[i]:emperor?emperor_motion_sizes[i]:melee?melee_motion_sizes[i]:
                        (remote?remote_motion_sizes:motion_sizes)[i]);
        a.view.resize(departure?(alternate?alt_drop_view_sizes:scaled?scaled_drop_view_sizes:drop_view_sizes)[i]:
                         live_size?live_size_view_sizes[i]:hover?hover_view_sizes[i]:emperor?emperor_view_sizes[i]:melee?melee_view_sizes[i]:
                         (remote?remote_view_sizes:view_sizes)[i]);
        if(sibling&&i==1)a.view.resize(sibling->view_bytes);
        if(stock&&i==1){
            a.view.resize(stock->view_bytes);a.motion.resize(stock->motion_bytes);
            a.spec_tail.resize(stock->spec_bytes-a.spec.size());
        }
        if(wire&&i==1){a.motion.resize(retail_live_wire_stock::motion_bytes);a.view.resize(retail_live_wire_stock::view_bytes);}
        read(a.spec);if(!a.spec_tail.empty())read(a.spec_tail);
        read(a.hit);read(a.motion);read(a.view);
    }
    AreaAssets common{};
    if(area){read(common.collision);common.view=archive::read_source();}
    Assets third{};
    if(remote_team_world(mode)){
        third.motion.resize(melee_motion_sizes[0]);third.view.resize(melee_view_sizes[0]);
        read(third.spec);read(third.hit);read(third.motion);read(third.view);
    }
    retail_stage_grid_replay::Grids grids{};
    if(emperor||hover||moving||departure||live_size)grids=live_size_ledge_world(mode)?
        retail_stage_grid_replay::input(st03_sizes,st03_signatures):retail_stage_grid_replay::input();
    auto next=std::unique_ptr<retail_world_body_exit::Delivery>{};
    if(queued_world(mode)){
        next=std::make_unique<retail_world_body_exit::Delivery>();
        retail_world_body_exit::read(*next);
    }
    if(std::getc(stdin)!=EOF||std::ferror(stdin))fail("extra dual scene assets");
    const auto original=load_ram(argv[1]);const Module mod(argv[2],original);
    if(mode==Run::team_pair){
        for(unsigned ally:{1u,2u})Replay(mod,original,assets,nullptr,mode,ally).observe(mode,&grids,nullptr);
    }else if(context_world(mode)){
        for(bool near:{false,true})Replay(mod,original,assets,nullptr,mode,0,near).observe(mode,nullptr,nullptr);
    }else Replay(mod,original,assets,area?&common:nullptr,mode,mode==Run::allied_ko?2:0,false,
                  remote_team_world(mode)?&third:nullptr,nullptr,sibling,stock,no_retry,wire)
          .observe(mode,(emperor||hover||moving||departure||live_size)?&grids:nullptr,next.get(),
                   nullptr,flat_geometry||ledge_geometry,trace_lock_loss,flat_norm||ledge_norm,fx);
}
