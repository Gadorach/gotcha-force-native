#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/native_battle_mvp.hpp"
#include "tests/unit/projectile_grid_fixture.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"push: %s\n",why);std::abort();}
}
const std::string base=R"(GFBORG-GAMEPLAY 1
variant=normal
health=250
movement=grounded-v1|5|13|15
rig-prefix=body.prefix
pose-profile=body.pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
move=cut|b|10|grounded|12|1:0
melee=cut|4|6|40|5|0|10|20
)";
const std::string sphere="push-sphere=1|0|0|0|30\n";
const std::string capsule="push-capsule=1|0|-20|0|0|20|0|30\n";
std::shared_ptr<const BorgGameplayProfile> profile(const std::string& extra){
    auto p=std::make_shared<BorgGameplayProfile>();std::string error;
    const auto ok=borg_read_gameplay_profile(base+extra,p.get(),&error);
    check(ok,error.c_str());return p;
}
struct Stage:IBattleMvpTerrain {
    bool supported=true,valid=true;
    std::vector<StageBodyPartition> walls;
    std::span<const StageBodyPartition> body_partitions()const override{return walls;}
    bool height(f32,f32,f32,f32* y)const override{*y=0;return true;}
    bool supports_push_pose()const override{return supported;}
    bool push_contact_pose(const NativeBattleMvp& world,unsigned i,CharacterWorldPose* out)const override{
        out->matrices.assign(2,mat4_translation(world.actors()[i].position.data()));
        return valid;
    }
};
void geometry(){
    for(const auto& bad:std::vector<std::string>{
        sphere,"push-weight=1\n","push-weight=1\npush-weight=2\n"+sphere,
        "push-weight=nan\n"+sphere,"push-weight=-1\n"+sphere,
        "push-weight=1\npush-sphere=32|0|0|0|1\n","push-weight=1\npush-sphere=0|0|0|0|0.1\n",
        "push-weight=1\npush-capsule=2|0|10|0|0|10|0|20\n"}){
        BorgGameplayProfile p;
        check(!borg_read_gameplay_profile(base+bad,&p,nullptr),"malformed body");
    }
    const auto light=profile("push-weight=1\n"+sphere);
    const auto heavy=profile("push-weight=3\n"+sphere);
    const auto leg=profile("push-weight=1\n"+capsule);
    const auto fixed=profile("push-weight=50000\n"+capsule);
    const auto pair=[](const auto& left,const auto& right,BattleMvpVec point){
        BorgPushPass pass;CharacterWorldPose p;p.matrices.resize(2);
        check(pass.sample(0,*left,{},p),"sample first");
        p.matrices[1]=mat4_translation(point.data());
        check(pass.sample(1,*right,point,p)&&pass.separate(),"separate");
        return pass;
    };
    const auto split=pair(light,heavy,{40,0,0});
    check(split.motion.slots[0].position[0]==-15&&split.motion.slots[1].position[0]==45&&
          split.bodies[0].contacts==2&&split.bodies[1].contacts==1,"mass-weighted sphere push");
    const auto coincident=pair(light,light,{});
    check(coincident.motion.slots[0].position[0]==-30&&coincident.motion.slots[1].position[0]==30,
          "coincident spheres choose +X");
    for(const auto& a:{light,leg})for(const auto& b:{light,leg}){
        const auto hit=pair(a,b,{0,0,50});
        check(hit.motion.slots[0].position[2]==-5&&hit.motion.slots[1].position[2]==55,
              "sphere, capsule, reversed and parallel pairs");
        check(!pair(a,b,{0,0,60}).bodies[0].contacts,"touching at exactly the combined radius is clear");
    }
    check(!pair(leg,light,{0,80,0}).bodies[0].contacts,"projection clamps to the near endpoint");
    const auto endpoint=pair(light,fixed,{0,70,0});
    check(endpoint.motion.slots[0].position[1]==-10&&!endpoint.motion.slots[1].moved1dd&&
          endpoint.bodies[1].contacts==1,"a heavy target can touch without moving");
    const auto centred=pair(light,leg,{});
    check(centred.bodies[0].contacts&&!centred.motion.slots[0].moved1dd,
          "sphere on capsule axis has a contact but no normal");
    const auto repeated=pair(profile("push-weight=1\n"+sphere+sphere),light,{0,0,50});
    check(repeated.motion.slots[0].position[2]==-5,"the second pair sees both earlier corrections");
    BorgPushPass pass;CharacterWorldPose p;p.matrices.resize(2);
    p.matrices[1].at(1,1)=.01f;
    check(pass.sample(0,*light,{},p)&&!pass.bodies[0].count,"degenerate matrix does not register a body");
    p.matrices[1]=Mat4{};
    check(pass.sample(2,*light,{},p,4)&&!pass.bodies[2].count&&pass.sample(3,*heavy,{},p,2,60)&&
          pass.bodies[3].count==1,"only solid suppression removes a push part; damage protection is separate");
    p.matrices.resize(1);
    check(!pass.sample(1,*light,{},p),"missing joint is not a fabricated miss");
}
void stage_contacts(){
    const std::string rules="stage-body=-5|7500|175\nwall-sphere=root|0|60|0|60\n";
    for(const auto& bad:std::vector<std::string>{
        "stage-body=-5|7500|175\n","wall-sphere=root|0|60|0|60\n",rules+"stage-body=-5|7500|175\n",
        "stage-body=-5|7500|0\nwall-sphere=root|0|60|0|60\n",
        rules+"wall-sphere=32|0|0|0|10\n",rules+"wall-sphere=root|10|0|0|10\n",
        rules+"wall-sphere=1|0|60|0|250\n",rules+"wall-sphere=1|0|10|0|0\n"}){
        BorgGameplayProfile p;
        check(!borg_read_gameplay_profile(base+bad,&p,nullptr),"malformed wall sphere");
    }
    struct Room:Stage {
        std::array<StihGrid,3> grids;
        bool neutral_chain_stage(CharacterMovementStaticGround* ground,StageProjectileBounds* bounds)const override{
            ground->grids={&grids[0],&grids[1],&grids[2]};
            ground->parameters={-500,500,500,0,-.5f,500,-500,true};
            *bounds={{0,499,0,499,500,true},500,true};
            return true;
        }
    } room;
    NativeBattleMvp w;BattleMvpConfig c;
    c.packages={profile(rules),profile("")};c.spawn={BattlePoint{220,100},BattlePoint{50,100}};
    check(!w.start(c,&room),"bounds alone do not supply stage geometry");
    for(unsigned i=0;i<3;++i){
        auto bytes=projectile_grid_fixture::grid(i==1?100:0,i==1);
        if(i==2)challenge_battle_spawn_fixture::p32(bytes,44,0xffffffffu);
        check(room.grids[i].load({bytes.data(),bytes.size()},nullptr),"room layer");
    }
    c.packages[0]=profile(rules+
        "ground-drive=5|10|20\ndash-back=0:4\ndash-left=0:5\ndash-right=0:6\n"
        "step-dash=4|400|2000|30|20|0.2\n"
        "ground-dash-timing=forward|2|4|0,0,0\nground-dash-timing=back|2|4|0,0,0\n"
        "ground-dash-timing=left|2|4|0,0,0\nground-dash-timing=right|2|4|0,0,0\n");
    check(w.start(c,&room),"wall step");
    NativeBorgMovementFrame view;
    check(native_borg_movement_frame({-1,0},&view),"view faces the test wall");
    GamePadState pad;pad.l=pad.dpad_up=true;
    for(unsigned i=0;i<5;++i)check(w.step({pad,{}},false,&room,nullptr,&view),"step into wall");
    const auto& body=w.actors()[0];
    check(body.stage_contact.wall&&body.position[0]==160&&body.stepping(*c.packages[0])&&
          !body.touching_target.generation,"stage wall keeps the actor out while the step clock continues");
    for(unsigned i=0;i<12;++i)check(w.step({},false,&room),"step rest");
    check(!body.dash_ticks&&!body.package_dash_frame,"wall contact does not stall recovery");
    c.packages[0]=profile(rules+
        "move=thrust|x|20|grounded|15|1:0\nfull-body-action=thrust\n"
        "pose-segment=thrust|0|1:0|0\npose-segment=thrust|10|1:1|0\n"
        "melee-sphere=thrust|3|6|1|0|1|25\n"
        "swing-volume=thrust|3|6|placed-sphere|1|0|0|0|0|0|0|25\n"
        "rush=thrust|3|4|100|3|0.5|8|0.25|3|0.9|2|15|0.95\nrush-pass-bodies=thrust\n");
    c.spawn[0]={180,100};
    check(w.start(c,&room),"thrust into wall");
    check(w.step({},false,&room,nullptr,nullptr,nullptr,{BorgBattleInputs{BorgBattleInputs::x,0,0},{}},nullptr),
          "thrust entry");
    for(unsigned i=0;i<4;++i)check(w.step({},false,&room),"thrust travel");
    check(body.rush_pass_bodies&&body.stage_contact.wall&&!body.stage_contact.wall_pushes&&
          body.position[0]==160&&!body.touching_target.generation,"body pass still tests the fast wall crossing");
    // Give the static solid pass a higher floor than the native motion
    // adapter. With no contact it must leave the original height alone.
    auto raised=projectile_grid_fixture::grid(55);
    check(room.grids[0].load({raised.data(),raised.size()},nullptr),"raised floor");
    c.packages[0]=profile(rules);c.spawn[0]={200,100};
    check(w.start(c,&room)&&w.step({},false,&room)&&body.position[1]==0,"no solid, no post-solid lift");
    auto low=projectile_grid_fixture::grid(110);
    using challenge_battle_spawn_fixture::p32;
    p32(low,56+3*4,f32_to_bits(500));p32(low,56+5*4,0);
    p32(low,56+6*4,0);p32(low,56+8*4,f32_to_bits(500));
    p32(low,56+10*4,f32_to_bits(-1));p32(low,56+12*4,f32_to_bits(110));
    check(room.grids[2].load({low.data(),low.size()},nullptr),"low ceiling");
    check(w.step({},false,&room)&&body.stage_contact.ceiling&&body.stage_contact.press==10&&
          body.position[1]==55&&body.solid_floor_hold==2&&!body.landing_ticks&&body.vertical_speed==0,
          "downward push uses the declared floor query height and sets hold without a landing");
    p32(low,44,0xffffffffu);
    check(room.grids[2].load({low.data(),low.size()},nullptr)&&w.step({},false,&room)&&body.solid_floor_hold==1&&
          w.step({},false,&room)&&body.solid_floor_hold==0,"subsequent visits consume the hold");
}
void world_pairs(){
    Stage stage;
    const auto body=profile("push-weight=1\npush-sphere=1|0|0|0|50\n");
    NativeBattleMvp w;BattleMvpConfig c;
    c.packages={body,body};c.spawn={BattlePoint{},BattlePoint{0,90}};
    check(!w.start(c),"paired poses require a provider");
    stage.supported=false;check(!w.start(c,&stage),"height alone does not authorize poses");
    stage.supported=true;check(w.start(c,&stage),"body duel");
    Stage other;check(!w.step({},false,&other)&&!w.tick(),"provider identity is bound to the round");
    auto tick=[&](GamePadState pad={}){
        check(w.step({pad,{}},false,&stage),"duel visit");
    };
    tick();
    const auto& a=w.actors()[0];const auto& b=w.actors()[1];
    check(a.position[2]==-5&&b.position[2]==95&&a.was_touching({1,1,0})&&b.was_touching({0,1,0})&&
          !a.was_touching({1,2,0})&&!a.was_touching({2,1,0})&&!a.movement_speed&&!b.movement_speed,
          "the contact belongs to these physical targets, separate from locomotion");
    tick();check(!a.touching_target.generation&&!b.touching_target.generation,"clear on next pair pass");
    GamePadState forward;forward.dpad_down=true;
    tick(forward);check(a.movement_speed>0&&a.position[2]>-5&&b.position[2]>95&&a.was_touching({1,1,0}),
                       "paired bodies split movement at the posed radius");
    stage.valid=false;check(!w.step({},false,&stage)&&!w.ready(),"pose loss refuses the visit");
    stage.valid=true;
    c.packages[1]=profile("");
    check(w.start(c),"one opt-in retains legacy contact");
    for(unsigned i=0;i<8;++i)tick(forward);
    check(a.position[2]>5.9f&&a.position[2]<=6&&!a.touching_target.generation,"native blocker cannot set contact bit");
    c.packages[1]=body;c.spawn[1].z=200;
    stage.walls.push_back({"wall",-100,43,100,50,true});
    check(w.start(c,&stage),"wall fixture");tick(forward);tick(forward);
    check(a.position[2]<=1&&!a.touching_target.generation,"a wall is not the target");
    stage.walls.clear();
    c.declared_actors=3;c.teams_declared=true;c.teams={0,1,0};
    c.packages[2]=body;c.spawn[2]={90,0};
    check(w.start(c,&stage)&&w.step_roster(std::array<GamePadState,3>{},std::array<BorgBattleInputs,3>{},false,&stage),
          "three solid bodies");
    check(a.position[0]==-5&&w.actors()[2].position[0]==95&&!a.touching_target.generation,
          "an allied bystander pushes without satisfying reach");
}
}
int main(){
    geometry();world_pairs();stage_contacts();
}
