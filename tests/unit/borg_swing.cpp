#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/borg_movement_audio.hpp"

namespace {
using namespace gf;
void check(bool pass,const char* why){
    if(!pass){std::fprintf(stderr,"swing: %s\n",why);std::abort();}
}
// Deliberately different from the retail move: tiny AI hint, offset socket,
// short activation window and independent hit/miss recoveries.
constexpr std::string_view text=R"(GFBORG-GAMEPLAY 1
variant=normal
health=250
movement=grounded-v1|5|13|15
rig-prefix=body.prefix
pose-profile=body.pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
move=charge|x|10|grounded|15|1:0
full-body-action=charge
pose-segment=charge|0|1:0|0
pose-segment=charge|10|1:1|0
melee-sphere=charge|3|6|1|0|1|25
swing-volume=charge|3|6|placed-sphere|1|0|0|0|0|0|0|25
swing-volume=charge|3|6|placed-sphere|1|0|0|-50|0|0|0|25
rush=charge|3|4|30|3|0.5|8|0.25|3|0.9|2|15|0.95
move=cut|b|20|grounded|14|2:0
full-body-action=cut
range=cut|1000
strike-slide=cut|0.125|50|14.0625|150|0.92|0.8|7
melee=cut|3|7|1|1|0|1|20
swing-volume=cut|3|7|capsule|2|0|0|5|0|0|185|20
swing-volume=cut|3|4|sphere|0|0|60|50|0|0|0|80
)";
struct Fixture:IBattleMvpTerrain {
    bool valid=true;
    std::vector<StageBodyPartition> walls;
    std::span<const StageBodyPartition> body_partitions()const override{return walls;}
    StageProjectileBounds bounds{{-1800,1800,-1800,1800,500,true},1000,true};
    bool neutral_chain_stage(CharacterMovementStaticGround*,StageProjectileBounds* out)const override{
        *out=bounds;return true;
    }
    f32 offset=220;
    mutable unsigned samples=0;
    mutable unsigned dash_samples=0;
    bool dash_pose=true;
    CharacterWorldPose prior;
    const CharacterWorldPose* previous_reaction_pose(const NativeBattleMvp&,unsigned)const override{
        return prior.matrices.empty()?nullptr:&prior;
    }
    bool height(f32,f32,f32,f32* out)const override{*out=0;return true;}
    bool supports_push_pose()const override{return true;}
    bool push_contact_pose(const NativeBattleMvp& w,unsigned seat,CharacterWorldPose* out)const override{
        out->matrices.assign(1,mat4_translation(w.actors()[seat].position.data()));
        return true;
    }
    bool swing_contact_pose(const NativeBattleMvp& w,unsigned seat,CharacterWorldPose* out)const override{
        ++samples;
        if(!valid)return false;
        const auto& actor=w.actors()[seat];
        out->matrices.assign(3,mat4_translation(actor.position.data()));
        out->matrices[1].at(2,3)+=offset;
        out->matrices[1].at(1,3)+=50;
        return true;
    }
    bool air_dash_pose(const NativeBattleMvp& w,unsigned seat,CharacterWorldPose* out)const override{
        ++dash_samples;
        if(!dash_pose)return false;
        out->matrices.assign(2,mat4_translation(w.actors()[seat].position.data()));
        out->matrices[1].at(1,3)+=37;
        return true;
    }
};
}
int main(){
    using namespace gf;
    auto p=std::make_shared<BorgGameplayProfile>();std::string error;
    const bool loaded=borg_read_gameplay_profile(text,p.get(),&error);
    check(loaded,error.c_str());
    for(const auto* row:{"swing-volume=cut|3|8|sphere|0|0|0|0|0|0|0|20",
                         "swing-volume=cut|3|7|capsule|1|0|0|0|0|0|0|10",
                         "swing-volume=charge|3|6|placed-sphere|2|0|0|0|0|0|0|20",
                         "swing-volume=charge|2|6|sphere|1|0|0|0|0|0|0|20",
                         "full-body-action=charge","strike-slide=charge|0.1|50|10|150|1|1|0"}){
        BorgGameplayProfile refused;
        check(!borg_read_gameplay_profile(std::string(text)+row+"\n",&refused,nullptr),row);
    }
    Fixture terrain;
    BattleMvpConfig c;c.packages={p,p};c.spawn={BattlePoint{},BattlePoint{0,200}};
    NativeBattleMvp w;
    auto step=[&](u8 button=0,u8 peer=0,GamePadState pad={}){
        check(w.step({pad,{}},false,&terrain,nullptr,nullptr,nullptr,
                     {BorgBattleInputs{button,0,0},BorgBattleInputs{peer,0,0}},nullptr),"tick");
    };
    auto start=[&](u8 button){terrain.samples=0;check(w.start(c,&terrain),"start");step(button);};
    const auto advance=[&](int count){while(count-->0)step();};
    start(BorgBattleInputs::x);
    advance(2);check(!terrain.samples&&w.actors()[1].health==250,"no contact before marker");
    step();check(w.actors()[1].health==225&&w.package_action(0).hit_latched,"overlapping spheres strike once");
    step();check(w.package_action(0).rush_hit_frame==4&&w.actors()[0].rush_rest_frame==12&&
                 w.actors()[0].vertical_speed==3,"hit branches after first rush step");
    step();check(std::abs(w.actors()[0].position[2]-36.75f)<.001f&&
                 std::abs(w.actors()[0].position[1]-2.7f)<.001f,"shared damping after lift and reduced speed");
    advance(12);check(w.package_action(0).move==255&&terrain.samples==1&&w.actors()[1].health==225,
                      "one token retired and recovery length respected");
    terrain.valid=false;start(BorgBattleInputs::x);advance(3);
    check(std::any_of(w.package_events().begin(),w.package_events().end(),[](auto e){
        return e.kind==BorgBattleEventKind::MeleeRefused;
    }),"no pose refuses contact");
    terrain.valid=true;advance(4);
    check(terrain.samples==1&&w.actors()[1].health==250&&!w.package_action(0).rush_hit_frame,
          "a refused window cannot rearm");
    c.spawn[1].z=800;start(BorgBattleInputs::x);advance(7);
    check(terrain.samples==4&&w.actors()[0].position[2]==120&&w.actors()[0].rush_rest_frame==10,
          "miss follows the socket for four ticks and completes four rush steps");
    step();check(std::abs(w.actors()[0].position[2]-133.5f)<.001f,"miss speed share once before damping");
    advance(7);check(w.package_action(0).move==255,"miss duration");
    c.spawn[1].z=200;
    auto defender=std::make_shared<BorgGameplayProfile>();
    const bool defender_loaded=borg_read_gameplay_profile(std::string(text)+
        "move=block|x|60|grounded|10|0:1\nguard=block|1|8|3.1|1|all\n"
        "move=counter|b|61|grounded|10|0:1\nmelee=counter|4|6|220|40|60|50|20\n",
        defender.get(),&error);
    check(defender_loaded,error.c_str());
    c.packages[1]=defender;
    check(w.start(c,&terrain),"guard start");
    step(BorgBattleInputs::x,BorgBattleInputs::x);
    advance(3);
    check(std::any_of(w.package_events().begin(),w.package_events().end(),[](auto e){
        return e.kind==BorgBattleEventKind::GuardBlocked;
    })&&!w.package_action(0).hit_latched&&w.actors()[1].health==250,"guard consumes group without a hit");
    advance(4);
    check(!w.package_action(0).rush_hit_frame&&w.actors()[0].rush_rest_frame==10&&w.actors()[1].health==250,
          "guard cannot trigger hit recovery or rearm the group");
    check(w.start(c,&terrain),"counter start");
    terrain.offset=600;
    step(BorgBattleInputs::x,BorgBattleInputs::b);
    advance(3);
    GamePadState pad{};pad.l=pad.b=pad.dpad_right=true;
    step(0,0,pad);
    check(w.actors()[0].health==230&&w.actors()[0].grounded&&!w.actors()[0].dash_ticks&&
          std::abs(w.actors()[0].position[2]-30)<.001f,"rush owns movement through the damage visit");
    step();
    check(w.package_action(0).move==255&&!w.actors()[0].rush_rest_frame&&
          std::any_of(w.package_events().begin(),w.package_events().end(),[](auto e){
              return e.actor==0&&e.kind==BorgBattleEventKind::MeleeRetired;
          }),"interruption retires a live swing and drops the rush clock");
    // A separately authored swing without a rush. Only the first visit
    // belongs to the move; the child keeps sampling through interruption.
    const auto carrier=std::string(text)+
        "move=orbit|x|50|grounded|16|1:0\nfull-body-action=orbit\n"
        "melee-sphere=orbit|3|13|1|0|1|25\n"
        "swing-volume=orbit|3|13|placed-sphere|1|0|0|0|0|0|0|25\n";
    const std::string declaration="attached-swing=orbit|10|audio/orbit.pcm\n";
    for(const auto& row:std::array<std::string,7>{"attached-swing=orbit|9|none","attached-swing=cut|4|none",
            "attached-swing=orbit|128|none","attached-swing=orbit|10|../cue.pcm",
            "attached-swing=missing|10|none",declaration+declaration,
            declaration+"contact-sound=orbit|0|0|audio/a.pcm|audio/b.pcm"}){
        BorgGameplayProfile bad;
        check(!borg_read_gameplay_profile(carrier+row+"\n",&bad,nullptr),row.c_str());
    }
    auto attached=std::make_shared<BorgGameplayProfile>();
    const bool child_ok=borg_read_gameplay_profile(carrier+declaration,attached.get(),&error);
    check(child_ok,error.c_str());
    c.packages[0]=attached;
    using Event=BorgBattleEventKind;
    const auto event=[&](Event kind){
        for(const auto& e:w.package_events())if(e.kind==kind&&e.actor==0)return e.object;
        return u32(0);
    };
    check(!w.start(c),"attached swing requires stage bounds");
    terrain.bounds.top34=std::numeric_limits<f32>::infinity();
    check(!w.start(c,&terrain),"invalid stage top refused at round start");
    terrain.bounds.top34=1000;
    auto special=std::make_shared<BorgGameplayProfile>(*p);special->damage_kind=1;
    c.packages[1]=special;
    check(!w.start(c,&terrain),"unsupported receiver latch refused");
    c.packages[1]=defender;
    terrain.offset=200;start(BorgBattleInputs::x);advance(3);
    const auto token=event(Event::MeleeArmed);
    check(token&&token==event(Event::Hit)&&w.has_attached_swing(0)&&!event(Event::SwingHitSound)&&
          w.actors()[1].health==225&&w.package_action(0).hit_latched,"opening hit credits the action before the cue");
    BorgMovementAudio audio;BorgContactSoundBank bank;std::vector<s16> output;
    bank[kBorgSwingSoundOffset+2]={2000,2000};
    const std::array sounds{BorgAudioSlot{.contact=&bank},BorgAudioSlot{}};
    check(audio.visit(w,sounds,&output)&&!audio.contact_started(),"no sound on the contact visit");
    step();
    check(event(Event::SwingHitSound)==token&&!event(Event::MeleeRetired)&&!w.has_attached_swing(0)&&
          terrain.samples==2&&audio.visit(w,sounds,&output)&&audio.contact_started()==1&&
          audio.contact_nonzero()&&output[0]==700,"next visit sounds once from the original move");
    step();check(event(Event::MeleeRetired)==token&&!event(Event::SwingReleased)&&!event(Event::SwingHitSound),
                 "retire the shape before releasing the carrier");
    step();check(event(Event::SwingReleased)==token&&!event(Event::MeleeRetired)&&w.actors()[1].health==225,
                 "release once without repeated damage");
    terrain.offset=600;start(BorgBattleInputs::x);advance(12);
    check(terrain.samples==10&&w.has_attached_swing(0)&&w.actors()[1].health==250,"zero timer remains active");
    terrain.offset=200;step();
    check(terrain.samples==11&&event(Event::Hit)&&!w.has_attached_swing(0)&&!event(Event::SwingHitSound),
          "negative timer schedules cleanup after the final pair pass");
    step();check(event(Event::MeleeRetired)&&!event(Event::SwingHitSound),"expiry bypasses another strike callback");
    step();check(event(Event::SwingReleased)&&!event(Event::SwingHitSound),"final contact cannot sound after expiry");
    check(w.start(c,&terrain),"attached guard start");step(BorgBattleInputs::x,BorgBattleInputs::x);advance(3);
    check(!w.has_attached_swing(0)&&!w.package_action(0).hit_latched&&w.actors()[1].health==250&&
          std::any_of(w.package_events().begin(),w.package_events().end(),[](auto e){return e.kind==Event::GuardBlocked;}),
          "guard spends the swing without damage");
    step();check(event(Event::MeleeRetired)&&!event(Event::SwingHitSound),"guard has no strike sound");
    terrain.offset=600;check(w.start(c,&terrain),"attached counter start");
    step(BorgBattleInputs::x,BorgBattleInputs::b);advance(4);terrain.offset=200;step();
    check(w.actors()[0].health==230&&w.package_action(0).move==255&&event(Event::Hit)&&
          w.actors()[1].health==225&&!w.package_action(0).hit_latched,"interrupted owner keeps child damage credit only");
    step();check(event(Event::SwingHitSound),"retained child can sound after interruption");
    terrain.valid=false;start(BorgBattleInputs::x);advance(3);
    check(event(Event::MeleeRefused)&&!w.has_attached_swing(0),"missing pose refuses the child");
    terrain.valid=true;advance(11);
    check(terrain.samples==1&&w.actors()[1].health==250,"missing pose cannot rearm");
    terrain.offset=2550;start(BorgBattleInputs::x);advance(3);
    check(w.has_attached_swing(0),"horizontal margin is inclusive");
    terrain.offset=2551;step();check(!w.has_attached_swing(0)&&!event(Event::MeleeRefused),"out of bounds expires");
    step();check(event(Event::MeleeRetired),"out-of-bounds cleanup");
    terrain.offset=200;start(BorgBattleInputs::x);advance(3);
    check(event(Event::Hit),"restart fixture has pending sound");
    start(0);step();check(!terrain.samples&&!event(Event::SwingHitSound)&&!event(Event::SwingReleased)&&
                          !w.has_attached_swing(0)&&w.actors()[1].health==250,"restart drops the entire old pool");
    std::array<BorgAttachedSwingState,1> pool{};u32 serial=0;
    using Child=BorgAttachedSwingState;
    check(Child::spawn(pool,serial,0,7,2,1,3)==1&&pool[0].follows(0,7)&&!pool[0].follows(0,8)&&
          !pool[0].follows(1,7),"socket identity includes generation and seat");
    for(auto phase:{Child::Phase::Active,Child::Phase::Retire,Child::Phase::Release}){
        pool[0].phase=phase;
        check(!Child::spawn(pool,serial,1,1,2,1,3)&&pool[0].owner==0&&serial==1,"occupied slot cannot be stolen");
    }
    pool={};serial=std::numeric_limits<u32>::max();
    check(!Child::spawn(pool,serial,0,1,2,1,3)&&!pool[0].object,"object identifiers never wrap");
    for(const auto* row:{"rush-pulses=charge","rush-pass-bodies=cut","rush-pass-bodies=charge\nrush-pass-bodies=charge",
                         "rush-flash=cut|30|255|255|255","rush-flash=charge|0|0|0|0",
                         "rush-flash=charge|30|256|0|0","rush-flash=charge|30|0|0|1\nrush-flash=charge|30|0|0|1"}){
        BorgGameplayProfile bad;
        check(!borg_read_gameplay_profile(std::string(text)+row+"\n",&bad,nullptr),row);
    }
    const auto pulse_rules=std::string(text)+
        "ground-walk=10|9.5|9|8.5|8|12|0.0399999991|11|19|clear\n"
        "impact-record-bank=visual/impact.hsd\narea-visual-split-bank=visual/split.hsd\n"
        "ground-pulse=100|1\nground-pulse-key=dash|1|0|1|1\nground-pulse-key=dash|1|5|2|1\n"
        "ground-pulse-key=tail|2|0|1|1\nground-pulse-key=tail|2|10|1|0\n"
        "ground-pulse-key=landing|3|0|1|1\nground-pulse-key=landing|3|10|1|0\n"
        "ground-pulse-trail=dash|8|100|50\nground-pulse-key=trail|4|0|1|1|1|1\n"
        "ground-pulse-key=trail|4|20|1|2|1|0\n"
        "rush-pulses=charge\nrush-flash=charge|30|255|127|60\nrush-pass-bodies=charge\n";
    auto effects=std::make_shared<BorgGameplayProfile>();
    const bool fx_ok=borg_read_gameplay_profile(pulse_rules,effects.get(),&error);
    check(fx_ok,error.c_str());
    c.packages={effects,p};terrain.offset=600;c.spawn[1].z=800;
    start(BorgBattleInputs::x);advance(2);
    check(!w.actors()[0].package_flash&&!w.ground_pulses()[0].state.allocated,"windup has no thrust effects");
    step();
    ActorFadeMaterial color;
    const auto& flash=w.actors()[0].package_flash;
    check(flash&&flash->material(&color)&&color.rgb==std::array<u8,3>{255,127,60}&&
          w.ground_pulses()[0].state.visible&&w.ground_pulses()[0].state.kind==0&&
          !w.actors()[0].package_ground_trail.elapsed80c,"mark samples the first color and requests the ground pulse");
    step();
    check(w.ground_pulses()[1].state.visible&&w.ground_pulses()[1].state.kind==1&&
          w.ground_pulses()[1].state.position[2]==80&&w.actors()[0].package_ground_trail.elapsed80c==1,
          "first travel uses the displaced root and forward offset");
    advance(6);
    const auto elapsed=w.actors()[0].package_ground_trail.elapsed80c;
    advance(8);
    check(elapsed>0&&w.actors()[0].package_ground_trail.elapsed80c==elapsed&&
          w.package_action(0).move==255&&flash&&flash->material(&color)&&color.rgb==std::array<u8,3>{127,63,30},
          "trail ends at rest while the actor color continues beyond action completion");
    advance(15);check(!flash,"terminal frame restores ordinary material");
    c.packages[1]=defender;c.spawn[1].z=200;
    check(w.start(c,&terrain),"interrupt during flash");
    step(BorgBattleInputs::x,BorgBattleInputs::b);advance(5);
    check(w.actors()[0].health==230&&!w.actors()[0].rush_pass_bodies&&w.package_action(0).move==255&&flash&&
          flash->age==2,"rush accepts damage and interruption restores solidity while the flash continues");
    start(0);check(!flash&&!w.ground_pulses()[0].state.allocated,"restart drops all move effects");
    c.packages[1]=p;c.spawn[1].z=100;
    start(BorgBattleInputs::x);advance(2);
    check(!w.actors()[0].rush_pass_bodies,"windup retains body contacts");
    step();check(w.actors()[0].rush_pass_bodies&&!w.actors()[0].ordinary_protected(),
                 "mark suppresses only the solid role");
    advance(4);
    check(w.actors()[0].position[2]==120&&w.actors()[0].rush_pass_bodies,"rush passes a nearby body");
    advance(2);check(w.actors()[0].rush_pass_bodies,"braking keeps the body pass");
    step();check(!w.actors()[0].rush_pass_bodies,"rest restores body contacts");
    c.spawn[1].z=200;terrain.walls.push_back({"wall",-100,100,100,110,true});
    start(BorgBattleInputs::x);advance(7);
    check(w.actors()[0].position[2]>57&&w.actors()[0].position[2]<=58,"body pass keeps walls solid");
    terrain.walls.clear();c.spawn[1].z=100;
    c.packages[0]=p;
    start(BorgBattleInputs::x);advance(7);
    check(w.actors()[0].position[2]<17,"legacy rush still stops at a body");
    // A deliberately slow turn cannot finish in the opening animation.
    // The socket provider is absent so the paid marker must refuse once.
    const auto shot_rules=std::string(text)+
        "move=wave|b|55|grounded|14|3:0\nfull-body-action=wave\n"
        "pose-segment=wave|0|3:0|0\npose-segment=wave|4|3:1|0\npose-segment=wave|9|3:2|0\n"
        "stock=waves|2|100\nprojectile=wave|shuriken|1|20|0|0|0|20|60|30|ignore-floor\n"
        "projectile-speed-ramp=wave|4|80\norigin=wave|1|0|0|0|fixed\nlaunch-heading=wave|socket\n"
        "socket-guidance=wave|3|4|200|1500\nrelease=wave|6|waves|1|wave\n"
        "shot-aim=wave|1|1|0.9\nshot-phases=wave|9|3|4|4|8|3|0.8|0.5\n";
    auto wave=std::make_shared<BorgGameplayProfile>();
    const bool wave_ok=borg_read_gameplay_profile(shot_rules,wave.get(),&error);
    check(wave_ok,error.c_str());
    c.packages[0]=wave;c.spawn[1].z=1200;terrain.prior.matrices.resize(2);
    check(w.start(c,&terrain),"shot phase fixture");
    GamePadState right;right.dpad_right=true;
    step(BorgBattleInputs::b,0,right);
    const auto speed=w.actors()[0].velocity.x;
    check(speed>0&&w.package_action(0).shot_turn_left==9,"entry motion precedes the turn budget");
    GamePadState left;left.dpad_left=left.b=left.l=true;
    step(0,0,left);advance(7);
    check(w.package_action(0).frame==3&&w.package_action(0).shot_turn_left==1&&
          w.actors()[0].grounded&&!w.actors()[0].dash_ticks&&
          std::abs(w.actors()[0].position[0]-9*speed)<.001f,"hold keeps travel independent of body yaw and new pad input");
    step();check(w.package_action(0).frame==4,"last failed turn opens the release clip");
    advance(2);
    check(w.package_action(0).stocks[0].current==1&&std::any_of(w.package_events().begin(),w.package_events().end(),
          [](auto e){return e.kind==Event::SocketRefused&&e.frame==6;}),"one attempted launch on the shifted marker");
    advance(3);check(w.package_action(0).frame==9,"grounded release end selects rest");
    step();check(std::abs(w.actors()[0].velocity.x-speed*.5f)<.001f,"rest damps saved travel before advancing");
    advance(4);check(w.package_action(0).move==255&&!w.actors()[0].velocity.x&&
                     w.package_action(0).stocks[0].current==1,"grounded finish stops the drive without retrying");
    {
        auto rules=pulse_rules+shot_rules.substr(text.size())+
            "shot-travel=wave|1|1|1|40|100\nshot-trail=wave|3\n"
            "ground-drive=10|12|20\ndash-back=0:4\ndash-left=0:5\ndash-right=0:6\n"
            "step-dash=4|400|2000|30|20|0.2\nair-dash=0:7|0\nair-dash-drive=8|20|1|0.25|0\n";
        for(auto dir:{"forward","back","left","right"})
            rules+=std::string("ground-dash-timing=")+dir+"|2|2|3,0,0\n";
        rules.replace(rules.find("grounded|14|3:0"),8,"any");
        auto travelling=std::make_shared<BorgGameplayProfile>();
        const bool ok=borg_read_gameplay_profile(rules,travelling.get(),&error);
        check(ok,error.c_str());
        c.packages[0]=travelling;
        check(!w.start(c),"travel needs the stage bounds provider");
        const auto& a=w.actors()[0];
        const auto press=BorgBattleInputs::b;
        check(w.start(c,&terrain),"standing shot fixture");
        step(press,0,right);
        check(a.shot_motion&&!a.shot_motion->speed&&!a.walk&&a.position==BattleMvpVec{},
              "simultaneous walk input cannot seed a standing shot");
        step(0,0,left);
        check(a.position==BattleMvpVec{}&&!a.package_ground_trail.elapsed80c,"standing has no dust or steering");

        start(0);step(0,0,right);
        check(a.walk&&a.walk->speed==9&&!a.velocity.x,"walk request publishes speed before translation");
        step(press);
        check(a.shot_motion&&a.shot_motion->heading==16384&&a.position[0]==9&&!a.walk&&
              !a.package_ground_trail.elapsed80c,"entry moves once along the previous walk heading");
        step(0,0,left);
        const auto& dust=w.ground_pulses()[0].state;
        check(dust.visible&&dust.kind==1&&dust.position[2]>49&&a.position[0]==18&&a.joint_aim->yaw<0&&
              a.shot_motion->heading==16384,"trail follows current aim while the root continues sideways");
        advance(7);
        check(w.package_action(0).frame==3&&a.position[0]==81&&a.package_ground_trail.elapsed80c==8,
              "held opening keeps advancing and visiting the trail");
        step();
        check(w.package_action(0).frame==4&&a.package_ground_trail.elapsed80c==8&&a.position[0]==90,
              "opening transition skips only the trail");
        advance(5);
        check(w.package_action(0).frame==9&&a.package_ground_trail.elapsed80c==5,
              "terminal release includes a trail visit");
        step();check(a.velocity.x==4.5f&&a.package_ground_trail.elapsed80c==5,"rest damps without dust");
        advance(4);
        check(!a.shot_motion&&!a.joint_aim&&!a.movement_speed&&!a.vertical_speed&&a.action==BattleMvpAction::Idle,
              "completed travel leaves a clean idle handoff");

        terrain.walls.push_back({"wall",60,-100,70,100,true});
        start(0);step(0,0,right);step(press);advance(3);
        check(a.position[0]<=18&&a.velocity.x<.01f&&a.shot_motion->speed==9,"wall clips displacement only");
        terrain.walls.clear();step();
        check(std::abs(a.velocity.x-9)<.001f,"saved speed survives a clipped visit");

        GamePadState burst;burst.l=true;
        start(0);step(0,0,burst);
        const auto heading=a.step_dash.heading;
        step(press);
        check(!a.dash_ticks&&!a.package_dash_frame&&a.shot_motion&&a.shot_motion->speed==20&&
              a.shot_motion->heading==heading&&std::abs(a.travel_distance-40)<.001f,
              "a step shot replaces the drive and keeps its speed and heading");
        start(0);step(0,0,burst);advance(3);
        check(a.stepping(*travelling)&&*a.package_dash_frame==3,"step settle sample");
        step(press);step();
        check(a.shot_motion->speed==3&&!a.package_ground_trail.elapsed80c,"settle retains exactly three without dust");

        GamePadState rise;rise.b=true;
        start(0);step(press,0,rise);
        check(!a.shot_motion&&!a.grounded,"jump precedes a simultaneous shot");
        const auto y=a.position[1],vy=a.vertical_speed;
        step(press);
        check(a.shot_motion&&a.position[1]==y+vy&&!a.takeoff_ticks,"first airborne visit inherits vertical speed");
        advance(9);
        check(w.package_action(0).shot_fall_left==8,"release over open air enters fall");
        advance(8);
        check(!a.shot_motion&&!a.grounded&&a.vertical_speed!=0&&!a.velocity.x&&!a.velocity.z,
              "timeout returns vertical motion to the jump controller");
        start(0);step(0,0,rise);advance(34);step(press);advance(9);
        check(w.package_action(0).shot_fall_left==8,"descending shot enters fall");
        for(unsigned n=0;n<8&&a.shot_motion;++n)step();
        check(!a.shot_motion&&a.grounded&&a.landing_ticks&&w.package_action(0).recovery_left==4&&
              a.action==BattleMvpAction::Land,"floor in fall hands off to landing and seeds recovery");
        start(0);step(0,0,rise);step(0,0,burst);
        check(a.package_air_dash_speed==19,"drive publishes post-acceleration speed");
        step(press);
        check(!a.package_air_dash_speed&&a.shot_motion&&a.movement_speed==19&&
              a.shot_motion->speed==18&&a.shot_motion->gravity==-.25f,"shot inherits the dash drive and acceleration");
        start(0);step(0,0,rise);
        for(unsigned n=0;n<80&&!a.grounded&&a.position[1]+a.vertical_speed>0;++n)step();
        check(!a.grounded&&a.vertical_speed<0,"last descending jump visit");
        step(press);
        check(a.shot_motion&&a.position[1]==0&&!a.grounded&&a.vertical_speed<0&&!a.landing_ticks,
              "an early snap does not enter landing or discard vertical speed");
        advance(9);
        check(a.grounded&&a.shot_motion&&a.vertical_speed<0&&!a.landing_ticks,"terminal release confirms ground");
        advance(5);
        check(!a.shot_motion&&!a.vertical_speed,"rest does not leak downward velocity into idle");

        c.spawn[1].z=200;c.packages[1]=defender;
        check(w.start(c,&terrain),"interrupted shot fixture");
        step(press,press);advance(5);
        check(a.health==230&&!a.shot_motion&&!a.joint_aim&&w.package_action(0).stocks[0].current==2,
              "damage cancels motion and aim before the paid marker");
        c.packages[1]=p;
    }
    c.packages[0]=p;terrain.prior.matrices.clear();
    c.packages[1]=p;terrain.offset=220;
    c.spawn[1].z=450;start(BorgBattleInputs::b);step();
    check(std::abs(w.actors()[0].position[2]-46)<.001f,"strike caps speed before damping");
    c.spawn[1].z=120;start(BorgBattleInputs::b);step();
    check(std::abs(w.actors()[0].position[2]-11.04f)<.001f,"near damping instead of a hard stop");
    advance(5);check(w.actors()[1].health==230,"sword and sphere share one contact");
    // A 3D rush uses the entry range only for targeting. The upper
    // joint turns over the windup, then the thrust preserves that pitch.
    const auto aimed_text=std::string(text)+"rush-aim=charge|1|400\nrush-rest=charge|2|4|0.8|4\n";
    auto aimed=std::make_shared<BorgGameplayProfile>();
    const auto aim_ok=borg_read_gameplay_profile(aimed_text,aimed.get(),&error);
    check(aim_ok,error.c_str());
    for(const auto* row:{"rush-aim=cut|1|300","rush-aim=charge|0|400","rush-rest=charge|2|5|1|3",
                         "rush-rest=charge|4|4|1|3","rush-rest=charge|2|4|0|3",
                         "pose-segment=charge|1|1:0|0|unknown|2","pose-segment=charge|1|1:0|0|hold|10"}){
        BorgGameplayProfile bad;
        check(!borg_read_gameplay_profile(std::string(text)+row+"\n",&bad,nullptr),row);
    }
    c.packages[0]=aimed;
    c.spawn[1].z=400;
    start(BorgBattleInputs::x);
    check(w.actors()[0].joint_aim&&w.actors()[0].joint_aim->pitch==0,"entry turns yaw only");
    check(!w.step({},false,&terrain),"a retained target needs a previous joint pose");
    terrain.prior.matrices.resize(2);
    terrain.prior.matrices[1].at(1,3)=-300;
    terrain.offset=800;
    start(BorgBattleInputs::x);step();
    const auto pitch=w.actors()[0].joint_aim->pitch;
    check(pitch==-2731,"inclusive horizontal range; upward turn uses signed binary angle");
    terrain.prior.matrices[1].at(1,3)=500;
    advance(2);
    check(w.actors()[0].joint_aim->pitch==pitch&&w.actors()[0].vertical_speed>7&&
          std::abs(std::hypot(w.actors()[0].strike_speed,w.actors()[0].vertical_speed)-30)<.001f&&
          w.actors()[0].position[1]==0,"mark sets the two speed components before movement");
    const auto rise=w.actors()[0].vertical_speed;
    advance(4);
    check(std::abs(w.actors()[0].position[1]-4*rise)<.001f&&
          std::abs(w.actors()[0].vertical_speed-rise*.5f)<.001f,"miss halves horizontal and vertical speed");
    step();
    check(w.actors()[0].joint_aim->pitch==s16(.9f*pitch)&&
          std::abs(w.actors()[0].vertical_speed-rise*.45f)<.001f,"braking damps pitch and both speeds");
    advance(2);
    const auto rest_pitch=w.actors()[0].joint_aim->pitch;
    check(!w.actors()[0].vertical_speed&&!w.actors()[0].strike_speed,"rest clears the drive");
    step();
    check(w.actors()[0].joint_aim->pitch==(rest_pitch>>1)&&w.actors()[0].vertical_speed==-.8f,
          "rest shifts signed pitch and applies declared gravity after movement");
    advance(4);
    check(!w.actors()[0].joint_aim&&w.package_action(0).recovery_left==5&&!w.actors()[0].grounded,
          "airborne end hands off to falling");
    c.spawn[1].z=401;terrain.prior.matrices.clear();
    start(BorgBattleInputs::x);advance(14);
    check(w.package_action(0).move==255&&w.actors()[0].grounded&&w.package_action(0).recovery_left==4,
          "outside range still rushes straight and exits at the grounded mark");
    {
        const auto momentum_text=std::string(text)+"rush-aim=charge|1|400|momentum\n";
        auto glide=std::make_shared<BorgGameplayProfile>();
        check(borg_read_gameplay_profile(momentum_text,glide.get(),&error),"momentum binding");
        auto delayed=*glide;
        delayed.moves[0].activation=BorgBattleActivation::ReleaseWindow;
        delayed.moves[0].maximum_hold=3;
        check(!borg_gameplay_profile_valid(delayed),"momentum requires a press before movement");
        for(const auto* suffix:{"unknown","momentum|momentum","momentum|"}){
            BorgGameplayProfile bad;
            check(!borg_read_gameplay_profile(std::string(text)+"rush-aim=charge|1|400|"+suffix+"\n",
                                               &bad,nullptr),"unrecognized rush entry policy");
        }
        c.packages[0]=glide;
        GamePadState right,reverse;
        right.dpad_right=reverse.dpad_left=true;
        check(w.start(c,&terrain),"momentum first visit");
        step(BorgBattleInputs::x,0,right);
        const auto& actor=w.actors()[0];
        check(actor.position==BattleMvpVec{}&&actor.rush_momentum==BattleMvpVec{},
              "entry with no root history cannot use this visit's stick");
        start(0);step(0,0,right);
        const auto x=actor.position[0];
        check(x>0,"walk before rush");
        step(BorgBattleInputs::x,0,reverse);
        check(std::abs(actor.position[0]-x*1.95f)<.001f&&actor.rush_momentum[0]==x*.95f&&
              actor.position[2]==0&&!actor.vertical_speed,"entry retains actual world travel despite reversed input");
        const auto stop=actor.position[0];
        terrain.walls.push_back({"wall",stop+c.actor_radius+.1f,-100,stop+c.actor_radius+10,100,true});
        step();
        const auto blocked=actor.position[0];
        check(blocked<stop+.2f&&actor.rush_momentum[0]==x*.95f*.95f,"wall clips travel but not stored momentum");
        terrain.walls.clear();step();
        check(std::abs(actor.position[0]-blocked-x*.95f*.95f*.95f)<.001f,"glide survives the blocked visit");
        step();
        check(actor.package_frame==3&&actor.rush_momentum==BattleMvpVec{}&&actor.strike_speed==30&&
              std::abs(actor.position[0]-blocked-x*.95f*.95f*.95f*1.95f)<.001f,"mark moves once then replaces glide");
        auto aerial=std::make_shared<BorgGameplayProfile>();
        auto rules=momentum_text;
        rules.replace(rules.find("|grounded|"),10,"|airborne|");
        check(borg_read_gameplay_profile(rules,aerial.get(),&error),"air momentum binding");
        c.packages[0]=aerial;
        GamePadState takeoff;takeoff.b=true;
        start(0);step(0,0,takeoff);
        const auto height=actor.position[1];
        check(height>0&&height!=actor.vertical_speed,"jump has distinct displacement and outgoing speed");
        step(BorgBattleInputs::x);
        check(!actor.grounded&&!actor.vertical_speed&&!actor.takeoff_ticks&&actor.rush_momentum[1]==height*.95f&&
              std::abs(actor.position[1]-height*1.95f)<.001f,"air entry uses the preceding rise before gravity");
        step();
        check(!actor.vertical_speed&&std::abs(actor.position[1]-height*(1.95f+.95f*.95f))<.001f,
              "windup damps the same vertical momentum independently of thrust speed");
    }
    const auto flight_rules=std::string(text)+
        "move=dive|b|15|airborne|24|1:2\nfull-body-action=dive\nrange=dive|400\n"
        "pose-segment=dive|0|1:2|0|hold|2\npose-segment=dive|20|0:2|0|hold|3\n"
        "air-strike=dive|1|2560|6|10|40|120|0.25|0.92|0.95|4|11|15|0.8|40|100|1\n"
        "melee=dive|6|7|10|5|0|10|20\nmelee-window=dive|13|14|10|5|0|10|20\n"
        "swing-volume=dive|6|7|sphere|0|0|0|90|0|0|0|100\n"
        "swing-volume=dive|13|14|sphere|0|0|0|90|0|0|0|100\n";
    auto dive=std::make_shared<BorgGameplayProfile>();
    const bool dive_ok=borg_read_gameplay_profile(flight_rules,dive.get(),&error);
    check(dive_ok,error.c_str());
    c.packages[0]=dive;
    check(!w.start(c),"air strike requires declared stage bounds");
    GamePadState jump;jump.b=true;
    const auto ascend=[&](float distance){
        c.spawn[1].z=distance;start(0);step(0,0,jump);
        check(!w.actors()[0].grounded&&w.actors()[0].takeoff_ticks,"rising entry");
    };
    ascend(400);step(BorgBattleInputs::b);
    check(w.package_action(0).move==255,"planar reach alone cannot admit the strike");
    ascend(360);
    check(w.primary_melee(0,1),"near reticle uses the same airborne entry gate");
    check(!w.step({},false,&terrain,nullptr,nullptr,nullptr,
                  {BorgBattleInputs{BorgBattleInputs::b,0,0},{}},nullptr),"missing prior flight joint refuses");
    terrain.prior.matrices.resize(2);
    terrain.prior.matrices[1].at(1,3)=80;
    ascend(360);const float rise_height=w.actors()[0].position[1];
    step(BorgBattleInputs::b);
    check(w.package_action(0).move==2&&!w.actors()[0].joint_aim&&w.package_action(0).air_strike.aim.pitch>0&&
          w.actors()[0].socket_target.seat==1&&w.actors()[0].socket_target.generation==w.actor_generation(1)&&
          std::abs(w.actors()[0].position[1]-1.95f*rise_height)<.001f,
          "entry glides from the previous root, retains target and keeps pitch off the skeleton");
    step(0,0,left);advance(3);
    const auto z=w.actors()[0].position[2];
    check(w.package_action(0).frame==4&&!w.actors()[0].dash_ticks&&!terrain.samples,"flight holds before contact");
    step();check(w.package_action(0).frame==4&&w.actors()[0].position[2]>z+39,"travel continues at held frame");
    std::vector<u32> strikes;
    for(unsigned i=0;i<30&&w.package_action(0).move!=255;++i){
        step();
        if(const auto id=event(Event::Hit)){
            check(id==event(Event::MeleeArmed),"each swing hits on its own opening visit");
            strikes.push_back(id);
        }
    }
    check(strikes.size()==2&&strikes.front()!=strikes.back()&&w.actors()[1].health==210&&terrain.samples==2,
          "two posed windows have distinct contact tokens");
    check(w.package_action(0).move==255&&w.actors()[0].socket_target.seat==255&&w.actors()[0].grounded&&
          w.package_action(0).recovery_left==2,"floor waits for negative upper mark and clears retention");
    {
        // Stay above the flat fixture through the recovery-to-fall transition.
        const std::string drive="air-dash=0:7|0\nair-dash-drive=8|20|1|0.07|0\n"
            "air-dash-windup=0:8|0.5|2|2|2|2|2\nair-dash-recovery=0:9|5|0.99|0.1|5\n";
        const std::string bank="impact-record-bank=visual/impact.hsd\n";
        const std::string keys="air-dash-ring-key=1|38|0|1|1\nair-dash-ring-key=1|38|10|2|0\n";
        auto boosted=flight_rules;
        boosted.insert(boosted.find('\n',boosted.find("air-strike=")),"|boost");
        auto controls=drive+"air-dash-turn=0.5|push\nground-drive=10|12|20\ndash-back=0:4\ndash-left=0:5\n"
            "dash-right=0:6\nstep-dash=4|400|2000|30|20|0.2\n";
        for(auto dir:{"forward","back","left","right"})
            controls+=std::string("ground-dash-timing=")+dir+"|2|2|3,0,0\n";
        for(const auto& bad:{boosted,flight_rules+bank+keys,flight_rules+drive+keys,flight_rules+bank+drive+keys+keys,
                flight_rules+drive+"air-dash-turn=0.5|push\n",flight_rules+bank+drive+keys+"air-dash-ring-key=1|37|11|1|1\n",
                flight_rules+bank+drive+keys+"air-strike-ring-key=|1|38|11|1|1\n"}){
            BorgGameplayProfile invalid;
            check(!borg_read_gameplay_profile(bad,&invalid,nullptr),"dash ring, stance and push require qualified owners");
        }
        auto legacy=std::make_shared<BorgGameplayProfile>(),boost=std::make_shared<BorgGameplayProfile>();
        check(borg_read_gameplay_profile(flight_rules+drive,legacy.get(),nullptr),"legacy drive");
        const bool bound=borg_read_gameplay_profile(boosted+controls+bank+keys,boost.get(),&error);
        check(bound,error.c_str());
        GamePadState push;push.stick_x=-128;
        GamePadState trigger;trigger.l=true;
        c.packages[0]=legacy;
        ascend(300);step(0,0,push);
        const auto& actor=w.actors()[0];
        check(!actor.in_air_dash(),"analogue push needs an opt-in");
        step(0,0,trigger);step(BorgBattleInputs::b);
        check(actor.in_air_dash()&&w.package_action(0).move==255&&!w.primary_melee(0,1),
              "legacy strike remains excluded during dash");
        c.packages[0]=boost;
        constexpr BorgStepWay ways[]={{0,1},{1,1},{1,0},{1,-1},{0,-1},{-1,-1},{-1,0},{-1,1}};
        for(int j=0;j<8;++j){
            check(ways[j].air_heading(30000)==source_heading_wrap(30000+j*8192),"push heading wraps around view");
            GamePadState tilt;tilt.stick_x=-ways[j].side*127;tilt.stick_y=-ways[j].ahead*127;
            ascend(300);step(0,0,tilt);advance(2);
            check(actor.package_air_dash_windup&&actor.package_air_dash_windup->turn.body72==
                  source_heading_wrap(-32768+j*8192),"released push retains both axes through windup");
        }
        for(unsigned phase:{0u,2u,3u,11u,18u}){
            terrain.dash_samples=0;
            ascend(300);step(0,0,push);
            check(actor.package_air_dash_windup&&!actor.step_push.way&&!terrain.dash_samples,"push spent on windup");
            advance(phase);
            check(actor.in_air_dash()&&w.primary_melee(0,1),"timed dash and recovery retain close B eligibility");
            check((phase<3&&actor.package_air_dash_windup)||(phase==3&&actor.package_air_dash_speed)||
                  (phase>=11&&actor.package_air_dash_recovery&&actor.package_air_dash_recovery->falling==(phase==18)),
                  "windup, active drive, recovery and fall fixtures");
            check(terrain.dash_samples==unsigned(phase>=3),"only drive entry samples a dash joint");
            step(BorgBattleInputs::b);
            check(w.package_action(0).move==2&&!actor.in_air_dash()&&!actor.dash_ticks&&actor.socket_target.seat==1,
                  "air strike replaces timed dash and keeps the chosen opponent");
            check(terrain.dash_samples==unsigned(phase>=3),"a winning attack on the handoff skips the ring");
        }
        terrain.dash_samples=0;
        ascend(600);step(0,0,push);advance(2);
        check(!w.primary_melee(0,1)&&!terrain.dash_samples,"range gate remains active during windup");
        step(0,0,right);
        const auto& ring=w.strike_rings().front();
        const auto fixed=ring.basis;
        check(ring.visible()&&!ring.move&&!ring.age&&ring.owner==0&&ring.generation==w.actor_generation(0)&&
              fixed.at(1,3)==actor.position[1]+37&&fixed.at(0,3)==actor.position[0]&&
              std::abs(fixed.at(0,2)-actor.facing.x)<.001f&&std::abs(fixed.at(2,2)-actor.facing.z)<.001f&&
              !terrain.samples&&terrain.dash_samples==1,"placed dash ring uses post-turn travel and current joint");
        advance(10);
        check(ring.visible()&&ring.age==10&&ring.basis==fixed&&terrain.dash_samples==1,
              "no follow or repeat across the burst and recovery");
        step();check(!ring.visible()&&ring.generation,"hidden allocation still owned");
        step();check(!ring.generation,"dash ring released");
        terrain.dash_pose=false;
        ascend(300);step(0,0,push);advance(3);
        check(actor.package_air_dash_speed&&!ring.generation&&!terrain.samples,"unavailable dash pose cannot borrow a melee pose");
        terrain.dash_pose=true;
        step();check(!ring.generation,"no late retry");
        c.packages[0]=dive;
    }
    {
        using Phase=BorgAirStrikeState::Phase;
        auto leading=std::make_shared<BorgGameplayProfile>(),peer=std::make_shared<BorgGameplayProfile>();
        check(borg_read_gameplay_profile(flight_rules+"push-weight=1\npush-sphere=0|0|0|260|45\n",
                                         leading.get(),nullptr)&&
              borg_read_gameplay_profile(std::string(text)+"push-weight=1\npush-sphere=0|0|0|0|45\n",
                                         peer.get(),nullptr),"offset contact fixture");
        c.packages={leading,peer};
        ascend(360);step(BorgBattleInputs::b);step();
        const auto& action=w.package_action(0);
        const auto& actor=w.actors()[0];
        check(action.air_strike.phase==Phase::Approach&&!actor.touching_target.generation,"start outside contact");
        step();
        check(action.air_strike.phase==Phase::Approach&&actor.was_touching(actor.socket_target),
              "contact is published after the attacking actor's visit");
        step();
        check(action.air_strike.phase==Phase::Strike&&w.actors()[1].position[2]-actor.position[2]>240,
              "prior target solid ends the approach beyond the distance threshold");
        c.packages={dive,p};
    }
    // Capsule attack_start.rs and samurai_and_dragons.rs (MIT, see
    // third_party/capsule/LICENSE): jump for eight ticks, wait for the
    // landing stance, then issue a fresh press. Short custom clips here.
    auto landing=std::make_shared<BorgGameplayProfile>();
    const auto landing_rules=flight_rules+
        "landing-clip=0:9\nlanding-sequence=8\nmove=land-cut|b|25|grounded|20|1:4\n"
        "range=land-cut|500\nfull-body-action=land-cut\n"
        "landing-strike=land-cut|2560|60|20|2.5|1|50|150|0.95|0.5|10|13|-0.125\n"
        "melee=land-cut|9|12|10|5|0|10|30\nswing-volume=land-cut|9|12|sphere|0|0|40|90|0|0|0|100\n";
    const bool landing_ok=borg_read_gameplay_profile(landing_rules,landing.get(),&error);
    check(landing_ok,error.c_str());
    c.packages[0]=landing;
    const auto land=[&](float gap){
        c.spawn[1].z=gap;start(0);
        for(unsigned tick=0;tick<8;++tick)step(0,0,jump);
        for(unsigned tick=0;tick<200&&!w.actors()[0].grounded;++tick)step();
        check(w.actors()[0].grounded&&w.actors()[0].landing_ticks==11,"land enters after ground contact");
    };
    land(300);step(BorgBattleInputs::b);
    check(w.package_action(0).move==2&&!w.actors()[0].grounded&&!w.actors()[0].landing_ticks,
          "first transition check still attacks in air");
    land(450);step(0,0,right);
    check(w.actors()[0].position[0]==0&&w.primary_melee(0,1),"non-sliding landing and near reticle");
    step(BorgBattleInputs::b);
    const auto retained=w.actors()[0].socket_target;
    check(w.package_action(0).move==3&&retained.seat==1&&!w.actors()[0].landing_ticks,"landing strike replaces land");
    step(0,0,left);
    check(!w.package_action(0).frame&&!w.actors()[0].movement_speed&&w.actors()[0].socket_target==retained,
          "held opening keeps the original target and ignores new movement input");
    step();check(w.package_action(0).frame==1&&std::abs(w.actors()[0].position[2]-47.5f)<.001f,
                 "first driven travel after alignment");
    advance(8);check(event(Event::Hit)&&w.actors()[1].health==220,"landing contact uses the shared swing pass");
    advance(11);check(w.package_action(0).move==255&&w.actors()[0].socket_target.seat==255&&terrain.samples==1,
                      "finish retires the one-shot swing and releases aim");
    land(450);advance(9);step(BorgBattleInputs::b);
    check(w.package_action(0).move==3,"last clip sample still admits landing");
    land(450);advance(10);step(BorgBattleInputs::b);
    check(w.package_action(0).move==1,"sequence over returns to ordinary melee");
    land(500);step();
    check(!w.primary_melee(0,1),"vertical offset keeps the body centre outside landing reach");
    step(BorgBattleInputs::b);
    check(w.package_action(0).move==255,"landing cannot fall through to an ordinary slide");
    land(300);step();step(0,0,jump);
    check(!w.actors()[0].grounded&&!w.actors()[0].landing_ticks,"jump leaves landing");
    land(300);step();GamePadState dash;dash.l=true;step(0,0,dash);
    check(w.actors()[0].dash_ticks&&!w.actors()[0].landing_ticks,"dash cancels landing");
    // Three poses timed like the step group but with a finite authored
    // window. The whole swing keeps its identity through renewals.
    const auto repeat_rules=std::string(text)+
        "move=spin|b|70|grounded|17|1:3\nfull-body-action=spin\nmelee=spin|2|15|10|5|0|10|8\n"
        "swing-volume=spin|2|15|capsule|1|0|0|5|0|0|150|30|6\n"
        "swing-volume=spin|2|15|capsule|2|0|0|5|0|0|150|30|6\n"
        "swing-volume=spin|2|15|sphere|1|0|0|0|0|0|0|90|6\n";
    auto spin=std::make_shared<BorgGameplayProfile>();
    const bool spin_ok=borg_read_gameplay_profile(repeat_rules,spin.get(),&error);
    check(spin_ok,error.c_str());
    for(const auto* suffix:{"0","128","6|6","-1"}){
        BorgGameplayProfile bad;
        auto invalid=repeat_rules;
        invalid.replace(invalid.rfind("|6\n")+1,1,suffix);
        check(!borg_read_gameplay_profile(invalid,&bad,nullptr),"invalid swing repeat");
    }
    BorgGameplayProfile invalid;
    check(!borg_read_gameplay_profile(std::string(text)+
        "swing-volume=charge|3|6|placed-sphere|1|0|0|0|0|0|0|25|6\n",&invalid,nullptr),
        "placed swings retain their own lifecycle");
    c.packages={spin,p};c.spawn[1].z=300;
    for(bool miss:{false,true}){
        terrain.offset=miss?600:300;
        start(BorgBattleInputs::b);
        u32 object=0;
        std::vector<unsigned> hits;
        for(unsigned frame=1;frame<=16;++frame){
            if(frame==5)terrain.offset=300;
            step();
            if(frame==2)object=event(Event::MeleeArmed);
            if(auto id=event(Event::Hit)){
                check(id==object,"renewals keep the swing identity");
                hits.push_back(frame);
            }
            if(frame==16)check(object&&event(Event::MeleeRetired)==object,"one retirement at the end");
        }
        check(hits==(miss?std::vector<unsigned>{5,8,9,14,15}:std::vector<unsigned>{2,3,8,9,14,15}),
              "repeat counter runs whether the first contact landed or missed");
    }
    terrain.valid=false;start(BorgBattleInputs::b);advance(2);
    check(event(Event::MeleeRefused),"repeating swing refuses absent pose");
    terrain.valid=true;advance(14);
    check(terrain.samples==1&&w.actors()[1].health==250,"renewals cannot restart a refused group");
    auto guarded=std::make_shared<BorgGameplayProfile>();
    const bool guarded_ok=borg_read_gameplay_profile(repeat_rules.substr(0,repeat_rules.find("swing-volume=spin"))+
        "swing-volume=spin|2|15|sphere|1|0|0|0|0|0|0|90|6\n",guarded.get(),&error);
    check(guarded_ok,error.c_str());
    c.packages={guarded,defender};
    check(w.start(c,&terrain),"repeat against guard");
    step(BorgBattleInputs::b,BorgBattleInputs::x);advance(2);
    check(std::any_of(w.package_events().begin(),w.package_events().end(),[](auto e){return e.kind==Event::GuardBroken;}),
          "first strike spent on the guard");
    advance(5);check(w.actors()[1].health==250,"broken guard covers the recipient until renewal");
    step();check(w.actors()[1].health==242&&event(Event::Hit),"renewal clears guard coverage");
    BorgSwingSample sample;CharacterWorldPose pose;pose.matrices.resize(3);
    const auto& charge=*p->moves[0].melee;
    pose.matrices[1].at(2,3)=300;
    check(sample.sample(charge,3,pose)&&sample.contact({0,0,250},100,5)&&!sample.contact({0,0,140},100,5),
          "rear sphere uses socket origin with root axes");
    pose.matrices[1].at(2,3)=0;
    check(sample.sample(charge,4,pose)&&sample.contact({0,0,140},100,5),"swept sphere catches crossing");
    sample={};pose.matrices[2].at(0,3)=300;
    const auto& cut=*p->moves[1].melee;
    check(sample.sample(cut,4,pose)&&sample.contact({0,0,50},100,10)&&
          sample.sample(cut,5,pose)&&!sample.contact({0,0,50},100,10)&&sample.contact({300,0,90},100,10),
          "individual sphere end leaves posed capsule live");
}
