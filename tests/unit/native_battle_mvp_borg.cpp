#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include "engine/core/headless_backends.hpp"
#include "engine/gameplay/native_battle_mvp_borg.hpp"
namespace {unsigned checks=0;void check(bool ok,const char* why){++checks;if(!ok){std::fprintf(stderr,"MVP Borg animation: %s\n",why);std::abort();}}
std::vector<gf::u8> read(const std::string& path){std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
void ninja_pulses(const std::shared_ptr<gf::BorgGameplayProfile>& profile,const std::string& text){
    using namespace gf;
    const auto& p=*profile->ground_pulse;
    check(p.valid()&&p.height==167.76f&&p.factor==1&&p.entries[0].record==31&&
          p.entries[1].record==32&&p.entries[2].record==5,"ground pulse records and parent dimensions");
    for(const auto& change:{"ground-pulse=1|1","ground-pulse-key=landing|5|25|1|0",
                            "ground-pulse-key=landing|6|26|1|0","ground-pulse-key=tail|32|120|1|0"}){
        BorgGameplayProfile bad;std::string error;
        check(!borg_read_gameplay_profile(text+change+"\n",&bad,&error),"reject duplicate or invalid pulse rows");
    }
    auto invalid=*profile;
    invalid.ground_pulse->entries[1]={};
    check(!borg_gameplay_profile_valid(invalid),"missing dash successor refuses");
    BattleGroundPulses pool;
    check(pool.request(0,p,{0,p.height,0},0,2,{})&&!pool.slots[0].state.visible&&
          pool.slots[0].state.phase==2,"exact half-height distance rejects artwork");
    for(unsigned j=1;j<pool.slots.size();++j)
        check(pool.request(0,p,{0,4,0},3,2,s16(123))&&pool.slots[j].state.scale[0]==2&&
              pool.slots[j].state.position[1]==3,"scaled pulse snaps to accepted floor");
    check(!pool.request(1,p,{},0,1,{})&&!pool.slots[0].state.visible,"full pool keeps previous entries");
    if(p.trail){
        check(!p.trail->dash&&p.entries[3].record==69&&p.entries[3].duration==20&&p.trail->interval==8&&
              p.trail->distance==100&&p.trail->offset==50,"converted travel trail");
        for(const auto& row:{"ground-pulse-trail=dash|8|100|50","ground-pulse-key=trail|69|21|1|0",
                             "ground-pulse-key=trail|69|21|1|5|1|0","ground-pulse-key=trail|70|21|1|1|1|0"}){
            BorgGameplayProfile bad;std::string error;
            check(!borg_read_gameplay_profile(text+row+"\n",&bad,&error),"invalid travel key or duplicate gate");
        }
        auto bad=p;bad.trail.reset();check(!bad.valid(),"orphaned trail art refuses");
        bad=p;bad.entries[3]={};check(!bad.valid(),"trail gate requires art");
        BattleGroundTrail mark;
        check(mark.visit(*p.trail,{},1,1),"zero timer emits");
        for(int i=1;i<8;++i)check(!mark.visit(*p.trail,{0,0,99.99f},1,1),"below distance and time");
        check(mark.visit(*p.trail,{},1,1)&&mark.elapsed80c==1,"inclusive time before increment");
        check(!mark.visit(*p.trail,{60,80,0},2,1)&&mark.visit(*p.trail,{120,160,0},2,.5f)&&
              mark.elapsed80c==.5f,"inclusive XYZ distance scales with owner");
        SourceByteRngState rng{195,1};
        const auto floor=[](const BattleMvpVec&)->std::optional<f32>{return 0;};
        check(!pool.request_trail(0,p,{},1,0,rng,floor)&&rng==SourceByteRngState{195,1},
              "full pool cannot consume yaw");
        BattleGroundPulses probe;
        check(probe.request_trail(0,p,{1,3,4},2,0,rng,[&](const BattleMvpVec& at)->std::optional<f32>{
                  check(at==BattleMvpVec{1,3,104},"forward offset before floor query");return 2;
              })&&rng==SourceByteRngState{200,5},"one shared byte for accepted trail");
        auto& slot=probe.slots[0];const auto& effect=slot.state;
        check(effect.kind==1&&effect.entry==3&&effect.position==BattleMvpVec{1,2,104}&&u16(effect.yaw)==0xc800,
              "random artwork yaw independent of placement");
        check(slot.advance(p,10)&&effect.scale==BattleMvpVec{2.25f,3.5f,2.25f}&&effect.alpha==.5f&&
              slot.advance(p,10)&&effect.scale==BattleMvpVec{2.5f,5,2.5f}&&effect.visible&&!effect.alpha&&
              slot.advance(p,1)&&!effect.visible&&effect.allocated&&slot.advance(p,1)&&!effect.allocated,
              "nonuniform trail growth, terminal sample, hide and release");
        check(probe.request_trail(0,p,{1,p.height,4},1,0,rng,floor)&&!effect.visible&&effect.phase==2&&
              rng==SourceByteRngState{217,17},"floor rejection still consumes a draw");
        check(probe.request_trail(1,p,{},1,0,rng,[](auto)->std::optional<f32>{return {};})&&
              !probe.slots[1].state.visible&&probe.slots[1].state.phase==2,"unresolved offset floor stays hidden");
    }
    struct Floor final:IBattleMvpTerrain {
        bool height(f32,f32,f32,f32* out)const override{*out=12;return true;}
        bool static_surface(f32,f32,f32,NativeBorgStaticSurface* out)const override{out->height=12;return true;}
        bool supports_projectile_stage()const override{return true;}
        bool target_anchor_point(const NativeBattleMvp&,unsigned,std::optional<BattleMvpVec>* out)const override{
            out->reset();return true; // isolated pulse test: no registered target
        }
    } floor;
    BattleMvpConfig config;config.packages[0]=config.packages[1]=profile;
    NativeBattleMvp world;
    auto movement=std::make_shared<BorgGameplayProfile>(*profile);
    if(profile->neutral_chain){
        check(!world.start(config,&floor),"a height stub cannot authorize a close-chain stage");
        movement->neutral_motion_sounds.reset();movement->neutral_sound.reset();movement->neutral_impact.reset();movement->neutral_response.clear();
        movement->neutral_contacts.reset();movement->neutral_chain.reset();
        config.packages[0]=config.packages[1]=movement;
    }
    check(world.start(config,&floor),"pulse world starts");
    std::array<GamePadState,2> pads{};
    const auto live=[&]{return std::count_if(world.ground_pulses().begin(),world.ground_pulses().end(),
        [](const auto& pulse){return pulse.state.allocated;});};
    auto step=[&]{check(world.step(pads,false,&floor),"pulse world tick");};
    pads[0].l=pads[0].dpad_right=pads[1].l=pads[1].dpad_left=true;
    if(p.trail){
        step();pads={};
        for(int age=1;age<=27;++age){
            step();
            check(live()==(age<27?2:0)&&!world.actors()[0].package_ground_trail.elapsed80c,
                  "Ninja dash skips both travel calls with configuration bit 2 clear");
        }
        // Exercise the bit-set path with a separate authored declaration.
        auto authored=std::make_shared<BorgGameplayProfile>(*movement);
        authored->ground_pulse->trail->dash=true;
        config.packages[0]=config.packages[1]=authored;
        check(world.start(config,&floor),"authored dash-trail control");
        pads[0].l=pads[0].dpad_right=pads[1].l=pads[1].dpad_left=true;
    }
    step();
    const auto& dash=world.ground_pulses()[0].state;
    const auto anchor=world.actors()[0].position;
    check(live()==2&&dash.position==anchor&&anchor[1]==12&&dash.time==0&&dash.scale[0]==1&&
          std::abs(int(dash.yaw))==16384&&world.ground_pulses()[1].state.yaw==-dash.yaw&&
          world.ground_pulses()[1].owner==1,"independent directional entry after accepted travel");
    pads={};
    for(int age=1;age<=33;++age){
        const auto previous=world.actors()[0].position;
        step();
        int expected=age<27?2:0;
        if(p.trail){
            for(int birth:{1,5,11})if(age>=birth&&age<birth+22)expected+=2;
            if(age==1||age==5||age==11){
                const auto& actor=world.actors()[0];
                const auto& mark=actor.package_ground_trail;
                check(mark.position800==(age==11?previous:actor.position)&&mark.elapsed80c==1,
                      "drive marks after movement, recovery marks before movement");
                const auto& trail=world.ground_pulses()[age==1?2:age==5?4:6].state;
                check(trail.kind==1&&trail.time==0&&trail.visible&&
                      std::abs(trail.position[0]-actor.position[0]-actor.dash_direction.x*50)<.001f,
                      "construction always anchors to the moved fighter");
                if(age==1)check(u16(trail.yaw)==0xc800&&u16(world.ground_pulses()[3].state.yaw)==0xd900,
                                "seat-ordered stream across both fighters");
            }
        }
        check(dash.position==anchor&&live()==expected&&dash.visible==(age<=25),"frozen anchor, hide then release");
        if(age==9)check(dash.entry==0&&dash.scale[0]==1.225f,"last first-segment sample");
        if(age==10)check(dash.entry==1&&!dash.time&&dash.scale[0]==1.225f&&dash.alpha==1,"transition preserves prior scale");
        if(age==25)check(dash.entry==1&&dash.scale[0]==1.225f*1.25f&&!dash.alpha,"transparent final tail");
    }
    check(world.start(config,&floor),"fresh jump");
    pads[0].b=true;step();pads={};
    for(int i=0;i<150&&!world.actors()[0].grounded;++i){
        check(!live(),"no ascent, airborne or pending dust");
        step();
    }
    const auto& dust=world.ground_pulses()[0].state;
    check(live()==1&&dust.kind==2&&dust.entry==2&&!dust.time&&!dust.yaw&&dust.position==world.actors()[0].position,
          "one independent landing request");
    for(int age=1;age<=25;++age){
        step();
        check(live()==1&&dust.time==age&&dust.visible,"landing clock independent of draw");
        if(age==5)check(dust.scale[0]==1.25f&&dust.alpha==1,"dust peak");
        if(age==15)check(dust.scale[0]==1.375f&&dust.alpha==.5f,"dust fade");
    }
    check(!dust.alpha&&dust.scale[0]==1.5f,"last landing sample");
    pads[0].y=true;step();check(!live(),"restart clears pending return");
    if(p.trail){
        pads={};pads[0].l=pads[0].dpad_right=true;step();pads={};step();
        check(live()==2&&u16(world.ground_pulses()[1].state.yaw)==0xc800,"restart resets cosmetic stream");
    }
}
void air_blends(const std::shared_ptr<gf::BorgGameplayProfile>& profile,gf::ByteView model,
                gf::ByteView prefix,gf::ByteView pose,gf::ByteView motions){
    using namespace gf;
    if(!profile->air_dash_blend)return;
    const auto& spec=*profile->air_dash_blend;
    const auto stop=profile->air_dash_drive->hold_frame;
    const bool loop=!stop;
    const bool follow=bool(profile->air_dash_recovery_followup);
    const bool metered=bool(profile->air_meter),knight=metered&&stop==16;
    const auto& relaunch=profile->metered_relaunch_clips;
    const unsigned recovery_visits=metered?(knight?9:43):follow?38:loop?11:*stop==40?13:*stop==23?34:26;
    if(metered){
        check(spec.windup==(knight?2:10)&&spec.drive==(knight?2:8)&&spec.recovery==(knight?0:40)&&
              spec.fall==(knight?10:40)&&stop==(knight?16:36),"metered dash blend operands");
    }else if(follow){
        check(spec.windup==5&&!spec.drive&&!spec.recovery&&spec.fall==10&&stop==20&&
              profile->air_dash_windup->elapsed_wait==5&&profile->air_dash_recovery_followup->blend==20,
              "two-clip recovery operands");
    }else check(spec.windup==(loop?2:4)&&spec.drive==(loop?4:*stop==40?2:*stop==23?0:5)&&
                spec.recovery==(loop?4:*stop==40?10:0)&&spec.fall==10,"air blend operands");
    std::string error;
    HsdModelBones bones;
    CharacterPoseRig rig;
    CharacterMotionBank bank;
    CharacterLocalPose rest;
    check(hsd_bones_load(prefix,model,&bones,&error)&&character_pose_rig_load(pose,bones,&rig,&error)&&
          character_motion_bank_load(motions,&bank,&error),
          "independent air pose rig");
    if(!loop){
        // Test-only split for the VM's two-lane input contract. The two
        // source requests agree; the installed body stays whole-body.
        check(rig.lane_mask==1&&(rig.cuts[1]==20||(follow&&rig.cuts[1]==28)||
              (metered&&rig.cuts[1]>=20)),"whole-body timed bank");
        rig.lane_mask=3;
        if(follow||metered){
            // Both requests address the 20 primary joints. Compare all
            // extra joints in the installed whole-body rig as well.
            rig.cuts[1]=11;rig.cuts[2]=rig.cuts[3]=20;
        }else rig.cuts[1]=10;
    }
    check(character_pose_initial_local(rig,&rest,&error),"independent VM initial pose");
    // Motion-only VM controls. Use the real packed tracks and terminal
    // recovery wait. The looping drive is interrupted by the phase owner.
    CharacterProgramAsset asset;
    asset.loaded=asset.control_flow=true;asset.model_hash=character_program_model_hash(model);asset.lane_mask=rig.lane_mask;
    std::vector<CharacterMotionClipBinding> clips;
    for(u8 index:{6,7,8,14,23,25,24}){
        if(metered?index==25:index<8||(!loop&&(index==8||index==(follow?14:25))))continue;
        CharacterMotionSelection selection;
        auto& clip=clips.emplace_back();clip.index=index;
        check(character_motion_select(bank,0,index,&selection,&error)&&!selection.fallback&&
              hsd_bone_motion_load(selection.archive,bones,&clip.clip,&error),"exact air pose bank");
        auto& d=asset.descriptors.emplace_back();d.choice=index;
        d.bytes[0]=d.bytes[9]=d.bytes[10]=255;
        for(unsigned at:{4u,12u}){
            d.bytes[at+1]=index;d.bytes[at+2]=loop&&index==23?5:1;d.bytes[at+3]=loop&&index==23?5:0;
        }
    }
    const auto program=[&](u8 choice,u8 clip,u8 duration,u8 start=0,u8 flags=1,u16 wait=65535){
        asset.programs.push_back({0,choice,{1,0,clip,u8(duration!=0),duration,0,0,start,0,flags,u8(wait>>8),u8(wait)}});
    };
    if(metered){
        program(6,6,0);
        program(7,7,0);
        program(8,8,knight?0:15,0,0);
        auto& bytes=asset.programs.back().bytes;
        bytes.insert(bytes.end(),{1,0,24,u8(!knight),u8(knight?0:25),0,0,0,0,1,255,255});
        if(relaunch){
            // Test program numbers are independent of the descriptor slots.
            program(30,knight?7:14,knight?2:10);
            program(31,7,knight?4:5);
            program(32,8,knight?0:15,0,0);
            auto& fall=asset.programs.back().bytes;
            fall.insert(fall.end(),{1,0,24,u8(!knight),u8(knight?0:9),0,0,0,0,1,255,255});
        }
    }else program(8,loop?8:24,0);
    if(follow)program(14,23,5,0,1,5);
    else program(14,14,spec.windup);
    if(loop)program(23,23,4,0,1,100);
    else if(follow)program(23,23,0);
    else if(*stop==40||*stop==36)program(23,23,spec.drive);
    else program(23,23,spec.drive,0,3,*stop);
    if(follow){
        program(25,25,0,0,0);
        auto& bytes=asset.programs.back().bytes;
        bytes.insert(bytes.end(),{1,0,24,1,20,0,0,0,0,1,255,255});
    }else if(loop)program(25,25,4);
    else if(*stop==40||*stop==36)program(25,24,spec.recovery);
    else program(25,23,0,*stop+1);
    program(24,24,spec.fall);
    CharacterMotionDriver driver;
    CharacterProgramVm vm;
    std::vector<CharacterProgramOperation> ops;
    if(!driver.load_frozen_target_transitions(model,rig,asset,clips,rest,&error)||
       !vm.load_fresh_actor_control_flow(asset,&error))check(false,error.c_str());
    NativeBattleMvpBorg live;
    auto held=std::make_shared<BorgGameplayProfile>(*profile);
    held->contact_pose_hold_receive=true; // test-only overlay across the wind-up/drive boundary
    check(live.load_package(held,model,prefix,pose,motions,&error),"blended air package");
    BattleMvpActor actor;
    actor.health=profile->health;actor.grounded=false;actor.position={0,0,0};actor.facing=actor.aim_facing={0,1};
    actor.package_ground_jump=loop;
    unsigned tick=0;
    const auto phase=[&](u8 index,unsigned visits,u32 duration){
        const bool paired=index==30||index==31;
        if(!paired){
            if(duration)actor.package_air_blend=BorgGroundBlend{duration,0};
            else actor.package_air_blend.reset();
        }
        for(unsigned age=0;age<visits;++age,++tick){
            if(metered&&index==6)actor.takeoff_ticks=visits-age;
            if(actor.package_lift){
                const unsigned at=knight?35:17;
                auto& lift=*actor.package_lift;
                if((index==8||index==32)&&age==at){
                    lift.tail=true;
                    if(!knight)actor.package_air_blend=BorgGroundBlend{index==32?9u:25u,0};
                }
                if(paired){
                    if(actor.package_air_blend)++actor.package_air_blend->visits;
                    check(lift.advance_relaunch(*relaunch,actor.package_air_blend)&&actor.package_air_blend&&
                          actor.package_air_blend->visits==age&&actor.package_air_blend->duration==duration,
                          "paired relaunch selects the next request on both lanes");
                }
                lift.age=lift.tail?age-at:index==31?age+(knight?5:13):age;
            }
            if(follow&&index==25&&age==15){
                actor.package_air_dash_recovery->following=true;
                actor.package_air_blend=BorgGroundBlend{20,0};
            }
            if(actor.package_air_blend&&!paired){
                const bool second=actor.package_air_dash_recovery&&actor.package_air_dash_recovery->following;
                actor.package_air_blend->visits=actor.package_lift?actor.package_lift->age:second?age-15:age;
            }
            if(actor.dash_airborne)actor.dash_ticks=visits-age;
            if(actor.package_air_dash_recovery)actor.package_air_dash_recovery->frame=age;
            actor.contact_pose_hold_ticks=(index==14&&age+1==visits)||(index==23&&!age);
            check(age?vm.update(rig.lane_mask,1,driver,&ops,&error):vm.request(0,index,rig.lane_mask,-1,1,driver,&ops,&error),
                  "VM air pose request or advance");
            const auto& lanes=vm.state().lanes;
            if(metered&&index==6)check(lanes[1].done==(age+1==visits),"takeoff waits for the lower lane");
            if(index==30)check(lanes[1].done==(age+1==visits)&&lanes[0].done==lanes[1].done&&
                               (actor.package_lift->stages.lower_stage==2)==lanes[1].done&&
                               (actor.package_lift->stages.upper_stage==2)==lanes[0].done,
                               "both relaunch latches observe terminal opening on the same visit");
            if(metered&&(index==8||index==32))check(lanes[1].descriptor_choice==(age<(knight?35u:17u)?8:24),
                                       "ordinary fall hands off on the nonterminal wait");
            if(follow&&index==14)check(lanes[1].motion.frame==0&&lanes[1].done==(age>=6),
                                       "elapsed windup wait freezes frame zero through the longest turn");
            if(follow&&index==25)check(lanes[1].descriptor_choice==(age<15?25:24),
                                       "nonterminal wait selects the second recovery clip on age 15");
            if(follow&&index==25&&age>=15)
                check(lanes[1].motion.frame==(age<36?0:1),"second recovery holds, re-requests and advances once");
            if(index==25)check(lanes[1].done==(age+1==visits),"recovery VM finishes on terminal wait");
            CharacterLocalPose local;
            CharacterPoseFrame frame;
            CharacterWorldPose world;
            check(driver.compose_local_pose({lanes[0].motion,lanes[1].motion},&local,&error)&&
                  character_pose_initial_frame(rig,mat4_identity(),&frame,&error)&&
                  character_pose_direct_world(rig,local,frame,&world,&error),"VM world comparison");
            BattleMvpVec socket{};
            const BorgBattleSocket spec{7,{2,3,4},false};
            if(tick)check(live.package_socket(actor,tick,actor.package_move,0,spec,nullptr,&socket),
                          "pre-publication air socket");
            for(int draw=0;draw<2;++draw){
                check(live.update(actor,tick,&error)&&live.package_pose_held()==bool(actor.contact_pose_hold_ticks),
                      "air pose, presentation hold and same-tick redraw");
                for(unsigned i=0;i<world.matrices.size();++i){
                    BattleMvpVec actual{},expected{};
                    mat4_transform_point(world.matrices[i],spec.local.data(),expected.data());
                    check(live.bone_point(i,spec.local,&actual)&&(!tick||i!=7||actual==socket),
                          "socket and published live bone agree");
                    for(unsigned k=0;k<3;++k)check(std::abs(actual[k]-expected[k])<.001f,
                                                  "air blend matches packed VM at every joint");
                }
            }
        }
    };
    if(metered){
        actor.grounded=true;phase(6,knight?14:6,0);
        actor.grounded=false;actor.takeoff_ticks=0;actor.package_lift.emplace();
        phase(7,27,0);
        actor.package_lift->release();phase(8,knight?38:45,knight?0:15);
        if(relaunch){
            actor.package_air_blend.reset();
            actor.package_lift.emplace().relaunch=true;
            phase(30,knight?5:13,knight?2:10);
            phase(31,34,knight?4:5);
            actor.package_lift->release();phase(32,knight?38:30,knight?0:15);
        }
        actor.package_lift.reset();
    }else phase(8,1,0);
    actor.package_ground_jump=false;actor.dash_airborne=true;
    actor.package_air_dash_windup.emplace();actor.dash_duration=follow?10:7;phase(14,actor.dash_duration,spec.windup);
    actor.package_air_dash_windup.reset();actor.package_air_dash_speed=30;actor.dash_duration=metered?50:31;
    phase(23,actor.dash_duration,spec.drive);
    actor.package_air_dash_speed.reset();actor.dash_airborne=false;actor.dash_ticks=0;
    actor.package_air_dash_recovery.emplace();phase(25,recovery_visits,spec.recovery);
    actor.package_air_dash_recovery->following=false;
    actor.package_air_dash_recovery->falling=true;phase(24,spec.fall+3,spec.fall);
    actor.package_air_blend=BorgGroundBlend{4,13};
    check(!live.update(actor,tick,&error),"a completed drive clock cannot own the carried fall");
    live.reset_control_test_pose();
    actor.package_air_blend=BorgGroundBlend{10,1};
    check(!live.update(actor,tick,&error),"reset cannot borrow a frozen air pose from an earlier round");
    if(loop)std::puts("Ninja air: 63 two-lane VM poses, loop, terminal wait, sockets and redraws passed");
    else{
        auto invalid=std::make_shared<BorgGameplayProfile>(*profile);
        if(relaunch){
            ++invalid->metered_relaunch_clips->end;
            check(!live.load_package(invalid,model,prefix,pose,motions,&error),"incorrect relaunch opening end refused");
            *invalid=*profile;
        }
        invalid->air_dash_drive->hold_frame=600;
        check(!live.load_package(invalid,model,prefix,pose,motions,&error),"hold outside the active bank refused");
        if(follow){
            *invalid=*profile;
            ++invalid->air_dash_recovery_followup->end_frame;
            check(!live.load_package(invalid,model,prefix,pose,motions,&error),"followup needs the real air clip end");
        }
    }
}
void timed_air_poses(const std::string& root,bool follow=false,bool metered=false){
    using namespace gf;
    const std::vector<std::string> basic={"0200","0201","0203","0204","020a","020c","020d","020f",
                                         "0700","0702","0703","0704","0707","0709","070a"};
    const std::vector<std::string> continued={"0900","0902","0903","0906","0907","0908","0909","090a","090b","090c","090d"};
    const std::vector<std::string> powered={"0208","020e","0400","0401","0402","0403","0404","0405","0407","0408","0409","040a"};
    for(const auto& id:metered?powered:follow?continued:basic){
        const auto path=root+"/gg4e08-"+id+"/";
        const auto rules=read(path+"gameplay.txt");
        auto profile=std::make_shared<BorgGameplayProfile>();
        check(borg_read_gameplay_profile(std::string(rules.begin(),rules.end()),profile.get(),nullptr)&&
              profile->air_dash_blend&&profile->air_dash_turn&&profile->air_dash_recovery&&
              bool(profile->air_dash_recovery_followup)==follow&&
              bool(profile->air_meter)==metered&&profile->air_dash_drive->hold_frame==
                  (metered?(id.starts_with("02")?16:36):follow?20:id.starts_with("07")?9:id=="0204"||id=="020d"?23:40),
              "installed timed air profile");
        const auto base=path+"visual/body.";
        const auto model=read(base+"hsd"),prefix=read(base+"prefix"),pose=read(base+"pose"),motions=read(base+"motions");
        auto view=[](const auto& bytes){return ByteView{bytes.data(),bytes.size()};};
        air_blends(profile,view(model),view(prefix),view(pose),view(motions));
    }
    std::puts(metered?"12 metered banks: VM takeoff, lift, fall, extended drive and recovery passed":
              follow?"11 recovery followup banks: elapsed waits and both VM requests passed":
                     "15 timed air banks: VM drive waits, recovery starts, sockets and redraws passed");
}
void ninja_walk_poses(const std::string& root){
    using namespace gf;
    for(const std::string id:{"0000","000a"}){
        const auto path=root+"/gg4e08-"+id+"/";
        auto rules=read(path+"gameplay.txt");
        auto profile=std::make_shared<BorgGameplayProfile>();
        std::string error;
        check(borg_read_gameplay_profile(std::string(rules.begin(),rules.end()),profile.get(),&error)&&
              profile->moves[0].walk_aim&&profile->ground_walk&&profile->walk_stop&&
              (profile->part_slots.size()==3||profile->part_slots.size()==4),
              "converted Ninja throw profile");
        if(profile->ground_pulse)ninja_pulses(profile,std::string(rules.begin(),rules.end()));
        const auto& move=profile->moves[0];
        check(!borg_part_active_swap(0,&move,8)&&borg_part_active_swap(0,&move,9)&&
              borg_part_active_swap(0,&move,9)->record==3&&!borg_part_active_swap(1,&move,9),"old-frame hand cue");
        const auto& dagger=profile->part_slots[2];
        const auto* sheath=borg_part_active_swap(2,&move,9);
        check(!borg_part_active_swap(2,&move,8)&&dagger.bone==7&&dagger.record==11&&dagger.pose&&
              dagger.pose->offset==std::array<f32,3>{-8,-3.2f,6.2f}&&dagger.basis==BorgPartBasis::BoneZyx&&
              sheath&&sheath->record==11&&sheath->bone==13&&sheath->pose&&
              sheath->pose->offset==std::array<f32,3>{-31.52f,-1.73f,-13.2f}&&
              sheath->pose->degrees==std::array<f32,3>{-90,0,90}&&!borg_part_active_swap(2,nullptr,9),
              "same dagger follows hand, mode-one mount, and immediate return on interruption");
        auto base=path+"visual/body.";
        auto model=read(base+"hsd"),prefix=read(base+"prefix"),pose=read(base+"pose"),motions=read(base+"motions");
        NativeBattleMvpBorg throwing,walking;
        auto view=[](const auto& bytes){return ByteView{bytes.data(),bytes.size()};};
        air_blends(profile,view(model),view(prefix),view(pose),view(motions));
        auto load=[&](auto& body,const auto& p){
            return body.load_package(p,view(model),view(prefix),view(pose),view(motions),&error);
        };
        auto bad=std::make_shared<BorgGameplayProfile>(*profile);
        if(profile->neutral_chain){
            const std::string text(rules.begin(),rules.end());
            const std::string tag="neutral-chain-preview=";
            const auto at=text.find(tag)+tag.size();
            const auto hex=text.substr(at,text.find('\n',at)-at);
            BorgNeutralChain candidate;
            check(borg_neutral_chain_read(hex,&candidate)&&candidate.valid(),"portable two-step chain");
            for(unsigned cut=0;cut<hex.size();++cut)
                check(!borg_neutral_chain_read(hex.substr(0,cut),&candidate),"truncated neutral chain");
            for(const auto& row:{hex+"00",hex+"g0",hex+"0",hex.substr(2),std::string(1026,'a')})
                check(!borg_neutral_chain_read(row,&candidate),"malformed neutral chain");
            for(const auto& [offset,bytes]:std::array<std::pair<unsigned,std::string>,7>{{
                {4,"02"},{12,"0000"},{72+20,"00"},{72+24,"0019"},{72+26,"04"},
                {72+36+42,"0000"},{72+80,"0a"}}}){
                auto broken=hex;broken.replace(offset*2,bytes.size(),bytes);
                check(!borg_neutral_chain_read(broken,&candidate),"version, timing, allocation, event, slash and opcode gates");
            }
            BorgGameplayProfile duplicate;
            check(!borg_read_gameplay_profile(text+tag+hex+"\n",&duplicate,&error),"duplicate preview refuses");
            if(!profile->neutral_response.empty()){
                const auto path=profile->neutral_response;
                check(!borg_read_gameplay_profile(text+"neutral-response="+path+"\n",&duplicate,&error),
                      "duplicate response bank refuses");
                auto invalid=text;
                invalid.replace(text.find(path),path.size(),"../bad.gfnr");
                check(!borg_read_gameplay_profile(invalid,&duplicate,&error),"response asset cannot escape package");
            }
            if(profile->neutral_motion_sounds){
                const auto& s=*profile->neutral_motion_sounds;
                check(s.samples.size()==(s.landing?5u:4u)&&s.scripts==std::array<u8,2>{22,23}&&s.end_frame==45&&
                      s.bank.find(23)&&s.bank.find(23)->rows.size()==2,"Ninja sound scripts including unreachable last row");
                if(s.landing){
                    check(*s.landing==16&&s.samples[s.index(16)].path=="audio/landing-impact.pcm",
                          "separate reaction landing sound");
                    check(!borg_read_gameplay_profile(text+"neutral-landing-sound=17|audio/other.pcm\n",&duplicate,&error),
                          "one reaction landing sound");
                }
                for(const auto& [source,change]:std::array<std::pair<std::string,std::string>,5>{{
                    {"|22|23|45|47465345","|22|23|45|47465344"},
                    {"|22|23|45|47465345","|22|21|45|47465345"},
                    {"|22|23|45|47465345","|22|23|39|47465345"},
                    {"neutral-motion-sample=10|","neutral-motion-sample=9|"},
                    {"neutral-motion-sample=15|audio/","neutral-motion-sample=15|../"}}}){
                    auto edited=text;edited.replace(text.find(source),source.size(),change);
                    check(!borg_read_gameplay_profile(edited,&duplicate,&error),"invalid motion scripts, clock or sample binding");
                }
            }
            if(profile->neutral_sound){
                const auto& cue=*profile->neutral_sound;
                check(!cue.lane&&cue.paths[0]=="audio/contact-48.pcm"&&cue.paths[1]=="audio/contact-49.pcm",
                      "neutral contact pair");
                for(const auto& [source,change]:std::array<std::pair<std::string,std::string>,4>{{
                    {"neutral-sound=0|","neutral-sound=1|"},
                    {"neutral-sound=0|audio/","neutral-sound=0|../"},
                    {"contact-sound-band=0","contact-sound-band=1"},
                    {"neutral-sound=0|","neutral-sound=0|a.pcm|b.pcm\nneutral-sound=0|"}}}){
                    auto edited=text;edited.replace(text.find(source),source.size(),change);
                    check(!borg_read_gameplay_profile(edited,&duplicate,&error),"invalid neutral sound binding");
                }
            }
            if(profile->neutral_impact){
                const auto& art=*profile->neutral_impact;
                check(art.valid()&&art.records==std::array<u16,2>{2,3}&&art.delay==5&&art.lifetime==16&&
                      art.layers[2].scale.size()==4&&art.layers[2].alpha.size()==5,"two waves and independent keys");
                for(const auto& [source,change]:std::array<std::pair<std::string,std::string>,6>{{
                    {"neutral-sparks=2|3|5|16","neutral-sparks=2|3|16|16"},
                    {"neutral-wave=0|1.5","neutral-wave=0|3.5"},
                    {"neutral-wave=1","neutral-wave=0"},
                    {"2|146|13|scale|3|1","2|146|13|scale|2|1"},
                    {"1|145|10|alpha|10|1","1|145|10|alpha|10|2"},
                    {"0|144|7|alpha|0|1","0|145|7|alpha|0|1"}}}){
                    auto edited=text;edited.replace(text.find(source),source.size(),change);
                    check(!borg_read_gameplay_profile(edited,&duplicate,&error),"invalid impact clock, wave or layer");
                }
            }
            auto copy=std::make_shared<BorgNeutralChain>(candidate);
            ++copy->motion.model_hash;copy->movement.model_hash=copy->motion.model_hash;bad->neutral_chain=copy;
            if(profile->neutral_contacts){
                check(!borg_gameplay_profile_valid(*bad),"contacts and motion must match");
                bad->neutral_motion_sounds.reset();bad->neutral_sound.reset();bad->neutral_impact.reset();
                bad->neutral_response.clear();bad->neutral_contacts.reset();
                const std::string key="neutral-contacts-preview=";
                const auto offset=text.find(key)+key.size();
                const auto payload=text.substr(offset,text.find('\n',offset)-offset);
                BorgNeutralContacts contacts;
                check(borg_neutral_contacts_read(payload,&contacts)&&contacts.valid(candidate,20)&&
                      !contacts.valid(candidate,10),"bounded contact bank and exact receiver joints");
                for(const auto& broken:{payload.substr(0,payload.size()-6),payload+"000001",payload+"ffff01",
                     payload+"0000",payload.substr(2),std::string(8194,'a')})
                    check(!borg_neutral_contacts_read(broken,&contacts),"bank hash, sparse order and byte budget");
                auto changed=contacts;
                changed.rows[4].flags10=0;
                check(!changed.valid(candidate),"slash cannot select nearest-only route");
                changed=contacts;changed.rows[2].repeat16=1;
                check(!changed.valid(candidate),"no repeating hand");
                check(!borg_read_gameplay_profile(text+key+payload+"\n",&duplicate,&error),"duplicate contact bank");
            }
            check(borg_gameplay_profile_valid(*bad)&&!load(throwing,bad),"chain must match model");
            bad->neutral_chain=profile->neutral_chain;
            bad->neutral_response=profile->neutral_response;
            bad->neutral_impact=profile->neutral_impact;
            bad->neutral_sound=profile->neutral_sound;
            bad->neutral_motion_sounds=profile->neutral_motion_sounds;
            bad->neutral_contacts=profile->neutral_contacts;
        }
        bad->moves[0].walk_aim->clips[1]={0,1};
        check(!load(throwing,bad),"direction clips need matching clocks");
        check(load(throwing,profile)&&load(walking,profile),"both throw banks load");
        model.clear();prefix.clear();pose.clear();motions.clear();
        BattleMvpActor actor;
        actor.facing=actor.aim_facing={0,1};
        bool upper_changed=false,stationary_lower=false;
        std::optional<BorgGroundBlend> returning;
        s16 heading=0;
        BattleMvpVec planted{};
        for(unsigned tick=0;tick<180;++tick){
            if(tick==1||tick==28||tick==111||tick==155){
                const s16 body=heading;
                if(tick==111)heading=16384;
                if(tick==155)heading=-16384;
                actor.walk_idle.reset();
                check(actor.walk.emplace().request(*profile->ground_walk,body,heading),"walk or restart");
            }else if(tick==25||tick==82||tick==136){
                actor.walk.reset();actor.walk_idle=BorgGroundBlend{10,0};
            }else if(actor.walk){
                check(actor.walk->advance(*profile->ground_walk,heading),"walking during throw");
                source_heading_xz(actor.walk->turn.body72,&actor.facing.x,&actor.facing.z);
                actor.aim_facing=actor.facing;
                actor.position[heading?0:2]+=(heading<0?-1:1)*actor.walk->speed;
            }else if(actor.walk_idle)++actor.walk_idle->visits;
            auto action=actor;
            const unsigned start=tick>=132?132:tick>=107?107:tick>=92?92:tick>=48?48:20;
            const bool moving=start!=92&&start!=107;
            if(tick>=start&&tick<start+10){
                action.package_move=0;action.package_frame=u16(tick-start);action.package_action_born=start;
                if(moving)action.walk_aim=s16((start==20?-1:1)*std::min(16384,2048*int(tick-start)));
            }else if(moving&&tick>=start+10){
                const BorgGroundBlend& lower=actor.walk?static_cast<const BorgGroundBlend&>(*actor.walk):*actor.walk_idle;
                if(tick==start+10)returning=BorgGroundBlend{16,0};
                if(returning){
                    borg_ground_return_extend(*returning,lower);
                    if(tick!=start+10&&++returning->visits>=returning->duration)returning.reset();
                    action.walk_return=returning;
                }
            }
            const auto& spec=*profile->projectiles[0].socket;
            BattleMvpVec point{},socket{};
            if(move.throw_aim&&tick==start+8){
                BattleThrowSocket held;
                check(throwing.throw_socket(action,tick+1,0,spec,&held)==false,"reject unpublished throw pose");
            }
            if(tick)check(throwing.package_socket(action,tick,action.package_move,action.package_frame,spec,nullptr,&socket),
                          "pending throw socket");
            check(throwing.update(action,tick,&error)&&walking.update(actor,tick,&error),"paired real pose");
            if(move.throw_aim&&tick==start+8){
                BattleThrowSocket held;
                check(throwing.throw_socket(action,tick+1,0,spec,&held)&&held.point==socket&&
                      held.forward==BattleMvpVec{action.facing.x,0,action.facing.z},"resident hand and forward on cue");
                BattleMvpVec x{},origin{};
                check(throwing.bone_point(spec.bone,{1,0,0},&x)&&throwing.bone_point(spec.bone,{},&origin),"hand basis");
                for(unsigned k=0;k<3;++k)check(std::abs(x[k]-origin[k]-held.hand_x[k])<.001f,"resident X axis");
                auto wrong=action;wrong.package_action_born++;
                check(!throwing.throw_socket(wrong,tick+1,0,spec,&held)&&!throwing.throw_socket(action,tick+2,0,spec,&held),
                      "refuse another request or skipped simulation tick");
            }
            if(tick)check(throwing.bone_point(spec.bone,spec.local,&point)&&point==socket&&
                          throwing.update(action,tick,&error)&&throwing.bone_point(spec.bone,spec.local,&point)&&point==socket,
                          "preview, published socket and same-tick redraw agree");
            for(unsigned joint=0;joint<20;++joint){
                BattleMvpVec a{},b{};
                for(const BattleMvpVec offset:{BattleMvpVec{},BattleMvpVec{1,0,0},BattleMvpVec{0,0,1}}){
                    check(throwing.bone_point(joint,offset,&a)&&walking.bone_point(joint,offset,&b),"paired joint");
                    if(joint<2||joint>=13){
                        if(tick<92||tick>=126)check(a==b,"moving throw must retain every lower transform");
                        else if(tick<102)stationary_lower|=a!=b;
                    }else if((tick>=74&&tick<92)||(tick>=126&&tick<132)||tick>=174)
                        check(a==b,"return converges to live walk");
                    else if(action.walk_aim)upper_changed|=a!=b;
                }
            }
            if(tick==54||tick==58||tick==66||tick==70){
                BattleMvpVec foot{};
                check(throwing.bone_point(tick<60?19:16,{},&foot),"planted foot");
                if(tick==54||tick==66)planted=foot;
                else check(std::abs(foot[2]-planted[2])<1,"planted foot travels under one unit during 48 units of walking");
            }
            if(std::getenv("GF_TRACE_FEET")){
                BattleMvpVec left{},right{};
                check(throwing.bone_point(16,{},&left)&&throwing.bone_point(19,{},&right),"foot trace");
                std::printf("%s %u root xz %.3f %.3f feet xyz %.3f %.3f %.3f %.3f %.3f %.3f\n",id.c_str(),tick,
                            actor.position[0],actor.position[2],left[0],left[1],left[2],right[0],right[1],right[2]);
            }
        }
        check(upper_changed&&stationary_lower,"moving upper and stationary lower actually animate");
        throwing.reset_control_test_pose();
        BattleMvpVec stale{};
        check(!throwing.bone_point(7,{},&stale)&&throwing.update(BattleMvpActor{},0,&error),"restart clears frozen poses");
        if(profile->part_slots.size()==4){
            const auto& held=profile->part_slots.back();
            check(held.id=="held-bomb"&&held.bone==11&&!held.record&&held.pose&&
                  held.pose->offset==BattleMvpVec{20,-20,0}&&profile->moves.size()==2,"held bomb mount");
            headless::Render backend;RenderEngine render{backend};
            check(render.initialize({},nullptr,&error),"headless held bomb backend");
            throwing.upload(render,1000);walking.upload(render,2000);
            Camera camera;camera.eye[2]=-500;camera.eye[1]=130;camera.target[1]=80;camera.far_plane=3000;
            walking.reset_control_test_pose();
            check(walking.update(BattleMvpActor{},0,&error),"empty stock control");
            BattleMvpActor full;full.package_move=1;full.package_stocked=2;
            for(u16 frame=0;frame<24;++frame){
                full.package_frame=frame;
                auto empty=full;empty.package_stocked=1;
                const bool visible=frame>=10&&frame<=21;
                check(throwing.update(full,frame+1,&error)&&walking.update(empty,frame+1,&error),"paired bomb poses");
                for(int view=0;view<2;++view){
                    render.begin_frame({});
                    unsigned with=0,without=0;
                    check(throwing.draw(render,camera,&with)>0&&walking.draw(render,camera,&without)>0&&
                          without>0&&(visible?with>without:with==without)&&render.end_frame(),"stock-gated bomb draw");
                }
                BattleMvpVec a{},b{};
                check(throwing.bone_point(11,{55,0,0},&a)&&walking.bone_point(11,{55,0,0},&b)&&a==b,
                      "held display leaves launch socket unchanged");
            }
            throwing.reset_control_test_pose();
            for(u16 tick=0;tick<=12;++tick){
                auto actor=full;
                actor.package_frame=tick;
                if(tick==12)actor.package_move=BorgBattleActionState::none;
                check(throwing.update(actor,tick,&error),"interrupt held pose");
                render.begin_frame({});
                unsigned parts=0;
                check(throwing.draw(render,camera,&parts)>0&&parts==(tick>=10&&tick<12?8u:6u)&&render.end_frame(),
                      "interruption immediately hides held bomb");
            }
        }
    }
    std::puts("Both Ninja banks: directional throws, feet, return, hand cue, release sockets and restart passed");
}
void timed_walk_poses(const std::string& root){
    using namespace gf;
    for(const std::string id:{"0b00","0b01","0b02","0b03","0b04","0b05","0b06","0b07",
                              "0a00","0a01","0a03","0a04","0a05","0a06","0a08","0a09","0a0a"}){
        const std::string package=root+"/gg4e08-"+id+"/";
        const bool tail=id[1]=='b';
        const unsigned joints=id=="0a01"?23:(id=="0a04"||id=="0a08"||id=="0a09")?29:28;
        auto rules=read(package+"gameplay.txt");
        auto profile=std::make_shared<BorgGameplayProfile>();
        std::string error;
        check(borg_read_gameplay_profile(std::string(rules.begin(),rules.end()),profile.get(),&error)&&
              profile->ground_walk&&profile->walk_cycle&&profile->walk_stop&&profile->walk_brake&&
              profile->walk_brake->separate.has_value()!=tail&&profile->locomotion[0]==BorgBattleClip{0,0}&&
              !profile->pose_ground_offset&&profile->idle_wrap_end_exclusive&&
              (!tail||(profile->walk_cycle->reselect_after==99&&profile->walk_cycle->end==140)),"extracted walk");
        const auto& brake=*profile->walk_brake;
        const auto& cycle=*profile->walk_cycle;
        const auto& idle=*profile->walk_stop;
        const auto base=package+"visual/body.";
        auto model=read(base+"hsd"),prefix=read(base+"prefix"),pose=read(base+"pose"),motions=read(base+"motions");
        auto view=[](const auto& bytes){return ByteView{bytes.data(),bytes.size()};};
        NativeBattleMvpBorg live,direct;
        auto reference=std::make_shared<BorgGameplayProfile>(*profile);
        reference->walk_cycle.reset();
        reference->ground_walk.reset();
        reference->walk_stick_radius=0;
        reference->walk_stop.reset();
        reference->walk_brake.reset();
        if(!tail){
            auto invalid=std::make_shared<BorgGameplayProfile>(*profile);
            ++invalid->walk_brake->separate->end;
            check(!live.load_package(invalid,view(model),view(prefix),view(pose),view(motions),&error),
                  "wrong separate brake end refused");
            reference->locomotion[2]=brake.separate->clip;
        }
        check(live.load_package(profile,view(model),view(prefix),view(pose),view(motions),&error)&&
              direct.load_package(reference,view(model),view(prefix),view(pose),view(motions),&error),"timed walk bank");
        BattleMvpActor actor,control;
        check(live.update(actor,0,&error)&&actor.walk.emplace().request(*profile->ground_walk,0,0),"timed walk inlet");
        control.movement_speed=profile->ground_walk->travel;
        const unsigned length=tail?205:35;
        for(unsigned n=0;n<length;++n){
            if(n)check(actor.walk->advance(*profile->ground_walk,0),"timed walk advance");
            check(live.update(actor,n+1,&error),"timed walk sample");
            const unsigned frame=(n-unsigned(n>=11))%100;
            if(!frame)direct.reset_control_test_pose();
            check(direct.update(control,frame,&error),"timed walk reference");
            if(n>=11)for(unsigned joint=0;joint<joints;++joint){
                BattleMvpVec actual{},expected{};
                check(live.bone_point(joint,{2,3,4},&actual)&&direct.bone_point(joint,{2,3,4},&expected)&&
                      actual==expected,"timed walk must bypass samples 100-140 and reselect without blending");
            }
        }
        actor.walk.reset();
        auto& state=actor.walk_brake.emplace();
        state.speed=12;state.duration=10;
        unsigned tick=length+1;
        const auto publish=[&]{
            const BorgBattleSocket spec{7,{2,3,4},false};
            BattleMvpVec socket{},bone{};
            check(live.package_socket(actor,tick,actor.package_move,0,spec,nullptr,&socket)&&
                  live.update(actor,tick,&error)&&live.bone_point(7,spec.local,&bone)&&bone==socket,
                  "brake and idle sockets follow the displayed transition");
            ++tick;
        };
        const auto compare=[&](unsigned frame,bool blending){
            publish();
            check(direct.update(control,frame,&error),"brake reference sample");
            bool differs=false;
            for(unsigned joint=0;joint<joints;++joint){
                BattleMvpVec actual{},expected{};
                check(live.bone_point(joint,{2,3,4},&actual)&&direct.bone_point(joint,{2,3,4},&expected),"brake joints");
                differs|=actual!=expected;
            }
            if(!blending)check(!differs,"post-blend pose agrees at every joint");
            return differs;
        };
        control.grounded=tail;
        direct.reset_control_test_pose();
        check(direct.update(control,0,&error),"seed brake reference clock");
        const unsigned end=tail?140:brake.separate->end;
        const unsigned finish=tail?42:end+63;
        bool blended=false;
        for(unsigned n=0;n<=finish;++n){
            if(n)state.advance(brake,cycle,idle);
            check(state.done==(n==finish),"stop completion");
            if(!tail&&n>=end+2){
                control.grounded=true;control.movement_speed=0;
                const unsigned elapsed=std::min(60u,n-end-2);
                if(!elapsed)direct.reset_control_test_pose();
                compare(elapsed-unsigned(elapsed>=10),elapsed<10);
            }else blended|=compare(std::min(end,(tail?100:0)+n-unsigned(n>=10)),n<10);
        }
        check(blended,"brake blends from walking");
        actor.walk_brake.reset();
        control.grounded=true;control.movement_speed=0;
        blended=false;
        for(unsigned n=0;n<idle.end+12u;++n){
            actor.walk_idle=BorgGroundBlend{10,n};
            const unsigned frame=(n-unsigned(n>=10))%idle.end;
            if(!frame)direct.reset_control_test_pose();
            blended|=compare(frame,n<10);
        }
        check(blended,"new idle blends from the terminal pose");
        actor.walk_idle.reset();
        check(actor.walk.emplace().request(*profile->ground_walk,0,0),"short walk");
        publish();
        actor.walk.reset();
        actor.walk_brake.emplace().duration=10;
        publish();
        actor.walk_brake.reset();
        check(actor.walk.emplace().request(*profile->ground_walk,0,0),"interrupt brake");
        publish();
    }
    std::puts("17 walk, brake and idle banks: all joints, socket transitions and interruptions passed");
}
void jump_poses(gf::ByteView model,gf::ByteView prefix,gf::ByteView pose,gf::ByteView motions){
    using namespace gf;
    auto profile=std::make_shared<BorgGameplayProfile>();
    std::string error;
    const std::string rows="GFBORG-GAMEPLAY 1\nvariant=normal\nmovement=grounded-v1|5|13|15\n"
        "health=180\nrig-prefix=body.prefix\npose-profile=body.pose\n"
        "idle=0:0\nwalk=0:1\nair=0:24\ndash=0:2\n"
        "ground-jump=26.1|11|0.1|1|5\nground-jump-clips=0:7|0:8\nlanding-clip=0:9\n"
        "air-dash=0:23|0\nair-dash-drive=31|30|0.18|0.2|5\n"
        "air-dash-recovery=0:25|5|0.99|1|5\nair-dash-floor-offset=55\n"
        "move=slash|b|10|grounded|12|0:0\nmelee=slash|6|8|88|38|52|44|12\n";
    if(!borg_read_gameplay_profile(rows,profile.get(),&error))check(false,error.c_str());
    NativeBattleMvpBorg live;
    if(!live.load_package(profile,model,prefix,pose,motions,&error))check(false,error.c_str());
    BattleMvpActor actor;actor.grounded=false;actor.position={20,150,75};actor.facing={1,0};
    unsigned tick=1;
    const auto compare=[&](u8 clip,unsigned visits){
        // Play the selected clip on an independent ordinary air clock.
        auto direct=std::make_shared<BorgGameplayProfile>(*profile);
        direct->locomotion[2]={0,clip};
        NativeBattleMvpBorg reference;
        if(!reference.load_package(direct,model,prefix,pose,motions,&error))check(false,error.c_str());
        BattleMvpActor control;control.grounded=false;control.position=actor.position;control.facing=actor.facing;
        for(unsigned frame=0;frame<visits;++frame,++tick){
            if(actor.package_air_dash_recovery)actor.package_air_dash_recovery->frame=frame;
            check(live.update(actor,tick,&error)&&reference.update(control,frame,&error),"jump pose publication");
            for(unsigned bone=0;bone<20;++bone){
                BattleMvpVec actual{},expected{};
                check(live.bone_point(bone,{2,3,4},&actual)&&reference.bone_point(bone,{2,3,4},&expected)&&
                      actual==expected,"jump role and independent clip transform agree");
            }
        }
    };
    actor.package_ground_jump=true;actor.takeoff_ticks=11;compare(7,11);
    actor.takeoff_ticks=0;compare(8,12);
    actor.package_ground_jump=false;actor.package_floor_offset=55;
    actor.package_air_dash_recovery=BattleMvpAirDashRecovery{24.6f,0};
    compare(25,7); // frame 5 and the final wait use the same end sample
    actor.package_floor_offset=0;actor.package_air_dash_recovery->falling=true;compare(24,7);
    actor.clear_package_air_dash();actor.grounded=true;actor.landing_ticks=6;compare(9,6);
    auto walking=std::make_shared<BorgGameplayProfile>(*profile);
    walking->ground_walk=BorgBattleGroundWalk{{10,9.5f,9,8.5f,8},12,.04f,11,19,true};
    walking->walk_cycle=BorgBattleWalkCycle{0,26};
    check(!live.load_package(walking,model,prefix,pose,motions,&error),"walk cycle refuses a mismatched clip end");
    walking->walk_cycle->end=25;
    walking->walk_stop=BorgBattleWalkStop{10,119};
    check(!live.load_package(walking,model,prefix,pose,motions,&error),"stop refuses a mismatched idle end");
    walking->walk_stop->end=120;
    check(live.load_package(walking,model,prefix,pose,motions,&error),"bind walk cycle to exact bank");
    actor={};
    check(live.update(actor,0,&error),"walk inlet pose");
    check(actor.walk.emplace().request(*walking->ground_walk,0,0),"walk transition");
    NativeBattleMvpBorg direct;
    check(direct.load_package(profile,model,prefix,pose,motions,&error),"reference clip");
    BattleMvpActor control;control.movement_speed=12;
    for(unsigned n=0;n<80;++n){
        if(n)check(actor.walk->advance(*walking->ground_walk,0),"walk visit");
        const auto frame=(n-unsigned(n>=11))%25;
        const BorgBattleSocket spec{7,{2,3,4},false};
        BattleMvpVec socket{},axis{},bone{},origin{},z{};
        check(live.package_socket(actor,n+1,actor.package_move,0,spec,nullptr,&socket,&axis)&&
              live.update(actor,n+1,&error)&&live.bone_point(7,spec.local,&bone)&&bone==socket,
              "socket and display use the same transition and loop");
        check(live.bone_point(0,{},&origin)&&live.bone_point(0,{0,0,1},&z),"sample root direction");
        for(unsigned k=0;k<3;++k)check(std::abs(axis[k]-(z[k]-origin[k]))<.0001f,"root axis excludes translation");
        check(!live.package_socket(actor,n+1,actor.package_move,0,spec,nullptr,&socket,&axis),
              "published visit cannot be reused as a pending release");
        if(!frame)direct.reset_control_test_pose();
        check(direct.update(control,frame,&error),"direct walk clip sample");
        if(n>=11)for(unsigned joint=0;joint<20;++joint){
            BattleMvpVec actual{},expected{};
            check(live.bone_point(joint,{2,3,4},&actual)&&direct.bone_point(joint,{2,3,4},&expected)&&
                  actual==expected,"post-blend walk matches each clip joint across wrap");
        }
    }
    actor.walk.reset();
    control.movement_speed=0;
    bool blended=false;
    for(unsigned n=0;n<130;++n){
        actor.walk_idle=BorgGroundBlend{10,n};
        const unsigned frame=(n-unsigned(n>=10))%120;
        const BorgBattleSocket spec{7,{2,3,4},false};
        BattleMvpVec socket{},bone{};
        check(live.package_socket(actor,n+81,actor.package_move,0,spec,nullptr,&socket)&&
              live.update(actor,n+81,&error)&&live.bone_point(7,spec.local,&bone)&&bone==socket,
              "stop socket follows the frozen walk pose and idle clock");
        if(!frame)direct.reset_control_test_pose();
        check(direct.update(control,frame,&error),"direct idle sample");
        for(unsigned joint=0;joint<20;++joint){
            BattleMvpVec actual{},expected{};
            check(live.bone_point(joint,{2,3,4},&actual)&&direct.bone_point(joint,{2,3,4},&expected),"stop joints");
            if(n<10)blended|=actual!=expected;
            else check(actual==expected,"idle continues from the stop across end-exclusive wrap");
        }
    }
    check(blended,"stop does not snap straight to idle");
}
void pose_followup(gf::ByteView model,gf::ByteView prefix,gf::ByteView pose,gf::ByteView motions){
    using namespace gf;
    const std::string common="GFBORG-GAMEPLAY 1\nvariant=normal\nmovement=grounded-v1|8|13|15\n"
        "health=180\nrig-prefix=body.prefix\npose-profile=body.pose\n"
        "idle=0:0\nwalk=0:1\nair=0:7\ndash=0:2\nmelee=slash|6|8|88|38|52|44|12\n"
        "contact-pose-hold-receive=normal\n";
    auto profile=[&](const std::string& rows){
        auto p=std::make_shared<BorgGameplayProfile>();std::string error;
        if(!borg_read_gameplay_profile(common+rows,p.get(),&error))check(false,error.c_str());
        return p;
    };
    const std::string lead_rules="move=slash|b|10|grounded|12|0:0\n";
    auto switched=profile(lead_rules+"pose-followup=slash|4|0:1|2\n");
    auto lead=profile(lead_rules);
    auto strike=profile("move=slash|b|10|grounded|12|0:1\npose-start=slash|2\n");
    NativeBattleMvpBorg body,before,after;
    auto load=[&](NativeBattleMvpBorg& into,const auto& rules){
        std::string error;
        if(!into.load_package(rules,model,prefix,pose,motions,&error))check(false,error.c_str());
    };
    load(body,switched);load(before,lead);load(after,strike);
    auto sample=[](NativeBattleMvpBorg& into,u16 frame,u32 tick){
        BattleMvpActor actor;actor.package_move=0;actor.package_frame=frame;
        check(into.update(actor,tick,nullptr),"follow-up fixture samples a live package pose");
        std::array<BattleMvpVec,20> points{};
        for(unsigned bone=0;bone<points.size();++bone)
            check(into.bone_point(bone,{2,3,4},&points[bone]),"follow-up fixture samples each transformed bone");
        return points;
    };
    check(sample(body,3,3)==sample(before,3,3),"the switch does not affect the lead-in");
    sample(after,0,3); // Match the locomotion clock; only the action clock is reset.
    const auto switched_pose=sample(body,4,4);
    check(switched_pose==sample(after,0,4),"switch tick samples the declared starting frame of the exact second clip");
    check(switched_pose!=sample(before,4,4),"switch tick does not keep the lead-in pose");
    check(sample(body,7,7)==sample(after,3,7),"the second clip clock is relative to the switch tick");
    check(sample(body,0,0)==sample(before,0,0),"restart does not keep the second clip's clock");
    NativeBattleMvpBorg live;
    load(live,switched);
    body.reset_control_test_pose();
    sample(body,3,3);sample(live,3,3);
    BattleMvpVec low{},high{},held_low{},held_high{},live_low{},live_high{};
    check(body.bounds(&low,&high),"bound moving skeleton before pause");
    BattleMvpActor held;held.package_move=0;held.package_frame=4;held.contact_pose_hold_ticks=2;
    check(body.update(held,4,nullptr)&&body.package_pose_held()&&body.bounds(&held_low,&held_high)&&
          held_low==low&&held_high==high,"held visual bounds use the earlier local sample across a clip switch");
    sample(live,4,4);
    check(live.bounds(&live_low,&live_high)&&(live_low!=low||live_high!=high),"the live clip would change the visible geometry");
    for(unsigned bone=0;bone<20;++bone){
        BattleMvpVec held_bone{},live_bone{};
        check(body.bone_point(bone,{2,3,4},&held_bone)&&live.bone_point(bone,{2,3,4},&live_bone)&&held_bone==live_bone,
              "held visual does not leak into the authoritative bone sample");
    }
    held.package_frame=5;held.contact_pose_hold_ticks=1;held.position={15,0,0};
    check(body.update(held,5,nullptr)&&body.package_pose_held()&&body.bounds(&held_low,&held_high)&&
          std::abs(held_low[0]-low[0]-15)<.001f&&std::abs(held_high[0]-high[0]-15)<.001f,
          "held animation sample follows the new body root");
    held.contact_pose_hold_ticks=0;
    check(body.update(held,6,nullptr)&&!body.package_pose_held(),"live pose resumes without resetting the move clock");
    body.reset_control_test_pose();held.contact_pose_hold_ticks=2;
    check(body.update(held,0,nullptr)&&!body.package_pose_held(),"no snapshot crosses a round reset");
    for(bool missing:{true,false}){
        load(body,switched);
        sample(body,4,4);
        auto bad=std::make_shared<BorgGameplayProfile>(*switched);
        auto& follow=*bad->moves.front().pose_followup;
        if(missing)follow.clip={15,127};else follow.start=600;
        std::string error;BattleMvpVec point{};
        check(!body.load_package(bad,model,prefix,pose,motions,&error)&&
              error.find("follow-up")!=error.npos&&!body.bone_point(0,{},&point),
              "missing or too short follow-up refuses without publishing the old actor pose");
    }
}
}
int main(){
    using namespace gf;NativeBattleMvpBorg borg;BattleMvpVec point{},low{},high{};std::string error;BattleMvpActor actor;actor.model=0x615;
    if(const auto* root=std::getenv("GF_WALK_ROSTER"))timed_walk_poses(root);
    if(const auto* root=std::getenv("GF_NINJA_ROSTER"))ninja_walk_poses(root);
    if(const auto* root=std::getenv("GF_TIMED_AIR_ROSTER"))timed_air_poses(root);
    if(const auto* root=std::getenv("GF_AIR_FOLLOWUP_ROSTER"))timed_air_poses(root,true);
    if(const auto* root=std::getenv("GF_METERED_AIR_ROSTER"))timed_air_poses(root,false,true);
    check(!borg.update(actor,0,&error)&&!borg.bone_point(0,{},&point)&&!borg.bounds(&low,&high),"no prepared/missing model can supply a live pose");
    check(!borg.load(0,{}, {}, {}, {},&error),"unsupported model identity refuses");
    check(!borg.load(0x615,{}, {}, {}, {},&error),"missing normal model data refuses");
    unsigned source_models=0;
    for(const auto& pair:{std::pair{"g-red",u16(0x615)},std::pair{"sasuke",u16(10)}}){
        const std::string base=std::string("local/content/native-battle-mvp-v1/")+pair.first;
        auto model=read(base+".hsd");if(model.empty())continue;
        auto prefix=read(base+".prefix"),pose=read(base+".pose"),motions=read(base+".motions");
        auto view=[](const auto& bytes){return ByteView{bytes.data(),bytes.size()};};
        if(pair.second==10){
            pose_followup(view(model),view(prefix),view(pose),view(motions));
            jump_poses(view(model),view(prefix),view(pose),view(motions));
        }
        check(borg.load(pair.second,view(model),view(prefix),view(pose),view(motions),&error),"real normal model and nonnull locomotion clips load");
        NativeBattleMvpBorg reference;
        if(pair.second==0x615)check(reference.load(pair.second,view(model),view(prefix),view(pose),view(motions),&error),"reference normal G-Red pose loads");
        check(!borg.bone_point(7,{},&point),"loaded art alone is not an evaluated gameplay pose");
        model.clear();prefix.clear();pose.clear();motions.clear();
        actor={};actor.model=pair.second;
        check(borg.update(actor,0,&error)&&borg.bounds(&low,&high),"owned source bytes survive caller buffer release");
        BattleMvpVec foot;check(borg.bone_point(16,{},&foot),"evaluated native actor has a real skeleton");
        std::array<BattleMvpVec,20> rest{};
        for(unsigned bone=0;bone<rest.size();++bone)check(borg.bone_point(bone,{},&rest[bone]),"rest pose bone exists");
        actor.reaction_yaw=.5f;actor.reaction_pitch=.2f;actor.reaction_ticks=BattleMvpActor::reaction_duration;
        check(borg.update(actor,0,&error),"a reaction republishes the pose on the same tick");
        bool reaction_moved=false;
        for(unsigned bone=0;bone<rest.size();++bone){
            BattleMvpVec posed;check(borg.bone_point(bone,{},&posed),"reaction pose bone exists");
            for(unsigned k=0;k<3;++k)reaction_moved|=std::abs(posed[k]-rest[bone][k])>.001f;
        }
        check(reaction_moved,"reaction angles rotate the upper body");
        actor.reaction_yaw=actor.reaction_pitch=0;actor.reaction_ticks=0;
        check(borg.update(actor,0,&error),"clearing the reaction republishes the pose");
        bool reaction_restored=true;
        for(unsigned bone=0;bone<rest.size();++bone){
            BattleMvpVec posed;check(borg.bone_point(bone,{},&posed),"cleared reaction bone exists");
            for(unsigned k=0;k<3;++k)reaction_restored&=std::abs(posed[k]-rest[bone][k])<.001f;
        }
        check(reaction_restored,"clearing the reaction restores the rest pose");
        actor.position={30,0,-20};actor.movement_speed=5;actor.move_forward=1;actor.travel_distance=40;actor.action=BattleMvpAction::Move;
        for(u32 tick=1;tick<20;++tick){actor.travel_distance+=5;check(borg.update(actor,tick,&error),"distance-based locomotion and transition sampling");}
        actor.move_forward=0;actor.move_right=1;
        for(u32 tick=20;tick<30;++tick){actor.travel_distance+=5;actor.attack_ticks=5;check(borg.update(actor,tick,&error),"moving lower body and attacking upper body blend independently");}
        actor.grounded=false;actor.position[1]=100;actor.action=BattleMvpAction::Jump;check(borg.update(actor,30,&error),"airborne presentation");
        if(pair.second==0x615){
            actor.grounded=true;actor.position[1]=0;actor.dash_duration=12;
            u32 tick=31;for(auto direction:{BattleMvpDashDirection::Forward,BattleMvpDashDirection::Backward,BattleMvpDashDirection::Left,BattleMvpDashDirection::Right}){
                actor.dash_motion=direction;for(unsigned remaining:{12u,6u,1u}){actor.dash_ticks=remaining;check(borg.update(actor,tick++,&error),"classified directional dash source poses sample");}
            }
            actor.grounded=false;actor.dash_airborne=true;actor.dash_ticks=6;check(borg.update(actor,tick++,&error),"classified forward air-dash source pose samples");
            actor.dash_ticks=0;actor.takeoff_ticks=4;check(borg.update(actor,tick++,&error),"classified takeoff source pose samples");
            actor.takeoff_ticks=0;actor.vertical_speed=8;check(borg.update(actor,tick++,&error),"classified ascending source pose samples");
            actor.vertical_speed=0;check(borg.update(actor,tick++,&error),"classified apex source pose samples");
            actor.vertical_speed=-8;check(borg.update(actor,tick++,&error),"classified falling source pose samples");
            actor.grounded=true;actor.landing_ticks=3;check(borg.update(actor,tick++,&error),"classified landing source pose samples");
            actor={};actor.model=pair.second;check(borg.update(actor,0,&error),"reset before short-phase regression");
            tick=1;actor.grounded=false;actor.vertical_speed=13;
            for(unsigned remaining=BattleMvpActor::takeoff_duration;remaining;--remaining){actor.takeoff_ticks=remaining;check(borg.update(actor,tick++,&error),"takeoff progresses through its full gameplay window");}
            check(reference.update(actor,100,&error),"unblended takeoff endpoint samples");
            for(unsigned bone=0;bone<20;++bone){
                BattleMvpVec actual,expected;check(borg.bone_point(bone,{},&actual)&&reference.bone_point(bone,{},&expected),"takeoff endpoint bone exists");
                for(unsigned k=0;k<3;++k)check(std::abs(actual[k]-expected[k])<.001f,"takeoff completes without lingering idle blend");
            }
            actor.grounded=true;actor.takeoff_ticks=0;actor.vertical_speed=0;
            for(unsigned remaining=BattleMvpActor::landing_duration;remaining;--remaining){actor.landing_ticks=remaining;check(borg.update(actor,tick++,&error),"landing progresses through its full gameplay window");}
            check(reference.update(actor,0,&error),"unblended landing endpoint samples");
            for(unsigned bone=0;bone<20;++bone){
                BattleMvpVec actual,expected;check(borg.bone_point(bone,{},&actual)&&reference.bone_point(bone,{},&expected),"landing endpoint bone exists");
                for(unsigned k=0;k<3;++k)check(std::abs(actual[k]-expected[k])<.001f,"landing completes without lingering airborne blend");
            }
        }
        actor={};actor.model=pair.second;check(borg.update(actor,0,&error),"restart resets displayed pose and transition clocks");
        check(!borg.load(0,{}, {}, {}, {},&error)&&!borg.bone_point(7,{},&point)&&!borg.bounds(&low,&high),"failed reload retires previous pose/muzzle observations");
        ++source_models;
    }
    check(source_models==0||source_models==2,"optional real-model coverage must include both normal Borgs");
    std::printf("MVP shared locomotion/blending/pose lifetimes: %u checks PASS; optional real models=%u\n",checks,source_models);
}
