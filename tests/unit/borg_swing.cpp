#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/native_battle_mvp.hpp"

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
    f32 offset=220;
    mutable unsigned samples=0;
    CharacterWorldPose prior;
    const CharacterWorldPose* previous_reaction_pose(const NativeBattleMvp&,unsigned)const override{
        return prior.matrices.empty()?nullptr:&prior;
    }
    bool height(f32,f32,f32,f32* out)const override{*out=0;return true;}
    bool swing_contact_pose(const NativeBattleMvp& w,unsigned seat,CharacterWorldPose* out)const override{
        ++samples;
        if(!valid)return false;
        const auto& actor=w.actors()[seat];
        out->matrices.assign(3,mat4_translation(actor.position.data()));
        out->matrices[1].at(2,3)+=offset;
        out->matrices[1].at(1,3)+=50;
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
