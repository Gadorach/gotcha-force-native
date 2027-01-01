#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/native_battle_mvp.hpp"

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
    geometry();world_pairs();
}
