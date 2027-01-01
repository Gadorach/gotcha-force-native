#include <cstdio>
#include <cstdlib>
#include <bit>
#include <filesystem>
#include <fstream>
#include "engine/gameplay/native_battle_mvp.hpp"
#include "engine/gameplay/borg_movement_audio.hpp"
#include "engine/gameplay/character_pose.hpp"

namespace {
using namespace gf;
constexpr std::string_view player=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
stock=primary|2|12
projectile=shot|beam|1|60|0|0|0|8|30|19|ignore-floor
projectile=twin|bullet|2|30|5|1|0.06|8|30|10|stop-on-floor
on-hit=twin|walk-speed|25|3
move=b-shot|b|10|any|4|0:4
move=x-volley|x|20|grounded|6|0:5
release=b-shot|2|primary|1|shot
release=x-volley|2|primary|1|twin
release=x-volley|4|none|0|shot
)";
constexpr std::string_view target=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=stationary-v1
health=500
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
)";
void check(bool ok,const char* name){
    if(!ok){std::fprintf(stderr,"Borg API: %s\n",name);std::abort();}
}
std::shared_ptr<const BorgGameplayProfile> parse(std::string_view text){
    BorgGameplayProfile p;std::string error;
    if(!borg_read_gameplay_profile(text,&p,&error)){std::fputs(error.c_str(),stderr);std::abort();}
    return std::make_shared<const BorgGameplayProfile>(std::move(p));
}
void step_dash(){
    // Capsule stick_push.rs tests, adapted to signed local pad axes.
    BorgStickPush push;
    push.advance(0,.2777778f);push.advance(0,.7222222f);
    check(push.way==BorgStepWay{0,1},"thresholds are inclusive");
    push.spend();push.advance(0,1);
    check(!push.way,"one push per deflection");
    push.advance(0,.4166667f);push.advance(0,1);
    check(push.way==BorgStepWay{0,1},"release at the dead zone rearms");
    for(unsigned i=0;i<18;++i)push.advance(0,1);
    check(bool(push.way),"unspent push remains available");
    push.advance(0,1);check(!push.way,"unspent push expires");
    push={};push.advance(0,.5f);push.advance(0,.6f);push.advance(0,1);
    check(!push.way,"slow forward tilt walks");
    push={};push.advance(-.5f,0);push.advance(-.6f,0);push.advance(-1,0);
    check(push.way==BorgStepWay{1,0},"side push has an extra tick");
    push={};push.advance(0,.5f);push.advance(.8f,.8f);
    check(push.way==BorgStepWay{0,1},"only matching components survive");
    const std::string rows=std::string(player)+R"(ground-drive=6|11|20
dash-back=0:6
dash-left=0:7
dash-right=0:8
ground-dash-timing=forward|2|3|0,0,0
ground-dash-timing=back|2|3|0,0,0
ground-dash-timing=left|2|3|0,0,0
ground-dash-timing=right|2|3|0,0,0
step-dash=4|400|2000|30|20|0.2
move=spin|b|25|grounded|20|2:1
range=spin|600
pose-segment=spin|0|2:1|0|advance|2
pose-segment=spin|8|2:1|7
full-body-action=spin
step-strike=spin|1000|8|10|10|300|20|0.9|8|0.2|4|5|10
melee=spin|5|7|100|20|0|40|8
swing-volume=spin|5|7|sphere|1|0|0|0|0|0|0|90|4
)";
    BattleMvpConfig config;
    config.packages={parse(rows),parse(target)};
    config.spawn={BattlePoint{0,0},BattlePoint{0,-450}};
    const auto& spec=*config.packages[0]->step_dash;
    BorgStepState steering;
    steering.begin({1,1},0,0);
    steering.steer(spec,0,400,true,true);
    check(steering.lead==16384&&steering.heading==10922&&steering.facing<0&&
          steering.is_held({1,-1}),"side takes priority; mid-distance bend and lead");
    steering.steer(spec,0,399,false,true);
    check(steering.heading==11832,"close circling angle");
    steering.steer(spec,0,2000,false,true);
    check(steering.heading==12743,"far circling angle");
    steering.begin({0,1},0,0);
    steering.steer(spec,200,450,true,true);
    steering.steer(spec,500,399,false,true);steering.steer(spec,900,450,false,true);
    check(steering.heading==200,"crossing near threshold retains the last forward heading");
    const BorgBattleInputs press{1,1,0};
    for(unsigned held:{1u,3u,12u}){
        NativeBattleMvp world;
        check(world.start(config),"step dash profile");
        const unsigned drive=std::clamp(held+1,3u,5u);
        for(unsigned i=0;i<=drive+4;++i){
            GamePadState pad;
            if(i<held)pad.stick_y=-128;
            check(world.step({pad,{}},false),"step visit");
            const auto& a=world.actors()[0];
            if(i<drive)check(a.package_dash_frame==std::min(i,2u)&&a.movement_speed==20,
                             "direction hold and release both drive on their last tick");
            else if(i<drive+4)check(a.package_dash_frame==std::min(i-drive+3,5u)&&a.movement_speed==0,
                                    "root settle, then terminal wait");
            else check(!a.package_dash_frame&&!a.dash_ticks,"step ends while direction stays held");
            check(a.stepping(*config.packages[0])==(i<drive+1),"rest mark closes step before the clip ends");
        }
    }
    for(unsigned at:{0u,1u,3u,4u,5u}){
        NativeBattleMvp world;
        check(world.start(config),"step edge duel");
        for(unsigned i=0;i<=at;++i){
            GamePadState pad;
            if(!i){pad.dpad_up=true;pad.l=true;}
            check(world.step({pad,{}},false,nullptr,nullptr,nullptr,nullptr,
                             {i==at?press:BorgBattleInputs{},{}}),"step edge visit");
        }
        const auto& actor=world.actors()[0];
        // At visit four the previous stance still wins over the transition
        // into rest. The following press sees standing.
        check(actor.package_move==(at>=1&&at<=4?2:0),"entry stance selects normal, stepping or rest B");
        if(at==1)check(!actor.dash_ticks&&actor.position[2]==-20,"attack owns entry displacement");
    }
    for(bool jump:{false,true}){
        NativeBattleMvp world;
        check(world.start(config),"digital walk duel");
        GamePadState pad;pad.digital_stick=true;pad.stick_x=80;pad.stick_y=-80;
        check(world.step({pad,{}},false)&&!world.actors()[0].dash_ticks,"keyboard diagonal stays a walk");
        pad={};pad.dpad_up=true;pad.l=true;pad.b=jump;
        check(world.step({pad,{}},false,nullptr,nullptr,nullptr,nullptr,{press,{}})&&
              !world.actors()[0].dash_ticks&&world.actors()[0].grounded!=jump&&
              world.actors()[0].package_move==(jump?255:0),"jump then attack then step priority");
    }
}
void driven_chain(){
    // A short authored chain, with the actual target distinct from the
    // second fighter that becomes selected during the opening.
    const auto moves=parse(std::string(player)+R"(move=first|b|30|grounded|9|2:1
range=first|600
full-body-action=first
chain-strike=first|4096|6|10|1|1|60|150|1|0.5|0|0
combo-next=first|second|3
melee=first|2|3|100|20|0|40|8
swing-volume=first|2|3|sphere|1|0|0|0|0|0|0|90
move=second|b|25|grounded|6|2:2
range=second|600
chain-only=second
full-body-action=second
chain-strike=second|4096|0|20|1|1|60|150|1|0.5|0|0
melee=second|2|3|100|20|0|40|8
swing-volume=second|2|3|sphere|1|0|0|0|0|0|0|90
)");
    struct Shapes final:IBattleMvpTerrain {
        bool drop=false;
        bool height(f32,f32,f32,f32* out)const override{*out=0;return true;}
        bool target_anchor_point(const NativeBattleMvp& duel,unsigned seat,std::optional<BattleMvpVec>* out)const override{
            if(drop&&seat==1&&duel.tick()==5)out->reset();
            else *out=seat==1?BattleMvpVec{0,60,400}:BattleMvpVec{400,60,0};
            return true;
        }
    } shapes;
    const auto rival=parse(std::string(player)+"body-record=0\ntarget-anchor=7|3|0|1|0\n");
    BattleMvpConfig config;
    config.packages={moves,rival,rival};
    config.declared_actors=3;config.local_aim_cycle=config.teams_declared=true;
    config.teams={0,1,1};config.spawn={BattlePoint{0,0},BattlePoint{0,650},BattlePoint{800,0}};
    for(bool drop:{false,true}){
        shapes.drop=drop;
        NativeBattleMvp world;
        check(world.start(config,&shapes),"authored chain world");
        for(unsigned i=0;i<=11;++i){
            std::array<GamePadState,3> pads{};pads[0].dpad_right=true;
            std::array<BorgBattleInputs,3> input{};
            if(i==0||i==2)input[0].pressed=BorgBattleInputs::b;
            check(world.step_roster(pads,input,false,&shapes,{},nullptr,nullptr,nullptr,{},
                                    {nullptr,u8(i==3),{}}),"chain through target change");
            const auto& actor=world.actors()[0];
            const bool locked=i<11&&(!drop||i<5);
            check(world.aim_target_of(0)==(i<3?1:2)&&actor.socket_target.seat==(locked?1:255),
                  "link retains the original target; lost shape cannot rebind");
            check(actor.package_move==(i<5?2:i<11?3:255)&&actor.facing==BattlePoint{0,1}&&
                  std::abs(actor.position[0])<.001f,"entry, link and exit own movement");
            const float z=i<2?0.f:i<5?40.f*(i-1):120.f+(drop?30.f:14.f)*(i-5);
            check(std::abs(actor.position[2]-z)<.001f,"planar drive, stationary link and terminal travel");
        }
    }
}
void ground_walk(){
    const std::string row="ground-walk=10|9.5|9|8.5|8|12|0.0399999991|11|19|clear\n";
    const auto base=std::string(player)+row;
    const auto cycle=base+"walk-cycle=0|25\n";
    const auto timed=base+"walk-reselect=99|140\n";
    const auto selected=parse(timed);
    check(selected->walk_cycle&&selected->walk_cycle->reselect_after==99&&selected->walk_cycle->end==140,
          "timed walk preserves the full clip end");
    BorgGameplayProfile refused;
    {
        const std::string rules=base+"body-record=0\ntarget-anchor=7|3|0|1|0\n";
        const auto rig=parse(rules);
        check(rig->target_anchor&&rig->target_anchor->bone==3&&rig->target_anchor->descriptor==7,
              "preferred anchor uses a logical body joint");
        check(!borg_read_gameplay_profile(rules+"target-anchor=7|3|0|1|0\n",&refused,nullptr),"duplicate anchor");
        for(auto bad:{"target-anchor=32|3|0|1|0","target-anchor=1|32|0|1|0",
                      "target-anchor=7|3|0|1|0|0","target-anchor=7|3|0|1|0|1001",
                      "target-anchor=7|3|0|1|0|nan","target-anchor=7|3|0|1|0|30|30",
                      "target-anchor=1|0|0|4001|0","target-anchor=7|3|0|nan|0"})
            check(!borg_read_gameplay_profile(base+"body-record=0\n"+bad,&refused,nullptr),"invalid anchor");
        check(!borg_read_gameplay_profile(base+"target-anchor=7|3|0|1|0\n",&refused,nullptr),
              "preferred anchor requires record zero");
        struct Targets final:IBattleMvpTerrain {
            bool height(f32,f32,f32,f32* out)const override{*out=0;return true;}
            unsigned tick=0;
            bool drop=false;
            bool target_anchor_point(const NativeBattleMvp& world,unsigned seat,
                                     std::optional<BattleMvpVec>* out)const override{
                if(world.tick()!=tick||seat>1)return false;
                if(drop){out->reset();return true;}
                *out=BattleMvpVec{float(tick),80,seat?60.f:0.f};return true;
            }
        } provider,foreign;
        NativeBattleMvp duel;BattleMvpConfig config;
        config.spawn={BattlePoint{0,0},BattlePoint{0,500}};
        config.packages[0]=config.packages[1]=rig;
        check(!duel.start(config)&&duel.start(config,&provider)&&!duel.selected_target(0),
              "round starts without an invented previous shape");
        const auto round=duel.presentation_scope();
        GamePadState forward;forward.dpad_up=true;
        check(!duel.step({},false,&foreign)&&!duel.tick()&&duel.step({forward,{}},false,&provider),
              "only bound provider supplies anchors");
        const auto first=duel.selected_target(0);
        check(first&&first->target.id==BorgMeleeTargetId{1,1,8}&&first->distance()==100&&
              first->root==BattleMvpVec{}&&!duel.primary_melee(0,1),"shape XYZ before movement, ranged B remains ranged");
        const auto id=first->target.id;
        check(!duel.step({},false,&provider)&&duel.tick()==1&&duel.retained_target(round,id)->center64==first->target.center64,
              "stale provider refuses before time or registry mutation");
        provider.tick=1;
        check(duel.step({},false,&provider)&&duel.retained_target(round,id)->center64[0]==1&&
              !duel.retained_target(round,{1,2,8})&&!duel.retained_target(round,{1,1,9}),
              "retained reference refreshes only its own generation and descriptor");
        provider.tick=2;provider.drop=true;
        check(duel.step({},false,&provider)&&!duel.selected_target(0)&&!duel.retained_target(round,id),
              "unregistered target cannot inherit the previous point");
        provider.tick=0;provider.drop=false;
        GamePadState restart;restart.y=true;
        check(duel.step({restart,{}},false,&provider)&&!duel.tick()&&duel.step({},false,&provider)&&
              duel.selected_target(0)&&!duel.retained_target(round,id),"same seat in a new round rejects old scope");
    }
    {
        auto rules=cycle;
        rules.replace(rules.find("|beam|"),6,"|shuriken|");
        rules.replace(rules.find("|any|4|"),7,"|grounded|10|");
        const std::string aim="pose-walk-aim=b-shot|3:6|3:5|3:7|6|4|16|2048|18432\n";
        const std::string spin="projectile-spin-record=shot|15|100|-4096\n";
        const auto valid=rules+aim+spin+"pose-both=x-volley|3\n";
        auto bound=parse(valid);
        const std::string palette="projectile-team-material=shot|0|1\n";
        auto tinted=parse(rules+palette+spin);
        check(!bound->projectiles[0].record_look->team_material&&
              tinted->projectiles[0].record_look->team_material==std::array<u16,2>{0,1},
              "optional friendly and opposing material times resolve independent of line order");
        check(bound->projectiles[0].record_look->spin_y==-4096&&bound->moves[0].walk_aim->turn==2048&&
              bound->moves[1].both_blend==3,"signed record spin and lane policies");
        for(const auto& bad:{valid+aim,valid+spin,valid+"pose-both=b-shot|3\n",valid+"pose-both=x-volley|3\n",
                valid+palette+palette,rules+palette,valid+"projectile-team-material=missing|0|1\n",
                valid+"projectile-team-material=shot|0|256\n",valid+"projectile-team-material=shot|1|1\n",
                valid+"projectile-animation=shot|0.36|0|0\n",valid+"look=shot|10|1|2|3\n",
                rules+"pose-both=x-volley|6\n",rules+"pose-walk-aim=b-shot|3:6|3:5|3:7|6|10|16|2048|18432\n",
                rules+"pose-walk-aim=b-shot|3:6|3:5|3:7|6|4|16|2048|16383\n",
                rules+"projectile-spin-record=shot|15|100|0\n",rules+"projectile-spin-record=shot|15|100|-32769\n",
                cycle+spin,cycle+aim})
            check(!borg_read_gameplay_profile(bad,&refused,nullptr),"reject ambiguous action or spin binding");
        BattleMvpConfig config;config.spawn={BattlePoint{0,0},BattlePoint{0,-1400}};
        config.packages={bound,parse(target)};
        NativeBattleMvp firing,walking;
        check(firing.start(config)&&walking.start(config),"layered walking pair");
        std::array<GamePadState,2> pad{};
        for(unsigned n=0;n<62;++n){
            pad[0].dpad_up=n!=10&&n!=11;
            std::array<BorgBattleInputs,2> buttons{};
            if(n==7||n==28)buttons[0]={1,1,0};
            check(firing.step_roster(pad,buttons,false)&&walking.step(pad,false),"matching walk visits");
            const auto& a=firing.actors()[0];const auto& b=walking.actors()[0];
            check(a.position==b.position&&a.facing==b.facing&&a.velocity==b.velocity&&
                  bool(a.walk)==bool(b.walk)&&(!a.walk||a.walk->visits==b.walk->visits),
                  "throw leaves stop, restart and travel untouched");
            check(bool(a.walk_aim)==((n>=7&&n<17)||(n>=28&&n<38))&&
                  bool(a.walk_return)==((n>=17&&n<28)||(n>=38&&n<54)),"moving throw and interrupted return lifetime");
        }
        BorgGroundBlend phase{16,0};
        borg_ground_return_extend(phase,{19,3});
        check(phase.duration==16,"equal remaining duration keeps the requested return");
        borg_ground_return_extend(phase,{19,2});
        check(phase.duration==18,"longer lower blend extends the initial return by the excess plus one");
        config.packages[0]=parse(valid+"walk-stop=10|120\n");
        check(firing.start(config),"return to stopped lower lane");
        for(unsigned n=0;n<48;++n){
            pad[0].dpad_up=n<14;
            pad[0].dpad_down=n>=30;
            std::array<BorgBattleInputs,2> buttons{};
            if(n==7)buttons[0]={1,1,0};
            check(firing.step_roster(pad,buttons,false),"throw, release and reverse");
            const auto& a=firing.actors()[0];
            if(n>=17&&n<30)check(a.walk_idle&&a.walk_return&&a.walk_return->visits==n-17&&
                a.walk_return->duration==16,"upper returns to idle after a moving throw");
            if(n==30)check(a.walk&&a.walk_return&&a.walk_return->visits==13&&
                a.walk_return->duration==12+a.walk->duration+1,"mode 5 extends before advancing on reversal");
        }
    }
    for(const auto& text:{std::string(target)+row,base+row,base+"ground-drive=9|12|30\n",
            std::string(player)+"walk-stick=30\n",base+"walk-stick=0\n",base+"walk-stick=128\n",
            base+"walk-stick=30\nwalk-stick=30\n",
            base+"walk-stop=10|120\n",cycle+"walk-stop=0|120\n",cycle+"walk-stop=121|120\n",
            cycle+"walk-stop=1|8193\n",cycle+"walk-stop=1|0\n",cycle+"walk-stop=1|1\nwalk-stop=1|1\n",
            std::string(player)+"ground-walk=10|9|9|8|8|12|0.04|11|19|native\nwalk-cycle=0|25\nwalk-stop=10|120\n",
            std::string(player)+"walk-cycle=0|25\n",base+"walk-cycle=25|25\n",base+"walk-cycle=0|8193\n",
            timed+"walk-cycle=0|140\n",cycle+"walk-reselect=19|25\n",timed+"walk-reselect=99|140\n",
            base+"walk-reselect=0|140\n",base+"walk-reselect=18|140\n",base+"walk-reselect=99|99\n",
            base+"walk-reselect=99|8193\n",std::string(player)+"walk-reselect=99|140\n",
            base+"walk-cycle=0|25\nwalk-cycle=0|25\n",std::string(player)+"ground-walk=10|9|9|8|8|12|0|11|19|clear\n",
            std::string(player)+"ground-walk=10|9|9|8|8|12|0.04|19|11|clear\n",
            std::string(player)+"ground-walk=10|9|9|8|8|12|0.04|11|19|drift\n"})
        check(!borg_read_gameplay_profile(text,&refused,nullptr),"malformed walk or conflicting binding refused");
    BattleMvpConfig c;
    c.spawn={BattlePoint{0,0},BattlePoint{0,-1000}};
    c.packages={parse(cycle+"ground-drive=10|12|30\nwalk-stop=10|120\n"),parse(target)};
    const auto& spec=*c.packages[0]->ground_walk;
    for(int sector=0;sector<=4;++sector){
        BorgGroundWalkState test;
        check(test.request(spec,0,source_heading_wrap(-8192*sector))&&test.duration==u32(11+2*sector)&&
              test.speed==10-.5f*f32(sector),"signed sector and turn span");
    }
    NativeBattleMvp world;
    std::array<GamePadState,2> pads{};
    pads[0].dpad_up=true;
    check(world.start(c)&&world.step(pads,false),"admit walk");
    const auto& actor=world.actors()[0];
    check(actor.walk&&actor.walk->duration==11&&!actor.movement_speed&&!actor.walk->visits,
          "aligned request without displacement");
    check(world.step(pads,false)&&actor.walk&&actor.walk->sustained&&actor.movement_speed==10,
          "zero turn completes on first movement");
    check(world.step(pads,false)&&actor.velocity==BattlePoint{0,-12},"travel starts after completion");
    pads[0]={};pads[0].dpad_right=true;
    check(world.step(pads,false)&&actor.walk&&actor.walk->turn.rate7e==-655&&actor.velocity.x>0&&
          actor.velocity.z< -11,"steer by a signed fraction of remaining angle");
    pads[0]={};
    check(world.step(pads,false)&&!actor.walk&&!actor.movement_speed,"clear stop has no braking displacement");
    for(unsigned n=0;n<14;++n){
        if(n)check(world.step(pads,false),"stop step");
        check(actor.walk_idle&&actor.walk_idle->visits==n&&actor.walk_idle->duration==10&&
              !actor.movement_speed&&actor.walk_idle->frame({0,120})==n-unsigned(n>=10),"idle continues after stop blend");
    }
    pads[0].dpad_right=true;
    check(world.step(pads,false)&&actor.walk&&!actor.walk_idle,"walk retires the idle pose clock");
    pads[0]={};
    check(world.step(pads,false)&&actor.walk_idle,"short walk enters stop");
    pads[0].dpad_right=true;
    check(world.step(pads,false)&&actor.walk&&!actor.walk_idle,"early movement interrupts stop");
    {
        auto gated=c;
        gated.packages[0]=parse(cycle+"ground-drive=10|12|30\nwalk-stop=10|120\nwalk-stick=30\n");
        NativeBattleMvp test;
        const auto& local=test.actors()[0];
        NativeBorgMovementFrame camera;
        check(test.start(gated)&&native_borg_movement_frame({1,0},&camera),"rotated camera");
        for(int i=0;i<8;++i){
            GamePadState input;
            input.stick_x=3;input.stick_y=-19;
            input.dpad_up=i==0||i==1||i==7;
            input.dpad_down=i>=3&&i<=5;
            input.dpad_right=i>=1&&i<=3;
            input.dpad_left=i>=5&&i<=7;
            check(borg_walk_heading(input,30,16384)==source_heading_wrap(16384-i*8192),
                  "digital movement follows all eight camera-relative sectors despite stick drift");
        }
        auto visit=[&](int x,int y){
            std::array<GamePadState,2> input{};
            input[0].stick_x=x;input[0].stick_y=y;
            check(test.step(input,false,nullptr,nullptr,&camera),"routed stick visit");
        };
        visit(17,-24);
        check(!local.walk&&local.velocity==BattlePoint{},"radius squared 865 stays neutral");
        visit(18,-24);
        check(local.walk&&local.walk->heading==8192&&local.velocity==BattlePoint{},"radius 30 includes diagonal");
        visit(0,-128);
        check(local.walk&&local.movement_speed>0,"start turning");
        auto stopped=local.position;
        visit(0,-29);
        check(local.walk_idle&&!local.walk&&local.position==stopped&&!local.movement_speed,
              "residual stick stops even during the initial blend");
        visit(0,-1);
        check(local.walk_idle&&local.walk_idle->visits==1&&local.position==stopped,
              "residual input cannot re-enter through ground-drive");
        visit(5,-30);
        check(local.walk&&!local.walk->visits&&local.walk->heading==16384&&local.position==stopped,
              "restart selects the camera octant with no retained displacement");
        visit(0,-127);
        check(local.walk&&local.velocity.x==local.walk->speed&&local.velocity.z==0,"entry pace on first movement");
        gated.packages[1]=gated.packages[0];
        std::array<GamePadState,2> pair{};
        pair[1].stick_y=-19;
        const auto& peer=test.actors()[1];
        check(test.start(gated)&&test.step(pair,false)&&peer.walk,"world-space duel command bypasses local stick gate");
        const auto peer_visit=[&]{
            return test.step_roster(pair,std::array<BorgBattleInputs,2>{},false,nullptr,{},nullptr,
                                    nullptr,nullptr,{},BattleMvpLocalRosterInput{&camera});
        };
        check(test.start(gated)&&peer_visit()&&!peer.walk,"peer camera uses local stick threshold");
        pair[1].stick_y=-30;
        check(peer_visit()&&peer.walk&&peer.walk->heading==16384,"peer camera controls its own walk heading");
    }
    check(world.start(c)&&!actor.walk&&world.step(pads,false)&&actor.walk&&actor.walk->duration==15,
          "restart and right-angle request");
    pads[0]={};pads[0].dpad_down=true;
    for(unsigned n=1;n<=16;++n)
        check(world.step(pads,false)&&actor.walk&&actor.velocity==BattlePoint{9,0}&&
              actor.walk->sustained==(n==16),"turn retains travel through signed division remainder");
    pads[0].l=true;
    check(world.step(pads,false)&&actor.dash_ticks&&!actor.walk,"dash takes ownership of travel");
    pads[0]={};pads[0].dpad_up=true;
    check(world.start(c)&&world.step(pads,false)&&actor.walk,"restart re-requests walk");
    pads[0].b=true;
    check(world.step(pads,false)&&!actor.grounded&&!actor.walk,"jump retires walk");
    const auto damp=std::string(player)+"ground-walk=6|5.5|5|4.5|4|12|0.0333|11|19|damp\n";
    const auto tail=damp+"walk-reselect=99|140\nidle-wrap=end-exclusive\nwalk-stop=10|65\n";
    const std::string brake="walk-brake=100|10|0.959999979\n";
    for(const auto& invalid:{damp,tail,tail+brake+brake,tail+"walk-brake=99|10|0.96\n",
            tail+"walk-brake=100|40|0.96\n",tail+"walk-brake=100|10|1\n",tail+"walk-brake=100|10|0\n",
            timed+brake,damp+"walk-cycle=0|140\nidle-wrap=end-exclusive\nwalk-stop=10|65\n"+brake,
            damp+"walk-reselect=99|140\nwalk-stop=10|65\n"+brake})
        check(!borg_read_gameplay_profile(invalid,&refused,nullptr),"invalid damped stop refused");
    c.packages[0]=parse(tail+brake);
    pads[0]={};pads[0].dpad_up=true;
    check(world.start(c)&&world.step(pads,false)&&world.step(pads,false)&&world.step(pads,false)&&
          actor.walk&&actor.walk->speed==12,"walk before brake");
    pads[0]={};
    f32 speed=12;
    for(unsigned n=0;n<=42;++n){
        if(n)speed*=.96f;
        if(n==42)speed=0;
        const f32 before=actor.position[2];
        check(world.step(pads,false)&&!actor.walk&&!actor.walk_idle&&actor.walk_brake&&
              actor.walk_brake->visits==std::min(n,41u)&&actor.walk_brake->speed==speed&&actor.position[2]==before-speed,
              "brake retains initial speed, damps before motion and stops on completion");
    }
    check(world.step(pads,false)&&!actor.walk_brake&&actor.walk_idle&&!actor.walk_idle->visits&&
          !actor.movement_speed,"completed brake requests idle");
    pads[0].dpad_right=true;
    check(world.step(pads,false)&&actor.walk&&!actor.walk_idle,"restart from idle");
    pads[0]={};
    check(world.step(pads,false)&&actor.walk_brake&&actor.walk_brake->speed==5&&actor.velocity==BattlePoint{5,0},
          "release during turn preserves the requested travel direction and entry speed");
    pads[0].dpad_up=true;
    check(world.step(pads,false)&&actor.walk&&!actor.walk_brake&&!actor.movement_speed,"fresh walk interrupts brake");
    pads[0]={};
    check(world.step(pads,false)&&actor.walk_brake,"second brake");
    pads[0].b=true;
    check(world.step(pads,false)&&!actor.grounded&&!actor.walk_brake,"jump interrupts brake");
    const auto stages=damp+"walk-cycle=25|65\nidle-wrap=end-exclusive\nwalk-stop=10|127\n";
    const std::string part="walk-brake-clip=0:21|25|10|60|0.959999979\n";
    for(const auto& invalid:{tail+part,stages+part+part,stages+brake+part,stages+"walk-brake-clip=0:21|10|10|60|0.96\n",
            stages+"walk-brake-clip=0:21|25|10|127|0.96\n",stages+"walk-brake-clip=0:21|25|10|10|0.96\n",
            stages+"walk-brake-clip=0:128|25|10|60|0.96\n",stages+"walk-brake-clip=0:21|25|10|60|1\n"})
        check(!borg_read_gameplay_profile(invalid,&refused,nullptr),"invalid separate brake refused");
    c.packages[0]=parse(stages+part);
    pads[0]={};pads[0].dpad_up=true;
    check(world.start(c)&&world.step(pads,false)&&world.step(pads,false)&&world.step(pads,false),"walk into stop clip");
    pads[0]={};
    speed=12;
    for(unsigned n=0;n<=88;++n){
        if(n)speed*=.96f;
        if(n==88)speed=0;
        check(world.step(pads,false)&&actor.walk_brake&&actor.walk_brake->idle_wait==(n>=27)&&
              actor.walk_brake->done==(n==88)&&actor.walk_brake->speed==speed&&!actor.walk_idle,
              "damping continues across the idle wait until the terminal check");
    }
    check(world.step(pads,false)&&actor.walk_idle&&!actor.walk_idle->visits&&!actor.walk_brake,
          "return to neutral after separate stop program");
}
void opening_pose(){
    const auto baseline=parse(player);
    const auto wrapped=parse(std::string(player)+"idle-wrap=end-exclusive\n");
    check(!baseline->idle_wrap_end_exclusive&&wrapped->idle_wrap_end_exclusive,"explicit idle sample period is independent of AObj admission");
    BorgGameplayProfile refused;
    for(const auto& text:{std::string(player)+"idle-wrap=inclusive\n",
                          std::string(player)+"idle-wrap=end-exclusive\nidle-wrap=end-exclusive\n",
                          std::string(target)+"idle-wrap=end-exclusive\n"}){
        check(!borg_read_gameplay_profile(text,&refused,nullptr),"unsupported or duplicate idle wrap refused");
    }
    const std::string keyed="idle-joint-translation-scale=0:0|1|0.92300928\n";
    const auto retarget=parse(std::string(player)+keyed);
    check(!baseline->idle_joint_translation_scale&&retarget->idle_joint_translation_scale&&
          retarget->idle_joint_translation_scale->joint==1&&f32_to_bits(retarget->idle_joint_translation_scale->factor)==0x3F6C4A56u,
          "a decimal opt-in retains the exact binary32 joint scale");
    auto canary=*baseline;
    for(const auto& text:{std::string(player)+keyed+keyed,
                         std::string(player)+"idle-joint-translation-scale=0:1|1|0.92300928\n",
                         std::string(player)+"idle-joint-translation-scale=0:0|0|0.92300928\n",
                         std::string(player)+"idle-joint-translation-scale=0:0|1|nan\n",
                         std::string(player)+"idle-joint-translation-scale=0:0|1|2.1\n",
                         std::string(player)+"body-record=0\nanimated-translation-percent=92\n"+keyed,
                         std::string(target)+keyed}){
        check(!borg_read_gameplay_profile(text,&canary,nullptr)&&!canary.idle_joint_translation_scale,
              "wrong clip, root, range, duplicate, static role or mixed retarget refused transactionally");
    }
    HsdBoneMotionSample sample;
    sample.bones.resize(3);
    auto& joint=sample.bones[1];
    joint.present=kCharacterKeyedXyz|(1u<<1)|(1u<<8);
    joint.value[5]=-2;joint.value[6]=10;joint.value[7]=4;joint.value[1]=.5f;joint.value[8]=1;
    sample.bones[2]=joint;
    check(character_pose_scale_joint_translation(sample,1,.5f)&&
          joint.value==std::array<f32,11>{0,.5f,0,0,0,-1,5,2,1,0,0}&&
          sample.bones[2].value[6]==10,"joint scale leaves rotation, scale and other joints alone");
    joint.present&=~(1u<<6);
    const auto before=joint.value;
    check(!character_pose_scale_joint_translation(sample,1,.5f)&&joint.value==before,
          "missing keyed axis cannot scale the bind fallback or leave a partial sample");
    BattleMvpConfig c;c.spawn={BattlePoint{450,300},BattlePoint{150,300}};
    c.packages={wrapped,parse(target)};
    NativeBattleMvp world;
    check(world.start(c)&&world.actors()[0].facing==BattlePoint{-1,0}&&!world.actors()[0].package_opening_idle_frame,
          "omitted opening pose still faces the default opponent");
    c.opening_pose[0]={0,9};
    check(world.start(c)&&world.actors()[0].facing==BattlePoint{0,1}&&world.actors()[0].aim_facing==BattlePoint{-1,0}&&
          world.actors()[0].package_opening_idle_frame==9,"spawn body heading and animation seed do not replace target aim");
    check(world.step({},false)&&world.actors()[0].facing==BattlePoint{0,1}&&world.aim_target_of(0)==1,
          "neutral target tracking does not force the declared heading");
    auto invalid=c;invalid.opening_pose[2].heading=0;
    check(!world.start(invalid)&&world.tick()==1,"out-of-round actor pose refuses without a partial restart");
    invalid=c;invalid.opening_pose[1].idle_frame=0;
    check(!world.start(invalid),"opening pose does not activate a stationary package pose clock");
    invalid=c;invalid.opening_pose[0].idle_frame=kBattleOpeningIdleFrameMax+1;
    check(!world.start(invalid),"in-memory phase input uses the same budget");
}
void ground_pose_profile(){
    const std::string base(player);
    const std::string policy="ground-pose=flat-legs-v1|15.86|40|10\n";
    const std::string leg="ground-leg=14|15|16|-2|3|1|2|3\n";
    const auto good=parse(base+policy+leg+"ground-leg=17|18|19|-2|3|1|2|3\n");
    check(good->ground_pose&&good->ground_pose->clearance==15.86f&&good->ground_legs.size()==2&&
          good->ground_legs[0].primary==-2,"bounded ground pose and signed logical leg parameters");
    BorgGameplayProfile out;
    for(const auto& text:{base+leg,base+policy,base+policy+policy+leg,base+policy+leg+leg,
                          base+policy+"ground-leg=14|17|14|-2|3|1|2|3\n",
                          base+policy+"ground-leg=14|15|16|-2|2|1|2|3\n",
                          base+policy+"ground-leg=14|15|16|-2|3|0|2|3\n",
                          base+"ground-pose=flat-legs-v1|15|0|10\n"+leg,
                          base+"ground-pose=other|15|40|10\n"+leg,
                          std::string(target)+policy+leg}){
        check(!borg_read_gameplay_profile(text,&out,nullptr),"invalid or unsupported ground leg profile refuses");
    }
    auto invalid=*good;
    invalid.contact_pose_hold_receive=true;
    check(!borg_gameplay_profile_valid(invalid),"held display and solved pose remain separate");
    invalid=*good;
    invalid.projectiles[0].socket=BorgBattleSocket{};
    check(!borg_gameplay_profile_valid(invalid),"unscoped pose socket refuses the spring");
}
bool has(const NativeBattleMvp& world,BorgBattleEventKind k,unsigned actor=0){
    const auto events=world.package_events();
    return std::any_of(events.begin(),events.end(),[&](auto e){return e.kind==k&&e.actor==actor;});
}
struct PullGround final:IBattleMvpTerrain {
    enum Kind {Flat,Step,Unknown,HighTarget} kind=Flat;
    bool height(f32,f32 z,f32,f32* out)const override{
        if(kind==Unknown&&z>11&&z<81)return false;
        *out=kind==Step&&z>11&&z<81?12.f:kind==HighTarget&&z>140?300.f:0.f;
        return true;
    }
};
struct WallGround:IBattleMvpTerrain {
    f32 plane=60;bool available=true,plane_is_floor=false;
    mutable unsigned queries=0;
    bool target_anchor_point(const NativeBattleMvp&,unsigned,std::optional<BattleMvpVec>* out)const override{
        out->reset();return true; // movement-only roster control has no registered pose
    }
    bool height(f32,f32,f32,f32* out)const override{*out=0;return true;}
    bool supports_projectile_stage()const override{return true;}
    bool projectile_stage(const std::array<f32,3>& start,const std::array<f32,3>& end,NativeBorgStageProjectileHit* out)const override{
        ++queries;
        if(!available)return false;
        *out={};
        if(plane_is_floor){
            if(start[1]>0&&end[1]<=0)*out={true,start[1]/(start[1]-end[1]),1,7};
        }else if(start[2]<plane&&end[2]>=plane)*out={true,(plane-start[2])/(end[2]-start[2]),2,7};
        return true;
    }
};
void throw_cases(){
    const std::string base=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
ground-walk=10|9.5|9|8.5|8|12|0.04|11|19|clear
walk-cycle=0|25
stock=primary|2|90
projectile=star|shuriken|1|40|0|0|0|8|599|9|stop-on-stage
origin=star|7|-50|0|20|target-height
move=throw|b|10|grounded|10|3:0
pose-walk-aim=throw|3:6|3:5|3:7|6|4|16|2048|18432
release=throw|9|primary|1|star
)";
    const std::string rule="throw-aim=throw|-x|60|4864|30\n";
    const auto profile=parse(base+rule);
    BorgGameplayProfile invalid;
    for(const auto& bad:{base+rule+rule,base+rule+"guidance=star|tracking|0.1|4\n",base+rule+"aim-lock=throw|1\n",
                         base+"throw-aim=throw|x|60|4864|30\n",base+"throw-aim=throw|-x|181|4864|30\n",
                         base+"throw-aim=throw|-x|60|0|30\n",base+"throw-aim=throw|-x|60|4864|0\n"})
        check(!borg_read_gameplay_profile(bad,&invalid,nullptr),"refuse ambiguous or out-of-domain throws");
    const auto& move=profile->moves[0];
    const auto spec=*move.throw_aim;
    BattleThrowSocket pose{{},{0,0,-2},{0,3,0},{3,4,0}};
    const auto fire=[&](BattleMvpVec p){return battle_throw_direction(spec,pose,p);};
    check(fire({0,3,4})==BattleMvpVec{0,.6f,.8f}&&fire({})==BattleMvpVec{0,1,0},"XYZ aim and coincident joint Z");
    check(fire({0,0,-1})==BattleMvpVec{1,0,0}&&battle_throw_direction(spec,pose,{})==BattleMvpVec{1,0,0},
          "rejection and absent target flatten caller Z");
    for(const int sign:{-1,1}){
        auto wide=spec;wide.degrees=85;
        const BattleMvpVec side{f32(sign)*4,0,1};
        check(fire(side)==BattleMvpVec{1,0,0}&&battle_throw_direction(wide,pose,side)->at(2)>.24f,
              "per-move hand cone distinguishes a 76 degree target");
        BorgThrowState state;state.request(spec,true);
        BorgVolleyVisit visit;visit.desired=s16(sign*18432);
        for(int i=1;i<=8;++i)check(state.steer(spec,*move.walk_aim,visit)==(i==8)&&state.angle==sign*i*2048,
                                    "inclusive walk limit and signed approach to quarter turn");
        visit.desired=s16(sign*18433);
        check(!state.steer(spec,*move.walk_aim,visit)&&state.stationary_pending&&state.remaining==23,
              "arc exit selects stationary without spending aim time");
    }
    // Refusal exactly at the paid cue must not consume stock. The next
    // visit re-enters at zero and turns the body before the replacement cue.
    BorgBattleActionState action;action.reset(*profile);
    BorgVolleyVisit visit;visit.walking=true;
    unsigned launches=0;
    for(unsigned n=0;n<=19;++n){
        if(n==9)visit.desired=20000;
        action.visit(*profile,{u8(!n),0,0},true,false,[&](const auto&,u8,u8){return ++launches;},
                     [](auto...){},{},0,nullptr,{},&visit);
        if(n==10)check(action.frame==0&&!action.throwing.angle&&visit.body==0,"stationary entry after moving refusal");
        if(n==11)check(visit.body==4864,"stationary turn uses the actor operand");
        check(launches==unsigned(n==19)&&action.stocks[0].current==(n==19?1:2),"only one debit after re-entry");
    }
    struct Hand final:IBorgBattleOrigins {
        bool reject=false,absent=false;
        bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{return false;}
        bool throw_socket(unsigned,const BattleMvpActor&,u32,u8,const BorgBattleSocket&,BattleThrowSocket* out)const override{
            *out={{0,50,0},{0,0,reject?1.f:-1.f},{0,1,0},{1,0,0}};
            return !absent;
        }
    } hand;
    BattleMvpConfig config;config.spawn={BattlePoint{0,0},BattlePoint{0,450}};
    config.packages={profile,parse(player)};
    NativeBattleMvp world;
    check(!world.start(config),"stage-dependent throw refuses missing terrain");
    for(int scene=0;scene<6;++scene){
        WallGround floor;floor.plane=scene==0?125:scene==1?400:1000;
        hand.reject=scene==3;hand.absent=scene==4;
        check(world.start(config,&floor),"throw fixture starts");
        unsigned walls=0;
        for(unsigned n=0;n<22;++n){
            std::array<GamePadState,2> pads{};pads[1].dpad_right=scene==5&&n>9;
            check(world.step(pads,false,&floor,nullptr,nullptr,nullptr,{BorgBattleInputs{u8(!n),0,0},{}},&hand),
                  "throw fixture step");
            for(auto& e:world.package_events())walls+=e.kind==BorgBattleEventKind::StageImpact;
            const auto& star=world.projectiles()[0];
            if(n==9&&scene!=4)check(star.active&&star.velocity==(scene==3?BattleMvpVec{40,0,0}:BattleMvpVec{0,0,40})&&
                world.aim_target_of(0)==1,"forward fallback keeps selected rival");
            if(scene==5&&n>9&&n<18)check(star.active&&star.velocity==BattleMvpVec{0,0,40},"no post-release steering");
        }
        if(scene==5)check(world.actors()[1].position[0]!=0,"target actually moved");
        check(walls==unsigned(scene<=1)&&world.shots_spawned()==unsigned(scene!=4)&&
              world.package_action(0).stocks[0].current==1,"stage wins early and tied crossings; denied socket stays paid");
        if(scene!=5)check(world.hits()==unsigned(scene==2),"only unobstructed aimed shot lands");
    }
    // Shape and HUD selection diverge during wind-up. Target 1 rises in
    // the completed pose while its actor root stays at the same height.
    struct ThrowTargets final:IBattleMvpTerrain {
        bool drop=false,behind=false;
        bool supports_projectile_stage()const override{return true;}
        bool projectile_stage(const BattleMvpVec&,const BattleMvpVec&,NativeBorgStageProjectileHit* out)const override{
            *out={};return true;
        }
        bool height(f32,f32,f32,f32* out)const override{*out=0;return true;}
        bool target_anchor_point(const NativeBattleMvp& duel,unsigned seat,std::optional<BattleMvpVec>* out)const override{
            if(seat==1&&drop&&duel.tick()==4){out->reset();return true;}
            *out=seat==1?BattleMvpVec{0,50.f+10*duel.tick(),behind?-450.f:450.f}:BattleMvpVec{450,50,450};
            return true;
        }
    } shapes;
    const auto retain=base+"throw-aim=throw|-x|60|4864|30|retain\n";
    const auto rival=parse(std::string(player)+"body-record=0\ntarget-anchor=7|3|0|1|0\n");
    check(!borg_read_gameplay_profile(base+"throw-aim=throw|-x|60|4864|30|unknown\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(retain+"repeat=throw|2\n",&invalid,nullptr),
          "no unknown retention policy or implicit held repeat");
    config.packages={parse(retain),rival,rival};
    config.declared_actors=3;config.local_aim_cycle=config.teams_declared=true;
    config.teams={0,1,1};config.spawn[2]={450,450};
    for(bool drop:{false,true}){
        shapes.drop=drop;hand={};
        check(world.start(config,&shapes),"retained throw world");
        BattleMvpVec velocity{};
        for(unsigned n=0;n<14;++n){
            std::array<GamePadState,3> pads{};
            std::array<BorgBattleInputs,3> inputs{};
            if(!n)inputs[0].pressed=BorgBattleInputs::b;
            check(world.step_roster(pads,inputs,false,&shapes,{},nullptr,nullptr,&hand,{},
                                    {nullptr,u8(n==3||n==11),{}}),"retained throw simulation");
            const auto& actor=world.actors()[0];
            const bool locked=n<10&&(!drop||n<4);
            check(world.aim_target_of(0)==(n>=3&&n<11?2:1)&&actor.volley_target==(locked?1:255)&&
                  actor.throw_shape==(locked?8:0)&&world.actors()[1].volley_members==unsigned(locked)&&
                  !world.actors()[2].volley_members,"aim cycling does not transfer action membership");
            const auto& star=world.projectiles()[0];
            if(n==9){
                velocity=star.velocity;
                const auto expected=battle_throw_direction(spec,{{0,50,0},{0,0,-1},{0,1,0},{1,0,0}},
                    drop?std::nullopt:std::optional{BattleMvpVec{0,140,450}});
                check(expected&&star.active&&actor.facing==BattlePoint{0,1}&&world.shots_spawned()==1&&
                      world.package_action(0).stocks[0].current==1,"one retained cue, body keeps the original heading");
                for(unsigned k=0;k<3;++k)check(std::abs(velocity[k]-(*expected)[k]*40)<.0001f,
                    "latest retained point or forward fallback on prior membership loss");
            }
            if(n>9)check(star.active&&star.velocity==velocity,"cycle and pose changes after launch cannot steer");
        }
    }
    shapes.drop=false;shapes.behind=true;
    check(world.start(config,&shapes),"moving throw to stationary re-entry");
    for(unsigned n=0;n<=11;++n){
        std::array<GamePadState,3> pads{};pads[0].dpad_down=n<2;
        std::array<BorgBattleInputs,3> inputs{};
        if(!n)inputs[0].pressed=BorgBattleInputs::b;
        check(world.step_roster(pads,inputs,false,&shapes,{},nullptr,nullptr,&hand,{},
                                {nullptr,u8(n==1),{}}),"re-entry simulation");
        const auto& actor=world.actors()[0];
        if(!n)check(actor.walk_aim&&actor.volley_target==1,"moving admission captures first selection");
        if(n==1)check(world.package_action(0).throwing.stationary_pending&&actor.volley_target==2&&
                      !world.actors()[1].volley_members&&world.actors()[2].volley_members==1,
                      "arc refusal is a new selector request and transfers membership");
        if(n==2)check(!actor.walk_aim&&!actor.package_frame&&!actor.movement_speed,"stationary successor starts once");
        check(world.shots_spawned()==unsigned(n==11),"one paid release after stationary re-entry");
    }
    check(world.projectiles()[0].velocity[0]>27&&world.projectiles()[0].velocity[2]>27,
          "stationary successor aims at replacement selection");
}
void roster_walks(const char* root){
    namespace fs=std::filesystem;
    unsigned clear=0,damp=0,native=0,airborne=0;
    BattleMvpConfig c;
    c.spawn={BattlePoint{0,0},BattlePoint{0,-1000}};
    c.packages[1]=parse(target);
    WallGround floor;
    for(const auto& item:fs::directory_iterator(root)){
        if(item.is_symlink()||!item.is_directory()||!item.path().filename().string().starts_with("gg4e08-"))continue;
        const auto path=item.path()/"gameplay.txt";
        if(!fs::is_regular_file(fs::symlink_status(path)))continue;
        check(fs::file_size(path)<=16384,"bounded gameplay profile");
        std::ifstream stream(path,std::ios::binary);
        const std::string rules{std::istreambuf_iterator<char>(stream),{}};
        const auto p=parse(rules);
        if(!p->ground_walk)continue;
        const auto& walk=*p->ground_walk;
        check(p->walk_stick_radius==30,"converted walk radius");
        c.packages[0]=p;
        NativeBattleMvp world;
        if(p->neutral_chain){
            check(!world.start(c,&floor),"refuse unsupported neutral stage");
            auto movement=std::make_shared<BorgGameplayProfile>(*p);
            movement->neutral_motion_sounds.reset();movement->neutral_sound.reset();movement->neutral_impact.reset();movement->neutral_response.clear();
            movement->neutral_contacts.reset();movement->neutral_chain.reset();
            c.packages[0]=movement;
        }
        if((item.path().filename()=="gg4e08-0000"||item.path().filename()=="gg4e08-000a")&&
           p->ground_jump_clips&&p->air_dash_windup&&p->air_dash_seeds_point){
            struct JumpFloor final:WallGround {
                bool static_surface(f32,f32,f32,NativeBorgStaticSurface* out)const override{
                    *out={};return true;
                }
            } jump_floor;
            check(world.start(c,&jump_floor),"converted ordinary jump");
            for(unsigned tick=1;tick<=74;++tick){
                GamePadState pad;pad.b=tick<=8;
                check(world.step({pad,{}},false,&jump_floor),"converted jump step");
                const auto& body=world.actors()[0];
                check(body.package_air_points_used==unsigned(tick<74)&&body.grounded==(tick>=73)&&
                      body.package_landing_pending==(tick==72),"converted jump contact and delayed point reset");
                if(tick==1||tick==36||tick==37)
                    check(std::abs(body.position[1]-(tick==1?26.1f:606.6f))<.002f,"converted launch and apex");
            }
            ++airborne;
        }
        check(world.start(c,&floor),"converted walk duel");
        const auto& a=world.actors()[0];
        auto visit=[&](int y){
            std::array<GamePadState,2> pads{};
            pads[0].stick_y=y;
            check(world.step(pads,false,&floor),"converted walk step");
        };
        visit(-30);
        check(a.walk&&!a.walk->visits&&!a.movement_speed,"converted entry at threshold");
        visit(-30);
        check(a.movement_speed==walk.entry[0],"converted straight entry speed");
        visit(-30);
        check(std::abs(a.movement_speed-walk.travel)<.0001f,"converted sustained speed");
        const auto before=a.position;
        visit(-29);
        check(!a.walk,"converted release below threshold");
        if(walk.clear_on_stop){
            ++clear;
            check(a.position==before&&!a.movement_speed&&bool(a.walk_idle)==bool(p->walk_stop),"converted clear stop");
        }else if(walk.damp_on_stop){
            ++damp;
            check(a.walk_brake&&std::abs(a.movement_speed-walk.travel)<.0001f,"converted retained brake entry");
            visit(0);
            check(a.walk_brake&&a.walk_brake->speed==walk.travel*p->walk_brake->retention,"converted damping");
        }else ++native;
        const auto stopped=a.position;
        visit(30);
        check(a.walk&&!a.walk->visits&&!a.walk_brake&&!a.walk_idle&&a.position==stopped&&!a.movement_speed&&
              a.walk->speed==walk.entry[4],"converted reversal selects a fresh sector without travel");
    }
    check(clear==142&&damp==17&&native==22,"converted stop coverage");
    std::puts("181 converted walks: threshold, entry, travel, release and reversal passed");
    if(airborne)std::printf("%u converted Ninja jumps: ascent, apex, contact and point reset passed\n",airborne);
}
void roster_direct_contact_cases(){
    struct SplitFloor final:IBattleMvpTerrain {
        bool wall=false;
        bool height(f32 x,f32 z,f32,f32* out)const override{
            *out=std::abs(x)<12.f&&z>=96.f&&z<=104.f?300.f:0.f;
            return true;
        }
        bool supports_projectile_stage()const override{return true;}
        bool projectile_stage(const BattleMvpVec& start,const BattleMvpVec& end,NativeBorgStageProjectileHit* hit)const override{
            *hit={};
            if(wall&&start[2]<170.f&&end[2]>=170.f)
                *hit={true,(170.f-start[2])/(end[2]-start[2]),2};
            return true;
        }
    } terrain;
    const std::string credit="damage-credit=0|1|1\ndamage-credit=1|1|1\n";
    const std::string receive="damage-receive=0|1|1\ndamage-receive=1|2|1\n";
    const auto shooter=parse(std::string(player)+credit);
    std::string stop_shot(player);
    stop_shot.replace(stop_shot.find("ignore-floor"),12,"stop-on-stage");
    const auto wall_shooter=parse(stop_shot+credit);
    const auto blaster=parse(std::string(player)+"blast=shot|actor|24|19|opponent\n");
    const auto dummy=parse(target);
    const auto vulnerable=parse(std::string(target)+receive);
    const std::string guard=std::string(player)+receive+
        "move=block|x|50|grounded|18|0:1\nguard=block|1|12|0.5|1|shots\n";
    const auto guard_user=parse(guard);
    const auto immune_guard=parse(guard+"damage-mask=2\n");
    BattleMvpConfig config;
    config.declared_actors=4;config.teams_declared=true;
    NativeBattleMvp world;
    for(unsigned scene=0;scene<7;++scene){
        config.packages={scene==3?wall_shooter:scene==5?blaster:shooter,dummy,dummy,
            scene==1?immune_guard:scene==2||scene==3?guard_user:vulnerable};
        config.teams={0,1,u8(scene==4?0:1),1};
        config.spawn={BattlePoint{0,0},BattlePoint{0,100},BattlePoint{45,220},BattlePoint{-45,220}};
        if(scene==3){config.spawn[2]={240,220};config.spawn[3]={0,220};}
        if(scene==4){config.spawn[2]={0,200};config.spawn[3]={0,300};}
        if(scene==6){config.spawn[2].z=210;config.spawn[3].z=228;}
        terrain.wall=scene==3;
        check(world.start(config,&terrain)&&world.target_of(0)==1&&world.actors()[1].position[1]==300,
              "roster fixture aims at a nearer elevated decoy");
        unsigned contact=255,guarded=0,obstructed=0;
        for(unsigned tick=0;tick<36;++tick){
            std::array<GamePadState,kBattleMvpMaxActors> pads{};
            std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{};
            if(!tick){
                inputs[0].pressed=BorgBattleInputs::b;
                if(scene>=1&&scene<=3)inputs[3].pressed=BorgBattleInputs::x;
            }
            check(world.step_roster(pads,inputs,false,&terrain),"roster direct shot step");
            for(const auto& e:world.package_events()){
                if(e.kind==BorgBattleEventKind::Hit){check(contact==255,"one shot contacts at most one body");contact=e.recipient;}
                if(e.kind==BorgBattleEventKind::GuardBlocked&&e.actor==3)++guarded;
                if(e.kind==BorgBattleEventKind::StageImpact&&e.value==2)++obstructed;
            }
        }
        check(world.target_of(0)==1&&world.actors()[1].health==500,"physical contact does not retarget aim");
        if(scene==0)check(contact==3&&world.actors()[3].health==462&&world.actors()[2].health==500,
                         "equal swept contacts choose the later slot and that body's receiving factors");
        if(scene==1)check(contact==2&&!guarded&&world.actors()[2].health==481&&world.actors()[3].health==250,
                         "immune candidate spends no guard and cannot hide the eligible body");
        if(scene==2)check(contact==255&&guarded==1&&world.hits()==0,"the selected body's guard stops the shot");
        if(scene==3)check(contact==255&&guarded==0&&obstructed==1,"a tied stage contact wins without spending guard");
        if(scene==4)check(contact==3&&world.actors()[2].health==500,"an allied body cannot take an enemy-only direct hit");
        if(scene==5)check(contact==255&&world.hits()==0,"actor-triggered blast retains the previous target policy");
        if(scene==6)check(contact==2&&world.actors()[3].health==500,"an earlier sweep entry wins over a later actor slot");
    }
    const auto swordsman=parse(std::string(player)+credit+
        "move=swing|x|50|grounded|14|0:0\nmelee=swing|3|9|165|35|60|22|12\n");
    config.declared_actors=3;config.teams={0,1,1};
    config.packages={swordsman,dummy,vulnerable};config.spawn[2]={0,196};terrain.wall=false;
    check(world.start(config,&terrain),"roster direct melee fixture");
    unsigned victim=255;
    for(unsigned tick=0;tick<18;++tick){
        std::array<GamePadState,kBattleMvpMaxActors> pads{};
        std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{};
        if(!tick)inputs[0].pressed=BorgBattleInputs::x;
        check(world.step_roster(pads,inputs,false,&terrain),"roster direct melee step");
        for(const auto& e:world.package_events())if(e.kind==BorgBattleEventKind::Hit)victim=e.recipient;
    }
    check(world.hits()==1&&victim==2&&world.actors()[2].health==476&&world.actors()[1].health==500&&world.target_of(0)==1,
          "the direct capsule hits an overlapping body instead of the elevated aim target");
}
void projectile_contact_continuation_cases(){
    constexpr std::string_view setup=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
stock=primary|2|180
projectile=bolt|bullet|1|20|0|0|0|8|24|19|stop-on-stage
move=fire|b|10|grounded|6|0:4
release=fire|2|primary|1|bolt
)";
    const std::string policy="actor-contact=bolt|continue-once-per-actor\n";
    const std::string base(setup),rules=base+policy;
    const auto plain=parse(base),continuing=parse(rules),body=parse(target);
    const auto ramping=parse(rules+"projectile-speed-ramp=bolt|7|35\n");
    const auto guard=parse(base+"move=block|x|50|grounded|22|0:1\nguard=block|1|20|0.5|1|shots\n");
    const auto immune=parse(std::string(target)+"damage-mask=2\n");
    check(!plain->projectiles[0].continue_after_actor_hit&&continuing->projectiles[0].continue_after_actor_hit,
          "recipient continuation is explicitly opted in");
    BorgGameplayProfile invalid;
    for(const auto& bad:std::array<std::string,7>{
            rules+policy, rules+"actor-contact=bolt|ignore\n",
            base+"actor-contact=missing|continue-once-per-actor\n",
            rules+"blast=bolt|actor|24|19|opponent\n",
            rules+"on-hit=bolt|walk-speed|25|3\n",
            rules+"release=fire|4|none|0|bolt\n",
            rules+"guidance=bolt|tracking|0.1|10\n"}){
        check(!borg_read_gameplay_profile(bad,&invalid,nullptr),"ambiguous or out-of-scope actor continuation refuses");
    }
    const auto child_rows=
        "projectile=seed|bullet|1|20|0|0|0|8|24|5|stop-on-stage\n"
        "flight-children=seed|bolt|2|2|1\nmove=seed|x|20|grounded|6|0:5\nrelease=seed|2|none|0|seed\n";
    check(borg_read_gameplay_profile(base+child_rows,&invalid,nullptr)&&
          !borg_read_gameplay_profile(rules+child_rows,&invalid,nullptr),"an indirect carrier cannot inherit recipient continuation");
    auto invalid_value=*continuing;
    invalid_value.projectiles[0].count=2;
    check(!borg_gameplay_profile_valid(invalid_value),"recipient continuation requires one shot per release");
    invalid_value=*continuing;
    invalid_value.moves.clear();
    check(!borg_gameplay_profile_valid(invalid_value),"unreachable continuation declarations refuse");

    enum class Scene {Default,Continue,Ramp,SecondGuard,TiedWall,FirstImmune,FreshShot,Duel};
    for(const auto scenario:{Scene::Default,Scene::Continue,Scene::Ramp,Scene::SecondGuard,Scene::TiedWall,
                             Scene::FirstImmune,Scene::FreshShot,Scene::Duel}){
        WallGround terrain;
        terrain.plane=1000;
        BattleMvpConfig config;
        config.declared_actors=scenario==Scene::Duel?2:scenario==Scene::SecondGuard?4:3;
        config.teams_declared=true;config.teams={0,1,1,1};
        config.packages={scenario==Scene::Default?plain:scenario==Scene::Ramp?ramping:continuing,
                         scenario==Scene::FirstImmune?immune:body,
                         scenario==Scene::SecondGuard?guard:body,body};
        for(unsigned i=config.declared_actors;i<config.packages.size();++i)config.packages[i].reset();
        config.spawn={BattlePoint{0,0},BattlePoint{0,120},BattlePoint{0,230},BattlePoint{0,345}};
        if(scenario==Scene::TiedWall)terrain.plane=config.spawn[2].z-config.actor_radius-8.f;
        NativeBattleMvp world;
        check(world.start(config,&terrain),"recipient continuation fixture starts");
        struct Contact {u8 recipient;u32 object,tick;};
        std::vector<Contact> contacts;
        unsigned debit=0,blocked=0,stage=0;
        const bool again=scenario==Scene::FreshShot;
        for(unsigned tick=0;tick<(again?76u:36u);++tick){
            std::array<GamePadState,kBattleMvpMaxActors> pads{};
            std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{};
            if(!tick||(again&&tick==40))inputs[0].pressed=BorgBattleInputs::b;
            if(!tick&&scenario==Scene::SecondGuard)inputs[2].pressed=BorgBattleInputs::x;
            check(world.step_roster(pads,inputs,false,&terrain),"recipient continuation fixture steps");
            unsigned this_visit=0;
            for(const auto& event:world.package_events()){
                if(event.kind==BorgBattleEventKind::StockSpent&&event.actor==0)++debit;
                if(event.kind==BorgBattleEventKind::GuardBlocked){check(event.actor==2,"guard selects the actual second body");++blocked;}
                if(event.kind==BorgBattleEventKind::StageImpact&&event.actor==0)++stage;
                if(event.kind!=BorgBattleEventKind::Hit)continue;
                ++this_visit;
                check(event.actor==0&&event.value==19,"accepted contact keeps the original owner and damage");
                contacts.push_back({event.recipient,event.object,tick});
                if(scenario!=Scene::Default){
                    const auto& shots=world.projectiles();
                    const auto shot=std::find_if(shots.begin(),shots.end(),[&](auto& s){return s.id==event.object;});
                    check(shot!=shots.end()&&shot->active&&(shot->package_hit_recipients&(1u<<event.recipient)),
                          "accepted body is recorded on a surviving shot");
                    check(std::abs(shot->position[2]-(config.spawn[event.recipient].z-config.actor_radius-8.f))<.001f,
                          "continuing shot keeps the accepted point for the next visit");
                }
            }
            check(this_visit<=1,"the continuation does not consume the rest of a step or hit twice in one visit");
        }
        std::vector<u8> recipients;
        for(const auto& hit:contacts)recipients.push_back(hit.recipient);
        if(scenario==Scene::Continue||scenario==Scene::Ramp||again){
            check(recipients==(again?std::vector<u8>{1,2,1,2}:std::vector<u8>{1,2}),
                  "each shot visits both bodies once and a new shot has fresh history");
            check(contacts[0].object==contacts[1].object&&contacts[0].tick<contacts[1].tick,
                  "second recipient uses the same surviving shot on a later visit");
            if(again)check(contacts[2].object==contacts[3].object&&contacts[2].object!=contacts[0].object,
                           "reused pool storage carries a different shot identity");
        }else if(scenario==Scene::FirstImmune){
            check(recipients==std::vector<u8>{2}&&world.actors()[1].health==500,
                  "immune first body does not spend the shot or hide the second body");
        }else check(recipients==std::vector<u8>{1},"ordinary shot, guard, tied wall, or duel permits only the first hit");
        check(blocked==unsigned(scenario==Scene::SecondGuard)&&stage==unsigned(scenario==Scene::TiedWall),
              "guard and tied wall keep their terminal precedence");
        check(debit==(again?2u:1u)&&world.package_action(0).stocks[0].current==(again?0:1)&&
              world.shots_spawned()==debit&&std::none_of(world.projectiles().begin(),world.projectiles().end(),
                                                          [](const auto& shot){return shot.active;}),
              "continuation does not allocate or debit again and still expires");
    }
}
void projectile_speed_ramp_cases(){
    const std::string base(player),rule="projectile-speed-ramp=shot|7|75\n";
    BorgGameplayProfile rejected;
    for(const auto& text:std::array<std::string,8>{
        base+rule+rule, base+"projectile-speed-ramp=missing|7|75\n",
        base+"projectile-speed-ramp=shot|7|60\n", base+"projectile-speed-ramp=shot|nan|75\n",
        base+"projectile-speed-ramp=shot|0|75\n", base+"projectile-speed-ramp=shot|7|141\n",
        base+rule+"guidance=shot|tracking|0.1|10\n", base+"projectile-speed-ramp=twin|7|75\n",
    })check(!borg_read_gameplay_profile(text,&rejected,nullptr),"invalid or incompatible flight ramp refuses");
    struct Muzzle final:IBorgBattleOrigins {
        bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec* out)const override{
            *out={0,200,54};return true;
        }
    } muzzle;
    const std::string socket_rows="origin=shot|1|0|0|0|fixed\nlaunch-heading=shot|socket\n";
    const std::string steering="socket-guidance=shot|3|4|200|1100\n";
    const auto socket_shot=parse(base+rule+socket_rows+steering);
    const std::string wing="flight-capsule=shot|0|-140|0|0|-50|0|5\n";
    const auto wing_shot=parse(base+rule+socket_rows+steering+wing+wing);
    for(const auto& text:{base+rule+steering,base+socket_rows+steering,base+rule+socket_rows+steering+steering,
                          base+rule+socket_rows+steering+"guidance=shot|tracking|0.1|10\n",
                          base+rule+socket_rows+"socket-guidance=shot|3|0|200|1100\n",
                          base+rule+socket_rows+"socket-guidance=shot|3|4|-1|1100\n",
                          base+rule+socket_rows+"socket-guidance=shot|3|4|200|1100|warn|warn\n",
                          base+rule+socket_rows+"socket-guidance=shot|3|4|200|1100|unknown\n",
                          base+rule+socket_rows+"socket-guidance=shot|3|4|200|0\n",base+wing,
                          base+rule+socket_rows+steering+"flight-capsule=shot|0|0|0|0|0|0|20\n"})
        check(!borg_read_gameplay_profile(text,&rejected,nullptr),"incomplete or competing socket flight refuses");
    struct Basis final:IBorgBattleOrigins {
        mutable unsigned reads=0;
        bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{
            return false; // one coherent basis sample supplies the point and axes
        }
        bool socket_basis(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,
                          BattleMvpVec* point,BattleMvpVec* z,BattleMvpVec* y)const override{
            ++reads;*point={0,180,0};*z={0,0,1};*y={0,1,0};return true;
        }
    } basis;
    {
        struct TargetStage:WallGround {
            bool registered=true;
            std::optional<s16> yaw=32767;
            mutable unsigned reads=0;
            bool target_anchor_point(const NativeBattleMvp& world,unsigned seat,
                                     std::optional<BattleMvpVec>* out)const override{
                if(seat!=1)return false;
                out->reset();
                if(registered)*out=BattleMvpVec{0,180,world.actors()[1].position[2]};
                return true;
            }
            std::optional<s16> previous_follow_yaw(const NativeBattleMvp&,unsigned seat)const override{
                check(seat==1,"the warning belongs to the retained recipient");
                ++reads;
                return yaw;
            }
        } stage;
        const auto source=parse(base+rule+socket_rows+"socket-guidance=shot|3|4|200|1100|warn\n");
        const auto sphere=parse(base+"body-record=0\ntarget-anchor=7|3|0|0|0|30\n");
        const auto proxy=parse(base+"body-record=0\ntarget-anchor=7|3|0|0|0\n");
        NativeBattleMvp world;BattleMvpConfig config;
        const auto& wave=world.projectiles()[0];
        const auto& recipient=world.actors()[1];
        auto tick=[&](bool press=false){
            check(world.step({},false,&stage,nullptr,nullptr,nullptr,
                  {BorgBattleInputs{u8(press?BorgBattleInputs::b:0),0,0},{}},&basis),"guided wave visit");
        };
        auto launch=[&](const auto& weapon,const auto& rival,f32 range){
            config.packages={weapon,rival};config.spawn={BattlePoint{},BattlePoint{0,range}};
            stage.reads=0;stage.registered=true;stage.yaw=32767;
            check(world.start(config,&stage),"anchored wave fixture");
            tick(true);tick();tick();
            check(wave.active&&wave.package_guide_ticks&&wave.package_guide_shape.shape==8&&
                  !recipient.incoming_sectors&&!stage.reads,"launch holds the preferred part without a warning");
        };
        launch(source,sphere,230);tick();
        check(wave.active&&!wave.package_guide_ticks,"clearance equality releases only the lock");
        launch(source,sphere,231);tick();
        check(wave.package_guide_ticks&&wave.package_guide_countdown==3,"one unit beyond the sphere retains guidance");
        launch(source,proxy,231);tick();
        check(!wave.package_guide_ticks,"an older anchor keeps the native 42-unit proxy");
        launch(source,sphere,1000);
        tick();tick();tick();
        check(!stage.reads&&!recipient.incoming_sectors,"locked straight flight cannot warn");
        tick();
        check(stage.reads==1&&recipient.incoming_sectors==1&&!world.actors()[0].incoming_sectors&&
              wave.package_guide_countdown==4,"the first refresh publishes the recipient sector");
        const auto endpoint=wave.position;
        tick();check(!recipient.incoming_sectors,"the next preparation clears the preceding warning");
        stage.yaw=16384;tick();tick();tick();
        check(stage.reads==2&&recipient.incoming_sectors==2,"the next turn uses the new camera heading");
        launch(source,sphere,1000);stage.yaw.reset();
        tick();tick();tick();tick();
        check(stage.reads==1&&!recipient.incoming_sectors&&wave.position==endpoint&&wave.package_guide_ticks,
              "missing camera data leaves flight unchanged");
        launch(socket_shot,sphere,1000);tick();tick();tick();tick();
        check(!stage.reads&&!recipient.incoming_sectors&&wave.position==endpoint,"legacy guidance has no warning");
        launch(source,sphere,1000);tick();tick();tick();stage.registered=false;tick();
        stage.registered=true;tick();
        check(!stage.reads&&!recipient.incoming_sectors&&!wave.package_guide_ticks&&wave.active,
              "lost shape on refresh cannot notify or reacquire");
    }
    {
        using Exit=BattleMvpProjectile::Exit;
        using Event=BorgBattleEventKind;
        struct WaveStage:WallGround {
            StageProjectileBounds bounds{{-1800,1800,-1800,1800,500,true},1000,true};
            bool neutral_chain_stage(CharacterMovementStaticGround*,StageProjectileBounds* out)const override{
                *out=bounds;return true;
            }
        } stage;
        std::string signed_life=base;
        signed_life.replace(signed_life.find("30|19|ignore-floor"),std::string_view("30|19|ignore-floor").size(),
                            "2|19|stop-on-stage");
        const auto guided=signed_life+rule+socket_rows+steering;
        const std::string close="socket-retirement=shot|2\n";
        const auto rules=guided+wing+close;
        const auto wave=parse(rules);
        for(const auto& invalid:{rules+close,guided+close,base+rule+socket_rows+steering+wing+close,
                guided+wing+"socket-retirement=shot|0\n",guided+wing+"socket-retirement=shot|9\n",
                guided+wing+"socket-retirement=twin|2\n",rules+"return-stock=shot|actor\n"})
            check(!borg_read_gameplay_profile(invalid,&rejected,nullptr),"unsupported socket retirement refuses");
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={wave,parse(target)};config.spawn={BattlePoint{},BattlePoint{0,140}};
        WallGround no_bounds;
        check(!world.start(config,&no_bounds),"wave retirement needs stage bounds in addition to a segment query");
        const auto& shot=world.projectiles()[0];
        auto tick=[&](bool press=false){
            check(world.step({},false,&stage,nullptr,nullptr,nullptr,
                             {BorgBattleInputs{u8(press?BorgBattleInputs::b:0),0,0},{}},&basis),"wave visit");
        };
        auto launch=[&](float gap,float wall){
            config.spawn[1].z=gap;stage.plane=wall;stage.queries=0;
            check(world.start(config,&stage),"wave start");
            tick(true);tick();tick();
            check(shot.active&&shot.life==2&&!stage.queries&&shot.socket_owner_generation==world.actor_generation(0),
                  "emission binds the owner without a flight step");
        };
        auto returned=[&](Exit reason){
            const auto object=shot.id;
            const auto root=shot.position;
            const auto probes=stage.queries;
            check(!shot.active&&!shot.slot_free()&&shot.package_contact_return_left==2&&
                  shot.package_return_reason==reason,"closed wave retains the carrier");
            tick();check(!shot.slot_free()&&shot.package_contact_return_left==1,"phase two only advances the selector");
            tick();check(shot.slot_free()&&stage.queries==probes&&shot.position==root&&
                std::count_if(world.package_events().begin(),world.package_events().end(),[&](const auto& event){
                    return event.kind==Event::Retired&&event.object==object&&event.value==u16(reason);
                })==1,"phase three returns one cell without moving or contacting again");
        };
        launch(140,1000);tick();tick();
        check(shot.active&&!shot.life&&shot.socket_contact==1&&world.actors()[1].health==481,
              "final flight visit can hit and retains the draw sample");
        tick();
        check(stage.queries==2&&std::any_of(world.package_events().begin(),world.package_events().end(),[](const auto& e){
            return e.kind==Event::ProjectileContactClosed&&e.recipient==1&&e.value==2;
        }),"prior hit precedes expiry and prevents another stage probe");
        returned(Exit::Actor);
        check(world.actors()[1].health==481,"contact was spent once");
        launch(140,1000);tick();tick();
        const auto initial=shot.id;
        tick(true);tick();tick();
        check(shot.slot_free()&&shot.id==initial&&world.projectiles()[1].active&&
              world.projectiles()[1].id!=initial&&world.projectiles()[1].life==2,
              "a new marker on the return visit cannot borrow the old cell before the projectile pass");
        launch(140,120);tick();tick();
        check(shot.position[2]==120&&!shot.life&&!world.hits(),"wall beats the final pair pass");
        returned(Exit::Stage);
        launch(800,1000);tick();tick();
        check(shot.active&&!shot.life&&shot.position[2]==141,"zero survives its final displacement");
        tick();returned(Exit::Expired);
        launch(800,1000);tick();tick();
        stage.bounds.horizontal.max_z=-610; // +750 leaves the old endpoint one unit outside
        tick();returned(Exit::Outside);
        stage.bounds.horizontal.max_z=1800;
        launch(800,1000);stage.available=false;tick();returned(Exit::UnknownStage);stage.available=true;

        // A third fighter keeps the round running when the owner falls.
        config.declared_actors=3;config.teams_declared=true;config.teams={0,1,0};
        config.spawn[1]={0,140};config.spawn[2]={800,0};
        config.packages[1]=parse(base+"move=finish|b|30|grounded|8|0:4\nmelee=finish|3|4|220|40|60|50|250\n");
        config.packages[2]=parse(target);
        check(world.start(config,&stage),"owner loss fixture");
        for(int visit=0;visit<4;++visit){
            std::array<BorgBattleInputs,3> inputs{};
            if(!visit)inputs[0].pressed=inputs[1].pressed=BorgBattleInputs::b;
            check(world.step_roster(std::array<GamePadState,3>{},inputs,false,&stage,{},nullptr,nullptr,&basis),
                  "owner loss visit");
        }
        check(!world.actors()[0].health&&!shot.active&&shot.package_return_reason==Exit::OwnerEnded&&
              shot.package_contact_return_left==1,"owner loss dispatches the closing phase immediately");
        check(world.step_roster(std::array<GamePadState,3>{},std::array<BorgBattleInputs,3>{},false,&stage)&&
              shot.slot_free(),"abandoned wave releases on the following visit");
    }
    for(const auto& profile:{socket_shot,wing_shot}){
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={profile,parse(target)};config.spawn={BattlePoint{},BattlePoint{0,140}};
        check(world.start(config),"posed projectile fixture");
        for(unsigned tick=0;tick<7;++tick)
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                             {BorgBattleInputs{u8(!tick?BorgBattleInputs::b:0),0,0},{}},&basis),"posed projectile visit");
        check(world.actors()[1].health==(profile==wing_shot?481u:500u),
              "only the offset capsules touch and overlapping axes share one damage token");
    }
    for(const float gap:{200.f,1000.f,1100.f}){
        const bool turns=gap==1000.f;
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={socket_shot,parse(target)};config.spawn={BattlePoint{},BattlePoint{0,gap}};
        check(world.start(config),"socket flight fixture");
        basis.reads=0;
        for(unsigned tick=0;tick<=6;++tick){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                             {BorgBattleInputs{u8(!tick?BorgBattleInputs::b:0),0,0},{}},&basis),"socket flight visit");
            if(tick<2)continue;
            const auto& shot=world.projectiles()[0];
            const auto age=tick-2;
            const float speed=std::min(75.f,60.f+7.f*age);
            check(shot.active&&shot.life==30-age&&basis.reads==1&&
                  std::abs(std::hypot(shot.velocity[1],shot.velocity[2])-speed)<.001f,
                  "allocation does not move; each powered visit ramps the spatial speed before travel");
            if(!age)check(shot.position==BattleMvpVec{0,180,0}&&bool(shot.package_guide_ticks)==(gap<1100),
                          "birth stays at the socket and uses 3D action-entry distance for the lock");
            if(age==1)check(shot.position[2]==67&&bool(shot.package_guide_ticks)==turns,
                            "clearance subtracts the native radius and drops only the lock");
            if(age<4||!turns)check(shot.velocity[1]==0,"no early turn or reacquisition");
            else check(std::abs(shot.velocity[1]+75.f*std::sin(.052359878f))<.001f,
                       "fourth powered visit turns down by three degrees");
        }
    }
    for(const bool pitched:{false,true})for(const bool accelerate:{false,true}){
        const auto profile=parse(base+(pitched?"origin=shot|0|0|0|0|target-height\n":"")+(accelerate?rule:""));
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={profile,parse(target)};config.spawn={BattlePoint{0,0},BattlePoint{0,1400}};
        check(world.start(config),"ramp fixture starts");
        constexpr std::array<f32,5> travel{60,67,74,75,75},next{67,74,75,75,75};
        unsigned visits=0;
        for(unsigned tick=0;tick<12&&visits<travel.size();++tick){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                             {BorgBattleInputs{u8(!tick?BorgBattleInputs::b:0),0,0},{}},&muzzle),"ramp fixture steps");
            const auto& shot=world.projectiles()[0];
            if(!shot.active)continue;
            const f32 distance=shot.position[2]-shot.previous[2];
            const f32 slope=pitched?-150.f/(1400.f-54.f):0.f;
            check(std::abs(distance-(accelerate?travel[visits]:60.f))<.001f&&
                  std::abs(shot.velocity[2]-(accelerate?next[visits]:60.f))<.001f&&
                  std::abs(shot.velocity[1]-shot.velocity[2]*slope)<.001f&&
                  std::abs(shot.position[1]-shot.previous[1]-distance*slope)<.001f,
                  "flight moves at old speed, ramps up to the cap, and retains its launch slope");
            ++visits;
        }
        check(visits==travel.size()&&world.shots_spawned()==1&&!world.hits(),"ramp did not replace or repeat the shot");
    }
    const auto field_move=base+"move=well|x|80|any|8|0:4\n";
    const auto attacker=parse(base+rule);
    for(const bool pull:{false,true}){
        const auto field=parse(field_move+(pull?
            "field=well|1|box|170|170|170|5|500|100|95|50|160|80\nfield-shot-pull=well|enemies|10\n":
            "slow-field=well|1|250|24|500|60|100|50|keep-guidance\n"));
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={field,attacker};config.spawn={BattlePoint{0,0},BattlePoint{0,600}};
        check(world.start(config),"ramp field fixture starts");
        bool saw_field=false,after_pull=false;
        for(unsigned tick=0;tick<15;++tick){
            const auto prior=world.projectiles()[0];
            const auto input=BorgBattleInputs{u8(!tick?BorgBattleInputs::x:0),0,0};
            const auto fire=BorgBattleInputs{u8(!tick?BorgBattleInputs::b:0),0,0};
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,{input,fire}),"ramp field fixture steps");
            const auto& shot=world.projectiles()[0];
            if(!shot.active)continue;
            if(pull){
                saw_field|=shot.pulling_field!=0;
                if(saw_field&&!shot.pulling_field&&prior.active){
                    check(shot.package_ramp_deflected&&shot.velocity==prior.velocity,
                          "ordinary ramp stays cancelled after field deflection");
                    after_pull=true;
                }
            }else{
                const f32 speed=prior.active?std::abs(prior.velocity[2]):60.f;
                const auto travelled=std::abs(shot.position[2]-shot.previous[2]);
                saw_field|=travelled<speed-.001f;
                check(std::abs(shot.velocity[2]+std::min(75.f,speed+7.f))<.001f,
                      "slow field shortens travel without changing the stored speed ramp");
            }
        }
        check(saw_field&&(!pull||after_pull),"ramp field controls exercised their actual field paths");
    }
}
void roster_body_motion_cases(){
    struct TwoLevels final:IBattleMvpTerrain {
        bool height(f32,f32,f32 current,f32* out)const override{
            *out=current>=200.f?300.f:0.f;return true;
        }
    } terrain;
    const auto fighter=parse(player),dummy=parse(target);
    const auto ally=parse(std::string(target)+"damage-mask=2\n");
    NativeBattleMvp world;BattleMvpConfig config;
    config.declared_actors=6;config.teams_declared=true;
    config.teams={0,1,1,0,1,0};
    config.packages={fighter,dummy,dummy,dummy,dummy,ally};
    config.spawn={BattlePoint{0,0},BattlePoint{0,100},BattlePoint{250,200},
                  BattlePoint{-250,200},BattlePoint{250,-100},BattlePoint{0,200}};
    config.spawn_query_y[1]=300;
    std::array<GamePadState,kBattleMvpMaxActors> pads{};
    std::array<BorgBattleInputs,kBattleMvpMaxActors> buttons{};
    pads[0].dpad_down=true;
    check(world.start(config,&terrain)&&world.actors()[1].position[1]==300,"six-body motion fixture");
    for(unsigned tick=0;tick<36;++tick)check(world.step_roster(pads,buttons,false,&terrain),"roster walk tick");
    check(world.target_of(0)==1&&world.actors()[0].position[2]>115.9f&&world.actors()[0].position[2]<=116.f,
          "walking passes under the elevated aim target and stops at the allied body's boundary");

    config.declared_actors=3;config.spawn_query_y={};config.teams={0,1,0};
    config.packages={fighter,dummy,ally};config.spawn[1]={0,220};config.spawn[2]={0,90};
    pads[0].l=true;
    check(world.start(config)&&world.step_roster(pads,buttons,false),"roster dash tick");
    check(world.actors()[0].position[2]>5.99f&&world.actors()[0].position[2]<=6.f&&
          !world.actors()[0].dash_ticks&&world.actors()[0].dash_cooldown,
          "an allied body clips a dash and consumes its existing exit condition");
    pads={};

    const auto fragile=parse("GFBORG-GAMEPLAY 1\nvariant=normal\nmovement=stationary-v1\n"
        "health=1\nrig-prefix=visual/prefix\npose-profile=visual/pose\nidle=0:0\n");
    config.packages={fighter,fighter,fragile};
    check(world.start(config),"defeated body fixture");
    for(unsigned tick=0;tick<10&&world.actors()[2].health;++tick){
        buttons[1].pressed=u8(tick==0?BorgBattleInputs::b:0);
        check(world.step_roster(pads,buttons,false),"defeat fixture tick");
    }
    check(!world.actors()[2].health&&world.actors()[0].position[2]==0.f,"only the intervening body was defeated");
    buttons={};pads[0].dpad_down=true;pads[0].l=true;
    check(world.step_roster(pads,buttons,false)&&world.actors()[0].position[2]==14.f&&world.actors()[0].dash_ticks,
          "a defeated body no longer clips locomotion");
    pads={};config.packages={fighter,dummy,ally};

    for(int height:{40,140}){
        config.packages[0]=parse(std::string(player)+"cruise-boost="+std::to_string(height)+"|10|6|4|2|3\n");
        check(world.start(config)&&world.step_roster(pads,buttons,false),"roster cruise tick");
        const auto& actor=world.actors()[0];
        check(!actor.grounded&&actor.position[1]==f32(height)&&
              (height==40?(actor.position[2]>5.99f&&actor.position[2]<=6.f):actor.position[2]==8.f),
              "cruise checks every body only when the vertical slabs overlap");
    }

    config.packages[0]=parse(std::string(player)+"on-hit=shot|pull-self|36\n");
    config.spawn[2]={0,100};
    check(world.start(config),"roster pull fixture");
    bool queued=false,refused=false;
    for(unsigned tick=0;tick<16&&!refused;++tick){
        buttons[0].pressed=u8(tick==0?BorgBattleInputs::b:0);
        check(world.step_roster(pads,buttons,false),"roster pull tick");
        for(const auto& e:world.package_events()){
            if(e.kind==BorgBattleEventKind::PullQueued&&e.recipient==1)queued=true;
            if(e.kind==BorgBattleEventKind::PullRefused&&e.recipient==1&&
               e.value==u16(BorgBattlePullRefusal::TerrainOrBody))refused=true;
        }
    }
    check(queued&&refused&&world.actors()[0].position==BattleMvpVec{}&&world.actors()[2].health==500,
          "a shot can pass its ally; the deferred physical step cannot, and refuses without a partial move");
}
void roster_body_sweep_cases(){
    struct DiagonalStep final:IBattleMvpTerrain {
        bool height(f32 x,f32 z,f32,f32* out)const override{
            *out=x>10&&z>10?100.f:0.f;return true;
        }
    } terrain;
    const NativeBorgContactRequest request{{0,0,0},{22,0,0},{100,100},1800,10,20,45,true,true};
    std::array bodies{BattleMvpVec{83,0,0},BattleMvpVec{0,0,60},BattleMvpVec{70,0,0},BattleMvpVec{30,40,0}};
    NativeBorgContactResult motion,reordered;
    check(native_borg_resolve_contact(request,bodies,&terrain,&motion)&&motion.slid&&motion.terrain_blocked&&
          motion.body_hit&&motion.position[0]>49.98f&&motion.position[0]<50.f&&motion.position[2]==0.f,
          "axis slide takes the longest legal step after clipping every overlapping body");
    std::reverse(bodies.begin(),bodies.end());
    check(native_borg_resolve_contact(request,bodies,&terrain,&reordered)&&reordered.position==motion.position&&reordered.slid,
          "multi-body clipping is independent of the peer order");
    check(native_borg_resolve_contact(request,&terrain,&reordered)&&reordered.position!=motion.position,
          "the single-peer overload retains its own body and does not use the roster");
    std::array<BattleMvpVec,kNativeBorgContactPeerLimit+1> excess{};
    check(!native_borg_resolve_contact(request,excess,&terrain,&reordered),"peer list above the supported actor cap refuses");
    bodies[0][1]=std::numeric_limits<f32>::quiet_NaN();
    check(!native_borg_resolve_contact(request,bodies,&terrain,&reordered),"an invalid peer sample refuses");
}
void roster_hit_history_cases(){
    std::string fighter(player);
    fighter.replace(fighter.find("primary|2|12"),12,"primary|12|90");
    fighter+="contact-power=b-shot|20\ndamage-credit=0|1|1\ndamage-credit=1|1|1\n";
    const std::string receive="damage-receive=0|1|1\ndamage-receive=1|2|1\n";
    const auto observer=parse(target),victim=parse(std::string(target)+receive);
    std::string fragile(target);
    fragile.replace(fragile.find("health=500"),10,"health=40");
    BattleMvpConfig config;
    config.declared_actors=6;config.teams_declared=true;config.teams={1,0,1,0,1,0};
    config.packages={observer,observer,victim,parse(fighter),parse(fragile+receive),observer};
    config.spawn={BattlePoint{-400,-400},BattlePoint{-400,400},BattlePoint{0,360},
                  BattlePoint{0,0},BattlePoint{0,180},BattlePoint{400,400}};
    config.team_force={1000,1000};
    NativeBattleMvp world;
    check(world.start(config),"six-slot hit history fixture");
    unsigned hits=0;
    for(unsigned tick=0;tick<100;++tick){
        std::array<GamePadState,kBattleMvpMaxActors> pads{};
        std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{};
        if(tick<81&&tick%9==0)inputs[3].pressed=BorgBattleInputs::b;
        check(world.step_roster(pads,inputs,false),"later-slot shot step");
        for(const auto& e:world.package_events())if(e.kind==BorgBattleEventKind::Hit){
            check(e.actor==3&&e.recipient==(hits?2:4)&&e.value==40,"record actual hit slot and final HP amount");
            ++hits;
        }
    }
    const auto& actors=world.actors();
    check(hits==9&&!actors[4].health&&actors[2].health==180&&world.team_force()[1]==640&&
          world.team_tally()[0]==900&&actors[3].damage_credited==360,
          "history does not alter hits, force drain or attacker credit");
    for(unsigned slot:{0u,1u,3u,5u}){
        const auto& observer_state=actors[slot];
        const bool allied=observer_state.team==1;
        check(observer_state.hit_history_index==1&&observer_state.hit_history_count==(allied?9:0)&&
              observer_state.hit_history_total==(allied?360u:0u)&&
              std::all_of(observer_state.hit_history.begin(),observer_state.hit_history.end(),[&](const auto& r){
                  return r==BattleMvpHitRecord{u16(allied?4:3),2};
              }),"each observer's ninth record overwrites its first and preserves its own relation");
    }
    check(actors[2].hit_history_index==1&&actors[2].hit_history_count==1&&actors[2].hit_history_total==40&&
          actors[2].hit_history[0]==BattleMvpHitRecord{4,4},
          "a recipient skips its own hit records but observes hits on its ally");
    check(!actors[4].hit_history_index&&actors[4].hit_history_count==8&&actors[4].hit_history_total==320&&
          actors[4].hit_history[7]==BattleMvpHitRecord{4,2},"a defeated slot still owns its admitted observer history");
    check(world.start(config),"restart the same roster");
    for(const auto& actor:world.actors())check(!actor.hit_history_index&&!actor.hit_history_count&&!actor.hit_history_total&&
        std::all_of(actor.hit_history.begin(),actor.hit_history.end(),[](const auto& r){return r==BattleMvpHitRecord{};}),
        "restart clears each observer's records and counts");
}
struct CommitMuzzle final:IBorgBattleOrigins {
    mutable unsigned visits=0;
    bool socket(unsigned owner,const BattleMvpActor& actor,u32 tick,u8 move,u16 frame,const BorgBattleSocket& spec,
                BattleMvpVec* out)const override{
        ++visits;
        check(owner==0&&tick==11&&move==0&&frame==10&&spec.bone==1&&actor.package_aim_heading&&
              std::abs(actor.aim_facing.x)<1e-5f&&actor.aim_facing.z>.999f,"committed aim reaches the socket sampler");
        *out={actor.position[0]+12,actor.position[1]+65,actor.position[2]+30};
        return true;
    }
};
void contact_sound_cases(){
    const std::string ordinary=std::string(player)+
        "projectile=second|beam|1|60|0|0|0|8|30|19|ignore-floor\n"
        "release-followup=b-shot|2|second\n";
    const std::string cue="contact-sound=b-shot|2|6|audio/hit-a.pcm|audio/hit-b.pcm\n";
    const auto attacker=parse(ordinary+cue);
    const auto recipient=parse(std::string(target)+"contact-sound-band=2\n");
    const auto unbound=parse(target);
    const auto refused=parse(std::string(target)+"contact-sound-band=2\ndamage-mask=2\n");
    NativeBattleMvp world;BattleMvpConfig config;
    config.spawn={BattlePoint{0,0},BattlePoint{0,140}};
    BorgMovementAudio audio;BorgContactSoundBank samples;std::vector<s16> output;
    samples[4]={2000,2000};samples[5]={4000,4000};
    const std::array sounds{BorgAudioSlot{.contact=&samples},BorgAudioSlot{}};
    for(const auto& receiver:{recipient,unbound,refused,recipient}){
        config.packages={attacker,receiver};
        check(world.start(config),"contact cue fixture");
        std::vector<u16> codes;std::vector<s16> pcm;
        for(unsigned tick=0;tick<30;++tick){
            const bool fire=tick==0||tick==16;
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                 {BorgBattleInputs{u8(fire?BorgBattleInputs::b:0),0,0},{}}),"contact audio tick");
            check(audio.visit(world,sounds,&output),"contact audio mix");
            for(const auto& event:world.package_events())if(event.kind==BorgBattleEventKind::ContactSound){
                check(event.actor==0&&event.recipient==1&&event.move==0&&event.object,
                      "sound event preserves contact attribution");
                codes.push_back(event.value);
            }
            if(audio.contact_started()){
                check(audio.contact_started()==1&&audio.contact_nonzero()&&!output.empty()&&
                      !audio.visit(world,sounds,&output),"one accepted cue visit per tick");
                pcm.push_back(output[0]);
            }
        }
        if(receiver==recipient)
            check(world.hits()==4&&codes==std::vector<u16>{4,5}&&pcm==std::vector<s16>{700,1400},
                  "same-tick hits share the cooldown; next hit flips parity and new rounds reset it");
        else check(codes.empty()&&pcm.empty()&&world.hits()==(receiver==unbound?4u:0u),
                   "unqualified recipients and rejected hits get no contact sound");
    }
    BorgGameplayProfile reject;
    for(const auto& text:{ordinary+cue+cue,ordinary+cue+"impact-sound=second|actor|audio/old.pcm\n",
                          ordinary+cue+"blast=shot|actor|160|19|opponent\n",
                          ordinary+"contact-sound=b-shot|4|6|audio/x.pcm|audio/y.pcm\n",
                          ordinary+"contact-sound=b-shot|0|13|audio/x.pcm|audio/y.pcm\n",
                          ordinary+"contact-sound=b-shot|0|1|../x.pcm|audio/y.pcm\n",
                          std::string(target)+"contact-sound-band=0\ncontact-sound-band=0\n"})
        check(!borg_read_gameplay_profile(text,&reject,nullptr),"ambiguous or out-of-scope contact audio refuses");
}
void roster_audio_cases(){
    const auto fighter=parse(std::string(player)+
        "action-sound=b-shot|audio/action.pcm\nrelease-sound=b-shot|2|audio/paid.pcm\n"
        "launch-sound=shot|audio/launch.pcm\n");
    BattleMvpConfig config;
    config.declared_actors=kBattleMvpMaxActors;config.packages.fill(fighter);
    config.spawn={BattlePoint{-450,-450},BattlePoint{450,-450},BattlePoint{-450,0},
                  BattlePoint{450,0},BattlePoint{-450,450},BattlePoint{450,450}};
    NativeBattleMvp world;BorgMovementAudio audio;
    std::vector<s16> pcm;
    std::array<BorgActionSoundBank,kBattleMvpMaxActors> actions;
    std::array<BorgReleaseSoundBank,kBattleMvpMaxActors> releases;
    std::array<BorgLaunchSoundBank,kBattleMvpMaxActors> launches;
    BorgMovementSoundBank movement;
    for(auto& clip:movement)clip={2000,2000};
    std::array<BorgAudioSlot,kBattleMvpMaxActors> bindings{};
    for(unsigned i=0;i<bindings.size();++i){
        const auto sample=s16((i+1)*1000);
        actions[i][0].assign(kBorgMovementAudioFrames*2*4,sample);
        releases[i][0]={0,2,{2000,2000}};
        launches[i][0]={1000,1000};
        bindings[i]={.launch=&launches[i],.release=&releases[i],.action=&actions[i]};
    }
    auto step=[&](unsigned press,unsigned jump=0){
        std::array<GamePadState,kBattleMvpMaxActors> pads{};
        std::array<BorgBattleInputs,kBattleMvpMaxActors> buttons{};
        for(unsigned i=0;i<buttons.size();++i){
            if(press&(1u<<i))buttons[i].pressed=BorgBattleInputs::b;
            pads[i].b=(jump&(1u<<i))!=0;
        }
        check(world.step_roster(pads,buttons,false),"roster audio tick");
    };
    const unsigned all=(1u<<kBattleMvpMaxActors)-1,tail=1u<<(kBattleMvpMaxActors-1);
    for(bool reserved:{false,true}){
        for(auto& binding:bindings)binding.movement=reserved?&movement:nullptr;
        check(world.start(config),"start roster audio round");step(all);
        check(!audio.visit(world,std::span<const BorgAudioSlot>(bindings).first(2),&pcm),
              "a duel-sized binding cannot omit the later live slots");
        check(audio.visit(world,bindings,&pcm)&&audio.mixed_actors()==all&&audio.dropped()==0&&
              !pcm.empty()&&pcm[0]==7350,"all six actor-specific action samples reach the common bus");
        check(audio.action().starts==6&&audio.action().blocks==1&&audio.action().nonzero&&
              !audio.launch().blocks&&!audio.launch().nonzero&&!audio.release().blocks&&!audio.release().nonzero,
              "active action samples do not masquerade as launch or debit samples");
        step(0);
        auto foreign=bindings;foreign.back().action=&actions[0];
        check(!audio.visit(world,foreign,&pcm)&&audio.visit(world,bindings,&pcm),
              "mid-round bank replacement refuses without consuming the legitimate tick");
        step(0);
        check(audio.visit(world,bindings,&pcm)&&audio.mixed_actors()==all&&world.shots_spawned()==kBattleMvpMaxActors,
              "the paid releases and shared mixing cannot alter combat or lose active voices");
        check(audio.launch_started()==(reserved?1:6)&&audio.release_started()==(reserved?1:6)&&
              audio.launch().blocks==1&&audio.launch().nonzero&&audio.release().blocks==1&&audio.release().nonzero&&
              audio.dropped()==(reserved?10:0)&&pcm[0]==(reserved?8400:13650)&&pcm[8]==7350,
              "reserve movement lanes, admit valid new cues in event order, and do not steal any active tails");
    }
    check(world.start(config),"restart saturated roster");step(0);
    check(audio.visit(world,bindings,&pcm)&&pcm.empty()&&!audio.mixed_actors(),"no old voices cross the new round");
    step(tail);
    check(audio.visit(world,bindings,&pcm)&&audio.mixed_actors()==tail&&pcm[0]==2100,
          "the last slot owns its sample and can start after saturation has cleared");
    check(world.start(config),"restart for last-slot movement cue");step(0,tail);
    check(audio.visit(world,bindings,&pcm)&&audio.mixed_actors()==tail&&pcm[0]==2000,
          "the last actor's two movement lanes mix without old action audio");

    // A single fast shooter can overlap more than eight long launch clips
    // without using the other actors' sample bindings.
    const auto rapid=parse(std::string(player)+
        "move=rotary|b|40|grounded|10|0:1\nheld-fire=rotary|none|0|shot|8|8|2|0\n"
        "launch-sound=shot|audio/launch.pcm\n");
    config={};config.packages={rapid,parse(target)};
    config.spawn={BattlePoint{0,0},BattlePoint{0,600}};
    check(world.start(config),"rapid audio fixture");
    launches[0][0].assign(kBorgMovementAudioFrames*2*48,1000);
    const std::array rapid_slots{BorgAudioSlot{.launch=&launches[0]},BorgAudioSlot{}};
    unsigned started=0;
    for(unsigned i=0;i<36;++i){
        check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                         {BorgBattleInputs{u8(!i?BorgBattleInputs::b:0),BorgBattleInputs::b,0},{}})&&
              audio.visit(world,rapid_slots,&pcm),"rapid audio visit");
        started+=audio.launch_started();
        check(!audio.dropped()&&started==world.shots_spawned()&&
              (!started||(!pcm.empty()&&pcm[0]==s16(started*350)&&audio.mixed_actors()==1)),
              "all overlapping launches keep their source sample");
    }
    check(started>8,"exercise shared cue capacity beyond eight voices");
}
void contact_impact_cases(){
    const std::string ordinary=std::string(player)+
        "projectile=second|beam|1|60|0|0|0|8|30|19|ignore-floor\n"
        "release-followup=b-shot|2|second\n";
    const std::string bank="impact-record-bank=visual/contact.hsd\n";
    const std::string team0="contact-impact=b-shot|0|2|100|16\n";
    const std::string team1="contact-impact=b-shot|1|144|100|3\ncontact-impact=b-shot|1|145|100|5\n";
    const auto attacker=parse(ordinary+bank+team0+team1);
    const auto receiver=parse(std::string(target)+"contact-impact-receive=normal\n");
    const auto unbound=parse(target);
    BattleMvpConfig config;NativeBattleMvp world;
    config.spawn={BattlePoint{0,0},BattlePoint{0,140}};
    for(unsigned scenario=0;scenario<3;++scenario){
        const unsigned team=scenario!=0;
        config.teams_declared=true;config.teams={u8(team),u8(1-team)};
        config.packages={attacker,scenario==2?unbound:receiver};
        check(world.start(config)&&std::none_of(world.impact_records().begin(),world.impact_records().end(),
              [](const auto& record){return record.ticks!=0;}),"new round has no contact artwork");
        for(unsigned tick=0;tick<12&&!world.hits();++tick)
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                 {BorgBattleInputs{u8(tick==0?BorgBattleInputs::b:0),0,0},{}}),"contact art fixture tick");
        check(world.hits()==2&&world.actors()[1].health==462,"art has no HP or carrier effect");
        const auto& records=world.impact_records();
        const unsigned active=unsigned(std::count_if(records.begin(),records.end(),[](const auto& r){return r.ticks!=0;}));
        const auto& rings=world.impacts();
        bool ring=std::any_of(rings.begin(),rings.end(),[](const auto& r){return r.ticks!=0;});
        if(scenario==2)check(!active&&ring,"unqualified receiver retains the ordinary ring");
        else{
            check(active==1+team&&!ring&&records[0].owner==0&&records[0].binding==borg_contact_impact_slot(0,team,0)&&
                  records[0].ticks==(team?3:16),"one qualified impact replaces the ring with the attacking team's layers");
            if(team){
                check(records[1].binding==borg_contact_impact_slot(0,team,1)&&records[1].ticks==5,
                      "the second layer keeps its own lifetime");
                for(unsigned i=0;i<3;++i)check(world.step({},false),"step contact record expiry");
                check(!records[0].ticks&&records[1].ticks==2,"layers retire independently");
            }
        }
    }
    BorgGameplayProfile reject;
    for(const auto& rules:{ordinary+bank+team0,ordinary+team0+team1,
                           ordinary+bank+team0+team1+team0,ordinary+bank+team0+team1+
                               "impact-record=second|actor|22|100|18\n",
                           ordinary+bank+team0+team1+"blast=shot|actor|160|19|opponent\n",
                           std::string(target)+"contact-impact-receive=normal\ncontact-impact-receive=normal\n"})
        check(!borg_read_gameplay_profile(rules,&reject,nullptr),"incomplete, mixed or duplicate contact impacts refuse");
}
void contact_pose_hold_cases(){
    const std::string marker="contact-pose-hold-receive=normal\n";
    const std::string shot="contact-pose-hold=b-shot|3|receiver\n";
    const std::string swing="move=swing|x|40|grounded|12|0:0\nmelee=swing|3|6|100|40|52|44|12\n"
                            "contact-pose-hold=swing|5|bodies\n";
    const auto attacker=parse(std::string(player)+marker+shot+swing+
        "projectile=second|beam|1|60|0|0|0|8|30|19|ignore-floor\n"
        "release-followup=b-shot|2|second\n");
    NativeBattleMvp world;BattleMvpConfig config;
    config.spawn={BattlePoint{0,0},BattlePoint{0,120}};
    for(unsigned scenario=0;scenario<4;++scenario){
        config.packages={attacker,parse(std::string(player)+(scenario==2?"":marker)+(scenario==3?"damage-mask=2\n":""))};
        check(world.start(config)&&!world.actors()[0].contact_pose_hold_ticks&&!world.actors()[1].contact_pose_hold_ticks,
              "restart clears the local presentation hold");
        for(unsigned tick=0;tick<15&&!world.hits();++tick)
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                 {BorgBattleInputs{u8(tick==0?(scenario==1?BorgBattleInputs::x:BorgBattleInputs::b):0),0,0},{}}),
                 "contact pose hold fixture tick");
        const unsigned expected=scenario==0?3:scenario==1?5:0;
        check(world.actors()[1].contact_pose_hold_ticks==expected&&world.actors()[0].contact_pose_hold_ticks==(scenario==1?5:0)&&
              world.hits()==(scenario==3?0:scenario==1?1:2),
              "projectiles hold only an opted-in receiver, melee holds both bodies, and repeated same-tick hits do not stack");
        const auto old=world.actors()[1].position;
        GamePadState move;move.dpad_right=true;
        check(world.step({GamePadState{},move},false)&&world.actors()[1].position!=old&&
              world.actors()[1].contact_pose_hold_ticks==(expected?expected-1:0),
              "presentation hold clocks down without blocking movement");
    }
    BorgGameplayProfile rejected;
    for(const auto& suffix:{shot+shot,marker+marker,shot+"blast=shot|actor|160|19|opponent\n",
                            std::string("contact-pose-hold=b-shot|3|bodies\n"),
                            std::string("contact-pose-hold=b-shot|8|receiver\n"),
                            std::string("contact-pose-hold=unknown|3|receiver\n")})
        check(!borg_read_gameplay_profile(std::string(player)+suffix,&rejected,nullptr),"invalid or indirect pose hold refuses");
}
void pose_followup_api_cases(){
    const std::string rules=std::string(player)+
        "move=slash|b|30|grounded|24|0:0\nmelee=slash|9|14|88|38|52|44|12\n";
    const std::string follow="pose-followup=slash|6|1:1|0\n";
    const auto authored=parse(rules+follow);
    const auto& move=authored->moves.back();
    check(move.pose_followup&&move.pose_followup->frame==6&&move.pose_followup->clip.choice==1&&
          move.pose_followup->start==0&&move.melee->first==9&&move.last_marker()==14&&
          move.duration==24&&move.melee->damage==12,"pose-followup does not replace any melee clock or mechanic");
    BorgGameplayProfile rejected;
    for(const auto invalid:{"pose-followup=slash|0|1:1|0\n","pose-followup=slash|10|1:1|0\n",
                            "pose-followup=slash|6|none|0\n","pose-followup=slash|6|1:1|601\n",
                            "pose-followup=missing|6|1:1|0\n","pose-followup=b-shot|2|1:1|0\n"})
        check(!borg_read_gameplay_profile(rules+invalid,&rejected,nullptr),"invalid or out-of-scope pose follow-up refuses");
    check(!borg_read_gameplay_profile(rules+follow+follow,&rejected,nullptr)&&
          !borg_read_gameplay_profile(rules+follow+"release=slash|9|primary|1|shot\n",&rejected,nullptr),
          "duplicate or mixed projectile-melee pose follow-up refuses");
    auto mutated=*authored;mutated.moves.back().pose_followup->frame=23;
    check(!borg_gameplay_profile_valid(mutated),"direct profile construction obeys the same pose follow-up bound");
}
void damage_role_cases(){
    const std::string credit="damage-credit=0|2|0.5\ndamage-credit=1|1.5|1\n";
    const std::string receive="damage-receive=0|0.5|1\ndamage-receive=1|2|1\n";
    const auto receiver=parse(std::string(target)+receive);
    const auto melee=parse(std::string(player)+credit+
        "move=slash|b|30|grounded|18|0:0\nmelee=slash|4|8|90|40|60|22|20\n");
    auto hit=[&](const auto& attacker,const auto& defender,bool swap,u8 button=BorgBattleInputs::b,
                 f32 distance=140){
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={attacker,defender};config.spawn={BattlePoint{0,0},BattlePoint{0,distance}};
        config.teams={u8(swap),u8(!swap)};config.teams_declared=true;
        check(world.start(config),"split damage role fixture starts");
        for(unsigned tick=0;tick<20&&!world.hits();++tick)
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                {BorgBattleInputs{tick==0?button:u8(0),0,0},{}}),"split damage role fixture steps");
        check(world.hits()==1,"split damage role fixture lands one hit");
        return defender->health-world.actors()[1].health;
    };
    check(hit(melee,receiver,false)==40&&hit(melee,receiver,true)==15,
          "credit follows the attacker team and class/rank follow the opposite receiver team");
    check(hit(parse(std::string(player)+credit),receiver,false)==38,
          "the same split factors apply at a direct projectile hit");
    check(hit(melee,parse(target),false)==20,"an unbound receiver does not partially scale a new credit profile");
    check(hit(parse(std::string(player)+"damage-side=0|0.5|1|1|1\n"),receiver,false)==9,
          "legacy rows do not stack on the new receiver factors");
    const auto field=parse(std::string(player)+credit+
        "move=well|x|80|any|4|0:4\nfield=well|1|sphere|170|170|170|10|400|50|95|50|160|80\n"
        "field-core-damage=well|enemies|40|7|3\n");
    check(hit(field,receiver,false,BorgBattleInputs::x,400)==7,"an indirect field never borrows split direct-hit factors");

    const std::string paired_roles="damage-credit=0|1|1\ndamage-credit=1|1|1\n"
        "damage-receive=0|1|1\ndamage-receive=1|1|1\n";
    const auto copper=parse(std::string(player)+paired_roles+
        "damage-matchup-group=copper\ndamage-matchup-from=silver|0.75\n");
    const auto silver=parse(std::string(player)+paired_roles+
        "damage-matchup-group=silver\ndamage-matchup-from=copper|1.25\n");
    const auto neutral=parse(std::string(player)+paired_roles+"damage-matchup-group=author-neutral\n");
    check(hit(copper,silver,false)==23&&hit(silver,copper,false)==14&&
          hit(neutral,silver,false)==19,"matchups use receiver-owned rows indexed by the attacking group");

    BorgGameplayProfile rejected;
    for(const auto& bad:{std::string("damage-credit=0|1|1\n"),std::string("damage-receive=1|1|1\n"),
                         credit+"damage-credit=1|1|1\n",credit+"damage-vs=10|1|1|1|1\n",
                         credit+"damage-side=0|1|1|1|1\n",credit+"damage-factors=1|1|1|1\n",
                         std::string("damage-credit=2|1|1\n"),std::string("damage-receive=0|nan|1\n")})
        check(!borg_read_gameplay_profile(std::string(player)+bad,&rejected,nullptr),
              "split damage roles refuse incomplete, invalid, duplicate or mixed attacker rows");
    auto malformed=*melee;malformed.damage_credit.declared=1;
    check(!borg_gameplay_profile_valid(malformed),"programmatic damage roles need the same validated pair");
    for(const auto& bad:{paired_roles+"damage-matchup-from=copper|1.25\n",
                         paired_roles+"damage-matchup-group=silver\ndamage-matchup-from=copper|1.25\n"
                                      "damage-matchup-from=copper|0.9\n",
                         credit+"damage-matchup-group=silver\ndamage-matchup-from=copper|1.25\n",
                         std::string("damage-matchup-group=copper\n")})
        check(!borg_read_gameplay_profile(std::string(player)+bad,&rejected,nullptr),
              "matchup rows require a unique incoming group and an opted-in receiving role");
}
void contact_power_cases(){
    const std::string shared=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
projectile=shot|beam|1|60|0|0|0|8|30|19|ignore-floor
move=primary|b|10|any|8|0:4
move=secondary|x|11|any|8|0:4
release=primary|2|none|0|shot
release=secondary|2|none|0|shot
)";
    const std::string power="contact-power=primary|30\n";
    const auto shoot=parse(shared+power);
    check(shoot->projectiles[0].damage==19&&shoot->moves[0].contact_power==30&&
          !shoot->moves[1].contact_power,"contact-power does not mutate a shared projectile definition");
    auto hit=[](const auto& attacker,const auto& defender,u8 button,f32 distance){
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={attacker,defender};config.spawn={BattlePoint{0,0},BattlePoint{0,distance}};
        check(world.start(config),"contact power fixture starts");
        for(unsigned tick=0;tick<30&&!world.hits();++tick)
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                {BorgBattleInputs{tick==0?button:u8(0),0,0},{}}),"contact power fixture steps");
        check(world.hits()==1,"contact power fixture lands one hit");
        return 500-world.actors()[1].health;
    };
    check(hit(shoot,parse(target),BorgBattleInputs::b,200)==30&&
          hit(shoot,parse(target),BorgBattleInputs::x,200)==19,
          "only the projectile emitted by the declaring move inherits its new base");
    const auto melee=parse(std::string(player)+
        "move=slash|b|30|grounded|18|0:0\nmelee=slash|4|8|90|40|60|22|12\n"
        "contact-power=slash|40\ndamage-credit=0|1|1\ndamage-credit=1|1|1\n");
    const auto receiver=parse(std::string(target)+"damage-receive=0|1|1\ndamage-receive=1|0.5|1\n");
    check(hit(melee,receiver,BorgBattleInputs::b,90)==20,
          "the recovered melee base passes through the same receiver scaling pipeline");
    BorgGameplayProfile rejected;
    for(const auto& bad:{std::string("contact-power=primary|0\n"),std::string("contact-power=primary|10001\n"),
                         std::string("contact-power=missing|30\n"),power+power,
                         power+"blast=shot|actor|160|19|opponent\n",
                         power+"melee=primary|1|2|90|40|60|22|12\n"})
        check(!borg_read_gameplay_profile(shared+bad,&rejected,nullptr),
              "invalid, mixed or indirect contact-power refuses");
}
std::string damage_ladder(std::string_view key,unsigned cell,std::string_view factor,unsigned teams=3){
    std::string lines;
    for(unsigned team=0;team<2;++team)if(teams&(1u<<team)){
        lines+=std::string(key)+"="+std::to_string(team);
        for(unsigned i=0;i<kBorgDamageLadderCells;++i){
            lines+='|';lines+=i==cell?factor:"1.0";
        }
        lines+='\n';
    }
    return lines;
}
void damage_receiver_ladder_cases(){
    check(!borg_damage_hp_cell(250,300,49)&&
          borg_damage_hp_cell(250,300,50)==0&&borg_damage_hp_cell(250,300,51)==1&&
          borg_damage_hp_cell(100,100,20)==7&&borg_damage_hp_cell(10,100,20)==31,
          "HP probe subtracts raw base, skips above 200, and clamps the divisor and zero-HP index");
    check(!borg_damage_force_cell(0,0)&&borg_damage_force_cell(30,30)==0&&
          borg_damage_force_cell(11,30)==21&&borg_damage_force_cell(0,30)==31,
          "force lookup uses a tracked cap, including a depleted pool");
    const std::string credit="damage-credit=0|1|1\ndamage-credit=1|1|1\n";
    const std::string receive="damage-receive=0|1|1\ndamage-receive=1|1|1\n";
    const auto shooter=parse(std::string(player)+credit);
    const std::string force=damage_ladder("damage-receive-force",21,"0.5");
    const auto receiver=parse(std::string(target)+receive+force);
    for(bool tracked:{false,true}){
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={shooter,receiver};config.team_force[1]=tracked?30u:0u;
        config.spawn={BattlePoint{0,0},BattlePoint{0,140}};
        check(world.start(config),"receiver force ladder fixture");
        bool saw_first=false;
        for(unsigned tick=0;tick<30&&world.hits()<2;++tick){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8((tick==0||tick==12)?BorgBattleInputs::b:0),0,0},{}}),"force ladder hit step");
            if(!saw_first&&world.hits()==1){
                check(world.actors()[1].health==481&&world.team_force()[1]==(tracked?11u:0u),
                      "first hit probes the full pool before decrementing it");
                saw_first=true;
            }
        }
        check(saw_first&&world.hits()==2&&world.actors()[1].health==(tracked?472u:462u)&&
              world.team_force()[1]==(tracked?2u:0u),
              "second hit uses remaining force, while an untracked pool stays neutral");
    }
    BorgGameplayProfile rejected;
    check(!borg_read_gameplay_profile(std::string(target)+force,&rejected,nullptr)&&
          !borg_read_gameplay_profile(std::string(target)+receive+damage_ladder("damage-receive-hp",31,"0.5",1),&rejected,nullptr)&&
          !borg_read_gameplay_profile(std::string(target)+receive+force+force,&rejected,nullptr)&&
          !borg_read_gameplay_profile(std::string(target)+receive+damage_ladder("damage-receive-hp",31,"0"),&rejected,nullptr),
          "receiver ladders refuse missing roles, incomplete pairs, duplicate teams and invalid cells");
}
void damage_attacker_ladder_cases(){
    check(borg_damage_hp_cell(80,100)==7&&borg_damage_hp_cell(80,100,19)==13,
          "outgoing HP uses the live pre-hit health, not the receiving projection");
    std::string attacker(player);
    attacker.replace(attacker.find("health=250"),10,"health=100");
    const std::string credit="damage-credit=0|1|1\ndamage-credit=1|1|1\n";
    const std::string curves=damage_ladder("damage-credit-hp",7,"2")+
                              damage_ladder("damage-credit-force",22,"1.5");
    const std::string marker="damage-credit-ladders=b-shot\n";
    const auto shooter=parse(attacker+credit+curves+marker+
        "move=swing|x|30|grounded|18|0:0\nmelee=swing|4|8|90|40|60|22|19\n");
    const auto opponent=parse(std::string(player)+"contact-power=b-shot|20\n"
        "damage-receive=0|1|1\ndamage-receive=1|1|1\n");
    for(unsigned scenario=0;scenario<3;++scenario){
        NativeBattleMvp world;BattleMvpConfig config;config.packages={shooter,opponent};
        config.spawn={BattlePoint{0,0},BattlePoint{0,140}};
        config.team_force[0]=scenario==1?0:30;
        check(world.start(config),"attacker ladder fixture");
        for(unsigned tick=0;tick<26&&world.hits()<2;++tick){
            const u8 attack=tick==12?(scenario==2?BorgBattleInputs::x:BorgBattleInputs::b):0;
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                {BorgBattleInputs{attack,0,0},BorgBattleInputs{u8(tick==0?BorgBattleInputs::b:0),0,0}}),
                "attacker ladder exchanges a wound and one response");
        }
        const unsigned expected=scenario==0?57u:scenario==1?38u:19u;
        check(world.hits()==2&&world.actors()[0].health==80&&world.actors()[1].health==250-expected&&
              world.team_force()[0]==(scenario==1?0u:10u),
              "only the marked live move receives the attacker HP and tracked-force bonuses");
    }
    BorgGameplayProfile rejected;
    for(const auto& suffix:{credit+curves,credit+marker,curves+marker,
                            credit+curves+marker+marker,
                            credit+damage_ladder("damage-credit-force",22,"1.5",1)+marker,
                            credit+curves+marker+"blast=shot|actor|160|19|opponent\n"})
        check(!borg_read_gameplay_profile(attacker+suffix,&rejected,nullptr),
              "outgoing ladders refuse missing roles, incomplete tables, absent or mixed direct moves");
}
std::string damage_index_row(std::string_view key,unsigned cells,unsigned bank,unsigned choice,std::string_view factor){
    std::string line=std::string(key)+"="+std::to_string(bank);
    for(unsigned i=0;i<cells;++i)line+=i==choice?"|"+std::string(factor):"|1";
    return line+'\n';
}
void damage_index_cases(){
    const auto row=damage_index_row;
    std::string credit="damage-credit=0|1|1\ndamage-credit=1|1|1\n";
    std::string receive="damage-receive=0|1|1\ndamage-receive=1|1|1\n";
    const auto credit_settings=row("damage-credit-setting",32,0,5,"2")+row("damage-credit-setting",32,1,22,"4");
    const auto credit_ranks=row("damage-credit-rank",8,0,7,"1.5")+row("damage-credit-rank",8,1,7,"4");
    const auto receive_settings=row("damage-receive-setting",32,0,5,"4")+row("damage-receive-setting",32,1,22,"0.5");
    const auto receive_ranks=row("damage-receive-rank",8,0,3,"4")+row("damage-receive-rank",8,1,3,"2");
    const auto shooter=parse(std::string(player)+"contact-power=b-shot|20\n"+credit+credit_settings+credit_ranks);
    const auto defender=parse(std::string(target)+receive+receive_settings+receive_ranks);
    BattleMvpConfig config;
    config.declared_actors=3;config.teams={0,1,0};config.teams_declared=true;
    config.spawn={BattlePoint{-100,0},BattlePoint{0,200},BattlePoint{100,0}};
    NativeBattleMvp world;
    for(unsigned variant=0;variant<3;++variant){
        config.packages={shooter,variant==2?parse(target):defender,shooter};
        if(variant)config.damage_indices=BattleMvpDamageIndices{{5,22},{7,3,0,0},3};
        else config.damage_indices.reset();
        check(world.start(config),"indexed damage fixture");
        std::vector<u16> amounts;
        for(unsigned tick=0;tick<29;++tick){
            std::array<GamePadState,kBattleMvpMaxActors> pads{};
            std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{};
            if(tick==0)inputs[0].pressed=BorgBattleInputs::b;
            if(tick==12)inputs[2].pressed=BorgBattleInputs::b;
            check(world.step_roster(pads,inputs,false),"indexed damage fixture tick");
            for(const auto& event:world.package_events())if(event.kind==BorgBattleEventKind::Hit){
                check(event.recipient==1&&event.actor==(amounts.empty()?0:2),"same-team attackers keep their actor slots");
                amounts.push_back(event.value);
            }
        }
        check(amounts==(variant==1?std::vector<u16>{60,40}:std::vector<u16>{20,20}),
            "setting comes from each team, rank from each actor; no caller indices or split recipient stays at the old amount");
    }
    config.packages={shooter,defender,shooter};
    config.damage_indices->ranks[2]=8;
    check(!world.start(config),"out-of-range rank refuses");
    config.damage_indices->ranks[2]=0;config.damage_indices->settings[1]=32;
    check(!world.start(config),"out-of-range setting refuses");
    config.damage_indices->settings[1]=22;config.damage_indices->rank_count=2;
    check(!world.start(config),"indexes must cover every actor");
    config.damage_indices->rank_count=3;
    config.damage_indices->bank_count=2;
    check(!world.start(config),"partial explicit bank rows refuse");
    config.damage_indices->bank_count=3;config.damage_indices->banks={0,1,2};
    check(!world.start(config),"out-of-range bank refuses");
    config.damage_indices->banks[2]=0;
    check(world.start(config),"an explicit bank for every actor is accepted");
    config.packages[1]=parse(std::string(target)+receive);
    check(!world.start(config),"an existing split role without indexed rows cannot impersonate the selected row");
    BorgGameplayProfile bad;
    for(const auto& text:{std::string(player)+credit_settings+credit_ranks,
                          std::string(player)+credit+credit_settings,
                          std::string(player)+credit+credit_settings+credit_ranks+credit_ranks,
                          std::string(player)+credit+credit_settings+row("damage-credit-rank",8,0,7,"0")+
                              row("damage-credit-rank",8,1,7,"1"),
                          std::string(target)+receive+row("damage-receive-setting",31,0,7,"1.5")+
                              receive_ranks})
        check(!borg_read_gameplay_profile(text,&bad,nullptr),"incomplete or invalid indexed roles refuse");
}
void damage_bank_cases(){
    const auto row=damage_index_row;
    const std::string credit="damage-credit=0|1|1\ndamage-credit=1|1|1\n";
    const std::string receive="damage-receive=0|1|1\ndamage-receive=1|1|1\n";
    std::string attacker(player),recipient(target);
    attacker.replace(attacker.find("health=250"),10,"health=180");
    recipient.replace(recipient.find("health=500"),10,"health=180");
    NativeBattleMvp world;
    BattleMvpConfig config;
    config.spawn={BattlePoint{0,0},BattlePoint{0,140}};
    config.team_force={80,110};
    const auto hit=[&](unsigned expected){
        check(world.start(config),"damage bank fixture starts");
        unsigned amount=0;
        for(unsigned tick=0;tick<14&&!world.hits();++tick){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                             {BorgBattleInputs{tick==0?BorgBattleInputs::b:u8(0),0,0},{}}),
                  "damage bank fixture tick");
            for(const auto& event:world.package_events())if(event.kind==BorgBattleEventKind::Hit){
                check(event.actor==0&&event.recipient==1,"changing a table bank never changes actual contact");
                amount=event.value;
            }
        }
        check(world.hits()==1&&amount==expected&&world.actors()[1].health==180-expected&&
              world.actors()[0].team==0&&world.actors()[1].team==1&&
              world.team_force()[0]==80&&world.team_force()[1]==110-expected,
              "table choice affects only the amount; force still follows the recipient team");
    };

    // The published original HP comparison: raw 40, settings 7,
    // rank 0, same teams, two receiver banks. This is arithmetic only.
    config.packages={
        parse(attacker+"contact-power=b-shot|40\n"+credit+
              row("damage-credit-setting",32,0,7,"1")+row("damage-credit-setting",32,1,7,"1")+
              row("damage-credit-rank",8,0,0,"0.85")+row("damage-credit-rank",8,1,0,"0.85")),
        parse(recipient+receive+
              row("damage-receive-setting",32,0,7,"0.92")+row("damage-receive-setting",32,1,7,"1.04")+
              row("damage-receive-rank",8,0,0,"1.15")+row("damage-receive-rank",8,1,0,"1.15"))};
    config.damage_indices=BattleMvpDamageIndices{{7,7},{0,0},2};
    hit(40); // No override uses the receiver team.
    config.damage_indices->bank_count=2;
    config.damage_indices->banks={0,0};
    hit(35);
    config.damage_indices->banks[1]=1;
    hit(40);

    // Distinct setting/rank indices and four non-neutral ladders make
    // the axes independent even when both actors use the opposite bank.
    config.packages={
        parse(attacker+"contact-power=b-shot|20\ndamage-credit-ladders=b-shot\n"+credit+
              row("damage-credit-setting",32,0,5,"1")+row("damage-credit-setting",32,1,5,"2")+
              row("damage-credit-rank",8,0,2,"1")+row("damage-credit-rank",8,1,2,"1.5")+
              row("damage-credit-hp",32,0,0,"1")+row("damage-credit-hp",32,1,0,"1.5")+
              row("damage-credit-force",32,0,0,"1")+row("damage-credit-force",32,1,0,"2")),
        parse(recipient+receive+
              row("damage-receive-setting",32,0,9,"0.5")+row("damage-receive-setting",32,1,9,"1.5")+
              row("damage-receive-rank",8,0,3,"0.5")+row("damage-receive-rank",8,1,3,"1")+
              row("damage-receive-hp",32,0,4,"0.5")+row("damage-receive-hp",32,1,4,"1")+
              row("damage-receive-force",32,0,0,"1.5")+row("damage-receive-force",32,1,0,"1"))};
    config.damage_indices=BattleMvpDamageIndices{{5,9},{2,3},2};
    hit(30);
    config.damage_indices->banks={1,0};config.damage_indices->bank_count=2;
    hit(33);
}
void damage_floor_cases(){
    const std::string rules=std::string(player)+"contact-power=b-shot|4\n"
        "damage-credit=0|1|1\ndamage-credit=1|1|1\n";
    const std::string floor="contact-minimum=b-shot|1\n";
    const std::string receive="damage-receive=0|0.2|1\ndamage-receive=1|0.2|1\n";
    NativeBattleMvp world;BattleMvpConfig config;
    config.spawn={BattlePoint{0,0},BattlePoint{0,140}};
    config.team_force={100,100};
    for(unsigned variant=0;variant<5;++variant){
        config.damage_scalar=variant==2?0.f:1.f;
        config.packages={parse(rules+(variant==0?"":variant==4?"contact-minimum=x-volley|1\n":floor)),
                         parse(std::string(target)+receive+(variant==3?"damage-mask=2\n":""))};
        check(world.start(config),"native one HP floor fixture");
        int accepted=-1;
        for(unsigned tick=0;tick<14;++tick){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                  {BorgBattleInputs{u8(tick==0?BorgBattleInputs::b:0),0,0},{}}),"floor fixture tick");
            for(const auto& event:world.package_events())if(event.kind==BorgBattleEventKind::Hit)accepted=event.value;
        }
        const unsigned amount=variant==1?1:0;
        check(world.hits()==(variant==3?0:1)&&accepted==(variant==3?-1:int(amount))&&
              world.actors()[1].health==500-amount&&world.team_force()[1]==100-amount,
            "only opted-in positive direct hits affect HP and force; zero scalar and refused hits stay zero");
    }
    BorgGameplayProfile invalid;
    for(const auto& suffix:{floor+floor,std::string("contact-minimum=b-shot|0\n"),
                           std::string("contact-minimum=b-shot|2\n"),std::string("contact-minimum=unknown|1\n"),
                           floor+"blast=shot|actor|160|19|opponent\n"})
        check(!borg_read_gameplay_profile(rules+suffix,&invalid,nullptr),"ambiguous or indirect floor rule refuses");
}
void contact_tier_cases(){
    BattleMvpDamageTier meter;
    meter.accept(255,60);
    check(meter.level==1&&meter.meter==0&&meter.remaining==60,"overshoot is discarded and promotes only once");
    for(unsigned i=0;i<100;++i)meter.accept(100,60);
    check(meter.level==63&&meter.meter==0,"tier caps at the last cell");
    for(unsigned i=0;i<59;++i)meter.advance();
    check(meter.level==63&&meter.remaining==1,"the tier lasts until the final compatible idle tick");
    meter.advance();
    check(!meter.level&&!meter.meter&&!meter.remaining,"expiry clears receiver charge and tier together");
    meter.accept(100,4,50,25);
    check(meter.level==1&&meter.reset_gauge==25,"reset wear and tier charge use different operands");
    meter.accept(100,4,50,25);
    check(meter.level==1&&meter.reset_gauge==50&&meter.reset_this_tick,
          "exact depletion clears the old tier before adding this hit's charge");
    meter.accept(60,4,50,50);
    check(meter.level==1&&meter.meter==60&&meter.reset_gauge==50,
          "one receiver's same-tick reset gate skips further wear, not charge");
    meter.advance();
    meter.accept(40,4,50,25);
    check(meter.level==2&&meter.reset_gauge==25&&!meter.reset_this_tick,"next tick resumes wear");
    for(unsigned i=0;i<3;++i)meter.advance();
    meter.accept(0,4);
    meter.advance();
    check(meter.level==2&&!meter.reset_gauge&&!meter.reset_remaining&&meter.remaining==3,
          "a contact with no wear binding can refresh the tier but not the reset gauge");

    std::string table="damage-tier-receive=18";
    for(unsigned i=0;i<kBorgDamageTierCells;++i)
        table+=i==0?"|1.0":i==1?"|0.8":i==2?"|0.5":"|0.25";
    table+='\n';
    const std::string credit="damage-credit=0|1|1\ndamage-credit=1|1|1\ncontact-power=b-shot|20\n";
    const std::string receive="damage-receive=0|1|1\ndamage-receive=1|1|1\n";
    const std::string scaled="contact-tier=b-shot|60|scale\n",bypass="contact-tier=b-shot|60|bypass\n";
    NativeBattleMvp world;BattleMvpConfig config;
    config.packages={parse(std::string(player)+credit+scaled),parse(std::string(target)+receive+table),
                     parse(std::string(player)+credit+bypass)};
    config.declared_actors=3;config.teams={0,1,0};config.teams_declared=true;
    config.spawn={BattlePoint{-100,0},BattlePoint{0,200},BattlePoint{100,0}};
    check(world.start(config),"receiver-owned tier fixture");
    auto step=[&](u8 left=0,u8 right=0){
        std::array<GamePadState,kBattleMvpMaxActors> pads{};
        std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{};
        inputs[0].pressed=left;inputs[2].pressed=right;
        check(world.step_roster(pads,inputs,false),"tier fixture step");
    };
    const std::array<unsigned,5> amounts{20,20,16,20,10},levels{0,1,1,2,2},meters{60,0,60,0,60};
    unsigned hit=0,previous=500;
    for(unsigned tick=0;tick<58&&hit<amounts.size();++tick){
        const auto button=BorgBattleInputs::b;
        step((tick==0||tick==24||tick==48)?button:0,(tick==12||tick==36)?button:0);
        if(world.hits()==hit)continue;
        const auto& victim=world.actors()[1];
        check(world.hits()==hit+1&&previous-victim.health==amounts[hit]&&
              victim.damage_tier.level==levels[hit]&&victim.damage_tier.meter==meters[hit]&&
              victim.damage_tier.remaining==18,
              "tier uses the prior receiver level, then charges across owners even on a bypass hit");
        previous=victim.health;++hit;
    }
    check(hit==amounts.size(),"all five scoped hits reach the shared receiver");
    for(unsigned i=0;i<18;++i)step();
    check(!world.actors()[1].damage_tier.level&&!world.actors()[1].damage_tier.meter,
          "idle simulation clears the meter without another hit");
    check(world.start(config)&&!world.actors()[1].damage_tier.remaining,"restart has no surviving tier state");
    const std::string wear="contact-tier-reset=b-shot|25\n";
    const std::string capacity="damage-tier-reset=50\n";
    config.packages={parse(std::string(player)+credit+scaled+wear),parse(std::string(target)+receive+table+capacity),
                     parse(std::string(player)+credit+bypass+wear)};
    check(world.start(config),"receiver reset fixture");
    hit=0;previous=500;
    const std::array<unsigned,5> reset_levels{0,0,1,0,1};
    for(unsigned tick=0;tick<58&&hit<amounts.size();++tick){
        const auto button=BorgBattleInputs::b;
        step((tick==0||tick==24||tick==48)?button:0,(tick==12||tick==36)?button:0);
        if(world.hits()==hit)continue;
        const auto& victim=world.actors()[1];
        check(world.hits()==hit+1&&previous-victim.health==20&&victim.damage_tier.level==reset_levels[hit]&&
              victim.damage_tier.reset_gauge==(hit%2?50:25),
              "qualified hits deplete the shared gauge and clear old tier before charging");
        previous=victim.health;++hit;
    }
    check(hit==amounts.size()&&world.start(config)&&!world.actors()[1].damage_tier.reset_remaining,
          "restart clears the separate receiver gauge");
    BorgGameplayProfile rejected;
    for(const auto& suffix:{scaled,credit+scaled+scaled,credit+scaled+"damage-chain=1|0.8|0.5|0.25\n",
                            credit+scaled+"blast=shot|actor|160|19|opponent\n",table,credit+wear,
                            credit+scaled+wear+wear,credit+scaled+"contact-tier-reset=b-shot|256\n",
                            receive+capacity,receive+table+capacity+capacity})
        check(!borg_read_gameplay_profile(std::string(player)+suffix,&rejected,nullptr),
              "contact tier refuses missing roles, duplicates, legacy chain mixing and indirect moves");
}
void aim_commit_cases(){
    constexpr std::string_view setup=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|12|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
projectile=beam|beam|1|60|0|0|0|8|30|19|ignore-floor
origin=beam|1|12|65|30|target-height
move=cannon|x|10|any|13|0:4
aim-lock=cannon|1
release=cannon|10|none|0|beam
)";
    const auto p=parse(setup);
    BorgGameplayProfile rejected;
    for(const auto* extra:{"aim-lock=cannon|0","aim-lock=other|0","guidance=beam|snapshot|0.1|10"})
        check(!borg_read_gameplay_profile(std::string(setup)+extra,&rejected,nullptr),"refuse duplicate, unknown or steering aim override");
    for(bool moving:{false,true}){
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;CommitMuzzle origin;
        config.packages={p,p};config.spawn={BattlePoint{0,0},BattlePoint{0,400}};
        check(world.start(config,&wall),"beam test on synthetic wall terrain");
        for(unsigned i=0;i<24;++i){
            GamePadState recipient;
            if(moving&&i>=2)recipient.dpad_right=true;
            check(world.step({GamePadState{},recipient},false,&wall,nullptr,nullptr,nullptr,
                  {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},{}},&origin),"committed beam visit");
            if(i==1)check(has(world,BorgBattleEventKind::AimCommitted)&&world.actors()[0].package_aim_heading&&!world.shots_spawned(),
                "commits on the authored frame before release");
            if(i==10)check(world.shots_spawned()==1&&world.projectiles()[0].velocity==BattleMvpVec{0,0,60},
                "offset muzzle does not retarget the committed release");
        }
        check(origin.visits==1&&wall.queries==0&&!world.actors()[0].package_aim_heading&&world.hits()==unsigned(!moving),
              "non-occluding beam still requires overlap and clears aim after the move");
    }
}
void body_heading_release_cases(){
    const auto base=std::string(player)+"origin=shot|0|0|0|0|fixed\n";
    BorgGameplayProfile refused;
    check(!borg_read_gameplay_profile(base+"launch-heading=shot|body\nlaunch-heading=shot|body\n",&refused,nullptr)&&
          !borg_read_gameplay_profile(std::string(player)+"origin=shot|0|0|0|0|target-height\nlaunch-heading=shot|body\n",&refused,nullptr),
          "body heading refuses duplicate bindings or a target-pitch socket");
    struct Muzzle final:IBorgBattleOrigins{
        bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec* out)const override{
            *out={18,60,54};return true;
        }
    } muzzle;
    for(bool body:{false,true}){
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={parse(base+(body?"launch-heading=shot|body\n":"")),parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,1000}};
        check(world.start(config),"body-heading release fixture");
        GamePadState right;right.dpad_right=true;
        for(unsigned i=0;i<3;++i)check(world.step({right,GamePadState{}},false,nullptr,nullptr,nullptr,nullptr,
                      {BorgBattleInputs{u8(i==0?BorgBattleInputs::b:0),0,0},{}},&muzzle),"body-heading release tick");
        const auto& actor=world.actors()[0];const auto& shot=world.projectiles()[0];
        check(shot.active&&shot.previous==BattleMvpVec{18,60,54}&&actor.facing.x>.1f&&actor.aim_facing.x<.01f,
              "muzzle position, movement heading and target aim stay independent");
        if(body)check(std::abs(shot.velocity[0]-actor.facing.x*60)<.001f&&std::abs(shot.velocity[2]-actor.facing.z*60)<.001f,
                      "body mode uses accepted heading at release");
        else check(shot.velocity[0]<0&&shot.velocity[2]>59,"ordinary socket launch retains targeted aim");
    }
}
void sustained_beam_cases(){
    constexpr std::string_view setup=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
projectile=ray|beam|1|60|0|0|0|8|12|7|ignore-floor
sustained-beam=ray|700|2|0.05
look=ray|90|255|210|65
move=channel|x|10|any|17|0:4
release=channel|2|none|0|ray
)";
    const auto p=parse(setup),plain=parse(target),recover=parse(std::string(target)+"beam-recovery=3\n");
    std::string clipped_text(setup);
    clipped_text.replace(clipped_text.find("ignore-floor"),12,"clip-on-stage");
    const auto clipped=parse(clipped_text);
    BorgGameplayProfile rejected;
    for(const auto* extra:{"aim-lock=channel|0","sustained-beam=ray|110|1|0.1","guidance=ray|snapshot|0.1|10",
                            "sustained-beam=ghost|110|1|0.1","beam-recovery=121"})
        check(!borg_read_gameplay_profile(std::string(setup)+extra,&rejected,nullptr),"sustained beam rejects ambiguous policy");
    auto invalid_clip=clipped_text;
    invalid_clip.erase(invalid_clip.find("sustained-beam="),std::string_view("sustained-beam=ray|700|2|0.05\n").size());
    check(!borg_read_gameplay_profile(invalid_clip,&rejected,nullptr),"travelling bolt cannot opt into sustained clipping");
    for(unsigned scenario=0;scenario<7;++scenario){
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;
        config.packages={scenario>=4?clipped:p,scenario==1?recover:scenario==3?p:plain};
        config.spawn={BattlePoint{0,0},BattlePoint{0,400}};
        if(scenario==6)wall.plane=500;
        if(scenario>=4)check(!world.start(config),"clipped beam requires qualified stage queries at start");
        check(world.start(config,&wall),"bind sustained beam fixture");
        for(unsigned i=0;i<18;++i){
            GamePadState caster;
            if(scenario==2&&i>=2)caster.dpad_right=true;
            if(scenario==4&&i==7)wall.plane=900;
            if(scenario==5&&i==3)wall.available=false;
            check(world.step({caster,GamePadState{}},false,&wall,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},
                 BorgBattleInputs{u8(i==0&&scenario==3?BorgBattleInputs::x:0),0,0}}),"active beam visit");
            const auto& shot=world.projectiles()[0];
            if(i==2)check(shot.active&&shot.sustained&&shot.package_radius==8&&shot.package_look.size==90&&
                          std::abs(shot.velocity[0])<20&&std::abs(std::hypot(shot.velocity[0],shot.velocity[2])-700)<.001f,
                          "one shared object begins along release aim without a same-visit turn");
            if(i==3&&scenario==2)check(shot.velocity[0]>20&&shot.velocity[0]<60,"one steering step is bounded");
            if(i==4&&scenario==1)check(world.hits()==1,"damage pulse is skipped during recovery");
            if(i==2&&scenario==3)check(world.shots_spawned()==2&&!world.projectiles()[1].active&&world.actors()[0].health==250,
                                      "a hit interrupts the other active owner's beam before its next damage check");
            if(i==2&&(scenario==4||scenario==5))check(shot.beam_fraction>0&&shot.beam_fraction<.02f&&!world.hits(),
                "near wall clips the segment before the target without retiring it");
            if(i==3&&scenario==5)check(!shot.active&&!world.hits(),"refused stage query retires the beam before damage");
            if(i==7&&scenario==4)check(shot.active&&shot.beam_fraction==1&&!world.hits(),
                "the visual endpoint refreshes even on updates without a damage pulse");
            if(i==2&&scenario==6)check(shot.beam_fraction<1&&world.hits()==1,"target ahead of obstruction receives damage");
            if(i==14)check(!shot.active,"beam expires once and does not linger on the last sample");
        }
        const auto hits=world.hits();
        check(wall.queries==(scenario<4?0u:scenario==5?2u:12u)&&world.actors()[1].health==(scenario==3?250u:500u)-7*hits,
              "only clipped beams query stage each visit; visible width does not define contact");
        check(scenario==2?(hits>0&&hits<6):hits==(scenario==1||scenario==4?3u:scenario==5?0u:6u),
              "damage tracks eligible exposure, not a guaranteed total");
    }
    {
        struct RaisedAimWall final:IBattleMvpTerrain {
            f32 plane=170;mutable unsigned queries=0;
            bool height(f32,f32,f32 y,f32* out)const override{*out=y>=200?300.f:0.f;return true;}
            bool supports_projectile_stage()const override{return true;}
            bool projectile_stage(const BattleMvpVec& start,const BattleMvpVec& end,NativeBorgStageProjectileHit* hit)const override{
                ++queries;
                *hit={};
                if(start[2]<plane&&end[2]>=plane)*hit={true,(plane-start[2])/(end[2]-start[2]),2};
                return true;
            }
        } terrain;
        const std::string brace=std::string(player)+"move=brace|x|50|any|18|0:4\nguard=brace|1|16|1|1|shots\n";
        const auto blocker=parse(brace),immune=parse(brace+"damage-mask=2\n");
        BattleMvpConfig config;config.declared_actors=4;config.teams={0,1,1,1};config.teams_declared=true;
        config.spawn={BattlePoint{0,0},BattlePoint{0,100},BattlePoint{0,220},BattlePoint{0,360}};
        config.spawn_query_y[1]=300;
        NativeBattleMvp world;
        for(unsigned scenario=0;scenario<6;++scenario){
            terrain.plane=scenario==5?300.f:170.f;terrain.queries=0;
            const auto front=scenario==1?recover:scenario==2?immune:scenario==3||scenario==4?blocker:plain;
            config.packages={scenario>=4?clipped:p,plain,front,plain};
            check(world.start(config,&terrain)&&world.target_of(0)==1&&world.actors()[1].position[1]==300,
                  "roster beam aims at a fighter above its segment");
            std::vector<unsigned> hit_ticks;
            unsigned blocks=0;
            for(unsigned tick=0;tick<18;++tick){
                std::array<GamePadState,kBattleMvpMaxActors> pads{};
                std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{};
                if(!tick)inputs[0].pressed=inputs[2].pressed=BorgBattleInputs::x;
                check(world.step_roster(pads,inputs,false,&terrain),"roster beam visit");
                if(tick==2&&scenario==4)
                    check(world.projectiles()[0].active&&world.projectiles()[0].beam_fraction<1&&!world.hits(),
                          "tied stage surface clips the beam rather than retiring it");
                for(const auto& e:world.package_events()){
                    if(e.kind==BorgBattleEventKind::GuardBlocked&&e.actor==2)++blocks;
                    if(e.kind!=BorgBattleEventKind::Hit||e.actor!=0)continue;
                    check(e.recipient==(scenario==2?3:2)&&e.value==7,"one pulse uses the first physically eligible recipient");
                    hit_ticks.push_back(e.tick);
                }
            }
            const std::vector<unsigned> full{3,5,7,9,11,13},recovered{3,7,11},guarded{5,7,9,11,13};
            check(hit_ticks==(scenario==4?std::vector<unsigned>{}:scenario==1?recovered:scenario==3?guarded:full)&&
                  blocks==unsigned(scenario==3)&&terrain.queries==(scenario>=4?12u:0u)&&
                  world.target_of(0)==1&&world.actors()[1].health==500,
                  "beam contact, guard and recovery are independent of aiming, with no hit through a wall");
            check(world.actors()[3].health==(scenario==2?458u:500u),
                  "recovery and a guard occlude the farther body; relation refusal does not");
        }
    }
    std::string swept_text(clipped_text);
    const auto steer=swept_text.find("|700|2|0.05");
    swept_text.replace(steer,std::string_view("|700|2|0.05").size(),"|700|2|0");
    swept_text+="beam-sweep=ray|330|490|32\n";
    const auto swept=parse(swept_text);
    check(!borg_read_gameplay_profile(clipped_text+"beam-sweep=ray|330|490|32\n",&rejected,nullptr),
          "scripted sweep cannot steer");
    NativeBattleMvp world;BattleMvpConfig config;WallGround floor;
    floor.plane_is_floor=true;config.packages={swept,plain};config.spawn={BattlePoint{0,0},BattlePoint{200,900}};
    check(world.start(config,&floor),"bind scripted sweep");
    BattleMvpVec seed{},delta{};
    unsigned contacts=0;
    for(unsigned i=0;i<18;++i){
        GamePadState caster;if(i>=3)caster.dpad_right=true;
        check(world.step({caster,GamePadState{}},false,&floor,nullptr,nullptr,nullptr,
                         {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},{}}),"sweep step");
        const auto& shot=world.projectiles()[0];
        if(i==2){seed=shot.position;delta=shot.velocity;check(delta[1]==-490,"sweep has fixed pitch");}
        if(i==13){
            check(shot.active&&shot.velocity==delta&&std::abs(std::hypot(shot.position[0]-seed[0],shot.position[2]-seed[2])-330)<.001f&&
                shot.position[1]==seed[1],"sweep traverses the declared straight path independently of caster input");
        }
        contacts+=has(world,BorgBattleEventKind::StageImpact);
    }
    unsigned effects=0;
    for(const auto& effect:world.impacts())if(effect.explosion){
        check(std::abs(effect.position[1])<.001f&&effect.radius==32,"visual explosion at accepted terrain contact");
        ++effects;
    }
    check(contacts==6&&effects==6&&floor.queries==12&&!world.hits(),"sweep terrain effects have a cadence and do not deal blast damage");
}
void bomb_proximity_cases(){
    constexpr std::string_view setup=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
stock=bombs|1|on-return
projectile=charge|bullet|1|20|-60|1|0|8|12|0|land-on-floor
actor-contact=charge|ignore
blast=charge|expiry|230|20|opponent
return-stock=charge|expiry-or-proximity
move=drop|x|10|any|5|0:4
release=drop|1|bombs|1|charge
)";
    const auto armed_text=std::string(setup)+"bomb-proximity=charge|230|4|blast\n";
    const auto ordinary=parse(armed_text);
    const auto quiet=parse(std::string(setup)+"bomb-proximity=charge|230|4|retire\n");
    BorgGameplayProfile bad;
    check(!borg_read_gameplay_profile(setup,&bad,nullptr)&&
          !borg_read_gameplay_profile(std::string(setup)+"bomb-proximity=charge|230|12|blast\n",&bad,nullptr),
          "proximity return requires a valid trigger");
    const auto has_event=[](auto events,BorgBattleEventKind kind){
        return std::find_if(events.begin(),events.end(),[kind](auto e){return e.kind==kind;});
    };
    for(unsigned scenario=0;scenario<4;++scenario){
        NativeBattleMvp world;BattleMvpConfig cfg;PullGround ground;
        cfg.packages={scenario==1?quiet:ordinary,parse(target)};
        cfg.spawn={BattlePoint{0,0},BattlePoint{0,scenario==2?900.f:200.f}};
        check(world.start(cfg,&ground),"bomb authored fixture");
        unsigned proximity=0,blasts=0,returns=0;
        for(unsigned i=0;i<18;++i){
            if(i==3&&scenario==3)ground.kind=PullGround::Unknown;
            check(world.step({},false,&ground,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},{}}),"bomb visit");
            if(i==3)check(world.package_action(0).stocks[0].current==0&&!has(world,BorgBattleEventKind::BombProximity),
                "unarmed or unsupported bomb does not sense an opponent");
            const auto events=world.package_events();
            const auto prox=has_event(events,BorgBattleEventKind::BombProximity),blast=has_event(events,BorgBattleEventKind::BlastTriggered),
                retired=has_event(events,BorgBattleEventKind::Retired),returned=has_event(events,BorgBattleEventKind::StockReturned);
            if(prox!=events.end()){
                ++proximity;check(i==5&&prox->recipient==1&&prox<retired,"armed landed bomb records its proximity recipient before retirement");
            }
            if(blast!=events.end()){++blasts;check(blast<retired,"blast precedes retirement");}
            if(returned!=events.end()){++returns;check(retired<returned,"stock return follows retirement");}
        }
        check(proximity==unsigned(scenario<2)&&blasts==unsigned(scenario==0||scenario==2)&&returns==unsigned(scenario!=3)&&
              world.actors()[1].health==(scenario==0?480u:500u),
              "blast, quiet retirement, fuse, and unknown support keep independent results");
    }
    const auto magnetic=parse(std::string(setup)+"bomb-proximity=charge|100|4|blast\nbomb-attraction=charge|320|3|6\n");
    check(!borg_read_gameplay_profile(armed_text+"bomb-attraction=charge|229|3|6\n",&bad,nullptr),
          "attraction must reach farther than the blast trigger");
    for(unsigned scenario=0;scenario<3;++scenario){
        NativeBattleMvp world;BattleMvpConfig cfg;WallGround wall;
        wall.plane=scenario==1?76.f:500.f;
        cfg.packages={magnetic,parse(target)};cfg.spawn={BattlePoint{0,0},BattlePoint{0,scenario==2?600.f:200.f}};
        check(!world.start(cfg)&&world.start(cfg,&wall),"magnetic carrier requires the stage query");
        f32 landed_z=0;
        for(unsigned i=0;i<18;++i){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},{}}),"magnetic bomb visit");
            const auto& shot=world.projectiles()[0];
            if(i==4){landed_z=shot.position[2];check(shot.landed&&shot.bomb_travel_speed==0,"no attraction before arming");}
            if(i==5)check(shot.position[2]==landed_z+(scenario==0?3.f:0.f),"first accepted attraction step or refusal");
            if(i==6)check(shot.position[2]==landed_z+(scenario==0?9.f:0.f),"second step caps at authored speed");
            if(i==7)check(shot.position[2]==landed_z+(scenario==0?15.f:0.f)&&!has(world,BorgBattleEventKind::BombProximity)&&
                world.package_action(0).stocks[0].current==0,"capped motion does not consume the sensor or return stock");
        }
        check((scenario==2?wall.queries==0:wall.queries>0)&&world.package_action(0).stocks[0].current==1,
              "out of range skips wall queries and only the terminal fuse returns stock");
    }
    const auto with_shards=std::string(setup)+
        "projectile=shard|bullet|4|28|6|1|0|3|10|4|stop-on-floor\n"
        "bomb-proximity=charge|100|4|retire\nbomb-fuse-tail=charge|3\nblast-children=charge|shard\n";
    const auto fragmentation=parse(with_shards);
    check(!borg_read_gameplay_profile(with_shards+"blast-children=shard|charge\n",&bad,nullptr),
          "fragment definitions cannot recurse");
    NativeBattleMvp world;BattleMvpConfig cfg;PullGround ground;
    cfg.packages={fragmentation,parse(target)};cfg.spawn={BattlePoint{0,0},BattlePoint{0,560}};
    check(world.start(cfg,&ground),"delayed fragmentation fixture");
    unsigned arm_tick=0,burst_tick=0;
    for(unsigned i=0;i<22;++i){
        check(world.step({},false,&ground,nullptr,nullptr,nullptr,
              {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},{}},nullptr),"delayed bomb visit");
        const auto events=world.package_events();
        if(has(world,BorgBattleEventKind::BombFuseCommitted))arm_tick=world.tick();
        if(arm_tick&&!burst_tick)check(world.tick()-arm_tick<=3,"bounded tail");
        if(has(world,BorgBattleEventKind::BlastChildren)){
            burst_tick=world.tick();
            const auto blast=has_event(events,BorgBattleEventKind::BlastTriggered);
            const auto returned=has_event(events,BorgBattleEventKind::StockReturned);
            const auto children=has_event(events,BorgBattleEventKind::BlastChildren);
            check(blast<returned&&returned<children&&children->value==4&&children->object==1,
                  "blast and one stock return precede the deferred child allocation");
            f32 x=0,z=0;unsigned count=0;
            for(const auto& shot:world.projectiles())if(shot.active){
                ++count;x+=shot.velocity[0];z+=shot.velocity[2];
                check(shot.id>1&&shot.owner==0&&shot.born_tick==burst_tick&&shot.position==BattleMvpVec{0,0,74}&&shot.life==10,
                      "fragment starts at blast origin, inherits actor credit, and waits for the next visit");
            }
            check(count==4&&std::abs(x)<.001f&&std::abs(z)<.001f,"even radial dispersion");
        }
        if(arm_tick&&!burst_tick)check(world.shots_spawned()==1&&world.package_action(0).stocks[0].current==0&&world.projectiles()[0].active,
              "fuse tail retains the carrier and spent stock");
    }
    check(arm_tick&&burst_tick==arm_tick+3&&world.shots_spawned()==5&&world.package_action(0).stocks[0].current==1,
           "one authored fuse tail and one child volley");

    struct ChargeRosterGround final:IBattleMvpTerrain {
        bool blocked=false;mutable unsigned queries=0;
        bool height(f32,f32,f32 y,f32* out)const override{*out=y>=200?300.f:0.f;return true;}
        bool supports_projectile_stage()const override{return true;}
        bool projectile_stage(const BattleMvpVec&,const BattleMvpVec&,NativeBorgStageProjectileHit* out)const override{
            ++queries;*out=blocked?NativeBorgStageProjectileHit{true,0.5f,2}:NativeBorgStageProjectileHit{};return true;
        }
    } roster_ground;
    const auto body=parse(target),immune=parse(std::string(target)+"damage-mask=2\n");
    auto all_text=std::string(setup);
    all_text.replace(all_text.find("|opponent"),9,"|all");
    const auto ordinary_roster=parse(std::string(setup)+"bomb-proximity=charge|150|4|blast\n");
    const auto quiet_at_expiry=parse(std::string(setup)+"bomb-proximity=charge|150|11|retire\nbomb-fuse-tail=charge|3\n");
    const auto all_roster=parse(all_text+"bomb-proximity=charge|150|4|blast\n");
    BattleMvpConfig roster;roster.declared_actors=4;roster.teams_declared=true;roster.spawn_query_y[1]=300;
    for(unsigned scene=0;scene<6;++scene){
        const bool moves=scene==3||scene==4;
        roster_ground.blocked=scene==4;roster_ground.queries=0;
        roster.teams={0,1,1,u8(scene==5?1:0)};
        roster.spawn={BattlePoint{0,0},BattlePoint{0,100},BattlePoint{0,200},BattlePoint{90,100}};
        if(moves)roster.spawn[2]={30,187};
        if(scene==5){roster.spawn[2]={45,188};roster.spawn[3]={-45,188};}
        roster.packages={moves?magnetic:scene==1?quiet_at_expiry:scene==2?all_roster:ordinary_roster,
                         body,scene==1?immune:body,body};
        check(world.start(roster,&roster_ground)&&world.target_of(0)==1&&world.actors()[1].position[1]==300,
              "charge fixture keeps the elevated enemy as the caster's aim target");
        unsigned sensed=255,sensor_tick=0,blasts=0,returns=0,tail=0;
        bool attracted=false;
        for(unsigned tick=0;tick<22;++tick){
            std::array<GamePadState,kBattleMvpMaxActors> pads{};
            std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{};
            if(!tick)inputs[0].pressed=BorgBattleInputs::x;
            check(world.step_roster(pads,inputs,false,&roster_ground),"roster charge visit");
            for(const auto& e:world.package_events()){
                if(e.kind==BorgBattleEventKind::BombProximity){check(sensed==255,"one sensor exit per carrier");sensed=e.recipient;sensor_tick=e.tick;}
                blasts+=unsigned(e.kind==BorgBattleEventKind::BlastTriggered);
                returns+=unsigned(e.kind==BorgBattleEventKind::StockReturned);
                tail+=unsigned(e.kind==BorgBattleEventKind::BombFuseCommitted);
            }
            attracted|=world.projectiles()[0].bomb_travel_speed>0&&world.projectiles()[0].position[0]>0;
        }
        check(sensed==(scene==4?255u:scene==5?3u:2u)&&world.target_of(0)==1&&returns==1&&
              world.package_action(0).stocks[0].current==1,
              "the device senses the nearest enemy to itself, breaking ties by later slot and returning stock once");
        check(blasts==unsigned(scene!=1)&&tail==0&&(scene!=1||sensor_tick==13),
              "quiet proximity wins over the tied expiry without committing the fuse tail");
        check(attracted==(scene==3)&&(moves?roster_ground.queries>0:roster_ground.queries==0),
              "attraction follows the physical enemy in X/Z and still respects an obstructed step");
        check(world.actors()[0].health==(scene==2?230u:250u)&&world.actors()[1].health==500&&
              world.actors()[2].health==(scene==1?500u:480u)&&world.actors()[3].health==(scene==2||scene==5?480u:500u),
              "opponent blasts exclude allies; all blasts still include the owner and ally in range");
    }
}
void smoke_cases(){
    constexpr std::string_view smoke_setup=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
projectile=can|bullet|1|20|-60|1|0|8|5|0|land-on-floor
actor-contact=can|ignore
blast=can|expiry|100|0|opponent
move=cloud|x|10|any|4|0:4
release=cloud|1|none|0|can
)";
    constexpr std::string_view aimer_setup=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
projectile=bolt|bullet|1|8|10|0|0|3|8|1|ignore-floor
move=committed|b|10|any|12|0:4
aim-lock=committed|0
release=committed|7|none|0|bolt
)";
    BorgGameplayProfile rejected;
    check(!borg_read_gameplay_profile(smoke_setup,&rejected,nullptr),"zero-damage blast needs an actual smoke effect");
    for(const bool obstructs:{false,true}){
        NativeBattleMvp world;BattleMvpConfig cfg;
        cfg.packages={parse(std::string(smoke_setup)+(obstructs?"blast-smoke=can|110|5|block-aim\n":"blast-smoke=can|110|5|visual\n")),parse(aimer_setup)};
        cfg.spawn={BattlePoint{0,0},BattlePoint{0,400}};
        check(world.start(cfg),"smoke fixture");
        const auto facing=world.actors()[1].facing;
        unsigned born=0;
        for(unsigned i=0;i<17;++i){
            GamePadState target_pad;if(i>=2)target_pad.dpad_right=true;
            check(world.step({GamePadState{},target_pad},false,nullptr,nullptr,nullptr,nullptr,
                  {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},BorgBattleInputs{u8(i==0?BorgBattleInputs::b:0),0,0}}),
                  "smoke step");
            if(has(world,BorgBattleEventKind::SmokeCreated)){
                born=world.tick();check(world.actors()[1].package_target_visible&&world.hits()==0,"creation cannot block aim earlier in the visit or deal damage");
            }
            if(born&&world.tick()>born&&world.tick()<=born+5)
                check(world.actors()[1].package_target_visible!=obstructs,"visual and mechanical clouds differ");
            if(i==7)check(world.actors()[1].package_aim_heading==facing&&world.shots_spawned()==2,
                          "committed shot still releases through the new cloud");
        }
        check(born&&world.actors()[1].package_target_visible&&
              std::none_of(world.smoke_clouds().begin(),world.smoke_clouds().end(),[](const auto& c){return c.parent!=0;}),
              "cloud expiry restores acquisition and leaves no live volume");
        check(world.start(cfg)&&world.smoke_clouds()[0].parent==0,"restart clears cloud ownership");
    }
}
void power_field_cases(){
    constexpr std::string_view setup=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
projectile=bolt|beam|1|140|0|0|0|8|20|10|ignore-floor
move=place|x|10|any|4|0:4
move=fire|b|15|any|4|0:4
release=fire|1|none|0|bolt
)";
    const auto placed=std::string(setup)+"power-field=place|1|20|30|100|60|200|150\n";
    std::string stopped(placed);
    stopped.replace(stopped.find("ignore-floor"),12,"stop-on-stage");
    BorgGameplayProfile invalid;
    check(!borg_read_gameplay_profile(placed+"power-field=place|1|20|8|100|60|200|150\n",&invalid,nullptr),
          "cannot declare two fields on the same move");
    for(unsigned scenario=0;scenario<5;++scenario){
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;
        config.packages={parse(scenario==1?std::string(setup)+"power-field=place|1|20|30|190|60|200|150\n":
                              scenario==2?stopped:scenario==3?std::string(setup)+"power-field=place|1|20|2|100|60|200|150\n":placed),
                         scenario==4?parse(placed):parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,190}};
        check(world.start(config,&wall),"power field placement");
        const auto visit=[&](u8 a=0,u8 b=0){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,{BorgBattleInputs{a,0,0},BorgBattleInputs{b,0,0}}),
                  "power field visit");
        };
        visit(BorgBattleInputs::x,scenario==4?BorgBattleInputs::x:0);visit();
        check(has(world,BorgBattleEventKind::PowerFieldPlaced)&&!world.shots_spawned(),"placement is independent of projectile allocation");
        const auto position=world.fields()[0].centre;
        visit();visit();visit();visit(BorgBattleInputs::b);visit();
        const bool powered=scenario==0||scenario==4;
        check(has(world,BorgBattleEventKind::ShotPowered)==powered&&
              world.actors()[1].health==(scenario==4?250u:500u)-(powered?20u:scenario==2?0u:10u),
              "only a crossing before a receiver or wall boosts direct damage once");
        const auto& bolt=world.projectiles()[0];
        check(bolt.package_radius==8&&bolt.power_visual_percent==(powered?150:100),"visual width changes independently of collision");
        if(world.fields()[0].id)check(world.fields()[0].centre==position,"placed sphere doesn't chase the target");
        check(world.start(config,&wall)&&!world.fields()[0].id,"field state does not survive restart");
    }
    NativeBattleMvp world;BattleMvpConfig config;WallGround terrain;
    std::string defender(target);
    defender.replace(defender.find("health=500"),10,"health=100");
    config.packages={parse(placed+"damage-credit=0|1|1\ndamage-credit=1|1|1\n"),
                     parse(defender+"damage-receive=0|1|1\ndamage-receive=1|1|1\n"+
                           damage_ladder("damage-receive-hp",4,"0.5"))};
    config.spawn={BattlePoint{0,0},BattlePoint{0,190}};
    check(world.start(config,&terrain),"powered HP ladder fixture");
    for(unsigned tick=0;tick<20&&!world.hits();++tick){
        const u8 button=tick==0?BorgBattleInputs::x:tick==5?BorgBattleInputs::b:0;
        check(world.step({},false,&terrain,nullptr,nullptr,nullptr,
            {BorgBattleInputs{button,0,0},{}}),"powered HP ladder step");
    }
    const auto& bolt=world.projectiles()[0];
    check(world.hits()==1&&bolt.package_base_damage==10&&bolt.package_damage==20&&world.actors()[1].health==90,
          "HP response indexes raw ten at cell four, not the power-field doubled damage");
}
void slow_field_cases(){
    constexpr std::string_view setup=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
projectile=bolt|beam|1|100|0|0|0|8|14|10|ignore-floor
guidance=bolt|tracking|0.1|9
move=place|x|20|any|4|0:4
move=fire|b|15|any|4|0:4
release=fire|1|none|0|bolt
)";
    for(bool break_lock:{false,true}){
        const auto p=parse(std::string(setup)+"slow-field=place|1|25|24|200|60|50|50|"+
                           (break_lock?"break-guidance\n":"keep-guidance\n"));
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={p,p};config.spawn={BattlePoint{0,0},BattlePoint{0,400}};
        check(world.start(config),"slow-field fixture");
        const auto visit=[&](u8 a=0,u8 b=0){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,{BorgBattleInputs{a,0,0},BorgBattleInputs{b,0,0}}),"slow visit");
        };
        visit(BorgBattleInputs::x);visit();
        check(has(world,BorgBattleEventKind::SlowFieldPlaced)&&world.fields()[0].centre==BattleMvpVec{0,60,200},"fixed enemy field");
        visit(0,BorgBattleInputs::b);visit();
        const auto& shot=world.projectiles()[0];
        check(shot.position[2]==246&&shot.package_guide_ticks==8,"ordinary approach does not lose guidance");
        visit();
        check(std::abs(shot.position[2]-185.5f)<.001f&&shot.velocity[2]==-100&&
              has(world,BorgBattleEventKind::FieldGuidanceBroken,1)==break_lock&&shot.package_guide_ticks==(break_lock?0:7),
              "field slows only the inside part, plus optional permanent guide break");
        visit();
        check(std::abs(shot.position[2]-96.f)<.001f&&shot.velocity[2]==-100&&shot.package_guide_ticks==(break_lock?0:6),
              "remaining outside segment restores normal speed");
        check(world.start(config)&&!world.fields()[0].id,"restart clears field state");
    }
    const auto actor_profile=parse(std::string(setup)+"slow-field=place|1|60|11|400|50|50|100|keep-guidance\n");
    NativeBattleMvp world;BattleMvpConfig config;config.packages={actor_profile,actor_profile};
    config.spawn={BattlePoint{0,0},BattlePoint{0,400}};
    check(world.start(config),"slow movement fixture");
    for(unsigned i=0;i<24;++i){
        GamePadState mover;if(i>=2)mover.dpad_right=true;
        check(world.step({GamePadState{},mover},false,nullptr,nullptr,nullptr,nullptr,
                         {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},{}}),"actor in slow sphere");
        if(i==10)check(std::abs(world.actors()[1].movement_speed-4)<.001f&&world.actors()[1].package_target_visible,
                       "enemy walk slows without affecting aiming visibility");
    }
    check(std::abs(world.actors()[1].movement_speed-8)<.001f&&!world.fields()[0].id,
          "normal walk cap returns without a lingering slow status");
    const auto combined=std::string(setup)+"field=place|1|box|110|45|250|30|200|50|80|195|220|82\n"
        "field-effect=place|actor-speed|source|150\nfield-effect=place|actor-speed|enemies|50\n"
        "field-effect=place|shot-damage|allies|200\nfield-effect=place|shot-speed|enemies|75\n";
    BorgGameplayProfile rejected;
    check(!borg_read_gameplay_profile(combined+"field-effect=place|actor-speed|source|125\n",&rejected,nullptr),
           "duplicate effect and scope are refused");
    check(!borg_read_gameplay_profile(combined+"field-texture=place|../unsafe.rgba\n",&rejected,nullptr),
           "field visual must be a safe local asset path");
    const auto complex=parse(combined);config.packages={complex,complex};
    check(world.start(config),"registered field effects fixture");
    for(unsigned i=0;i<15;++i){
        GamePadState mover;if(i>=2)mover.dpad_right=true;
        check(world.step({mover,mover},false,nullptr,nullptr,nullptr,nullptr,
                         {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},{}}),"mixed field visit");
        if(i==1)check(has(world,BorgBattleEventKind::FieldPlaced)&&world.fields()[0].spec.effects.size()==4&&
                      world.fields()[0].spec.shape==BorgFieldShape::Box,"one field owns both scopes and both subject classes");
        if(i==14)check(std::abs(world.actors()[0].movement_speed-11.7f)<.01f&&
                       std::abs(world.actors()[1].movement_speed-4)<.001f,"source speeds up while the same box slows an enemy");
    }
}
void resident_beam_field_cases(){
    constexpr std::string_view setup=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
projectile=ray|beam|1|60|0|0|0|8|10|7|ignore-floor
sustained-beam=ray|700|2|0.05
move=place|x|20|any|4|0:4
move=channel|b|10|any|17|0:4
release=channel|1|none|0|ray
)";
    const auto power=parse(std::string(setup)+"power-field=place|1|45|7|250|60|200|150\n");
    const auto slow=parse(std::string(setup)+"slow-field=place|1|100|8|200|60|100|25|break-guidance\n");
    std::string clipped(setup);
    clipped.replace(clipped.find("ignore-floor"),12,"clip-on-stage");
    const auto clipped_power=parse(clipped+"power-field=place|1|45|7|250|60|200|150\n");
    for(unsigned scenario=0;scenario<4;++scenario){
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;
        wall.plane=170;
        config.packages={scenario==2?clipped_power:power,scenario==3?slow:parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,scenario==1?190.f:400.f}};
        check(world.start(config,&wall),"resident field fixture");
        const auto visit=[&](u8 a=0,u8 b=0){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,{BorgBattleInputs{a,0,0},BorgBattleInputs{b,0,0}}),
                  "resident field visit");
        };
        visit(scenario!=3?BorgBattleInputs::x:0,scenario==3?BorgBattleInputs::x:0);
        for(unsigned i=0;i<4;++i)visit();
        visit(BorgBattleInputs::b);visit(); // tick 7, first pulse
        const auto& ray=world.projectiles()[0];
        const unsigned initial=scenario==3?250:500;
        const unsigned first_damage=scenario==0?14:scenario==1?7:0;
        check(ray.active&&ray.package_damage==7&&ray.package_radius==8&&world.actors()[1].health==initial-first_damage,
              "only a downstream contact gets power; clipped and slowed reach excludes farther targets");
        if(scenario<2)check(ray.beam_power_entry>0&&ray.beam_power_entry<ray.beam_fraction&&ray.beam_power_visual==150,
            "boosted portion has an independent draw width");
        else check(ray.beam_fraction<.4f&&!ray.power_field&&ray.beam_power_visual==100,"obstruction precedes power");
        visit();visit(); // tick 9, power field expires
        if(scenario<2)check(!ray.power_field&&world.actors()[1].health==initial-first_damage-7,
                            "resident boost is recalculated, not latched after expiry");
        if(scenario==3){
            check(ray.beam_fraction<.4f&&world.hits()==0,"slow field doesn't create a delayed hit");
            visit();check(ray.beam_fraction==1&&world.hits()==0,"reach restores on next sample, not pulse timer");
            visit();check(world.hits()==1&&world.actors()[1].health==243,"the original next eligible pulse can hit");
        }
    }
}
void overlapping_field_cases(){
    constexpr std::string_view field_setup=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
move=first|x|20|any|4|0:4
move=second|b|10|any|4|0:4
field=first|1|sphere|20|20|20|40|300|60|80|150|198|80
field-effect=first|shot-speed|enemies|50
)";
    constexpr std::string_view projectile_setup=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
projectile=bolt|beam|1|140|0|0|0|8|20|10|ignore-floor
move=fire|b|10|any|4|0:4
release=fire|1|none|0|bolt
)";
    const auto shooter=parse(projectile_setup);
    for(const bool overlap:{false,true}){
        const auto casters=parse(std::string(field_setup)+"field=second|1|box|20|20|20|40|"+
                           (overlap?"285":"255")+"|60|80|150|198|80\nfield-effect=second|shot-speed|enemies|25\n");
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={casters,shooter};config.spawn={BattlePoint{0,0},BattlePoint{0,400}};
        check(world.start(config),"mixed-shape field fixture");
        const auto visit=[&](u8 a=0,u8 b=0){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                {BorgBattleInputs{a,0,0},BorgBattleInputs{b,0,0}}),"multiple slab visits");
        };
        visit(BorgBattleInputs::x);for(unsigned i=0;i<4;++i)visit();
        visit(BorgBattleInputs::b, BorgBattleInputs::b);visit(); // placement and shot use the same tick
        const auto& shot=world.projectiles()[0];
        const f32 expected=overlap?284.f:267.75f;
        check(world.fields()[0].id&&world.fields()[1].id&&std::abs(shot.position[2]-expected)<.001f&&shot.velocity[2]==-140,
              "traversal spends one update across both fields, with the smallest cap in overlap");
        if(overlap){visit();check(std::abs(shot.position[2]-201.f)<.001f,"next visit exits the overlapping fields without losing nominal speed");}
    }
    const auto two_fields=std::string(field_setup)+
        "field=second|1|box|20|20|20|40|255|60|80|150|198|80\nfield-effect=second|shot-speed|enemies|25\n";
    BorgGameplayProfile rejected;
    check(!borg_read_gameplay_profile(two_fields+"field-follow=first|opponent\n",&rejected,nullptr)&&
          !borg_read_gameplay_profile(two_fields+"field-follow=first|source\nfield-follow=first|source\n",&rejected,nullptr),
          "follow must belong to one source-owned declared field");
    for(bool follow:{false,true}){
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={parse(two_fields+(follow?"field-follow=first|source\n":"")),shooter};
        config.spawn={BattlePoint{0,0},BattlePoint{0,400}};
        check(world.start(config),"field follow fixture");
        check(world.step({},false,nullptr,nullptr,nullptr,nullptr,{BorgBattleInputs{BorgBattleInputs::x,0,0},{}})&&
              world.step({},false)&&world.fields()[0].centre==BattleMvpVec{0,60,300},"placement snapshots offset");
        GamePadState right;right.dpad_right=true;
        for(unsigned i=0;i<6;++i)check(world.step({right,GamePadState{}},false),"source walks after placement");
        const auto& field=world.fields()[0];
        const auto& actor=world.actors()[0];
        check(field.centre==BattleMvpVec{follow?actor.position[0]:0.f,60,300}&&field.offset==BattleMvpVec{0,60,300},
              "fixed field stays put; following field tracks translation without rotating its offset");
        check(world.start(config)&&!world.fields()[0].id,"restart clears attached fields");
    }
    struct FieldSocket final:IBorgBattleOrigins {
        mutable unsigned visits=0;
        u32 refusal=0;
        bool socket(unsigned owner,const BattleMvpActor& actor,u32 tick,u8 move,u16 frame,
                    const BorgBattleSocket& spec,BattleMvpVec* out)const override{
            check(owner==0&&move==actor.package_move&&frame==actor.package_frame&&
                  spec.bone==12&&spec.local==BattleMvpVec{1,2,3}&&!spec.aim_height,
                  "socket uses current accepted pose instead of deployment action when that action is over");
            ++visits;
            *out={f32(tick)*7,60,300};
            if(tick==refusal)(*out)[0]=NAN; // a nonfinite sample must not publish
            return true;
        }
    };
    std::string socket_setup(two_fields);
    socket_setup.replace(socket_setup.find("|300|60|"),std::string_view("|300|60|").size(),"|0|0|");
    socket_setup+="field-socket=first|12|1|2|3\n";
    check(!borg_read_gameplay_profile(two_fields+"field-socket=first|12|1|2|3\n",&rejected,nullptr),
          "ambiguous root and socket offsets are refused");
    for(unsigned scenario=0;scenario<3;++scenario){
        NativeBattleMvp world;BattleMvpConfig config;FieldSocket sample;
        config.packages={parse(socket_setup+(scenario?"field-follow=first|source\n":"")),shooter};
        config.spawn={BattlePoint{0,0},BattlePoint{0,400}};
        sample.refusal=scenario==2?6:0;
        check(world.start(config),"field socket fixture");
        const auto step=[&](u8 button=0){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,{BorgBattleInputs{button,0,0},{}},&sample),
                "pose-anchored field tick");
        };
        step(BorgBattleInputs::x);step();
        check(world.fields()[0].id&&world.fields()[0].centre==BattleMvpVec{14,60,300},"place at actual release socket");
        step();step();step();
        check(world.actors()[0].package_move==BorgBattleActionState::none&&
              world.fields()[0].centre==BattleMvpVec{scenario?35.f:14.f,60,300},
              "only following field resamples the new idle pose");
        step();
        check(scenario==2?!world.fields()[0].id&&has(world,BorgBattleEventKind::FieldAnchorLost):
              world.fields()[0].id&&sample.visits==(scenario?5u:1u),"uncertain socket retires rather than using stale centre or fallback");
    }
}
void blast_accuracy_cases(){
    constexpr std::string_view ink_bomb=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
projectile=can|bullet|1|20|-60|1|0|8|5|0|land-on-floor
actor-contact=can|ignore
blast=can|expiry|170|10|opponent
move=throw|x|10|any|4|0:4
release=throw|1|none|0|can
)";
    constexpr std::string_view launcher=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
projectile=bolt|beam|1|25|70|0|0|6|8|11|ignore-floor
move=fire|b|10|any|4|0:4
release=fire|1|none|0|bolt
)";
    BorgGameplayProfile refused;
    const std::string sensitive=std::string(launcher)+"accuracy-sensitive=bolt\n";
    check(!borg_read_gameplay_profile(sensitive+"guidance=bolt|tracking|0.1|6\n",&refused,nullptr),
          "guided travellers must not silently consume the direct-shot accuracy policy");
    f32 previous_deflection=0;
    for(unsigned scenario=0;scenario<5;++scenario){
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={parse(std::string(ink_bomb)+(scenario==0?"blast-ink=can|20|50|220\n":"blast-accuracy=can|20|0.4\n")),
                         parse(scenario==2?std::string(launcher):sensitive)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,200}};
        check(world.start(config),"start accuracy fixture");
        const unsigned press=scenario==3?27:16;
        for(unsigned i=0;i<=press+1;++i){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                         {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},
                          BorgBattleInputs{u8(i==press?BorgBattleInputs::b:0),0,0}}),"accuracy visit");
            if(has(world,BorgBattleEventKind::BlastHit)){
                check(has(world,BorgBattleEventKind::AccuracyApplied)==(scenario!=0)&&
                      bool(world.ink_overlay(1))==(scenario==0)&&!world.ink_overlay(0),
                      "accepted recipient alone gets the declared visual or accuracy effect");
            }
        }
        const bool affected=scenario==1||scenario==4;
        const auto& shot=world.projectiles()[0];
        check(world.shots_spawned()==2&&shot.active&&shot.owner==1&&world.actors()[1].health==240&&
              has(world,BorgBattleEventKind::AccuracyAffected,1)==affected,
              "only eligible shots inside the status window are affected");
        check(std::abs(shot.previous[0])<.001f&&std::abs(shot.previous[1]-60)<.001f&&std::abs(shot.previous[2]-146)<.001f&&
              std::abs(std::hypot(shot.velocity[0],shot.velocity[2])-25)<.001f&&
              world.actors()[1].aim_facing==BattlePoint{0,-1}&&shot.package_damage==11,
              "no change to muzzle, lock direction, projectile speed or damage");
        if(affected){
            check(std::abs(shot.velocity[0])>.01f&&std::abs(shot.velocity[0])<=25*std::sin(.4f)+.001f,
                  "single-projectile launch has bounded deterministic yaw error");
            if(scenario==4)check(shot.velocity[0]==previous_deflection,"same release sequence reproduces the yaw");
            previous_deflection=shot.velocity[0];
        }else check(shot.velocity[0]==0,"visual ink, ineligible shots and expired penalties preserve launch aim");
    }
}
void movement_and_attraction_cases(){
    const auto pulse=parse(std::string(player)+"walk-pulse=16|8|120|20|8|13\n");
    const auto core_base=std::string(player)+
        "move=well|x|80|any|4|0:4\nfield=well|1|sphere|170|170|170|10|400|50|95|50|160|80\n";
    BorgGameplayProfile invalid;
    check(!borg_read_gameplay_profile(std::string(player)+"walk-pulse=1|8|120|20|8|13\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(core_base+"field-core-damage=well|enemies|171|7|3\n",&invalid,nullptr),
          "pulse stride and core extent are bounded");
    const auto debit_base=std::string(player)+
        "move=well|x|80|any|4|none\nfield=well|1|sphere|170|170|170|10|400|50|95|50|160|80\n"
        "field-core-damage=well|enemies|170|7|3\n";
    check(!borg_read_gameplay_profile(debit_base+"field-debit=well|primary|0\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(debit_base+"field-debit=well|missing|1\n",&invalid,nullptr),
          "field debit needs a bounded cost and a declared stock");
    {
        const auto debit=parse(debit_base+"field-debit=well|primary|1\n");
        NativeBattleMvp world;BattleMvpConfig config;config.packages={debit,parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,140}};
        check(world.start(config),"field debit fixture");
        for(unsigned i=0;i<4;++i)check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
            {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},BorgBattleInputs{}}),"field debit step");
        check(world.fields()[0].id,"field debit places the field");
        check(world.package_action(0).stocks[0].current==1,"field debit spends one stock");
        check(world.package_action(0).stocks[0].previous==2,"field debit keeps the previous count");
    }
    {
        const std::string rules=std::string(player)+
            "move=charge-move|x|80|any|20|none\n"
            "field=charge-move|1|sphere|90|90|90|30|60|40|190|90|220|120\n"
            "field-follow=charge-move|source\nfield-core-damage=charge-move|enemies|90|10|6\n"
            "move-charge=charge-move|20\n";
        const auto charge=parse(rules);
        NativeBattleMvp world;BattleMvpConfig config;config.packages={charge,parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,140}};
        check(world.start(config),"move charge fixture");
        for(unsigned i=0;i<24;++i)check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
            {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},BorgBattleInputs{}}),"move charge step");
        check(world.actors()[0].position[2]>10,"move charge moves the actor forward");
        check(world.fields()[0].id&&world.actors()[1].health<500,
              "move charge keeps the following field and damages");
        const std::string art=
            "impact-record-bank=visual/impact.hsd\narea-visual-split-bank=visual/split.hsd\n"
            "ground-pulse=100|1\nground-pulse-key=dash|1|0|1|1\nground-pulse-key=dash|1|5|2|1\n"
            "ground-pulse-key=tail|2|0|1|1\nground-pulse-key=tail|2|10|1|0\n"
            "ground-pulse-key=landing|3|0|1|1\nground-pulse-key=landing|3|10|1|0\n"
            "ground-pulse-trail=dash|8|100|50\nground-pulse-key=trail|4|0|1|1|1|1\n"
            "ground-pulse-key=trail|4|20|1|2|1|0\n";
        const auto walking=rules+"ground-walk=10|9.5|9|8.5|8|12|0.0399999991|11|19|clear\n";
        check(!borg_read_gameplay_profile(rules+art,&invalid,nullptr)&&
              !borg_read_gameplay_profile(walking+art+"ground-drive=10|12|30\n",&invalid,nullptr),
              "native pulse path requires a walker without partial dash overrides");
        const std::string entries="ground-entry-sound=jump|audio/lift.pcm\nground-entry-sound=dash|audio/lift.pcm\n"
                                  "ground-entry-sound=landing|audio/land.pcm\n";
        for(const auto* bad:{"ground-entry-sound=jump|a\n","ground-entry-sound=rise|a\n",
                             "movement-sound=takeoff|a\n","movement-sound=landing|a\n"})
            check(!borg_read_gameplay_profile(walking+entries+bad,&invalid,nullptr),"duplicate or unknown entry sound");
        check(!borg_read_gameplay_profile(walking+"ground-entry-sound=dash|../escape\n",&invalid,nullptr)&&
              !borg_read_gameplay_profile(std::string(target)+entries,&invalid,nullptr),"entry sounds require a grounded actor and local files");
        const std::string air="air-dash-sound=audio/burst.pcm\n";
        for(const auto& bad:{air,std::string("air-dash=none\n"),std::string("powered-flight=5|2\n")})
            check(!borg_read_gameplay_profile(walking+air+bad,&invalid,nullptr),"conflicting air dash sound rules");
        check(!borg_read_gameplay_profile(walking+"air-dash-sound=../escape\n",&invalid,nullptr)&&
              !borg_read_gameplay_profile(std::string(target)+air,&invalid,nullptr),"air dash sound owner and path");
        config.packages[0]=parse(walking+art+entries+air);
        config.spawn[1]={0,1000};
        check(world.start(config),"charge with independent ground art");
        for(int i=0;i<24;++i){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},BorgBattleInputs{}}),"charge travel");
            check((i!=1||world.actors()[0].dash_ticks)&&!world.actors()[0].package_ground_trail.elapsed80c&&
                  !world.ground_pulses()[0].state.allocated&&!has(world,BorgBattleEventKind::GroundSound),
                  "charge cannot inherit ordinary trail or sound");
        }
        GamePadState press;press.l=true;
        check(world.step({press,{}},false)&&world.ground_pulses()[0].state.visible&&
              has(world,BorgBattleEventKind::GroundSound)&&world.package_events().front().value==u16(BorgGroundEntry::Dash)&&
              world.step({},false)&&world.ground_pulses()[1].state.kind==1&&world.ground_pulses()[1].state.visible,
               "ordinary dash owns entry and active effects");
        check(!has(world,BorgBattleEventKind::GroundSound),"dash sound is entry only");
        BorgGroundSoundBank bank;
        bank[0].assign(80,2000);bank[2].assign(80,-2000);
        const std::vector<s16> burst(80,4000);
        const std::array slots{BorgAudioSlot{.ground=&bank,.air_dash=&burst},BorgAudioSlot{}};
        BorgMovementAudio mixer;
        std::vector<s16> pcm;
        for(int round=0;round<2;++round){
            check(world.start(config),"ground audio restart");
            unsigned starts=0;
            for(unsigned i=0;i<80;++i){
                GamePadState jump;jump.b=i<2;jump.l=(i>=5&&i<=7)||i==10;
                check(world.step({jump,{}},false)&&mixer.visit(world,slots,&pcm),"ground entry playback");
                check(has(world,BorgBattleEventKind::AirDashSound)==(i==5)&&
                      mixer.air_dash().starts==unsigned(i==5)&&mixer.air_dash().nonzero==(i==5),
                      "ordinary airborne entry only, excluding held and refused re-presses");
                if(mixer.ground().starts){
                    const bool launch=starts++==0;
                    check(mixer.ground().starts==1&&mixer.ground().nonzero&&mixer.mixed_actors()==1&&
                          (launch?(i==0&&pcm.front()>0):(world.actors()[0].grounded&&pcm.front()<0)),
                          "jump and landing each select their own sample");
                }
                check(has(world,BorgBattleEventKind::GroundSound)==bool(mixer.ground().starts),
                      "no ground dash request during air dash");
            }
            check(starts==2,"jump and landing only, including after restart");
        }
        check(world.start(config),"airborne charge start");
        GamePadState jump;jump.b=true;
        check(world.step({jump,{}},false)&&world.step({},false,nullptr,nullptr,nullptr,nullptr,
              {BorgBattleInputs{BorgBattleInputs::x,0,0},BorgBattleInputs{}})&&world.actors()[0].dash_airborne&&
              world.actors()[0].package_charge_total&&!has(world,BorgBattleEventKind::AirDashSound),
              "airborne charge reuses travel without firing an air dash cue");
    }
    for(unsigned scenario=0;scenario<4;++scenario){
        NativeBattleMvp world;BattleMvpConfig config;config.packages={pulse,parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,140}};
        check(world.start(config),"walk pulse fixture");
        unsigned born=0;
        auto wave_origin=BattleMvpVec{};
        for(unsigned i=0;i<20;++i){
            GamePadState pad;
            pad.dpad_down=!born&&scenario!=3&&i<7;
            pad.b=scenario==1&&i==0;pad.l=scenario==2&&i==0;
            check(world.step({pad,{}},false),"walk pulse step");
            if(has(world,BorgBattleEventKind::WalkPulseCreated)){
                check(!born&&world.actors()[0].grounded&&!world.hits(),"walk pulse starts after accepted walking and has no same-tick damage");
                born=world.tick();wave_origin=world.actors()[0].position;
            }
            for(const auto& wave:world.walk_pulses())if(wave.id)
                check(wave.origin==wave_origin&&wave.radius(world.tick())>=8,"shockwave grows from a fixed ground point");
        }
        check(bool(born)==(scenario==0)&&world.hits()==unsigned(scenario==0)&&
              world.actors()[0].health==250&&world.actors()[1].health==(scenario==0?487u:500u),
              "only grounded walking pulses hit the opposing actor, once per wave");
    }
    {
        struct HighAimFloor final:IBattleMvpTerrain {
            bool height(f32,f32,f32 y,f32* out)const override{*out=y>=200?300.f:0.f;return true;}
        } terrain;
        const auto walker=parse(std::string(player)+"walk-pulse=16|8|180|20|8|13\n");
        const auto body=parse(target);
        const std::string brace=std::string(player)+"move=brace|x|50|grounded|25|0:0\nguard=brace|1|22|0.75|1|all\n";
        const auto blocker=parse(brace),immune=parse(brace+"damage-mask=2\n");
        BattleMvpConfig config;config.declared_actors=4;config.teams_declared=true;config.spawn_query_y[1]=300;
        NativeBattleMvp world;
        for(unsigned scene=0;scene<5;++scene){
            config.teams={0,1,1,u8(scene==4?0:1)};
            config.packages={walker,body,body,scene==2?immune:scene==3?blocker:body};
            config.spawn={BattlePoint{0,0},BattlePoint{0,89},BattlePoint{55,168},BattlePoint{-55,scene==1?185.f:168.f}};
            check(world.start(config,&terrain)&&world.target_of(0)==1&&world.actors()[1].position[1]==300,
                  "pulse fixture aims at a body too high for the annulus");
            u32 object=0,born=0,contact=0;
            u8 recipient=255;
            unsigned hits=0,blocks=0;
            for(unsigned tick=0;tick<24;++tick){
                std::array<GamePadState,kBattleMvpMaxActors> pads{};
                std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{};
                pads[0].dpad_down=!object;
                if(!tick&&(scene==2||scene==3))inputs[3].pressed=BorgBattleInputs::x;
                check(world.step_roster(pads,inputs,false,&terrain),"roster pulse tick");
                for(const auto& e:world.package_events()){
                    if(e.kind==BorgBattleEventKind::WalkPulseCreated){
                        check(!object,"one accepted stride starts one wave");
                        object=e.object;born=e.tick;
                    }
                    if(e.object!=object||!object)continue;
                    if(e.kind==BorgBattleEventKind::Hit&&e.actor==0){
                        ++hits;recipient=e.recipient;contact=e.tick;
                    }
                    if(e.kind==BorgBattleEventKind::GuardBlocked&&e.recipient==0){
                        ++blocks;recipient=e.actor;contact=e.tick;
                    }
                }
            }
            check(object&&contact==born+6&&hits==unsigned(scene!=3)&&blocks==unsigned(scene==3)&&
                  recipient==(scene==0||scene==3?3:2)&&world.target_of(0)==1,
                  "annulus entry selects one actual enemy, not the aim target, and an eligible guard spends the contact");
            check(world.actors()[1].health==500&&world.actors()[2].health==(recipient==2?487u:500u)&&
                  world.actors()[3].health==(scene==0?487u:scene==2||scene==3?250u:500u)&&
                  std::none_of(world.walk_pulses().begin(),world.walk_pulses().end(),[](const auto& w){return w.id!=0;}),
                  "resolve only once and expire without spending guards on immune or allied bodies");
        }
    }
    for(bool enemy:{false,true}){
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={parse(core_base+"field-core-damage=well|"+(enemy?"enemies":"source")+"|40|7|3\n"),parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,400}};
        check(world.start(config),"field core fixture");
        for(unsigned i=0;i<16;++i)check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
            {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},{}}),"field core tick");
        check(world.hits()==(enemy?3u:0u)&&world.actors()[0].health==250&&world.actors()[1].health==(enemy?479u:500u),
              "field damages on its own cadence and only in the chosen scope and core");
    }
    constexpr std::string_view caster=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
move=well|x|80|any|4|0:4
field=well|1|box|170|170|170|10|300|100|95|50|160|80
)";
    for(bool enemy:{false,true}){
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={parse(std::string(caster)+"field-shot-pull=well|"+(enemy?"enemies":"source")+"|10\n"),parse(player)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,400}};
        check(world.start(config),"shot attraction fixture");
        for(unsigned i=0;i<3;++i)check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
            {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},BorgBattleInputs{u8(i==0?BorgBattleInputs::b:0),0,0}}),
            "shot attraction tick");
        const auto& shot=world.projectiles()[0];
        check(shot.active&&shot.owner==1&&shot.package_damage==19&&world.hits()==0,"pull does not retarget ownership or credit");
        const f32 norm=std::hypot(40.f,46.f);
        check(std::abs(shot.velocity[1]-(enemy?400.f/norm:0.f))<.001f&&
              std::abs(shot.velocity[2]-(-60.f-(enemy?460.f/norm:0.f)))<.001f,
              "pull bends a travelling round toward the point only for the affected scope");
    }
    const auto actor_field=[&](unsigned forward,bool cone,std::string_view scope="enemies"){
        return std::string(player)+"move=well|x|80|any|4|0:4\nfield=well|1|sphere|550|550|550|10|"+
               std::to_string(forward)+"|50|95|50|160|80\nfield-actor-pull=well|"+std::string(scope)+"|12|"+
               (cone?"0.6":"0")+"\n";
    };
    check(!borg_read_gameplay_profile(actor_field(0,true)+"field-actor-pull=well|source|4|0\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(std::string(player)+"field-actor-pull=b-shot|enemies|12|0\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(core_base+"field-shot-pull=well|enemies|2\nfield-actor-pull-point=well|0|0|0\n",&invalid,nullptr),
          "actor pull only binds once to an explicit field");
    for(unsigned scenario=0;scenario<6;++scenario){
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;wall.plane=10;wall.available=scenario!=5;
        config.packages={parse(actor_field(scenario==2||scenario==3?450:0,scenario!=3,
                                           scenario==4?"source":"enemies")),parse(player)};
        config.spawn={BattlePoint{0,400},BattlePoint{0,0}};
        const auto* terrain=scenario==1||scenario==5?&wall:nullptr;
        check(world.start(config,terrain),"actor magnet fixture");
        const auto visit=[&](bool open=false,GamePadState target_input={}){
            check(world.step({GamePadState{},target_input},false,terrain,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(open?BorgBattleInputs::x:0),0,0},{}}),"actor magnet visit");
        };
        visit(true);visit();
        const auto start=world.actors()[1].position;
        const auto heading=world.actors()[1].facing;
        check(has(world,BorgBattleEventKind::FieldPlaced)&&start==BattleMvpVec{0,0,0},"no pull on the placement visit");
        GamePadState sideways;sideways.dpad_left=true;visit(false,sideways);
        const f32 moved=scenario==0?12.f:scenario==3?-12.f:0.f;
        check(world.actors()[1].position[2]==moved&&world.actors()[1].health==250&&!world.shots_spawned()&&
              has(world,BorgBattleEventKind::FieldActorPulled)==(moved!=0)&&
              has(world,BorgBattleEventKind::FieldActorPullRefused)==(scenario==1||scenario==5),
              "actor-only pull obeys cone, scope, solid terrain and unknown queries");
        if(moved)check(world.actors()[1].position[0]==0&&world.actors()[1].facing==heading&&world.actors()[1].velocity==BattlePoint{},
                       "accepted attraction replaces one walk step without turning or adding momentum");
        GamePadState jump;jump.b=true;visit(false,jump);
        check(!world.actors()[1].grounded&&!has(world,BorgBattleEventKind::FieldActorPulled),"jump input takes priority");
    }
    for(unsigned scenario=0;scenario<5;++scenario){
        NativeBattleMvp world;BattleMvpConfig config;
        const auto point=scenario==3?"-200|40|450":scenario==2?"-200|0|450":"-200|0|0";
        auto declaration=actor_field(500,false)+"field-actor-pull-point=well|"+point+"\n";
        if(scenario==4)declaration+="field-actor-polarity=well|away\n";
        if(scenario==1){
            // The new pull point is close enough but the receiver is
            // outside the detector. They must be tested independently.
            const auto at=declaration.find("|sphere|550|550|550|");
            declaration.replace(at,std::string_view("|sphere|550|550|550|").size(),"|sphere|90|90|90|");
        }
        config.packages={parse(declaration),parse(player)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,400}};
        check(world.start(config),"separate actor pull point fixture");
        for(unsigned i=0;i<3;++i)check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
            {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},{}}),"separate actor pull point visit");
        const bool accepted=scenario==0||scenario==4;
        check(has(world,BorgBattleEventKind::FieldActorPulled)==accepted&&
              world.actors()[1].position[2]==(scenario==4?412.f:accepted?388.f:400.f),
              "detection centre stays fixed while the effect has a separate point, dead zone and polarity");
    }
}
void drifting_field_cases(){
    const auto text=std::string(player)+"move=well|x|80|any|4|0:4\n"
        "field=well|1|sphere|260|260|260|8|0|50|95|50|160|80\n"
        "field-core-damage=well|enemies|200|7|1\nfield-drift=well|20|10|";
    BorgGameplayProfile invalid;
    check(!borg_read_gameplay_profile(text+"active\nfield-follow=well|source\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(text+"unknown\n",&invalid,nullptr),
          "startup drift cannot replace a following anchor or accept unknown phase");
    for(bool while_moving:{false,true}){
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={parse(text+(while_moving?"active\n":"after-stop\n")),parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,180}};
        check(world.start(config),"field drift fixture");
        for(unsigned i=0;i<10;++i){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                       {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},{}}),"field drift tick");
            if(i==1)check(world.fields()[0].centre[2]==0&&!world.hits(),"at placement no startup translation");
            if(i==2)check(world.fields()[0].centre[2]==20&&world.fields()[0].speed==10&&
                          world.hits()==unsigned(while_moving),"first drift step and opt-in effects");
            if(i>=3&&i<9)check(world.fields()[0].centre[2]==30&&world.fields()[0].active(),"braking settles exactly and activates field");
        }
        check(!world.fields()[0].id&&world.hits()==(while_moving?7u:6u),"lifetime still starts at placement");
    }
    const auto setup=std::string(player)+
        "move=old|x|80|any|4|0:4\nfield=old|1|sphere|40|40|40|30|0|50|95|50|160|80\n"
        "field-effect=old|shot-speed|enemies|50\nfield-slot=old|scope|on-place\n"
        "move=new|b|81|any|4|0:4\nfield=new|1|sphere|40|40|40|30|0|50|95|50|160|80\n"
        "field-effect=new|shot-speed|enemies|25\nfield-drift=new|20|10|after-stop\n";
    check(!borg_read_gameplay_profile(setup+"field-slot=old|scope|on-ready\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(setup+"field-slot=new|scope|on-ready\nfield-slot=new|scope|on-place\n",&invalid,nullptr),
          "slot binding requires a valid phase and a unique declaration");
    for(unsigned scenario=0;scenario<3;++scenario){
        const bool on_ready=scenario!=0,outside=scenario==2;
        auto declaration=setup+std::string(on_ready?"field-slot=new|scope|on-ready\n":"field-slot=new|scope|on-place\n");
        NativeBattleMvp world;BattleMvpConfig config;
        // Both opponents can share slot names without ownership aliasing.
        config.packages={parse(declaration),parse(declaration)};
        config.spawn={BattlePoint{0,0},outside?BattlePoint{0,200}:BattlePoint{0,300}};
        if(outside){
            const auto at=declaration.find("sphere|40|40|40|30|0|50",declaration.find("field=new"));
            declaration.replace(at,std::string_view("sphere|40|40|40|30|0|50").size(),"sphere|40|40|40|30|500|50");
            config.arena_half=510;config.packages[0]=parse(declaration);
        }
        check(world.start(config),"owned field-slot fixture");
        const auto visit=[&](u8 press=0,u8 other=0){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                {BorgBattleInputs{press,0,0},BorgBattleInputs{other,0,0}}),"owned field-slot tick");
        };
        visit(BorgBattleInputs::x,BorgBattleInputs::x);visit();
        const auto incumbent=world.fields()[0].id,foreign=world.fields()[1].id;
        visit();visit();visit();visit(BorgBattleInputs::b);visit();
        const auto contains=[&](u32 id){
            return std::any_of(world.fields().begin(),world.fields().end(),[&](const auto& f){return f.id==id;});
        };
        check(contains(incumbent)==on_ready&&contains(foreign)&&has(world,BorgBattleEventKind::FieldReplaced)==!on_ready,
              "immediate and deferred replacement have different publication boundaries");
        visit();visit();
        check(contains(incumbent)==outside&&contains(foreign)&&
              has(world,BorgBattleEventKind::FieldReplaced)==(on_ready&&!outside),
              "settled drift replaces just its own incumbent; failed travel leaves it active");
    }
}
void fence_cases(){
    const auto text=std::string(player)+R"(
anchor-set=fence|3
move=wire|x|80|any|6|0:4
place-anchor=wire|1|fence|none|0
place-anchor=wire|2|fence|none|0
place-anchor-offset=wire|1|130|50
place-anchor-offset=wire|2|300|50
anchor-fence=fence|12|17|12
)";
    BorgGameplayProfile invalid;
    check(!borg_read_gameplay_profile(text+"move=r|x|81|any|4|0:4\nrewind=r|1|fence|12\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(text+"place-anchor-offset=wire|1|0|0\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(text+"fence-recoil=missing|12\n",&invalid,nullptr),"fence bindings reject invalid links and rewind reuse");
    for(unsigned scenario=0;scenario<3;++scenario){
        NativeBattleMvp world;BattleMvpConfig config;
        const auto defender=std::string(player)+(scenario==2?"move=g|x|80|any|6|0:4\nguard=g|1|5|3.1|1|all\n":"");
        config.packages={parse(text+(scenario==1?"":"fence-recoil=fence|12\n")),parse(defender)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,340}};
        check(world.start(config),"electric fence fixture");
        unsigned recoils=0,blocks=0;
        for(unsigned i=0;i<15;++i){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
               {BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0},
                BorgBattleInputs{u8(i==0&&scenario==2?BorgBattleInputs::x:0),0,0}}),"electric fence visit");
            if(i==1)check(world.anchor_paths()[0][0].count==1&&world.fence_links().empty()&&!world.hits(),"one anchor has no effect");
            if(i==2)check(world.fence_links().size()==1&&world.fence_links()[0].end==BattleMvpVec{0,50,300},
                          "second anchor makes a finite link at its accepted height");
            recoils+=has(world,BorgBattleEventKind::FenceRecoilApplied);
            blocks+=has(world,BorgBattleEventKind::GuardBlocked,1);
        }
        check(world.fence_links().empty()&&world.anchor_paths()[0][0].count==0&&recoils==unsigned(!scenario)&&
              world.actors()[0].health==250&&world.actors()[1].health==(scenario==2?250u:233u)&&blocks==unsigned(scenario==2),
              "fence expires, owner is immune, one entry can damage or be guarded, only opt-in recoil moves");
        check(world.actors()[1].position[2]==(scenario?340.f:352.f),"recoil takes one accepted step away");
    }
}
void roster_fence_cases(){
    const std::string rules=std::string(player)+R"(
anchor-set=wire|2
move=place|x|80|any|6|0:4
place-anchor=place|1|wire|none|0
place-anchor=place|2|wire|none|0
place-anchor-offset=place|1|120|50
place-anchor-offset=place|2|380|50
anchor-fence=wire|12|17|100
)";
    const auto dummy=parse(target);
    const auto mask=parse(std::string(target)+"damage-mask=2\n");
    const auto walker=parse(player);
    const auto fence=parse(rules);
    NativeBattleMvp world;BattleMvpConfig config;
    config.declared_actors=4;config.teams_declared=true;config.teams={1,1,0,0};
    config.spawn={BattlePoint{0,150},BattlePoint{35,280},BattlePoint{0,0},BattlePoint{-40,370}};
    std::array<unsigned,kBattleMvpMaxActors> hits{};
    unsigned guarded=0,recoils_to_guard=0;
    auto visit=[&](GamePadState runner={},bool place=false,bool guard=false){
        std::array<GamePadState,kBattleMvpMaxActors> pads{};
        std::array<BorgBattleInputs,kBattleMvpMaxActors> buttons{};
        pads[0]=runner;
        if(place)buttons[2].pressed=BorgBattleInputs::x;
        if(guard)buttons[1].pressed=BorgBattleInputs::x;
        check(world.step_roster(pads,buttons,false),"late-owner fence visit");
        for(const auto& e:world.package_events()){
            if(e.kind==BorgBattleEventKind::Hit&&e.actor==2){
                check(e.recipient<world.actor_count(),"fence trace identifies a live roster slot");
                ++hits[e.recipient];
            }
            if(e.kind==BorgBattleEventKind::GuardBlocked&&e.actor==1&&e.recipient==2)++guarded;
            if((e.kind==BorgBattleEventKind::FenceRecoilApplied||e.kind==BorgBattleEventKind::FenceRecoilRefused)&&
               e.actor==2&&e.recipient==1)++recoils_to_guard;
        }
    };

    config.packages={walker,dummy,fence,dummy};
    check(world.start(config)&&world.target_of(2)==0,"fence owner outside the first two slots");
    visit({},true);visit();
    check(world.anchor_paths()[2][0].count==1&&world.fence_links().empty(),"one late-owner anchor is inactive");
    visit();visit();visit();
    check(hits[0]==1&&hits[1]==1&&hits[2]==0&&hits[3]==0&&world.fence_links().size()==1,
          "one visible fence hits two enemies once without hitting the ally inside it");
    GamePadState right;right.dpad_right=true;
    for(unsigned tick=0;tick<17;++tick)visit(right);
    check(world.actors()[0].position[0]>55&&hits[0]==1&&hits[1]==1,"one enemy exits while the other stays latched");
    GamePadState left;left.dpad_left=true;
    for(unsigned tick=0;tick<55&&hits[0]==1;++tick)visit(left);
    check(hits[0]==2&&hits[1]==1,"only the fighter who reenters can take a second hit");
    for(unsigned tick=world.tick();tick<105;++tick)visit();
    check(world.anchor_paths()[2][0].count==0&&world.fence_links().empty()&&hits[1]==1,
          "late-owner points expire and leave no active link");

    const std::string guard=std::string(player)+"move=block|x|80|any|8|0:4\nguard=block|1|6|3.1|1|all\n";
    for(bool immune:{true,false}){
        config.packages={immune?dummy:mask,parse(guard+(immune?"damage-mask=2\n":"")),
                         parse(rules+"fence-recoil=wire|12\n"),dummy};
        check(world.start(config)&&world.fence_links().empty(),"new round has no fence or latch");
        hits={};guarded=recoils_to_guard=0;
        visit({},true,true);
        for(unsigned tick=0;tick<14;++tick)visit();
        check(guarded==unsigned(!immune)&&!recoils_to_guard&&hits[0]==unsigned(immune)&&!hits[1]&&!hits[3],
              "an immune body spends no guard; a guarded crossing does not hit or recoil when the guard expires");
    }
    auto fragile=rules;fragile.replace(fragile.find("health=250"),10,"health=1");
    config.packages={walker,dummy,parse(fragile),dummy};
    check(world.start(config),"late-owner defeat fixture");
    visit({},true);
    for(unsigned tick=0;tick<15;++tick)visit();
    check(world.fence_links().size()==1&&world.actors()[2].health==1,"late owner's fence is active before defeat");
    for(unsigned tick=0;tick<10&&world.actors()[2].health;++tick){
        std::array<GamePadState,kBattleMvpMaxActors> pads{};
        std::array<BorgBattleInputs,kBattleMvpMaxActors> buttons{};
        if(!tick)buttons[0].pressed=BorgBattleInputs::b;
        check(world.step_roster(pads,buttons,false),"late fence owner receives a direct hit");
    }
    check(!world.actors()[2].health,"the late owner has been defeated");
    visit();
    check(world.anchor_paths()[2][0].count==0&&world.fence_links().empty(),"defeat retires the late owner's path");
}
void full_roster_fence_capacity(){
    std::string rules(player);
    for(unsigned set=0;set<kBorgBattleAnchorSets;++set){
        const auto name="fence-"+std::to_string(set),move="place-"+std::to_string(set);
        rules+="anchor-set="+name+"|"+std::to_string(kBorgBattleAnchors)+"\n";
        rules+="anchor-fence="+name+"|12|1|50\n";
        rules+="move="+move+(set?"|x":"|b")+"|"+std::to_string(80+set)+"|any|12|0:4\n";
        for(unsigned frame=1;frame<=kBorgBattleAnchors;++frame){
            const auto tick=std::to_string(frame);
            rules+="place-anchor="+move+"|"+tick+"|"+name+"|none|0\n";
            rules+="place-anchor-offset="+move+"|"+tick+"|"+std::to_string(50+20*frame)+"|50\n";
        }
    }
    NativeBattleMvp world;BattleMvpConfig config;
    config.declared_actors=kBattleMvpMaxActors;config.packages.fill(parse(rules));
    config.spawn={BattlePoint{-450,-450},BattlePoint{450,-450},BattlePoint{-450,0},
                  BattlePoint{450,0},BattlePoint{-450,450},BattlePoint{450,450}};
    check(world.start(config),"full fence roster fixture");
    for(unsigned tick=0;tick<75;++tick){
        std::array<GamePadState,kBattleMvpMaxActors> pads{};
        std::array<BorgBattleInputs,kBattleMvpMaxActors> buttons{};
        for(auto& input:buttons)input.pressed=u8(tick==0?BorgBattleInputs::b:tick==14?BorgBattleInputs::x:0);
        check(world.step_roster(pads,buttons,false),"full fence roster tick");
        if(tick==26)check(world.fence_links().size()==kBattleMvpMaxActors*kBorgBattleAnchorSets*(kBorgBattleAnchors-1),
                         "the display holds exactly one link per active segment at full legal roster capacity");
    }
    check(world.fence_links().empty(),"every owner's full fence set expires");
}
void anchor_return_cases(){
    const auto text=std::string(player)+R"(
stock=wire-stock|2|on-return
anchor-set=return-wire|2
anchor-return=return-wire|on-reach
move=plant|x|80|any|5|0:4
place-anchor=plant|1|return-wire|wire-stock|1
place-anchor=plant|2|return-wire|wire-stock|1
place-anchor-offset=plant|1|-20|0
move=retract|b|81|any|4|0:4
rewind=retract|1|return-wire|12
)";
    const auto profile=parse(text);
    BorgGameplayProfile refused;
    check(!borg_read_gameplay_profile(text+"anchor-return=return-wire|on-reach\n",&refused,nullptr)&&
          !borg_read_gameplay_profile(text+"on-hit=shot|rewind-recipient|return-wire|12\n",&refused,nullptr)&&
          !borg_read_gameplay_profile(text+"anchor-fence=return-wire|10|5|20\n",&refused,nullptr),
          "return-bearing anchor sets refuse duplicate, recipient and fence binding");
    for(bool blocked:{false,true}){
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;
        wall.available=!blocked;wall.plane=1600;
        config.packages={profile,parse(target)};config.spawn={BattlePoint{0,0},BattlePoint{0,1000}};
        check(world.start(config,&wall),"return-bearing wire fixture");
        unsigned paid=0,returned=0,stopped=0;
        for(unsigned i=0;i<15;++i){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,
               {BorgBattleInputs{u8(!i?BorgBattleInputs::x:i==6?BorgBattleInputs::b:0),0,0},{}}),"return-bearing wire tick");
            paid+=has(world,BorgBattleEventKind::StockSpent);
            returned+=has(world,BorgBattleEventKind::StockReturned);
            stopped+=has(world,BorgBattleEventKind::RewindStopped);
            if(i==4)check(paid==2&&world.package_action(0).stocks[1].current==0&&!returned,"stored points don't return stock early");
        }
        check(paid==2&&stopped==unsigned(blocked)&&world.package_action(0).stocks[1].current==(blocked?1:2)&&
              world.actors()[0].position[2]==(blocked?0.f:-20.f),"only reached points return; refusal does not roll back a reached point");
        // Each reached point can publish its own return even on one visit.
        check(returned==(blocked?1u:2u),"one return per accepted arrival");
    }
}
void add_debit_stock_cases(){
    const auto declaration=std::string(player)+"stock-clock=primary|add-on-debit\n";
    const auto spec=parse(declaration);
    BorgGameplayProfile unchanged;
    auto multi=declaration;
    const auto at=multi.find("release=b-shot|2|primary|1|shot");
    multi.replace(at,std::string_view("release=b-shot|2|primary|1|shot").size(),"release=b-shot|2|primary|2|shot");
    check(!borg_read_gameplay_profile(multi,&unchanged,nullptr)&&
          !borg_read_gameplay_profile(declaration+"stock-clock=primary|add-on-debit\n",&unchanged,nullptr)&&
          !borg_read_gameplay_profile(declaration+"stock=returned|2|on-return\nstock-clock=returned|add-on-debit\n",&unchanged,nullptr),
          "debit clock is opt-in on exactly one timed pool and refuses multi-unit spends");
    BorgBattleActionState state;state.reset(*spec);
    unsigned attempts=0,debits=0,refills=0,refusals=0;
    auto visit=[&](bool b=false){
        state.visit(*spec,{u8(b?BorgBattleInputs::b:0),0,0},true,false,
            [&](const auto&,u8,u8 channel)->u32{check(channel==255,"timed operation is not object return");++attempts;return 0;},
            [&](auto kind,u8,u16,u32,u16){debits+=kind==BorgBattleEventKind::StockSpent;
                refills+=kind==BorgBattleEventKind::StockRefilled;refusals+=kind==BorgBattleEventKind::StockRefused;});
    };
    visit(true);visit();visit(); // tick 3: stock 1, debt 12
    check(state.stocks[0].current==1&&state.stocks[0].refill_clock==12&&attempts==1,
          "first debit starts countdown before depletion even when projectile allocation fails");
    visit();visit();visit(true);visit();visit(); // tick 8: 7 remaining + 12
    check(state.stocks[0].current==0&&state.stocks[0].refill_clock==19&&attempts==2,
          "second debit extends the existing clock rather than replacing it");
    visit();visit();visit(true);visit();visit();
    check(state.stocks[0].current==0&&state.stocks[0].refill_clock==14&&attempts==2&&debits==2&&refusals==1,
          "insufficient stock cannot add debt or request emission");
    visit();visit();check(!state.stocks[0].current,"exact first boundary still holds stock at zero");
    visit();check(state.stocks[0].current==1&&refills==1,"one unit returns at the observed interval crossing");
    for(unsigned i=0;i<11;++i)visit();
    check(state.stocks[0].current==2&&!state.stocks[0].refill_clock&&refills==2,"clock exhaustion restores capacity");
}
void entry_stock_cases(){
    const auto text=std::string(player)+"stock-clock=primary|add-on-debit\nentry-stock=b-shot|primary|1\n"
        "move=empty|b|1|any|4|0:4\nrelease=empty|2|none|0|twin\n";
    const auto spec=parse(text);
    BorgGameplayProfile invalid;
    check(!borg_read_gameplay_profile(text+"entry-stock=empty|primary|3\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(text+"entry-stock=b-shot|primary|1\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(text+"entry-stock=none|primary|1\n",&invalid,nullptr),
          "entry stock binds one existing timed or untimed pool within capacity");
    for(unsigned scenario=0;scenario<3;++scenario){
        BorgBattleActionState state;state.reset(*spec);
        if(!scenario)state.stocks[0].current=0;
        using Event=BorgBattleEventKind;
        std::vector<Event> trace;
        std::string emitted;
        const auto visit=[&](bool press){
            state.visit(*spec,{u8(press?BorgBattleInputs::b:0),0,0},true,false,
                [&](const auto& definition,u8,u8)->u32{emitted=definition.id;return 1;},
                [&](Event kind,u8,u16,u32,u16){trace.push_back(kind);});
        };
        const auto before=state.stocks[0];
        visit(true);
        check(state.stocks[0]==before&&emitted.empty()&&
              trace==(!scenario?std::vector<Event>{Event::EntryStockRefused,Event::Started}:std::vector<Event>{Event::Started}),
              "check-only entry leaves stock untouched and allows eligible lower-priority fallback");
        if(scenario==2)state.stocks[0].current=0; // pool became unavailable after entry
        trace.clear();visit(false);visit(false);
        check(emitted==(scenario==2?"":scenario==1?"shot":"twin")&&
              (std::count(trace.begin(),trace.end(),Event::StockSpent)==int(scenario==1))&&
              (std::count(trace.begin(),trace.end(),Event::StockRefused)==int(scenario==2)),
              "release rechecks the debit and does not substitute another move after entry");
    }
}
void aim_gated_release_cases(){
    const auto text=std::string(player)+"release-aim-gate=b-shot|2|0.25|3\n";
    const auto spec=parse(text);
    BorgGameplayProfile refused;
    check(!borg_read_gameplay_profile(std::string(player)+"release-aim-gate=b-shot|1|0.25|3\n",&refused,nullptr)&&
          !borg_read_gameplay_profile(text+"aim-lock=b-shot|0\n",&refused,nullptr)&&
          !borg_read_gameplay_profile(text+"release-aim-gate=b-shot|2|0.25|3\n",&refused,nullptr),
          "gated release can only bind its own unique cue");
    for(unsigned scenario=0;scenario<4;++scenario){
        BorgBattleActionState action;action.reset(*spec);
        using Event=BorgBattleEventKind;
        unsigned markers=0,spent=0,emitted=0,interrupted=0,step=0,fired=0;
        for(;step<8;++step){
            // A release edge happens one visit before the actual pose cue.
            const BorgBattleInputs input{u8(step==0?BorgBattleInputs::b:0),
                u8(step==0?BorgBattleInputs::b:0),u8(step==1?BorgBattleInputs::b:0)};
            const std::optional<f32> aim=scenario==0&&step==2?.1f:scenario==1&&step==3?.2f:std::optional<f32>{};
            action.visit(*spec,input,true,scenario==3&&step==3,
                [&](const auto&,u8,u8)->u32{++emitted;fired=step;return 1;},
                [&](Event event,u8,u16,u32,u16){markers+=event==Event::Marker;spent+=event==Event::StockSpent;
                    interrupted+=event==Event::Interrupted;},{},0,nullptr,aim);
            if(step<2)check(!markers&&!spent&&!emitted,"release input can't replace the cue");
            if(step==2&&scenario)check(action.release_pending&&action.frame==2&&!spent,"cue waits without payment");
            if(step==4&&scenario==2)check(action.frame==2&&!emitted,"wait holds cue frame and does not run early");
        }
        const std::array expected{2u,3u,5u,0u};
        check(markers==1&&fired==expected[scenario]&&spent==unsigned(scenario!=3)&&emitted==spent&&
              interrupted==unsigned(scenario==3)&&!action.release_pending,"aim, bounded timeout and interruption resolve once");
    }
}
void turning_volley_cases(){
    using E=BorgBattleEventKind;
    const std::string text=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=500
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
stock=ammo|5|300
projectile=first|bullet|1|32|0|0|0|12|70|8|ignore-floor
projectile=second|bullet|1|32|0|0|0|12|70|8|ignore-floor
move=fire|b|10|grounded|41|3:11
release=fire|16|ammo|1|first
release-followup=fire|16|second
actor-contact=first|continue-once-per-actor
actor-contact=second|continue-once-per-actor
turning-volley=fire|1200|3072|30|8|20|3:0|5|11|5|20|4
)";
    const auto p=parse(text);
    const auto& v=*p->moves.front().turning_volley;
    check(v.windup_frame(4)==0&&v.windup_frame(5)==1&&v.windup_frame(15)==11,"windup freeze and cue boundary");
    BorgGameplayProfile refused;
    struct Muzzles final:IBorgBattleOrigins {
        bool coincident=false;
        bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket& spec,BattleMvpVec* out)const override{
            *out={0,spec.bone?200.f:50.f,-9900};return true;
        }
        bool spatial_socket(unsigned owner,const BattleMvpActor& actor,u32 tick,u8 move,u16 frame,
                            const BorgBattleSocket& spec,BattleMvpVec* point,BattleMvpVec* root)const override{
            *root={3,4,0};
            if(coincident){*point={0,50,9900};return true;}
            return socket(owner,actor,tick,move,frame,spec,point);
        }
    } muzzles;
    for(const bool fast:{false,true}){
        const auto speed=fast?80.f:50.f,cap=fast?160.f:120.f;
        auto flight=text;
        for(unsigned i=0;i<2;++i){
            const std::string name=i?"second":"first",old="|32|0|0|0|12|70|";
            flight.replace(flight.find(old),old.size(),fast?"|80|0|0|0|12|300|":"|50|0|0|0|12|300|");
            flight+="origin="+name+"|"+std::to_string(i)+"|0|0|0|target-height\n";
            flight+="projectile-spatial-ramp="+name+(fast?"|0.5|160\n":"|0.5|120\n");
        }
        for(const auto& bad:{flight+"projectile-speed-ramp=first|1|100\n",
                             text+"projectile-spatial-ramp=first|0.5|160\n",
                             text+"origin=first|0|0|0|0|target-height\nprojectile-spatial-ramp=first|0.5|161\n"}){
            check(!borg_read_gameplay_profile(bad,&refused,nullptr),"mixed ramp, absent origin or excess cap refused");
        }
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={parse(flight),parse(target)};
        config.arena_half=10000;config.spawn={BattlePoint{0,-9900},BattlePoint{0,9900}};
        check(world.start(config),"spatial flight starts");
        for(unsigned tick=0;tick<=178;++tick){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                             {BorgBattleInputs{u8(!tick),0,0},{}},&muzzles),"spatial flight steps");
            if(tick<16)continue;
            const unsigned age=tick-16;
            for(unsigned i=0;i<2;++i){
                const auto& shot=world.projectiles()[i];
                const auto travel=std::hypot(shot.position[0]-shot.previous[0],shot.position[1]-shot.previous[1],
                                             shot.position[2]-shot.previous[2]);
                check(shot.active&&shot.life==300-age&&shot.package_flight_speed==std::min(cap,speed+.5f*age)&&
                      std::abs(travel-(age?std::min(cap,speed+.5f*(age-1)):1.f))<.002f&&
                      (i?shot.velocity[1]<0:shot.velocity[1]==0),
                       "unit launch, then XYZ displacement at old speed and independent capped scalar");
            }
        }
        check(!world.actors()[1].volley_members&&world.actors()[0].volley_target==255,"cleanup releases membership");
        muzzles.coincident=true;
        check(world.start(config),"coincident target fixture");
        for(unsigned tick=0;tick<=16;++tick)
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(!tick),0,0},{}},&muzzles),"coincident target steps");
        const auto& shot=world.projectiles()[0];
        check(shot.velocity==BattleMvpVec{speed*.6f,speed*.8f,0},"coincident target uses normalized resident Z");
        muzzles.coincident=false;
        config.declared_actors=3;config.local_aim_cycle=true;config.teams_declared=true;
        config.packages[2]=parse(target);config.teams={0,1,1};
        config.spawn[1]={0,-6900};config.spawn[2]={4000,-9900};
        check(world.start(config),"two eligible rivals");
        for(unsigned tick=0;tick<=25;++tick){
            std::array<BorgBattleInputs,3> buttons{};
            buttons[0].pressed=u8(tick==0||tick==17);
            check(world.step_roster(std::array<GamePadState,3>{},buttons,false,nullptr,{},nullptr,nullptr,&muzzles,
                                    {},{nullptr,u8(tick==1),{}}),"cycle pending rival during volley");
            check(world.actors()[0].volley_target==(tick<25?1:2)&&world.actors()[1].volley_members==u8(tick<25)&&
                  world.actors()[2].volley_members==u8(tick==25),"only repeat transfers membership");
            if(tick==16)check(world.aim_target_of(0)==2&&world.projectiles()[0].velocity==BattleMvpVec{0,0,speed},
                              "installed rival owns the first bearing despite an early target cycle");
        }
    }
    for(const auto& invalid:{text+"entry-stock=fire|ammo|1\n",text+"stock-clock=ammo|add-on-debit\n",
                            text+"turning-volley=fire|1200|3072|30|8|20|3:0|5|11|5|20|4\n",
                            text+"release-aim-gate=fire|16|1|3\n",text+"aim-lock=fire|2\n"}){
        check(!borg_read_gameplay_profile(invalid,&refused,nullptr),"volley refuses competing scheduler or stock policy");
    }
    for(auto field:{"|41|","|3072|","|11|","|30|8|","|16|ammo","|1|first"}){
        auto invalid=text;const auto begin=invalid.find(field)+1;
        invalid.replace(begin,invalid.find('|',begin)-begin,"0");
        check(!borg_read_gameplay_profile(invalid,&refused,nullptr),"volley rejects changed timing, turn or debit");
    }
    BorgVolleyVisit angles{{},32760,-32760};
    check(angles.turn(16)&&angles.body==-32760,"signed angle wrap accepts equality");
    angles={0.f,0,-32768};
    check(!angles.turn(3072)&&angles.body==-3072,"opposite heading turns negative");
    angles.desired.reset();
    check(angles.turn(3072)&&angles.body==-3072,"lost target leaves heading and settles");
    BorgVolleyState gate{1};
    check(!gate.wait(v,[](int step){return step!=1;},[]{return false;})&&gate.aim_left==0,
          "timeout without a cue never fires");
    gate={2};
    check(!gate.wait(v,[](int step){return step==1;},[]{return false;})&&gate.upper_event==1&&gate.aim_left==1,
          "a missed turn latches the cue");
    check(!gate.wait(v,[](int step){check(!step,"pending cue still visits VM with zero step");return false;},
                     []{return true;})&&gate.aim_left==1&&!gate.upper_event,
          "read the post-VM event; a settled turn bypasses subtraction");
    for(unsigned scenario=0;scenario<13;++scenario){
        BorgBattleActionState a;a.reset(*p);
        BorgVolleyVisit target_visit{scenario==0?1200.f:1201.f,0,16384};
        if(scenario==4||scenario==5)a.stocks[0].current=scenario==4?0:1;
        std::vector<E> events;std::vector<unsigned> paid,attempts,completed;
        std::vector<u32> admitted;
        const auto count=[&](E e){return std::count(events.begin(),events.end(),e);};
        for(unsigned n=0;n<=(scenario==5?316u:65u);++n){
            const bool press=!n||(n==17&&(scenario==5||scenario==6||scenario>=10))||(n==25&&scenario==7);
            target_visit.cancel=(n==25&&scenario==7)||(n==24&&scenario==10);
            if(n==25&&scenario==11)a.volley.upper_event=-1;
            if(scenario==8)target_visit.desired=source_heading_wrap(target_visit.body+16384);
            a.visit(*p,{u8(press),u8(n<=19),0},scenario!=12||n<25,scenario==9&&n==16,
                [&](const auto& shot,u8,u8 channel)->u32{
                    check(channel==255&&a.volley.post_release&&a.volley.rearm_left==8&&a.volley.aim_left==20&&
                          paid.back()==n&&shot.id==(attempts.size()%2?"second":"first"),
                          "setup and payment precede both ordered requests");
                    attempts.push_back(n);
                    if(scenario==1||(scenario==2&&attempts.size()==2))return 0;
                    return 40+unsigned(attempts.size());
                },[&](E e,u8,u16,u32 object,u16){
                    events.push_back(e);
                    if(e==E::StockSpent)paid.push_back(n);
                    if(e==E::Completed)completed.push_back(n);
                    if(e==E::Emitted||e==E::ExtraEmitted)admitted.push_back(object);
                },{},0,nullptr,{},&target_visit);
            if(!n&&scenario==4)check(count(E::EntryStockEmpty)==1&&a.move==0,"empty feedback does not veto entry");
            if(n==16&&scenario==4)check(a.volley.post_release&&a.volley.rearm_left==8&&a.volley.aim_left==20,
                                        "refused debit still enters the second phase");
            if(n==16&&scenario==5)check(a.stocks[0].refill_clock==300,"last stock arms the full clock");
            if(scenario==6&&n>=25&&n<=30){
                check(a.volley.blend_left==(n<=26?4u:30-n)&&a.frame==16,"repeat prefix, zero-step wait and blend");
            }
            if(n==315)check(!a.stocks[0].current&&a.stocks[0].refill_clock==1,"depletion stays empty for 299 visits");
        }
        if(!scenario){check(events.empty(),"inclusive close branch has no ranged fallback");continue;}
        if(scenario==9){check(count(E::Interrupted)==1&&!count(E::Marker)&&paid.empty(),"interruption wins over cue");continue;}
        if(scenario==4){
            check(paid.empty()&&attempts.empty()&&count(E::StockRefused)==1,"refused debit creates no carrier");continue;
        }
        check(!paid.empty()&&paid[0]==(scenario==8?30u:16u)&&attempts.size()==2*paid.size(),
              "unit-step cue or timeout pays once per pair");
        if(scenario==5){
            check(count(E::RepeatStockRefused)==1&&count(E::StockRefilled)==1&&a.stocks[0].current==5&&
                  completed==std::vector<unsigned>{25},"unsatisfied repeat exits and depletion restores the cap");continue;
        }
        if(scenario==10||scenario==12){
            check(!count(E::Repeated)&&paid==std::vector<unsigned>{16}&&
                  (scenario==10?completed==std::vector<unsigned>{24}:count(E::Interrupted)==1),
                  "cancel on final decrement or unsupported airborne successor prevents re-entry");continue;
        }
        if(scenario==6||scenario==7||scenario==11){
            check(count(E::Repeated)==1&&paid==std::vector<unsigned>{16,26}&&completed==std::vector<unsigned>{scenario==11?51u:55u},
                  "fresh B buffers, check precedes cancel, successor pays on its next wait");continue;
        }
        check(a.stocks[0].current==4&&a.stocks[0].previous==5&&!a.stocks[0].refill_clock&&
              paid.size()==1&&completed==std::vector<unsigned>{paid.front()+25},
              "holding cannot repeat and refusal never refunds");
        check(admitted.size()==(scenario==1?0u:scenario==2?1u:2u)&&
              (admitted.size()<2||admitted[0]!=admitted[1]),"pool pressure keeps independent identities");
    }
}
void grouped_stock_return_cases(){
    constexpr std::string_view body=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
stock=pair|1|on-return
projectile=first|bullet|1|25|0|0|0|3|3|7|ignore-floor
projectile=second|bullet|1|30|0|0|0|3|6|7|ignore-floor
origin=first|0|0|0|0|fixed
origin=second|1|0|0|0|fixed
move=pair-move|b|10|any|4|0:4
release=pair-move|1|pair|1|first
release-extra=pair-move|1|second
)";
    const auto text=std::string(body)+"release-return=pair-move|1|all-retired\n";
    const auto spec=parse(text);
    BorgGameplayProfile invalid;
    check(!borg_read_gameplay_profile(body,&invalid,nullptr)&&
          !borg_read_gameplay_profile(text+"return-stock=first|expiry\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(text+"release-return=pair-move|1|all-retired\n",&invalid,nullptr),
          "grouped return must be explicit and mutually exclusive with projectile returns");
    struct Origins final:IBorgBattleOrigins{
        unsigned accept=0;
        mutable unsigned offered=0;
        bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket& s,BattleMvpVec* out)const override{
            offered|=1u<<s.bone;
            if(!(accept&(1u<<s.bone)))return false;
            *out={0,60,54};return true;
        }
    };
    for(unsigned mask=0;mask<4;++mask){
        NativeBattleMvp world;BattleMvpConfig config;Origins origins;origins.accept=mask;
        const auto expected=unsigned(std::popcount(mask));
        config.packages={spec,parse(target)};config.spawn={BattlePoint{0,0},BattlePoint{0,1200}};
        check(world.start(config),"grouped stock fixture");
        unsigned debit=0,returned=0,retired=0,last=0;
        for(unsigned i=0;i<12;++i){
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(i==0?BorgBattleInputs::b:0),0,0},{}},&origins),"grouped stock tick");
            if(has(world,BorgBattleEventKind::StockSpent)){
                ++debit;last=world.tick();
                check(!world.package_action(0).stocks[0].current&&origins.offered==3,"both requests observed behind a single debit");
            }
            for(const auto& e:world.package_events())if(e.kind==BorgBattleEventKind::Retired){++retired;last=world.tick();}
            if(has(world,BorgBattleEventKind::StockReturned)){
                ++returned;
                check(retired==expected&&world.tick()==last+1,"one owner visit after both branches resolve");
            }
        }
        check(debit==1&&returned==1&&world.package_action(0).stocks[0].current==1&&
              world.shots_spawned()==expected&&!world.hits(),"no hit or second credit required");
    }
}
void ordered_followup_cases(){
    const auto prefix=std::string(player)+
        "stock=pack|200|30\n"
        "projectile=third|bullet|1|30|0|0|0|4|8|3|ignore-floor\n"
        "projectile=fourth|bullet|1|32|0|0|0|4|8|3|ignore-floor\n"
        "projectile=fifth|bullet|1|34|0|0|0|4|8|3|ignore-floor\n"
        "projectile=sixth|bullet|1|36|0|0|0|4|8|3|ignore-floor\n"
        "move=cannon|x|80|any|4|0:4\nrelease=cannon|1|pack|1|shot\n";
    const auto text=prefix+"release-followup=cannon|1|twin\n"
        "release-followup=cannon|1|third\nrelease-followup=cannon|1|fourth\n"
        "release-followup=cannon|1|fifth\nrelease-followup=cannon|1|sixth\n";
    const auto spec=parse(text);
    BorgGameplayProfile rejected;
    check(!borg_read_gameplay_profile(text+"release-followup=cannon|1|shot\n",&rejected,nullptr)&&
          !borg_read_gameplay_profile(text+"release-extra=cannon|1|shot\n",&rejected,nullptr)&&
          !borg_read_gameplay_profile(text+"release-return=cannon|1|all-retired\n",&rejected,nullptr)&&
          !borg_read_gameplay_profile(text+"stock=bad|256|30\n",&rejected,nullptr),
          "ordered releases and expanded stock stay bounded");
    const std::array<std::string_view,6> expected{"shot","twin","third","fourth","fifth","sixth"};
    for(unsigned mask=0;mask<(1u<<expected.size());++mask){
        BorgBattleActionState state;state.reset(*spec);
        unsigned visited=0,paid=0,success=0;
        for(unsigned i=0;i<2;++i)state.visit(*spec,{u8(i?0:BorgBattleInputs::x),0,0},true,false,
            [&](const auto& projectile,u8,u8 channel)->u32{
                check(channel==255&&visited<expected.size()&&projectile.id==expected[visited],
                      "one marker attempts all six authored requests in order");
                const auto j=visited++;
                return mask&(1u<<j)?j+1:0;
            },[&](auto kind,u8,u16,u32,u16){
                paid+=kind==BorgBattleEventKind::StockSpent;
                success+=kind==BorgBattleEventKind::Emitted||kind==BorgBattleEventKind::ExtraEmitted;
            });
        check(visited==expected.size()&&paid==1&&state.stocks[1].current==199&&success==unsigned(std::popcount(mask)),
              "each branch result is independent of the single debit and preceding results");
    }
}
void action_sound_cases(){
    BorgGameplayProfile profile;
    check(borg_read_gameplay_profile(std::string(player)+"action-sound=b-shot|audio/action.pcm\n",
                                     &profile,nullptr),"action sound binds a move");
    const auto found=std::find_if(profile.moves.begin(),profile.moves.end(),
                                  [](const auto& move){return move.id=="b-shot";});
    check(found!=profile.moves.end()&&found->action_sound=="audio/action.pcm",
          "action sound reaches the bound move");
    check(std::none_of(profile.moves.begin(),profile.moves.end(),
                       [](const auto& move){return move.id=="x-volley"&&!move.action_sound.empty();}),
          "action sound does not touch other moves");
    BorgGameplayProfile invalid;
    check(!borg_read_gameplay_profile(std::string(player)+"action-sound=missing|audio/action.pcm\n",
                                      &invalid,nullptr),"action sound refuses an unknown move");
    check(!borg_read_gameplay_profile(std::string(player)+"action-sound=b-shot|/abs/action.pcm\n",
                                      &invalid,nullptr),"action sound refuses an absolute path");
    check(!borg_read_gameplay_profile(std::string(player)+"action-sound=b-shot|audio/a.pcm\naction-sound=b-shot|audio/b.pcm\n",
                                      &invalid,nullptr),"action sound refuses a duplicate");
}
void pose_ground_offset_cases(){
    BorgGameplayProfile positive,negative;
    check(borg_read_gameplay_profile(std::string(player)+"pose-ground-offset=83\n",&positive,nullptr)&&
          std::abs(positive.pose_ground_offset-83.f)<1e-3f,"pose ground offset loads");
    check(borg_read_gameplay_profile(std::string(player)+"pose-ground-offset=-42.5\n",&negative,nullptr)&&
          std::abs(negative.pose_ground_offset+42.5f)<1e-3f,"pose ground offset accepts a negative shift");
    BorgGameplayProfile invalid;
    check(!borg_read_gameplay_profile(std::string(player)+"pose-ground-offset=5000\n",&invalid,nullptr),
          "pose ground offset refuses above the range");
    check(!borg_read_gameplay_profile(std::string(player)+"pose-ground-offset=abc\n",&invalid,nullptr),
          "pose ground offset refuses non-numeric");
}
void air_action_budget_cases(){
    BorgGameplayProfile profile;
    check(borg_read_gameplay_profile(std::string(player)+"air-action-budget=3\n",&profile,nullptr),
          "air-action budget loads on a grounded body");
    check(profile.air_action_budget==3&&profile.air_jump_points==0,"air-action budget keeps the jump field clear");
    BorgGameplayProfile invalid;
    check(!borg_read_gameplay_profile(std::string(player)+"air-action-budget=0\n",&invalid,nullptr),
          "air-action budget refuses zero");
    check(!borg_read_gameplay_profile(std::string(player)+"air-jump-points=2\nair-action-budget=3\n",
                                      &invalid,nullptr),
          "air-action budget refuses a competing jump count");
    check(!borg_read_gameplay_profile(std::string(player)+"air-action-budget=9\n",&invalid,nullptr),
          "air-action budget refuses more than eight");
}
void cruise_boost_cases(){
    const auto text=std::string(player)+"cruise-boost=100|10|6|4|2|3\n";
    BorgGameplayProfile invalid;
    check(!borg_read_gameplay_profile(text+"air-jump-points=2\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(text+"air-action-budget=3\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(text+"cruise-boost=100|10|6|4|2|3\n",&invalid,nullptr),
          "cruise refuses competing movement budgets");
    NativeBattleMvp world;BattleMvpConfig config;
    config.packages={parse(text),parse(target)};config.spawn={BattlePoint{0,0},BattlePoint{0,1200}};
    check(world.start(config)&&!world.actors()[0].grounded&&world.actors()[0].position[1]==100,"cruise spawns airborne");
    const auto visit=[&](bool boost){
        GamePadState pad;pad.b=boost;
        check(world.step({pad,GamePadState{}},false),"cruise tick");
        check(!world.actors()[0].grounded&&world.actors()[0].position[1]==100&&!world.actors()[0].landing_ticks,
              "constant terrain-relative height does not enter landing");
    };
    const auto& actor=world.actors()[0];
    visit(true);check(actor.package_boost_meter.value736==4&&actor.movement_speed==14,"fresh boost pays and accelerates");
    visit(true);check(actor.package_boost_meter.value736==0&&actor.package_boosting,"depletion cannot skip the latch");
    visit(true);check(!actor.package_boost_meter.value736&&actor.package_boosting&&actor.movement_speed==8,
                     "empty latch holds state without free boost speed");
    visit(true);check(!actor.package_boosting&&actor.package_boost_meter.delay73a==2,"exit visit does not run refill early");
    visit(true);visit(true);
    check(!actor.package_boost_meter.value736&&!actor.package_boost_meter.delay73a,"delay-to-zero visit does not refill");
    visit(true);check(actor.package_boost_meter.value736==4&&!actor.package_boosting,"airborne cruise refills without restarting held boost");
    visit(false);visit(true);check(actor.package_boost_meter.value736==4&&actor.package_boosting,
                                  "fresh boost after enough airborne recovery");
    check(world.start(config)&&world.actors()[0].package_boost_meter.value736==10&&!world.actors()[0].package_boosting,
          "restart resets authored movement budget");
}
void flight_children_cases(){
    constexpr std::string_view body=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
stock=ball|4|90
projectile=ball|orb|1|55|0|0|0|9|12|0|ignore-floor
actor-contact=ball|ignore
projectile=child|bullet|2|21|6|0|0.4|4|6|3|ignore-floor
flight-children=ball|child|1|2|2
move=toss|b|10|any|4|0:4
release=toss|1|ball|1|ball
)";
    BorgGameplayProfile rejected;
    check(!borg_read_gameplay_profile(std::string(body)+"flight-children=child|ball|1|2|2\n",&rejected,nullptr),
          "flight child chains are refused instead of multiplying recursively");
    for(unsigned scenario=0;scenario<3;++scenario){
        std::string example(body);
        if(scenario){
            const auto row=example.find("|55|0|0|0|9|12|0|ignore-floor");
            example.replace(row,std::string_view("|55|0|0|0|9|12|0|ignore-floor").size(),
                            scenario==1?"|55|0|0|0|9|12|0|stop-on-stage":"|55|-100|0|0|9|12|0|land-on-floor");
        }
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;
        wall.plane=150;config.packages={parse(example),parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,1200}};
        check(world.start(config,&wall),"flight carrier starts");
        unsigned volleys=0;
        for(unsigned i=0;i<14;++i){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,
                 {BorgBattleInputs{u8(i==0?BorgBattleInputs::b:0),0,0},{}}),"flight carrier update");
            if(i==1)check(world.shots_spawned()==1,"nothing emits on the release tick");
            for(const auto& event:world.package_events())if(event.kind==BorgBattleEventKind::FlightChildren){
                ++volleys;
                check(event.object==1&&event.value==2&&(i==2||i==4),"only scheduled surviving flight updates emit");
                 const auto& parent=world.projectiles()[0];
                 check(parent.package_direct_release,"move emission owns a direct flight sample");
                 unsigned fresh=0;
                 for(const auto& shot:world.projectiles())if(shot.active&&shot.id!=1&&shot.born_tick==world.tick()){
                     ++fresh;check(shot.owner==0&&shot.position==parent.position&&shot.life==6&&shot.velocity[2]>20&&
                                   !shot.package_direct_release,
                                   "child copies accepted position and direction, not the direct release provenance");
                }
                check(fresh==2,"all-or-nothing child volley allocation");
            }
        }
        check(volleys==(scenario?0u:2u)&&world.shots_spawned()==(scenario?1u:5u)&&world.package_action(0).stocks[0].current==3,
              "landing and blocking wall suppress children; no additional stock is spent");
    }
}
void impact_children_cases(){
    constexpr std::string_view body=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
stock=ball|1|on-return
projectile=ball|orb|1|55|0|0|0|9|12|0|stop-on-stage
projectile=child|bullet|3|21|6|0|0|4|6|3|ignore-floor
return-stock=ball|stage
move=toss|b|10|any|4|0:4
release=toss|1|ball|1|ball
)";
    const auto stage=std::string(body)+"impact-children=ball|child|stage|radial\n";
    BorgGameplayProfile rejected;
    check(!borg_read_gameplay_profile(stage+"impact-children=child|ball|actor|forward\n",&rejected,nullptr),
          "impact child chains are refused");
    for(const bool hit:{false,true}){
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;wall.plane=hit?150.f:1600.f;
        config.packages={parse(stage),parse(target)};config.spawn={BattlePoint{0,0},BattlePoint{0,1200}};
        check(world.start(config,&wall),"impact children fixture");
        unsigned attempts=0,stock_returns=0;
        for(unsigned i=0;i<15;++i){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(i==0?BorgBattleInputs::b:0),0,0},{}}),"impact visit");
            stock_returns+=has(world,BorgBattleEventKind::StockReturned);
            if(has(world,BorgBattleEventKind::ImpactChildren)){
                ++attempts;
                check(has(world,BorgBattleEventKind::StageImpact)&&
                      !has(world,BorgBattleEventKind::BlastTriggered)&&world.package_action(0).stocks[0].current==1,
                      "impact children are independent of blast and stock return");
                unsigned count=0;
                for(const auto& child:world.projectiles())if(child.active&&child.born_tick==world.tick()){
                    ++count;check(child.owner==0&&std::abs(child.position[2]-150)<.001f&&child.life==6,
                                  "children start on the accepted wall point and don't advance yet");
                }
                check(count==3,"accepted impact emits complete volley");
            }
        }
        check(attempts==unsigned(hit)&&stock_returns==unsigned(hit)&&world.shots_spawned()==(hit?4u:1u),
              "clear fuse expiry emits no impact children or return");
    }
    const auto guard=parse(std::string(player)+"move=guard|x|50|grounded|18|0:1\nguard=guard|1|12|0.5|1|shots\n");
    const auto actor_impact=parse(std::string(body)+"impact-children=ball|child|actor|forward\n");
    for(unsigned scenario=0;scenario<4;++scenario){
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;
        wall.plane=scenario==0?167.f:1600.f;
        config.packages={scenario==0?parse(stage):actor_impact,guard};
        config.spawn={BattlePoint{0,0},BattlePoint{0,scenario==3?1200.f:220.f}};
        check(world.start(config,&wall),"impact ordering with directional guard");
        unsigned blocked=0,children=0,stage_hits=0;
        for(unsigned i=0;i<(scenario==3?6u:4u);++i){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(i==0?BorgBattleInputs::b:0),0,0},
                 BorgBattleInputs{u8(i==0&&scenario!=2?BorgBattleInputs::x:0),0,0}}),"guard/impact visit");
            if(i<=2)check(!has(world,BorgBattleEventKind::GuardBlocked,1)&&world.projectiles()[0].active==bool(i),
                          "height overlap alone cannot intercept a travelling shot");
            blocked+=has(world,BorgBattleEventKind::GuardBlocked,1);
            children+=has(world,BorgBattleEventKind::ImpactChildren);
            stage_hits+=has(world,BorgBattleEventKind::StageImpact);
            if(has(world,BorgBattleEventKind::GuardBlocked,1))
                check(std::abs(world.projectiles()[0].position[2]-169.f)<.001f,
                      "guard resolves at body entry, not at the previous projectile position");
        }
        check(blocked==unsigned(scenario==1)&&children==unsigned(scenario==0||scenario==2)&&stage_hits==unsigned(scenario==0),
              "wall before body, accepted body, blocked body and far miss use distinct terminal paths");
    }
    constexpr std::string_view trail_row="impact-trail=ball|stage|3|2|20|10|90|2|23|3\n";
    const auto trail_text=std::string(body)+std::string(trail_row);
    constexpr std::string_view world_row="impact-pattern-space=ball|world\n";
    check(!borg_read_gameplay_profile(trail_text+std::string(trail_row),&rejected,nullptr)&&
          !borg_read_gameplay_profile(std::string(body)+"impact-trail=ball|floor|3|2|20|10|90|2|23|3\n",&rejected,nullptr)&&
          !borg_read_gameplay_profile(std::string(body)+"impact-trail=ball|stage|32|2|20|80|90|2|23|3\n",&rejected,nullptr),
          "duplicate, unreachable or unbounded visual trails are refused");
    check(!borg_read_gameplay_profile(std::string(body)+std::string(world_row),&rejected,nullptr)&&
          !borg_read_gameplay_profile(trail_text+std::string(world_row)+std::string(world_row),&rejected,nullptr),
          "impact pattern coordinates require a single binding to a declared pattern");
    for(unsigned scenario=0;scenario<4;++scenario){
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;
        wall.plane=scenario==1?1600.f:150.f;
        wall.available=scenario!=2;
        const bool world_space=scenario==3,accepted=!scenario||world_space;
        config.packages={parse(world_space?trail_text+std::string(world_row):trail_text),parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,1200}};
        check(world.start(config,&wall),"visual-only carrier admits");
        unsigned starts=0,marks=0;
        u32 born=0;
        const std::array<BattleMvpVec,3> expected{{{world_space?30.f:-30.f,60,150},{0,60,190},{world_space?-50.f:50.f,60,150}}};
        for(unsigned i=0;i<17;++i){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,
                  {BorgBattleInputs{u8(i==0?BorgBattleInputs::b:0),0,0},{}}),"visual trail visit");
            if(has(world,BorgBattleEventKind::ImpactTrailStarted)){
                ++starts;born=world.tick();
                check(!world.projectiles()[0].active&&has(world,BorgBattleEventKind::StageImpact)&&
                      has(world,BorgBattleEventKind::StockReturned),"trail starts at accepted stage retirement alongside stock return");
            }
            for(const auto& mark:world.impacts())if(mark.radius==23&&mark.ticks==3){
                check(marks<expected.size()&&world.tick()==born+2*(marks+1)&&mark.total_ticks==3,
                      "visual marks have bounded cadence and lifetime");
                for(unsigned a=0;a<3;++a)check(std::abs(mark.position[a]-expected[marks][a])<.001f,
                                             "marks rotate and advance around the captured impact point");
                ++marks;
            }
            check(world.shots_spawned()<=1&&!world.hits()&&!has(world,BorgBattleEventKind::BlastTriggered),
                  "trail doesn't allocate projectiles or apply damage");
        }
        check(starts==unsigned(accepted)&&marks==(accepted?3u:0u)&&
              std::none_of(world.impacts().begin(),world.impacts().end(),[](const auto& mark){return mark.radius==23&&mark.ticks;}),
              "only accepted surface contact schedules a trail, and all marks expire");
    }
    {
        constexpr std::string_view slow_trail="impact-trail=ball|stage|3|30|20|10|90|2|23|3\n";
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;wall.plane=150;
        config.packages={parse(std::string(body)+std::string(slow_trail)),parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,1200}};
        check(world.start(config,&wall),"trail slot cap fixture");
        unsigned accepted=0,refused=0,returned=0;
        for(unsigned i=0;i<45;++i){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(i%5==0?BorgBattleInputs::b:0),0,0},{}}),"trail slot cap visit");
            accepted+=has(world,BorgBattleEventKind::ImpactTrailStarted);
            refused+=has(world,BorgBattleEventKind::ImpactTrailRefused);
            returned+=has(world,BorgBattleEventKind::StockReturned);
        }
        check(accepted==8&&refused==1&&returned==9,"full visual pool does not reject impact or stock return");
        check(world.start(config,&wall),"restart with pending trails");
        for(unsigned i=0;i<31;++i)check(world.step({},false,&wall),"empty restarted world");
        check(std::none_of(world.impacts().begin(),world.impacts().end(),[](const auto& mark){return mark.radius==23;}),
              "restart discards pending visual marks");
    }
    const auto hazard=[&](unsigned height){
        return std::string(body)+"impact-hazard=ball|stage|1|2|20|0|0|1|18|"+std::to_string(height)+"|5|11\n";
    };
    check(!borg_read_gameplay_profile(hazard(601),&rejected,nullptr)&&
          !borg_read_gameplay_profile(hazard(0)+"impact-hazard=ball|stage|1|2|20|0|0|1|18|0|5|11\n",&rejected,nullptr),
          "hazard height and duplicates are validated");
    constexpr std::string_view timing="impact-pattern-timing=ball|4|3|2\n";
    check(!borg_read_gameplay_profile(hazard(60)+std::string(timing),&rejected,nullptr)&&
          !borg_read_gameplay_profile(hazard(60)+"impact-pattern-timing=ball|0|121|2\n",&rejected,nullptr)&&
          !borg_read_gameplay_profile(hazard(60)+"impact-pattern-timing=ball|0|3|0\nimpact-pattern-timing=ball|0|0|2\n",&rejected,nullptr),
          "timing needs reachable patterns and can't be merged across repeated rows");
    for(unsigned scenario=0;scenario<5;++scenario){
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;wall.plane=150;
        config.actor_height=120; // At release height, both vertical axes overlap.
        const auto guard_all=parse(std::string(player)+"move=guard|x|50|grounded|18|0:1\nguard=guard|1|12|0.5|1|all\n");
        config.packages={parse(hazard(scenario==1?0:60)),guard_all};
        config.spawn={BattlePoint{0,0},BattlePoint{0,scenario<=1?230.f:scenario==4?300.f:229.f}};
        check(world.start(config,&wall),"impact hazard fixture");
        unsigned starts=0,places=0,blocks=0;
        u32 born=0,id=0;
        const bool guarded=scenario==3;
        const bool hit=scenario==1||scenario==2;
        for(unsigned i=0;i<14;++i){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(i==0?BorgBattleInputs::b:0),0,0},
                 BorgBattleInputs{u8(i==0&&guarded?BorgBattleInputs::x:0),0,0}}),"hazard visit");
            if(has(world,BorgBattleEventKind::ImpactHazardStarted)){
                ++starts;born=world.tick();
                check(has(world,BorgBattleEventKind::StageImpact)&&has(world,BorgBattleEventKind::StockReturned),
                      "hazard takes accepted impact, not stock ownership");
            }
            for(const auto& event:world.package_events()){
                if(event.kind==BorgBattleEventKind::ImpactHazardPlaced){
                    ++places;id=event.object;
                    check(id>1&&world.tick()==born+2&&!world.hits(),"hazard placed after delay without a same-tick hit");
                }
                if(event.kind==BorgBattleEventKind::Hit)
                    check(event.object==id&&event.recipient==1&&event.value==11&&world.tick()==born+3,
                          "accepted hazard hit has distinct identity and credit");
                if(event.kind==BorgBattleEventKind::GuardBlocked){
                    ++blocks;check(event.object==id,"guard resolves the placed hazard, not the original carrier");
                }
            }
        }
        check(starts==1&&places==1&&blocks==unsigned(guarded)&&world.shots_spawned()==1&&
              world.hits()==unsigned(hit)&&world.actors()[1].health==(hit?239u:250u)&&world.actors()[0].health==250,
              "sphere tangency, capsule tangency, actual contact, guard and miss remain distinct");
    }
    {
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;wall.plane=150;
        config.actor_height=120;
        config.packages={parse(hazard(60)+std::string(trail_row)+std::string(timing)),parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,229}};
        check(world.start(config,&wall),"separate impact clocks");
        unsigned placements=0,first_mark=0,hits=0;
        u32 born=0;
        for(unsigned i=0;i<15;++i){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(i==0?BorgBattleInputs::b:0),0,0},{}}),"deferred pattern visit");
            if(has(world,BorgBattleEventKind::ImpactHazardStarted))born=world.tick();
            if(has(world,BorgBattleEventKind::ImpactHazardPlaced)){
                ++placements;check(born&&world.tick()==born+3&&!world.hits(),"explicit first placement age");
            }
            if(!first_mark&&std::any_of(world.impacts().begin(),world.impacts().end(),[](const auto& mark){return mark.radius==23&&mark.ticks;})){
                first_mark=world.tick();check(born&&first_mark==born+4,"visual pattern has its own first placement age");
            }
            if(has(world,BorgBattleEventKind::Hit)){
                ++hits;check(born&&world.tick()==born+5,"contact warmup elapses independently of placement and art");
            }
        }
        check(placements==1&&first_mark&&hits==1,"deferred clocks resolve once");
    }
    {
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;wall.plane=150;
        config.packages={parse(std::string(body)+"impact-hazard=ball|stage|5|1|20|0|0|1|18|60|60|11\n"),parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,1200}};
        check(world.start(config,&wall),"bounded hazard pool fixture");
        unsigned placed=0,refused=0,returned=0;
        for(unsigned i=0;i<47;++i){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,
                 {BorgBattleInputs{u8(i<40&&i%5==0?BorgBattleInputs::b:0),0,0},{}}),"bounded hazard pool visit");
            placed+=has(world,BorgBattleEventKind::ImpactHazardPlaced);
            refused+=has(world,BorgBattleEventKind::ImpactHazardRefused);
            returned+=has(world,BorgBattleEventKind::StockReturned);
        }
        check(placed==32&&refused==8&&returned==8&&!world.hits(),"hazard refusal doesn't retry or cancel stock return");
    }
}
void impact_area_cases(){
    const std::string body=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
stock=ball|1|3600
projectile=ball|orb|1|55|0|0|0|9|12|0|stop-on-stage
move=toss|b|10|any|4|0:4
release=toss|1|ball|1|ball
)";
    const std::string row="impact-area=ball|stage|3.1|31|65.1|4|17\n";
    const auto definition=parse(body+row);
    const auto& spec=definition->projectiles[0].impact_area;
    check(spec&&!spec->clock.base_radius&&spec->clock.value==3.1f&&spec->clock.gain==31.f&&spec->clock.cap==65.1f&&spec->queries==4&&spec->damage==17,
          "impact area is an explicit authored projectile capability");
    BorgGameplayProfile rejected;
    for(const std::string_view extra:{"impact-area=missing|stage|3.1|31|65.1|4|17\n",
          "impact-area=ball|actor|3.1|31|65.1|4|17\nimpact-area=ball|stage|0|1|2|4|17\n",
          "impact-area=ball|floor|3.1|31|65.1|4|17\n","impact-area=ball|stage|3.1|0|65.1|4|17\n",
          "impact-area=ball|stage|3.1|31|3.1|4|17\n","impact-area=ball|stage|3.1|31|1201|61|17\n"})
        check(!borg_read_gameplay_profile(body+std::string(extra),&rejected,nullptr),
              "unknown, duplicate, unreachable and out-of-domain areas refuse");
    for(const std::string_view extra:{"blast=ball|stage|60|17|opponent\n",
                                      "impact-hazard=ball|stage|1|1|0|0|0|1|60|0|4|17\n"})
        check(!borg_read_gameplay_profile(body+row+std::string(extra),&rejected,nullptr),
              "a carrier cannot bind two incompatible damage areas");
    auto invalid=*definition;invalid.projectiles[0].impact_area->clock.gain=std::numeric_limits<f32>::quiet_NaN();
    check(!borg_gameplay_profile_valid(invalid),"programmatic nonfinite impact growth is refused");

    const auto guard=parse(std::string(player)+"move=block|x|50|grounded|18|0:1\nguard=block|1|12|0.5|1|all\n");
    const auto idle=parse(target);
    for(unsigned scene=0;scene<6;++scene){
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;
        config.actor_radius=22;config.actor_height=120;wall.plane=scene==5?1600.f:150.f;
        wall.available=scene!=4;
        config.packages={definition,scene==3?guard:idle};
        config.spawn={BattlePoint{0,0},BattlePoint{0,scene==1?207.f:scene==2?238.f:206.f}};
        check(world.start(config,&wall),"authored expanding impact area fixture");
        unsigned placed=0,blocks=0,spent=0;
        u32 id=0,born=0;
        for(unsigned i=0;i<20;++i){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,
                  {BorgBattleInputs{u8(!i?BorgBattleInputs::b:0),0,0},
                   BorgBattleInputs{u8(!i&&scene==3?BorgBattleInputs::x:0),0,0}}),"expanding area visit");
            spent+=has(world,BorgBattleEventKind::StockSpent);
            for(const auto& e:world.package_events()){
                if(e.kind==BorgBattleEventKind::ImpactHazardPlaced){
                    ++placed;born=e.tick;id=e.object;
                    check(id>1&&has(world,BorgBattleEventKind::StageImpact)&&
                          !world.projectiles()[0].active&&!world.hits(),"area starts on the committed impact with no same-tick query");
                }
                if(e.kind==BorgBattleEventKind::Hit)
                    check(id&&e.object==id&&e.recipient==1&&e.value==17&&e.tick==born+(scene==1?2u:1u),
                          "growth happens before queries and credits a separate area id");
                if(e.kind==BorgBattleEventKind::GuardBlocked){
                    ++blocks;check(id&&e.object==id&&e.actor==1&&e.tick==born+1,"guard spends this area's recipient contact once");
                }
            }
        }
        check(placed==unsigned(scene<4)&&blocks==unsigned(scene==3)&&world.hits()==unsigned(scene<2)&&
              world.actors()[1].health==(scene<2?483u:scene==3?250u:500u)&&spent==1&&
              !world.package_action(0).stocks[0].current&&world.shots_spawned()==1,
              "near/far growth, cap, guard, unknown stage and expiry preserve authored damage and stock");
    }
    for(bool floor:{false,true}){
        NativeBattleMvp world;BattleMvpConfig config;PullGround ground;
        auto text=body;
        constexpr std::string_view original="55|0|0|0|9|12|0|stop-on-stage";
        text.replace(text.find(original),original.size(),floor?"20|-25|0|0|9|12|0|stop-on-floor":
                                                              "55|0|0|0|9|12|12|ignore-floor");
        text+=floor?"impact-area=ball|floor|3.1|31|100|4|17\n":"impact-area=ball|actor|3.1|31|100|4|17\n";
        config.actor_radius=22;config.actor_height=120;
        config.packages={parse(text),idle};config.spawn={BattlePoint{0,0},BattlePoint{0,floor?135.f:206.f}};
        check(world.start(config,&ground),"explicit floor or actor impact lane starts");
        u32 born=0,area=0,opening=0;
        unsigned direct=0,followup=0;
        for(unsigned i=0;i<18;++i){
            check(world.step({},false,&ground,nullptr,nullptr,nullptr,
                  {BorgBattleInputs{u8(!i?BorgBattleInputs::b:0),0,0},{}}),"floor or actor impact visit");
            for(const auto& e:world.package_events()){
                if(e.kind==BorgBattleEventKind::ImpactHazardPlaced){born=e.tick;area=e.object;}
                if(e.kind==BorgBattleEventKind::Hit){
                    if(e.value==12){++direct;opening=e.object;}
                    else if(e.value==17){
                        ++followup;check(area&&e.object==area&&area!=opening&&e.tick>born,
                                         "area never borrows the opening hit ID or same-tick damage");
                    }else check(false,"unexpected impact damage");
                }
            }
        }
        check(born&&direct==unsigned(!floor)&&followup==1&&world.actors()[1].health==(floor?483u:471u),
              "floor-only area and separate actor/area damage use their explicit lanes");
    }
    {
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;wall.plane=150;
        config.actor_radius=22;config.actor_height=120;config.declared_actors=4;
        config.teams_declared=true;config.teams={0,1,0,1};
        config.packages={idle,idle,parse(body+"impact-area=ball|stage|3.1|31|125|5|17\n"),idle};
        config.spawn={BattlePoint{-80,150},BattlePoint{0,206},BattlePoint{0,0},BattlePoint{80,225}};
        check(world.start(config,&wall)&&world.target_of(2)==1,"area roster starts with one aimed opponent and two eligible bodies");
        std::array<GamePadState,kBattleMvpMaxActors> pads{};
        std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{};
        u32 id=0,born=0;
        std::array<unsigned,4> contacts{};
        for(unsigned i=0;i<18;++i){
            inputs[2].pressed=!i?BorgBattleInputs::b:0;
            check(world.step_roster(pads,inputs,false,&wall),"area roster tick");
            for(const auto& e:world.package_events()){
                if(e.kind==BorgBattleEventKind::ImpactHazardPlaced){id=e.object;born=e.tick;}
                if(e.kind==BorgBattleEventKind::Hit){
                    check(e.actor==2&&(e.recipient==1||e.recipient==3)&&e.object==id&&e.value==17&&
                          e.tick==born+(e.recipient==1?1u:3u),"area hits the first live overlap per opponent, not the aim slot");
                    ++contacts[e.recipient];
                }
            }
        }
        check(contacts==std::array<unsigned,4>{0,1,0,1}&&world.hits()==2&&
              world.actors()[0].health==500&&world.actors()[2].health==250,
              "allies and caster are excluded while the same area persists for another opponent");
    }
    {
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;wall.plane=150;
        config.packages={parse(body+row+"projectile=seed|orb|1|55|0|0|0|9|12|0|stop-on-stage\n"
            "move=seed|x|20|any|4|0:4\nrelease=seed|1|none|0|seed\n"
            "impact-hazard=seed|stage|32|1|0|0|0|1|1|0|60|1\n"),idle};
        config.spawn={BattlePoint{0,0},BattlePoint{0,1200}};
        check(world.start(config,&wall),"shared impact pool fixture");
        unsigned fixed=0,refused=0,placed=0;
        for(unsigned i=0;i<100;++i){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,
                  {BorgBattleInputs{u8(!i?BorgBattleInputs::x:i==40?BorgBattleInputs::b:0),0,0},{}}),"full impact pool visit");
            for(const auto& e:world.package_events()){
                if(e.kind==BorgBattleEventKind::ImpactHazardPlaced)(e.move?fixed:placed)++;
                if(e.kind==BorgBattleEventKind::ImpactHazardRefused){
                    ++refused;check(e.move==0&&fixed==32&&has(world,BorgBattleEventKind::StageImpact),
                                    "full native pool refuses at impact without retry");
                }
            }
        }
        check(refused==1&&!placed&&fixed==32&&!world.package_action(0).stocks[0].current&&
              world.shots_spawned()==2&&!world.hits(),"fixed and expanding objects share the existing pool and refusal does not refund");
        check(world.start(config,&wall),"restart resets the impact pool");
        for(unsigned i=0;i<10;++i){
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,
                  {BorgBattleInputs{u8(!i?BorgBattleInputs::b:0),0,0},{}}),"restarted impact pool visit");
            placed+=has(world,BorgBattleEventKind::ImpactHazardPlaced);
        }
        check(placed==1,"impact area can allocate again in the restarted round");
    }
}
void shared_impact_shape_cases(){
    const std::string root=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|8|13|14
health=250
rig-prefix=visual/prefix
pose-profile=visual/pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
stock=ball|2|3600
move=toss|b|10|any|4|0:4
release=toss|1|ball|1|ball
)";
    constexpr std::string_view shared="impact-area-shapes=ball|shared\n";
    const auto profile=[&](unsigned lane,bool combined=false){
        const auto projectile=lane==0?"projectile=ball|orb|1|55|0|0|0|9|12|12|ignore-floor\n":
                              lane==1?"projectile=ball|orb|1|20|-25|0|0|9|12|0|stop-on-floor\n":
                                      "projectile=ball|orb|1|55|0|0|0|9|12|0|stop-on-stage\n";
        return root+projectile+"impact-area=ball|"+(combined?"impact":lane==0?"actor":lane==1?"floor":"stage")+
               "|3.1|31|100|4|17\n";
    };
    const auto idle=parse(target);
    const auto probe=parse(root+"projectile=ball|orb|1|5|0|0|0|9|3|0|stop-on-stage\n"
        "impact-area=ball|stage|1|1|2|1|1\n"+std::string(shared));
    const auto staged=profile(2);
    BorgGameplayProfile rejected;
    const std::string sound="impact-area-sound=ball|audio/area.pcm\n";
    const std::string scaled="impact-area-scaled=ball|stage|310|0.01|0.1|1.25|16|20\n";
    const auto scaled_rules=staged.substr(0,staged.find("impact-area="))+scaled+std::string(shared);
    auto clock=parse(scaled_rules+sound)->projectiles[0].impact_area->clock;
    constexpr u32 radii[]{0x40466666,0x42086666,0x42823334,0x42c03333,0x42fe3333,0x431e1999,0x433d199a,
                          0x435c199a,0x437b199b,0x438d0cce,0x439c8cce,0x43ac0cce,0x43bb8cce,0x43c1c000,
                          0x43c1c000,0x43c1c000,0x43c1c000};
    for(unsigned age=0;age<17;++age)
        check(std::bit_cast<u32>(age?clock.advance():clock.radius(clock.value))==radii[age],
              "advance scale before multiplying by the original radius");
    for(const auto& bad:{staged+scaled,staged+sound,scaled_rules+sound+sound,
                         scaled_rules+sound+"impact-sound=ball|stage|audio/other.pcm\n",
                         scaled_rules+"impact-area-sound=ball|../bad.pcm\n",
                         scaled_rules+"impact-area-sound=nope|audio/area.pcm\n"})
        check(!borg_read_gameplay_profile(bad,&rejected,nullptr),"ambiguous, unshared or invalid child sound");
    const std::string art="impact-record-bank=visual/impact.hsd\n"
        "area-visual-key=ball|22|material-zero|0|0.01|0.01|0.01|1\n"
        "area-visual-key=ball|22|material-zero|16|1.25|1.25|1.25|1\n"
        "area-visual-key=ball|18|static|1|2|1|2|1\narea-visual-key=ball|18|static|10|2.5|1|2.5|0\n"
        "area-visual-key=ball|23|static|17|1.25|1.25|1.25|1\narea-visual-key=ball|23|static|47|1.5625|1.5625|1.5625|0\n";
    const auto visual=parse(staged+art);
    const std::string split_bank="area-visual-split-bank=visual/split.hsd\n";
    check(parse(staged+split_bank+art)->area_visual_split_bank=="visual/split.hsd","split area bank resolves before layers");
    for(const auto& bad:{staged+split_bank,staged+art+split_bank+split_bank,
                         staged+art+"area-visual-split-bank=../other.hsd\n",
                         staged+art+"area-visual-split-bank=visual/impact.hsd\n"})
        check(!borg_read_gameplay_profile(bad,&rejected,nullptr),"split archive requires a distinct local bank and area layers");
    const auto& area=*visual->projectiles[0].impact_area;
    const auto halfway=borg_area_visual_sample(area.layers[2],32);
    check(area.visual_ticks()==48&&area.layers.size()==3&&halfway&&halfway->alpha==.5f&&halfway->scale[1]==1.40625f&&
          !borg_area_visual_sample(area.layers[0],17)&&!borg_area_visual_sample(area.layers[1],0)&&
          !borg_area_visual_sample(area.layers[2],16)&&!borg_area_visual_sample(area.layers[2],48),
          "area visual layers use independent inclusive windows");
    for(const auto extra:{"22|material-zero|17|1|1|1|0","18|static|10|1|1|1|1","23|static|120|1|1|1|1",
                          "22|static|18|1|1|1|1","19|static|0|1|1|1|1","23|static|48|nan|1|1|1"})
        check(!borg_read_gameplay_profile(staged+art+"area-visual-key=ball|"+extra+"\n",&rejected,nullptr),
              "ambiguous, invalid and over-budget area effects refuse");
    check(!borg_read_gameplay_profile(staged+art.substr(art.find("area-visual-key=")),&rejected,nullptr),
          "area visual requires its archive");
    check(!parse(staged)->projectiles[0].impact_area->shared_shape&&
           parse(staged+std::string(shared))->projectiles[0].impact_area->shared_shape,
          "native shape occupancy is opt-in");
    check(!borg_read_gameplay_profile(staged+std::string(shared)+std::string(shared),&rejected,nullptr)&&
          !borg_read_gameplay_profile(staged+"impact-area-shapes=missing|shared\n",&rejected,nullptr)&&
          !borg_read_gameplay_profile(staged+"impact-area-shapes=ball|borrow-parent\n",&rejected,nullptr)&&
          !borg_read_gameplay_profile(std::string(player)+"impact-area-shapes=shot|shared\n",&rejected,nullptr),
          "pool opt-in clauses require exactly one previously declared impact area");
    {
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;wall.plane=150;
        config.impact_shape_slots=0;
        check(!world.start(config),"zero native impact shape capacity is invalid");
        config.impact_shape_slots=BattleMvpConfig::max_impact_shape_slots+1;
        check(!world.start(config),"oversized native impact shape capacity is invalid");
        config.impact_shape_slots=1;config.packages={parse(staged),idle};
        config.actor_radius=22;config.actor_height=120;
        config.spawn={BattlePoint{0,0},BattlePoint{0,206}};
        check(world.start(config,&wall),"legacy independent area starts with a one-slot shared policy");
        for(unsigned i=0;i<16;++i)
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,{BorgBattleInputs{u8(!i?BorgBattleInputs::b:0),0,0},{}}),
                  "independent area still updates under the new budget");
        check(world.hits()==1&&world.actors()[1].health==483,"existing unshared area ignores the new shape budget");
    }
    for(unsigned lane=0;lane<3;++lane)for(u8 slots:{1,2}){
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;wall.plane=150;
        config.actor_radius=22;config.actor_height=120;config.impact_shape_slots=slots;
        config.declared_actors=3;config.teams_declared=true;config.teams={0,1,0};
        config.packages={parse(profile(lane,slots==2)+std::string(shared)+art+sound),idle,probe};
        config.spawn={BattlePoint{0,0},BattlePoint{0,lane==1?135.f:206.f},BattlePoint{-300,0}};
        check(world.start(config,&wall),"shared impact shapes start");
        std::array<GamePadState,kBattleMvpMaxActors> pads{};
        std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{};
        u32 expected_impact=0;
        for(unsigned i=0;i<12&&!expected_impact;++i){
            inputs[0].pressed=!i?BorgBattleInputs::b:0;
            check(world.step_roster(pads,inputs,false,&wall),"locate the unopposed parent impact");
            if(has(world,BorgBattleEventKind::ImpactHazardRefused)||has(world,BorgBattleEventKind::ImpactHazardPlaced))
                expected_impact=world.tick();
        }
        check(world.impact_records()[0].ticks==(slots==2?48:0),"area effects require successful shape allocation");
        check(expected_impact&&world.start(config,&wall)&&!world.impact_records()[0].ticks,
              "restart clears cosmetic state before the timed probe");
        u32 impact_tick=0,area_id=0,parent_id=0,sounds=0;
        unsigned area_refusals=0,area_hits=0,direct_hits=0,probe_attempts=0,probe_refusals=0;
        for(unsigned i=0;i<24;++i){
            inputs[0].pressed=!i?BorgBattleInputs::b:0;
            const auto next=world.tick()+1;
            // Start the move one tick before its frame-one release.
            inputs[2].pressed=(next==expected_impact||next==expected_impact+9)?BorgBattleInputs::b:0;
            check(world.step_roster(pads,inputs,false,&wall),"shared attack shape visit");
            for(const auto& event:world.package_events()){
                if(event.actor==0){
                    if(event.kind==BorgBattleEventKind::Emitted)parent_id=event.object;
                    if(event.kind==BorgBattleEventKind::ImpactSound){
                        ++sounds;
                        check(area_id&&parent_id&&parent_id!=area_id&&event.object==area_id&&
                              event.source_object==parent_id&&event.tick==impact_tick,"bound child owns the area cue");
                    }
                    if(event.kind==BorgBattleEventKind::ImpactHazardRefused){impact_tick=event.tick;++area_refusals;}
                    if(event.kind==BorgBattleEventKind::ImpactHazardPlaced){impact_tick=event.tick;area_id=event.object;}
                    if(event.kind==BorgBattleEventKind::Hit){
                        if(event.object==area_id){
                            ++area_hits;
                            check(event.value==17&&event.tick>impact_tick,"successful shared area is still a distinct later hit");
                        }else{++direct_hits;check(event.value==12&&lane==0,"direct hit happens independently of area admission");}
                    }
                }else if(event.actor==2){
                    if(event.kind==BorgBattleEventKind::Emitted){
                        ++probe_attempts;
                        check(event.tick==impact_tick+(probe_attempts==1?1u:10u),"probe visits the intended recycling boundary");
                    }
                    if(event.kind==BorgBattleEventKind::ProjectileShapeRefused){
                        ++probe_refusals;
                        check(lane&&event.tick==impact_tick+1,"terrain keeps its slot through the next projectile pass");
                    }
                }
            }
        }
        check(sounds==unsigned(slots==2)&&impact_tick==expected_impact&&area_refusals==unsigned(slots==1)&&area_hits==unsigned(slots==2)&&direct_hits==unsigned(!lane)&&
              probe_attempts==2&&probe_refusals==unsigned(lane!=0)&&world.actors()[1].health==500-12*direct_hits-17*area_hits&&
              world.package_action(0).stocks[0].current==1&&!world.package_action(2).stocks[0].current,
              "same-pass area needs a spare, actor and terrain recycle separately, and refusal never refunds or retries");
    }
    {
        NativeBattleMvp world;BattleMvpConfig config;WallGround wall;wall.plane=150;
        config.impact_shape_slots=2;config.packages={parse(staged+std::string(shared)),idle};
        config.spawn={BattlePoint{0,0},BattlePoint{0,1100}};
        check(world.start(config,&wall),"shared area expiry fixture");
        unsigned areas=0;
        for(unsigned i=0;i<26;++i){
            const u8 pressed=(!i||i==12)?BorgBattleInputs::b:0;
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,{BorgBattleInputs{pressed,0,0},{}}),
                  "reuse shared slots after area expiry");
            areas+=has(world,BorgBattleEventKind::ImpactHazardPlaced);
            check(!has(world,BorgBattleEventKind::ImpactHazardRefused)&&
                  !has(world,BorgBattleEventKind::ProjectileShapeRefused),"expired carrier and area leave room for another pair");
        }
        check(areas==2&&world.shots_spawned()==2&&!world.hits()&&!world.package_action(0).stocks[0].current,
              "two-slot budget recycles both owners without a contact or stock return");
    }
}
}
int main(){
    step_dash();
    driven_chain();
    ground_walk();
    throw_cases();
    if(const auto* root=std::getenv("GF_WALK_ROSTER"))roster_walks(root);
    opening_pose();
    ground_pose_profile();
    {
        BattleMvpConfig drive;
        drive.packages={parse(std::string(player)+"ground-drive=9|12|30\n"
            "camera-follow=160|450|550|0.0199999996|0.0450000018|0.0199999996|0.0450000018\n"),parse(target)};
        NativeBattleMvp world;
        check(world.start(drive),"admit the walk and dash speed profile");
        std::array<GamePadState,2> pads{};
        pads[0].stick_y=-32;
        const auto speed=[&](f32 expected){return std::abs(world.actors()[0].movement_speed-expected)<.001f;};
        check(world.step(pads,false)&&speed(9)&&world.step(pads,false)&&speed(12),
              "ground walk applies the entry and sustained displacement");
        pads[0].l=true;
        check(world.step(pads,false)&&speed(30),"ground dash uses its own entry speed");
        pads[0].l=false;pads[0].b=true;
        check(world.step(pads,false)&&!world.actors()[0].grounded,"jump exits the ground drive");
        for(unsigned i=0;i<100;++i)check(world.step({},false),"advance the native landing");
        pads[0].b=false;
        check(world.actors()[0].grounded&&world.step(pads,false)&&speed(9),"walk after landing uses the entry speed again");
    }
    {
        const std::string base=std::string(player)+"ground-drive=9|12|30\n";
        const std::string timing="ground-dash-timing=forward|2|3|12,3,0\n";
        BattleMvpConfig config;
        config.packages={parse(base+timing),parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,1000}};
        const auto close=[](f32 actual,f32 expected){return std::abs(actual-expected)<.001f;};
        for(unsigned held:{1u,3u,8u}){
            NativeBattleMvp world;
            check(world.start(config),"admit the timed ground dash");
            const unsigned active=std::clamp(held+1,3u,5u);
            for(unsigned visit=0;visit<active+4;++visit){
                std::array<GamePadState,2> pads{};
                pads[0].l=visit<held;
                check(world.step(pads,false),"advance the timed ground dash");
                const auto& actor=world.actors()[0];
                if(visit<active){
                    check(actor.package_dash_frame==std::min(visit,2u)&&close(actor.movement_speed,30),
                          "dash advances to the cue, then holds that frame while driving");
                }else if(visit<active+3){
                    const std::array<f32,3> settle{12,3,0};
                    check(actor.package_dash_frame==visit-active+3&&close(actor.movement_speed,settle[visit-active]),
                          "dash settle publishes its frame and planar speed together");
                }else{
                    check(!actor.package_dash_frame&&!actor.dash_ticks&&close(actor.position[2],f32(active*30+15)),
                          "release and expiry return to idle after the full settle");
                }
            }
        }
        NativeBattleMvp blocked;
        config.spawn[1]={0,100};
        std::array<GamePadState,2> pads{};
        pads[0].l=true;
        check(blocked.start(config)&&blocked.step(pads,false)&&!blocked.actors()[0].package_dash_frame&&
              !blocked.actors()[0].dash_ticks&&blocked.actors()[0].position[2]<30,
              "solid body contact cancels the timed dash and later settle");
        BorgGameplayProfile invalid;
        check(!borg_read_gameplay_profile(base+timing+timing,&invalid,nullptr)&&
              !borg_read_gameplay_profile(base+"ground-dash-timing=left|2|3|12,3,0\n",&invalid,nullptr)&&
              !borg_read_gameplay_profile(base+"ground-dash-timing=forward|2|3|12,\n",&invalid,nullptr),
              "duplicate, unbound directional and incomplete dash timings refuse");
    }
    {
        const std::string base=std::string(player)+"air-jump-points=3\n";
        const std::string jump="ground-jump=26.1|11|0.100000001|1|5\n";
        BattleMvpConfig config;
        config.packages={parse(base+jump),parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{1000,1000}};
        const auto close=[](f32 actual,f32 expected){return std::abs(actual-expected)<.002f;};
        const std::array<std::pair<unsigned,f32>,7> heights{{
            {1,26.1f},{11,281.6f},{12,306.6f},{36,606.6f},{37,606.6f},{38,605.6f},{71,11.6f}
        }};
        for(bool steer:{false,true}){
            NativeBattleMvp world;
            check(world.start(config),"admit the ordinary ground jump");
            for(unsigned visit=1;visit<=73;++visit){
                std::array<GamePadState,2> pads{};
                pads[0].b=visit<=8;
                if(steer&&visit>=12)pads[0].stick_y=32;
                check(world.step(pads,false),"advance the ordinary ground jump");
                const auto& actor=world.actors()[0];
                check(actor.grounded==(visit==73)&&actor.package_ground_jump==(visit<73)&&
                      actor.package_landing_pending==(visit==72)&&
                      (visit!=72||(actor.position[1]==0&&actor.package_air_points_used==1)),
                      "flat contact selects landing; the following entry clears airborne state");
                check(close(actor.position[2],steer&&visit>=12?f32(std::min(visit,72u)-11)*5.f:0.f),
                      "fall steering uses five units per visit after the rise phase");
                for(const auto& [sample,expected]:heights)
                    if(visit==sample)check(close(actor.position[1],expected),"ground jump matches retained airborne heights");
            }
            check(world.actors()[0].position[1]==0,"native contact clamps the crossing to the floor");
        }
        NativeBattleMvp relaunch;
        std::array<GamePadState,2> pads{};
        pads[0].b=true;
        check(relaunch.start(config)&&relaunch.step(pads,false)&&relaunch.step({},false)&&relaunch.step(pads,false)&&
              !relaunch.actors()[0].package_ground_jump&&relaunch.actors()[0].package_air_points_used==2&&
              close(relaunch.actors()[0].vertical_speed,config.packages[0]->jump-config.gravity),
              "air relaunch returns to native jump parameters");
        BorgGameplayProfile invalid_jump;
        std::string error;
        check(!borg_read_gameplay_profile(base+jump+jump,&invalid_jump,&error)&&
              !borg_read_gameplay_profile(base+"ground-jump=2|60|1|1|5\n",&invalid_jump,&error),
              "duplicate jump programs and an exhausted rise are refused");
    }
    const std::string scoped=std::string(player)+"body-record=0\n";
    check(!parse(player)->record_zero_body&&parse(scoped)->record_zero_body,"record-zero is a declared authored body scope");
    BorgGameplayProfile invalid_scope;
    std::string scope_error;
    check(!borg_read_gameplay_profile(std::string(player)+"body-record=1\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(scoped+"body-record=0\n",&invalid_scope,&scope_error),
          "unsupported and duplicate body scopes refuse");
    auto mixed_scope=*parse(scoped);mixed_scope.movement=BorgBattleMovement::NormalGRed;
    check(!borg_gameplay_profile_valid(mixed_scope),"record-zero scope cannot override the exact source body binder");
    const std::string highlight=scoped+"body-material=immutable-highlight\n";
    check(!parse(scoped)->body_immutable_highlight&&parse(highlight)->body_immutable_highlight&&
          !borg_read_gameplay_profile(highlight+"body-material=immutable-highlight\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(scoped+"body-material=guess\n",&invalid_scope,&scope_error),
          "immutable highlight is an explicit, singular body material policy");
    auto mixed_highlight=*parse(std::string(player)+"body-material=immutable-highlight\n");
    mixed_highlight.movement=BorgBattleMovement::NormalGRed;
    check(!borg_gameplay_profile_valid(mixed_highlight),"immutable highlight cannot override the exact source body binder");
    const std::string loop=std::string(player)+"idle-loop=authored-bit\n";
    check(!parse(player)->idle_authored_loop&&parse(loop)->idle_authored_loop&&
          !borg_read_gameplay_profile(loop+"idle-loop=authored-bit\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(std::string(player)+"idle-loop=guess\n",&invalid_scope,&scope_error),
           "idle loop is an explicit, singular package policy");
    const std::string walk_loop=std::string(player)+"walk-loop=authored-bit\n";
    check(!parse(player)->walk_authored_loop&&parse(walk_loop)->walk_authored_loop&&
          !parse(walk_loop)->idle_authored_loop&&
          !borg_read_gameplay_profile(walk_loop+"walk-loop=authored-bit\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(std::string(player)+"walk-loop=guess\n",&invalid_scope,&scope_error),
          "walk loop is a separate explicit role");
    const std::string static_cruise=
        "GFBORG-GAMEPLAY 1\nvariant=normal\nhealth=250\nmovement=grounded-v1|6|13|12\n"
        "rig-prefix=visual/prefix\npose-profile=visual/pose\nbody-record=0\nbody-motion=static-cruise\n"
        "cruise-boost=240|240|12|12|8|4\nstock=main|5|180\n"
        "projectile=shot|bullet|1|32|0|0|0|12|70|8|ignore-floor\n"
        "move=b-shot|b|10|airborne|28|none\nrelease=b-shot|12|main|1|shot\n";
    const auto static_profile=parse(static_cruise);
    check(static_profile->static_cruise_body&&static_profile->moves[0].static_pose&&
          !borg_read_gameplay_profile(static_cruise+"idle=0:0\n",&invalid_scope,&scope_error),
          "static flight has an explicit body and pose policy, never an implicit clip");
    auto invalid_static=*static_profile;
    invalid_static.cruise.reset();
    check(!borg_gameplay_profile_valid(invalid_static),"static body cannot use unrelated movement");
    invalid_static=*static_profile;
    invalid_static.moves[0].pose_start=1;
    check(!borg_gameplay_profile_valid(invalid_static),"static body has no action frame to seek");
    auto animated_cruise=static_cruise;
    constexpr std::string_view static_policy="body-motion=static-cruise";
    animated_cruise.replace(animated_cruise.find(static_policy),static_policy.size(),"cruise-entry=4:6");
    const auto animated_profile=parse(animated_cruise);
    check(animated_profile->cruise_entry&&animated_profile->cruise_entry->group==4&&animated_profile->cruise_entry->choice==6&&
          !animated_profile->static_cruise_body,"animated flight uses one exact explicit entry");
     for(auto row:{"idle=0:0\n","cruise-entry=2:0\n","body-motion=static-cruise\n","idle-loop=authored-bit\n","walk-loop=authored-bit\n"})
        check(!borg_read_gameplay_profile(animated_cruise+row,&invalid_scope,&scope_error),
              "cruise entry conflicts with alternate pose sources");
    auto invalid_jet=*animated_profile;
    invalid_jet.cruise.reset();
    check(!borg_gameplay_profile_valid(invalid_jet),"cruise entry cannot masquerade as ground movement");
    invalid_jet=*animated_profile;invalid_jet.moves[0].context=BorgBattleContext::Any;
    check(!borg_gameplay_profile_valid(invalid_jet),"cruise entry shot is scoped to airborne release");
    invalid_jet=*animated_profile;invalid_jet.moves[0].static_pose=false;
    check(!borg_gameplay_profile_valid(invalid_jet),"cruise entry shot does not replace the entry pose");
    auto static_ground=static_cruise;
    static_ground.replace(static_ground.find(static_policy),static_policy.size(),"body-motion=static-grounded");
    const auto boost=static_ground.find("cruise-boost=");
    static_ground.erase(boost,static_ground.find('\n',boost)-boost+1);
    static_ground.replace(static_ground.find("|airborne|"),10,"|grounded|");
    const auto ground_body=parse(static_ground);
    check(ground_body->static_body()&&ground_body->static_grounded_body&&!ground_body->cruise,
          "static grounded body uses no clips or cruise rules");
    std::string free_ground=static_ground;
    const std::string paid="release=b-shot|12|main|1|shot";
    free_ground.replace(free_ground.find(paid),paid.size(),
                        "free-release=b-shot\nrelease=b-shot|12|none|0|shot");
    const auto free_profile=parse(free_ground);
    check(free_profile->moves[0].free_release&&free_profile->moves[0].static_pose,
          "free static release is an explicit no-stock projectile");
    check(!borg_read_gameplay_profile(free_ground+"release=b-shot|13|main|1|shot\n",&invalid_scope,&scope_error),
          "free release cannot mix a paid shot");
    for(auto row:{"idle=0:0\n","cruise-boost=240|240|12|12|8|4\n","body-motion=static-cruise\n"})
        check(!borg_read_gameplay_profile(static_ground+row,&invalid_scope,&scope_error),
              "static ground policy rejects animation and cruise substitutes");
    auto wrong_ground=*ground_body;
    wrong_ground.moves[0].context=BorgBattleContext::Airborne;
    check(!borg_gameplay_profile_valid(wrong_ground),"static ground policy limits releases to ground");
    auto record_orb=static_ground;
    record_orb.replace(record_orb.find("|bullet|"),8,"|orb|");
    const auto record_profile=parse(record_orb+"projectile-record=shot|8|25\n");
    check(record_profile->projectiles[0].record_look&&record_profile->projectiles[0].record_look->record==8,
          "projectile record is an explicit visual binding");
    const auto trail_text=record_orb+"projectile-record=shot|8|25\nprojectile-record-trail=shot|9|5|1|15\n";
    const auto trail=parse(trail_text);
    check(trail->projectiles[0].record_trail&&trail->projectiles[0].record_trail->count==5,
          "projectile record trail is bounded independently");
    check(!borg_read_gameplay_profile(record_orb+"projectile-record-trail=shot|9|5|1|15\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(trail_text+"projectile-record-trail=shot|9|5|1|15\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(record_orb+"projectile-record=shot|8|25\nprojectile-record-trail=shot|9|6|0|15\n",
                                      &invalid_scope,&scope_error),"record trail rejects unbound, duplicate or unbounded declarations");
    for(const auto* row:{"projectile-record=shot|0|100\n","projectile-record=shot|32|100\n",
                         "projectile-record=shot|8|0\n","projectile-record=unknown|8|25\n",
                         "projectile-record=shot|8|25\nprojectile-record=shot|9|25\n",
                         "projectile-record=shot|8|25\nlook=shot|12|255|255|255\n"})
        check(!borg_read_gameplay_profile(record_orb+row,&invalid_scope,&scope_error),
              "invalid or conflicting record appearance refuses");
    std::string no_dash(player);
    const auto dash_line=no_dash.find("\ndash=");
    check(dash_line!=std::string::npos,"fixture has a dash binding");
    no_dash.erase(dash_line+1,no_dash.find('\n',dash_line+1)-dash_line);
    check(parse(no_dash+"dash-policy=disabled\n")->dash_disabled&&
          !borg_read_gameplay_profile(no_dash,&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(std::string(player)+"dash-policy=disabled\n",&invalid_scope,&scope_error),
              "an absent dash clip is valid only with the explicit disabled policy");
    const auto on_contact=std::string(player)+"impact-record-bank=visual/effects.hsd\nimpact-record=shot|actor|22|10|18\n";
    check(parse(on_contact)->projectiles[0].impact_record->ticks==18&&
          !borg_read_gameplay_profile(std::string(player)+"impact-record=shot|actor|22|10|18\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(on_contact+"impact-record=shot|actor|22|10|18\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(std::string(player)+"impact-record-bank=visual/effects.hsd\nimpact-record=shot|stage|22|10|18\n",
                                      &invalid_scope,&scope_error),"impact record requires exact bank, accepted lane and bounded unique row");
    const std::string growth="impact-record-growth=shot|25\n";
    check(parse(std::string(player)+growth+on_contact.substr(std::string_view(player).size()))->projectiles[0].impact_record->end_scale==25&&
          !borg_read_gameplay_profile(std::string(player)+growth,&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(on_contact+growth+growth,&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(on_contact+"impact-record-growth=shot|401\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(std::string(player)+"impact-record-bank=visual/effects.hsd\nimpact-record=shot|actor|22|10|1\n"+growth,
                                      &invalid_scope,&scope_error),"growth requires a unique bound visual with bounded scale and duration");
    const auto first=borg_impact_record_appearance(10,25,18,18),middle=borg_impact_record_appearance(10,25,18,9),
               last=borg_impact_record_appearance(10,25,18,1),fixed=borg_impact_record_appearance(10,0,18,1);
    check(std::abs(first.scale-.1f)<1e-6f&&first.alpha==1&&middle.scale>first.scale&&middle.scale<last.scale&&
          middle.alpha==.5f&&std::abs(last.scale-.25f)<1e-6f&&last.alpha==1.f/18&&
          fixed.scale==first.scale&&fixed.alpha==1,"visual samples expand and fade by remaining ticks; legacy appearance stays fixed");
    const auto hit_cue=std::string(player)+"impact-sound=shot|actor|audio/hit.pcm\n";
    check(parse(hit_cue)->projectiles[0].impact_sound->path=="audio/hit.pcm"&&
          !borg_read_gameplay_profile(hit_cue+"impact-sound=shot|actor|audio/hit.pcm\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(std::string(player)+"impact-sound=shot|stage|audio/hit.pcm\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(std::string(player)+"impact-sound=shot|actor|../hit.pcm\n",&invalid_scope,&scope_error),
          "impact cue is lane-qualified and package-local independent of visual declarations");
    {
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={parse(no_dash+"dash-policy=disabled\n"),parse(target)};
        check(world.start(config),"disabled dash fixture");
        GamePadState pad;pad.dpad_right=true;pad.l=true;
        check(world.step({pad,{}},false)&&world.actors()[0].grounded&&!world.actors()[0].dash_ticks,
              "ground dash refuses without suppressing the movement controller");
        pad.l=false;pad.b=true;
        for(unsigned i=0;i<18&&world.actors()[0].grounded;++i)check(world.step({pad,{}},false),"jump with dash disabled");
        check(!world.actors()[0].grounded,"jump is still enabled");
        pad.l=true;pad.b=false;
        check(world.step({pad,{}},false)&&!world.actors()[0].dash_ticks&&!world.actors()[0].air_dashes_used,
              "air dash refuses without spending a charge");
    }
    const auto pose_free=parse(std::string(player)+"move=keep-motion|b|30|any|6|none\n"
                                    "release=keep-motion|2|primary|1|shot\n");
    check(pose_free->moves.back().static_pose&&!pose_free->static_cruise_body,
          "a paid projectile move can keep ordinary locomotion");
    // A field is a visible executable marker, so a pose-free ground move may be
    // field-only; the same move may not also carry a release.
    const auto field_only=parse(std::string(player)+"move=breath|b|30|grounded|48|none\n"
                                       "field=breath|12|sphere|600|600|600|30|500|70|255|150|60|170\n"
                                       "field-follow=breath|source\n"
                                       "field-core-damage=breath|enemies|600|6|8\n");
    check(field_only->moves.back().static_pose&&field_only->moves.back().field.has_value(),
          "a pose-free field attack keeps ordinary locomotion");
    check(!borg_read_gameplay_profile(std::string(player)+"move=breath|b|30|grounded|48|none\n"
                                      "field=breath|12|sphere|600|600|600|30|500|70|255|150|60|170\n"
                                      "field-core-damage=breath|enemies|600|6|8\n"
                                      "release=breath|2|primary|1|shot\n",&invalid_scope,&scope_error),
          "a pose-free field move cannot also release a projectile");
    for(auto text:{"move=keep-motion|b|30|any|6|none\nrelease=keep-motion|2|none|0|shot\n",
                   "move=keep-motion|b|30|any|6|none\nmelee=keep-motion|1|2|4|50|15|0|10\n",
                   "move=keep-motion|b|30|any|6|none\nrelease=keep-motion|2|primary|1|shot\npose-start=keep-motion|1\n"})
        check(!borg_read_gameplay_profile(std::string(player)+text,&invalid_scope,&scope_error),
              "pose-free ground move cannot fake an animation or an unpaid/nonprojectile move");
    pose_followup_api_cases();
    damage_role_cases();
    contact_power_cases();
    damage_receiver_ladder_cases();
    damage_attacker_ladder_cases();
    damage_index_cases();
    damage_bank_cases();
    damage_floor_cases();
    contact_tier_cases();
    contact_sound_cases();
    roster_audio_cases();
    contact_impact_cases();
    contact_pose_hold_cases();
    roster_direct_contact_cases();
    projectile_contact_continuation_cases();
    projectile_speed_ramp_cases();
    roster_body_motion_cases();
    roster_body_sweep_cases();
    roster_hit_history_cases();
    aim_commit_cases();
    body_heading_release_cases();
    sustained_beam_cases();
    bomb_proximity_cases();
    smoke_cases();
    blast_accuracy_cases();
    flight_children_cases();
    impact_children_cases();
    impact_area_cases();
    shared_impact_shape_cases();
    power_field_cases();
    slow_field_cases();
    resident_beam_field_cases();
    overlapping_field_cases();
    movement_and_attraction_cases();
    drifting_field_cases();
    fence_cases();
    roster_fence_cases();
    full_roster_fence_capacity();
    anchor_return_cases();
    add_debit_stock_cases();
    entry_stock_cases();
    aim_gated_release_cases();
    turning_volley_cases();
    cruise_boost_cases();
    air_action_budget_cases();
    pose_ground_offset_cases();
    action_sound_cases();
    grouped_stock_return_cases();
    ordered_followup_cases();
    {
        const auto text=std::string(player)+"release-extra=b-shot|2|twin\n";
        const auto paired=parse(text);
        BorgGameplayProfile invalid;
        for(const auto& bad:{text+"release-extra=b-shot|2|twin\n",std::string(player)+"release-extra=x-volley|4|twin\n",
                             std::string(player)+"release-extra=b-shot|3|twin\n",std::string(player)+"release-extra=b-shot|2|unknown\n"})
            check(!borg_read_gameplay_profile(bad,&invalid,nullptr),"refuse ambiguous or unpaid extra releases");
        for(unsigned mask=0;mask<8;++mask){
            using Event=BorgBattleEventKind;
            BorgBattleActionState state;state.reset(*paired);
            const bool paid=mask<4;
            if(!paid)state.stocks[0].current=0;
            std::vector<Event> trace;std::vector<std::string> attempted;
            auto step=[&](u8 press){
                state.visit(*paired,{press,0,0},true,false,
                    [&](const auto& def,u8,u8 channel)->u32{
                        check(channel==255,"extra release has no inherited stock token");
                        attempted.push_back(def.id);
                        return def.id=="shot"?(mask&1?1:0):(mask&2?2:0);
                    },
                    [&](Event event,u8,u16,u32,u16){trace.push_back(event);});
            };
            step(BorgBattleInputs::b);step(0);trace.clear();step(0);
            if(paid)check(attempted==std::vector<std::string>{"shot","twin"}&&state.stocks[0].current==1&&
                trace==std::vector<Event>{Event::Marker,Event::StockSpent,mask&1?Event::Emitted:Event::EmitRefused,
                                          mask&2?Event::ExtraEmitted:Event::ExtraEmitRefused},
                "paid cue attempts both releases in order regardless of earlier outcome");
            else check(attempted.empty()&&!state.stocks[0].current&&trace==std::vector<Event>{Event::Marker,Event::StockRefused},
                "stock refusal does not visit either release");
        }
    }
    const auto p=parse(player),t=parse(target);
    check(p->moves[1].releases[0].projectile==1&&p->moves[1].releases[1].stock==255&&p->projectiles[1].walk_ticks==3,
        "typed move, volley, stock and hit bindings");
    BorgGameplayProfile unchanged=*p;std::string error;
    for(auto bad:{"release=b-shot|3|ghost|1|shot","release=x-volley|3|none|0|shot",
                  "on-hit=twin|walk-speed|50|3","playable=yes","projectile=bad|bullet|2|NaN|2|1|0|5|20|5|ignore-floor"}){
        check(!borg_read_gameplay_profile(std::string(player)+bad,&unchanged,&error)&&!error.empty()&&unchanged.moves.size()==2,
              "broken definitions refuse atomically");
    }
    BorgBattleActionState action;action.reset(*p);
    std::vector<BorgBattleEventKind> trace;
    unsigned attempts=0;
    auto step=[&](bool b,bool x,bool ground,bool interrupted){
        trace.clear();
        action.visit(*p,{u8((b?1:0)|(x?2:0)),0,0},ground,interrupted,[&](const auto&,u8,u8){++attempts;return u32(0);},
            [&](auto kind,u8,u16,u32,u16){trace.push_back(kind);});
    };
    step(true,true,false,false);check(action.move==0&&!attempts&&action.stocks[0].current==2,"airborne X declines; no debit on press");
    step(false,false,false,false);step(false,false,false,true);
    check(action.move==255&&!attempts&&trace==std::vector{BorgBattleEventKind::Interrupted},"interruption before marker leaves stock intact");
    step(true,true,true,false);check(action.move==1,"explicit priority wins simultaneous press");
    step(false,false,true,false);step(false,false,true,false);
    check(attempts==1&&action.stocks[0].current==1&&!action.stocks[0].refill_clock&&
          trace==std::vector{BorgBattleEventKind::Marker,BorgBattleEventKind::StockSpent,BorgBattleEventKind::EmitRefused},
          "paid release before allocation; no refund or early refill");
    step(false,false,true,false);step(false,false,true,false);
    check(attempts==2&&action.stocks[0].current==1,"explicit second marker and stockless release");
    step(false,false,true,false);step(false,false,true,false);
    step(true,false,true,false);step(false,false,true,false);step(false,false,true,false);
    check(action.stocks[0].current==0&&action.stocks[0].refill_clock==12,"last debit starts its own clock");
    for(int i=0;i<11;++i)step(false,false,true,false);
    check(action.stocks[0].current==0,"clock does not refill early");
    step(false,false,true,false);check(action.stocks[0].current==2&&trace==std::vector{BorgBattleEventKind::StockRefilled},"eligible refill");

    NativeBattleMvp world;BattleMvpConfig config;config.packages={p,t};config.spawn={BattlePoint{0,0},BattlePoint{0,220}};
    check(world.start(config)&&world.actor_count()==2&&world.maximum_health(1)==500,"admit exact definitions as live actors");
    const auto old=world.presentation_scope();
    const auto tick=[&](bool b=false,bool x=false){
        std::array<BorgBattleInputs,2> press{};press[0].pressed=u8((b?1:0)|(x?2:0));
        check(world.step({},false,nullptr,nullptr,nullptr,nullptr,press),"live API step");
    };
    tick(false,true);tick();tick();
    check(world.shots_spawned()==2&&has(world,BorgBattleEventKind::Emitted)&&world.package_action(0).stocks[0].current==1,
          "two allocated projectiles from one live paid marker");
    const auto& a=world.projectiles()[0];const auto& b=world.projectiles()[1];
    check(a.id!=b.id&&a.velocity[0]!=b.velocity[0]&&a.position[1]==65.f&&a.velocity[1]==4.f,"first ballistic tick and symmetric spread");
    tick();check(a.position[1]==69.f&&a.velocity[1]==3.f,"authored gravity affects vertical trajectory only");
    bool saw_hit=false,refusal=false;
    for(unsigned i=0;i<15;++i){
        tick();saw_hit|=has(world,BorgBattleEventKind::Hit);refusal|=has(world,BorgBattleEventKind::ModifierRefused);
    }
    check(saw_hit&&refusal&&world.hits()==3&&world.actors()[1].health==461,"resolved hits, damage and stationary modifier refusal");
    tick(true);tick();
    check(world.start(config)&&!world.owns_motion_scope(old)&&!world.shots_spawned()&&world.package_events().empty()&&
        world.package_action(0).stocks[0].current==2,"restart retires old requests, stock, effects and world identity");
    tick();tick();tick();check(!world.shots_spawned(),"old release cannot fire in new session");

    config.packages={p,p};check(world.start(config),"two independent authored actors");
    tick(false,true);bool applied=false,expired=false;
    unsigned applied_at=0;
    for(unsigned i=0;i<16;++i){
        GamePadState away;if(applied)away.dpad_up=true;
        check(world.step({GamePadState{},away},false),"live modifier updates");
        if(has(world,BorgBattleEventKind::ModifierApplied)){applied=true;applied_at=world.tick();}
        if(has(world,BorgBattleEventKind::ModifierExpired)){
            expired=true;
            check(world.tick()==applied_at+3&&std::abs(world.actors()[1].movement_speed-2.f)<.001f,
                "modifier scales real motion through the last recipient update");
        }
    }
    check(applied&&expired&&world.actors()[1].movement_speed>2.f,"expiry restores unmodified movement");

    auto pool=*p;
    pool.projectiles[0].count=8;pool.projectiles[0].speed=1;pool.projectiles[0].lifetime=600;
    pool.stocks[0].capacity=20;
    config.packages={std::make_shared<const BorgGameplayProfile>(pool),t};
    config.spawn[1]={0,1200};
    check(world.start(config),"pool saturation test world");
    for(unsigned i=0;i<16;++i){tick(true);tick();tick();tick();tick();}
    check(world.shots_spawned()==128&&world.package_action(0).stocks[0].current==4&&!world.hits(),"all slots remain occupied");
    tick(true);tick();tick();
    check(has(world,BorgBattleEventKind::EmitRefused)&&world.shots_spawned()==128&&world.package_action(0).stocks[0].current==3,
        "live full pool refuses the entire paid volley without refund or overwrite");

    const auto grappler=parse(std::string(player)+"on-hit=shot|pull-self|36\non-hit=twin|pull-self|24\n");
    check(grappler->projectiles[0].pull_units==36&&grappler->projectiles[1].pull_units==24&&grappler->projectiles[1].walk_ticks==3,
        "independent hit effects compose");
    for(auto bad:{"on-hit=shot|pull-self|0","on-hit=shot|pull-self|41","on-hit=missing|pull-self|8"})
        check(!borg_read_gameplay_profile(std::string(player)+bad,&unchanged,&error),"out-of-range or unresolved pull refusal");
    check(!borg_read_gameplay_profile(std::string(player)+"on-hit=shot|pull-self|4\non-hit=shot|pull-self|7",&unchanged,&error),
        "a second pull declaration cannot replace the first");
    auto unsupported=*grappler;unsupported.movement=BorgBattleMovement::NormalGRed;
    check(!borg_gameplay_profile_valid(unsupported),"source-owned movement cannot be displaced by authored effects");

    PullGround terrain;
    config.packages={grappler,t};config.spawn[1]={0,220};
    auto pull_step=[&](bool b=false,bool x=false,bool jump=false){
        std::array<BorgBattleInputs,2> press{};press[0].pressed=u8((b?1:0)|(x?2:0));
        GamePadState pad;pad.b=jump;
        check(world.step({pad,{}},false,&terrain,nullptr,nullptr,nullptr,press),"pull battle step");
    };
    auto reach_pull=[&](bool x=false){
        pull_step(!x,x);
        for(unsigned i=0;i<20;++i){
            pull_step();
            const auto events=world.package_events();
            const auto queued=std::find_if(events.begin(),events.end(),[](auto e){return e.kind==BorgBattleEventKind::PullQueued;});
            if(queued==events.end())continue;
            const auto hit=std::find_if(events.begin(),queued,[&](auto e){
                return e.kind==BorgBattleEventKind::Hit&&e.object==queued->object&&e.recipient==queued->recipient;
            });
            check(queued->recipient==1&&hit!=queued&&world.actors()[0].position==BattleMvpVec{}&&!has(world,BorgBattleEventKind::PullApplied),
                "accepted hit stages its actual recipient; root unchanged on contact tick");
            return queued->object;
        }
        check(false,"hit did not queue pull");return u32(0);
    };
    check(world.start(config,&terrain),"flat grapple fixtures");
    const auto object=reach_pull();const auto queued_tick=world.tick();
    const auto facing=world.actors()[0].facing;
    check(world.set_paused(true),"pause with pull pending");pull_step();
    check(world.tick()==queued_tick&&world.actors()[0].position==BattleMvpVec{},"pause does not consume a pull");
    check(world.set_paused(false),"resume pending pull");pull_step();
    const auto receipt=world.package_events().front();
    check(receipt.kind==BorgBattleEventKind::PullApplied&&receipt.object==object&&receipt.tick==queued_tick+1&&receipt.value==36&&
        world.actors()[0].position==BattleMvpVec{0,0,36}&&world.actors()[0].facing==facing&&world.actors()[0].velocity==BattlePoint{},
        "matching deferred result, actual root and preserved body heading, no residual velocity");
    pull_step();check(!has(world,BorgBattleEventKind::PullApplied)&&world.actors()[0].position[2]==36,"request is single use");
    for(auto [kind,reason]:{std::pair{PullGround::Step,BorgBattlePullRefusal::TerrainOrBody},
                            std::pair{PullGround::Unknown,BorgBattlePullRefusal::SupportUnavailable},
                            std::pair{PullGround::Flat,BorgBattlePullRefusal::OwnerBusy}}){
        terrain.kind=kind;
        check(world.start(config,&terrain),"refusal fixture");
        const auto source=reach_pull();
        pull_step(false,false,reason==BorgBattlePullRefusal::OwnerBusy);
        const auto event=world.package_events().front();
        check(event.kind==BorgBattleEventKind::PullRefused&&event.object==source&&event.value==u16(reason)&&
              world.actors()[0].position[2]==0,"failed request leaves the planar root unchanged");
    }
    terrain.kind=PullGround::Flat;
    config.spawn[1]={0,90};
    check(world.start(config,&terrain),"body obstruction fixture");
    reach_pull();pull_step();
    check(has(world,BorgBattleEventKind::PullRefused)&&world.actors()[0].position[2]==0,"body blocking refuses rather than partially commits");
    config.spawn[1]={0,220};
    check(world.start(config,&terrain),"volley ownership");
    reach_pull(true);
    check(has(world,BorgBattleEventKind::PullRefused),"two same-tick hits cannot queue two owner pulls");
    pull_step();check(world.actors()[0].position[2]==24,"first queued volley pull wins");
    auto fragile=*t;fragile.health=1;config.packages[1]=std::make_shared<const BorgGameplayProfile>(fragile);
    check(world.start(config,&terrain),"lethal contact fixture");
    reach_pull();
    check(has(world,BorgBattleEventKind::PullCancelled)&&world.result()==BattleMvpResult::GRedWins,"a round-ending hit cancels the pending pull");
    config.packages[1]=t;
    check(world.start(config,&terrain),"restart fixture");
    reach_pull();
    check(world.start(config,&terrain),"restart while a request is pending");
    pull_step();check(world.actors()[0].position==BattleMvpVec{}&&world.package_events().empty(),"new round cannot consume old pull");
    terrain.kind=PullGround::HighTarget;
    check(world.start(config,&terrain),"miss fixture with target on a different layer");
    pull_step(true);
    for(unsigned i=0;i<34;++i){pull_step();check(!has(world,BorgBattleEventKind::PullQueued),"a miss supplies no contact destination");}
    check(!world.hits()&&world.actors()[0].position==BattleMvpVec{},"no movement or hit from a miss");

    const auto activation_text=std::string(player)+
        "activation=x-volley|release-window|1|3\n"
        "move=charged|x|30|any|6|0:5\nactivation=charged|release-window|4|600\n"
        "release=charged|2|primary|2|shot\nrepeat=b-shot|3\n";
    const auto charged=parse(activation_text);
    for(auto bad:{"repeat=charged|3","activation=b-shot|release-window|0|2","activation=unknown|release-window|1|3"})
        check(!borg_read_gameplay_profile(activation_text+bad,&unchanged,&error)&&!error.empty(),
            "duplicate and incompatible input policies refuse");
    check(!borg_read_gameplay_profile(std::string(player)+"repeat=x-volley|3",&unchanged,&error),"repeat cannot span multiple markers");
    constexpr auto b_bit=BorgBattleInputs::b,x_bit=BorgBattleInputs::x;
    action.reset(*charged);attempts=0;
    u16 charge_ticks=0;
    const auto gesture=[&](BorgBattleInputs in,bool interrupted=false,bool ground=true){
        trace.clear();
        action.visit(*charged,in,ground,interrupted,[&](const auto&,u8,u8){return ++attempts;},
            [&](auto kind,u8,u16,u32,u16 value){trace.push_back(kind);if(kind==BorgBattleEventKind::ButtonRelease)charge_ticks=value;});
    };
    gesture({x_bit,x_bit,0});gesture({0,x_bit,0});gesture({0,x_bit,0});
    check(action.move==255&&attempts==0&&action.stocks[0].current==2,"holding release-only button neither starts nor pays");
    gesture({0,0,x_bit});
    check(action.move==1&&charge_ticks==3&&trace==std::vector{BorgBattleEventKind::ButtonRelease,BorgBattleEventKind::Started}&&
        action.stocks[0].current==2,"inclusive tap ceiling selects move; button release is not the animation marker");
    gesture({});gesture({});
    check(attempts==1&&trace==std::vector{BorgBattleEventKind::Marker,BorgBattleEventKind::StockSpent,BorgBattleEventKind::Emitted},
        "only animation marker pays and emits tap");
    action.reset(*charged);
    gesture({x_bit,x_bit,0});for(unsigned i=0;i<3;++i)gesture({0,x_bit,0});
    gesture({0,0,x_bit});
    check(action.move==2&&charge_ticks==4&&action.stocks[0].current==2,"lower charge threshold");
    gesture({});gesture({},true);
    check(attempts==1&&action.stocks[0].current==2&&trace==std::vector{BorgBattleEventKind::Interrupted},
        "hit before charged marker consumes nothing");
    gesture({x_bit,x_bit,0});gesture({0,x_bit,0},true);gesture({0,x_bit,0});gesture({0,0,x_bit});
    check(action.move==255&&trace.empty(),"interrupt clears hold; still-held button does not rearm it");
    gesture({x_bit,x_bit,0});for(unsigned i=0;i<600;++i)gesture({0,x_bit,0});
    gesture({0,0,x_bit});
    check(action.move==255&&trace.empty(),"overlong hold is not truncated into a valid release window");
    action.reset(*charged);
    gesture({b_bit,b_bit,0});gesture({0,b_bit,0});gesture({0,b_bit,0});gesture({0,b_bit,0});gesture({0,b_bit,0});
    check(action.move==0&&action.cycle==2&&action.frame==0&&action.stocks[0].current==1&&attempts==2&&
        trace==std::vector{BorgBattleEventKind::Repeated},"held repeat checks availability without paying or emitting");
    for(unsigned i=0;i<4;++i)gesture({0,b_bit,0});
    check(action.move==255&&action.stocks[0].current==0&&attempts==3&&
        trace==std::vector{BorgBattleEventKind::RepeatStockRefused,BorgBattleEventKind::Completed},"eligible repeat pays on its own marker then stops at empty stock");
    action.reset(*charged);action.stocks[0].current=4;
    gesture({b_bit,b_bit,0});
    for(unsigned i=0;i<12;++i)gesture({0,b_bit,0});
    check(action.move==255&&action.stocks[0].current==1&&attempts==6&&
        trace==std::vector{BorgBattleEventKind::Completed},"maximum counts initial and repeat cycles");

    terrain.kind=PullGround::Flat;
    config.packages={charged,t};check(world.start(config,&terrain),"live charge fixture");
    const auto world_gesture=[&](BorgBattleInputs input){
        check(world.step({},false,&terrain,nullptr,nullptr,nullptr,{input,{}}),"live timed gesture");
    };
    world_gesture({x_bit,x_bit,0});world_gesture({0,x_bit,0});
    check(world.set_paused(true)&&world.set_paused(false),"world pause boundary");
    world_gesture({0,0,x_bit});check(!has(world,BorgBattleEventKind::Started),"pause discards pending charge");
    world_gesture({x_bit,x_bit,0});world_gesture({0,x_bit,0});
    check(world.start(config,&terrain),"restart during charge");
    world_gesture({0,0,x_bit});check(!has(world,BorgBattleEventKind::Started),"restart cannot inherit held charge");
    const auto blade_text=std::string(player)+
        "move=cut|b|30|grounded|10|0:1\nrange=cut|170\nmelee=cut|4|7|90|12|60|22|18\n";
    const auto blade=parse(blade_text);
    for(auto bad:{"range=cut|175","melee=cut|3|6|95|12|60|22|15","melee=missing|3|6|60|12|60|22|15","repeat=cut|3"})
        check(!borg_read_gameplay_profile(blade_text+bad,&unchanged,&error),"duplicate, missing or incompatible melee binding refuses");
    auto outside=blade_text;outside.replace(outside.find("cut|4|7"),7,"cut|4|10");
    check(!borg_read_gameplay_profile(outside,&unchanged,&error),"melee end must fit move");

    config.packages={p,t};config.spawn[1]={0,120};
    check(world.start(config,&terrain)&&!world.primary_melee(0,1),"shot-only B never indicates melee");
    auto low_priority=blade_text;low_priority.replace(low_priority.find("cut|b|30"),8,"cut|b|5");
    config.packages={parse(low_priority),t};
    check(world.start(config,&terrain)&&!world.primary_melee(0,1),"eligible lower-priority slash loses to ranged B");
    tick(true);
    check(world.package_action(0).move==0&&!world.primary_melee(0,1),"active shot keeps the ranged indication");
    config.packages={parse(low_priority+"entry-stock=b-shot|primary|2\n"),t};
    check(world.start(config,&terrain)&&!world.primary_melee(0,1),"stock admits the higher-priority shot");
    tick(true);
    for(unsigned i=0;i<4;++i)tick();
    check(world.package_action(0).move==BorgBattleActionState::none&&world.package_action(0).stocks[0].current==1&&
          world.primary_melee(0,1),"stock gate makes the lower-priority slash available");
    tick(true);
    check(world.package_action(0).move==2,"stock-gated preview matches the next B press");
    config.packages={blade,t};config.spawn[1]={0,170};
    check(world.start(config,&terrain)&&world.primary_melee(0,1)&&!world.primary_melee(0,0)&&
          !world.primary_melee(1,0)&&!world.primary_melee(255,1),"inclusive B range belongs to the viewer and selected rival");
    std::array<GamePadState,2> jumping{};jumping[0].b=true;
    check(world.step(jumping,false,&terrain)&&!world.actors()[0].grounded&&!world.primary_melee(0,1),
          "grounded slash is unavailable to airborne B");
    config.spawn[1]={0,120};
    check(world.start(config,&terrain),"close melee fixture");
    check(world.primary_melee(0,1)&&world.primary_melee(0,1)&&world.package_action(0).move==BorgBattleActionState::none&&
          world.package_action(0).stocks[0].current==2&&world.package_events().empty()&&!world.shots_spawned(),
          "repeated HUD queries do not begin a move, debit or emit");
    tick(true);
    check(world.package_action(0).move==2&&world.primary_melee(0,1)&&!world.shots_spawned()&&!world.hits(),
          "higher priority close B keeps the melee indicator during wind-up");
    for(unsigned i=0;i<3;++i)tick();
    check(!world.hits()&&!has(world,BorgBattleEventKind::MeleeArmed),"wind-up cannot hit early");
    tick();
    auto contact=world.package_events();
    check(contact.size()==2&&contact[0].kind==BorgBattleEventKind::MeleeArmed&&contact[0].frame==4&&
        contact[1].kind==BorgBattleEventKind::Hit&&contact[1].recipient==1&&contact[1].object==contact[0].object&&
        contact[1].value==18&&world.actors()[1].health==482,"actor-bound shape authorizes the real hit in its window");
    for(unsigned i=0;i<4;++i)tick();
    check(world.hits()==1&&has(world,BorgBattleEventKind::MeleeRetired)&&!world.shots_spawned()&&world.package_action(0).stocks[0].current==2,
        "window retires, cannot duplicate damage, and is not a projectile or a debit");
    config.spawn[1]={0,171};
    check(world.start(config,&terrain)&&!world.primary_melee(0,1),"outside melee entry range");
    tick(true);tick();tick();
    check(world.shots_spawned()==1&&world.package_action(0).move==0,"standard shot when close B is ineligible");
    config.spawn[1]={0,165};
    check(world.start(config,&terrain),"close gate, but outside live shape");
    tick(true);bool armed_window=false,retired_window=false;
    for(unsigned i=0;i<10;++i){
        tick();armed_window|=has(world,BorgBattleEventKind::MeleeArmed);retired_window|=has(world,BorgBattleEventKind::MeleeRetired);
    }
    check(armed_window&&retired_window&&!world.hits()&&!world.shots_spawned(),"an admitted melee can whiff without falling back to a shot");
    config.packages={blade,p};config.spawn[1]={0,120};
    check(world.start(config,&terrain),"interruption before marker");
    check(world.step({},false,&terrain,nullptr,nullptr,nullptr,{BorgBattleInputs{b_bit,0,0},BorgBattleInputs{b_bit,0,0}}),
        "both start independent attacks");
    bool interrupted_cut=false;
    for(unsigned i=0;i<10;++i){
        check(world.step({},false,&terrain),"interruption visit");
        interrupted_cut|=has(world,BorgBattleEventKind::Interrupted);
        if(world.actors()[0].hit_flash)check(!world.primary_melee(0,1),"hit interruption suppresses the slash preview");
        check(!has(world,BorgBattleEventKind::MeleeArmed),"prior damage interrupts before arming melee");
    }
    check(interrupted_cut&&world.actors()[1].health==250,"interrupted cut cannot damage recipient");

    const auto rotary_text=std::string(player)+
        "move=rotary|b|40|grounded|10|0:1\nheld-fire=rotary|primary|1|shot|8|8|2|8\n";
    const auto rotary=parse(rotary_text);
    for(auto bad:{"held-fire=rotary|none|0|shot|8|8|2|0","release=rotary|2|none|0|shot",
                  "activation=rotary|release-window|1|3","held-fire=b-shot|primary|1|shot|8|8|2|0",
                  "held-fire=x-volley|primary|1|shot|8|2|8|0"})
        check(!borg_read_gameplay_profile(rotary_text+bad,&unchanged,&error),
              "held fire refuses mixed trigger/cadence rules and invalid numbers");
    auto reset_rotary=*rotary;reset_rotary.moves.back().held_fire->cooldown=0;
    auto free_rotary=reset_rotary;free_rotary.moves.back().held_fire->stock=255;free_rotary.moves.back().held_fire->cost=0;
    check(borg_gameplay_profile_valid(reset_rotary)&&borg_gameplay_profile_valid(free_rotary),"tested reset and independent stockless policy");
    unsigned emissions=0;bool pool_accepts=true;u16 spin_readout=0,interval=0;
    auto fire=[&](const BorgGameplayProfile& spec,BorgBattleInputs input,bool hit=false,bool grounded=true){
        trace.clear();
        action.visit(spec,input,grounded,hit,[&](const auto&,u8,u8){++emissions;return pool_accepts?u32(emissions):0;},
            [&](auto kind,u8,u16,u32,u16 value){
                trace.push_back(kind);
                if(kind==BorgBattleEventKind::HeldFireStarted||kind==BorgBattleEventKind::HeldFireStopped)spin_readout=value;
                if(kind==BorgBattleEventKind::HeldFireCadence)interval=value;
            });
    };
    action.reset(*rotary);action.stocks[0].current=20;
    fire(*rotary,{b_bit,b_bit,0});
    check(!emissions&&spin_readout==0&&trace.back()==BorgBattleEventKind::HeldFireStarted,"cold entry does not spend or fire");
    std::vector<unsigned> firing_ticks;std::vector<u16> intervals;
    for(unsigned i=1;i<=13;++i){
        fire(*rotary,{0,b_bit,0});
        if(std::find(trace.begin(),trace.end(),BorgBattleEventKind::Emitted)!=trace.end()){
            firing_ticks.push_back(i);intervals.push_back(interval);
        }
    }
    check(firing_ticks==std::vector{5u,8u,10u,12u}&&intervals==std::vector<u16>{5,2,2,2}&&
          action.stocks[0].current==16,"held fire ramps to cap and pays once per cadence, independent of pose loop");
    fire(*rotary,{0,0,b_bit});
    check(emissions==4&&spin_readout==875&&action.move==255&&trace==std::vector{BorgBattleEventKind::HeldFireStopped},
        "release on a due shot stops before any debit");
    fire(*rotary,{});check(emissions==4&&trace.empty(),"cooling never fires");
    fire(*rotary,{b_bit,b_bit,0});
    check(spin_readout==625&&emissions==4,"short gap retains only the explicitly configured spin, not a shot timer");
    fire(*rotary,{0,b_bit,0});fire(*rotary,{0,b_bit,0});fire(*rotary,{0,b_bit,0});
    check(emissions==5&&action.stocks[0].current==15,"quick re-press reaches the first emission sooner");
    fire(*rotary,{0,b_bit,0},true);check(action.move==255&&emissions==5&&trace.back()==BorgBattleEventKind::Interrupted,"damage cancels held fire before another emission");
    fire(*rotary,{0,b_bit,0});check(action.move==255,"still-held input cannot restart an interrupted move");
    for(unsigned i=0;i<8;++i)fire(*rotary,{});
    fire(*rotary,{b_bit,b_bit,0});check(spin_readout==0,"a full cooldown restores cold start");
    fire(*rotary,{0,b_bit,0},false,false);check(action.move==255&&trace.back()==BorgBattleEventKind::HeldFireStopped,"leaving the move context stops the stream");

    action.reset(reset_rotary);emissions=0;pool_accepts=false;
    fire(reset_rotary,{b_bit,b_bit,0});for(unsigned i=0;i<5;++i)fire(reset_rotary,{0,b_bit,0});
    check(emissions==1&&action.stocks[0].current==1&&trace.back()==BorgBattleEventKind::EmitRefused,
        "pool refusal occurs after debit and does not create a backlog");
    fire(reset_rotary,{0,0,b_bit});
    check(spin_readout==0&&action.move==255,"reset policy loses all speed on release");
    fire(reset_rotary,{b_bit,b_bit,0});
    check(!spin_readout&&emissions==1,"instant re-press in reset mode starts cold");
    action.reset(free_rotary);pool_accepts=true;emissions=0;
    fire(free_rotary,{b_bit,b_bit,0});for(unsigned i=0;i<5;++i)fire(free_rotary,{0,b_bit,0});
    check(emissions==1&&action.stocks[0].current==2&&trace==std::vector{BorgBattleEventKind::HeldFireCadence,BorgBattleEventKind::Emitted},
        "cadence can be independently stockless");
    action.reset(*rotary);
    check(action.spin==std::array<u32,kBorgBattleMoves>{}&&action.fire_gap==0&&action.move==255,"round reset discards spin and cadence");
    const std::string bombs=std::string(player)+
        "projectile=bomb|bullet|1|20|0|0|0|8|5|0|ignore-floor\n"
        "actor-contact=bomb|ignore\nblast=bomb|expiry|200|28|opponent\n"
        "move=bomb-throw|x|40|grounded|6|0:1\nrelease=bomb-throw|2|primary|1|bomb\n";
    const auto bomber=parse(bombs);
    for(auto bad:{"blast=bomb|floor|100|15|all","blast=unknown|expiry|100|15|all",
                  "actor-contact=shot|ignore","actor-contact=bomb|ignore","on-hit=bomb|walk-speed|50|8"})
        check(!borg_read_gameplay_profile(bombs+bad,&unchanged,&error),"duplicate, impossible, or unresolved blast/contact rule");
    const auto replace_one=[](std::string text,std::string_view original,std::string_view replacement){
        const auto pos=text.find(original);check(pos!=text.npos,"find text fixture");text.replace(pos,original.size(),replacement);return text;
    };
    check(!borg_read_gameplay_profile(replace_one(bombs,"blast=bomb|expiry","blast=bomb|actor"),&unchanged,&error),
        "disabling a collision also disables its trigger");
    check(!borg_read_gameplay_profile(replace_one(bombs,"blast=bomb|expiry|200|28|opponent\n",""),&unchanged,&error),
        "an otherwise inert carrier needs an effect");
    config.packages={bomber,t};config.spawn[1]={0,120};terrain.kind=PullGround::Flat;
    check(world.start(config,&terrain),"expiry blast fixture");
    pull_step(false,true);pull_step();pull_step();
    check(world.shots_spawned()==1&&world.projectiles()[0].from_package&&!world.projectiles()[0].package_damage&&
        world.package_action(0).stocks[0].current==1,"a paid blast-only carrier is still a package object");
    for(unsigned i=0;i<3;++i){
        pull_step();
        check(!has(world,BorgBattleEventKind::BlastTriggered)&&!has(world,BorgBattleEventKind::Hit)&&
             !has(world,BorgBattleEventKind::ProjectileContact),"fuse carrier ignores the actor, independent of its area filter");
    }
    pull_step();
    auto area=world.package_events();
    check(area.size()>=3,"expiry outcome sequence exists");
    area=area.last(3);
    check(area[0].kind==BorgBattleEventKind::BlastTriggered&&area[0].value==4&&
          area[1].kind==BorgBattleEventKind::BlastHit&&area[1].recipient==1&&area[1].value==28&&area[2].kind==BorgBattleEventKind::Retired&&
          area[0].object==area[1].object&&area[1].object==area[2].object&&world.actors()[0].health==250&&world.actors()[1].health==472,
          "expiry, opponent-only damage and retirement are distinct outcomes");
    pull_step();check(world.hits()==1&&!has(world,BorgBattleEventKind::BlastHit),"blast is a one-time pulse, not a repeated damaging field");
    config.spawn[1]={0,500};check(world.start(config,&terrain),"expiry misses all targets");
    pull_step(false,true);for(unsigned i=0;i<6;++i)pull_step();
    check(has(world,BorgBattleEventKind::BlastTriggered)&&!has(world,BorgBattleEventKind::BlastHit),"an area trigger does not guarantee a recipient");
    config.spawn[1]={0,120};
    const auto contact_bombs=replace_one(replace_one(bombs,"actor-contact=bomb|ignore\n",""),
        "blast=bomb|expiry|200|28|opponent","blast=bomb|actor|200|28|all");
    config.packages[0]=parse(contact_bombs);check(world.start(config,&terrain),"contact blast fixture");
    pull_step(false,true);pull_step();pull_step();
    area=world.package_events();
    check(area.size()==8&&has(world,BorgBattleEventKind::ProjectileContact)&&has(world,BorgBattleEventKind::BlastTriggered)&&
           !has(world,BorgBattleEventKind::Hit)&&world.hits()==2&&world.actors()[0].health==222&&world.actors()[1].health==472,
           "accepted contact triggers area without direct damage; explicit all policy includes caster once");
    check(world.actors()[0].reaction_ticks==0&&world.actors()[1].reaction_ticks>0,
          "a self blast still applies damage but cannot open an attacker-directed reaction");
    const auto floor_bombs=replace_one(replace_one(bombs,"20|0|0|0|8|5|0|ignore-floor","20|-80|0|0|8|5|0|stop-on-floor"),
                                       "blast=bomb|expiry","blast=bomb|floor");
    config.packages[0]=parse(floor_bombs);check(world.start(config,&terrain),"floor blast fixture");
    pull_step(false,true);pull_step();pull_step();
    check(has(world,BorgBattleEventKind::BlastTriggered)&&!has(world,BorgBattleEventKind::ProjectileContact)&&
          world.actors()[1].health==472,"floor can trigger a blast without actor contact");
    terrain.kind=PullGround::Unknown;check(world.start(config,&terrain),"unknown floor fixture");
    pull_step(false,true);pull_step();pull_step();
    check(!has(world,BorgBattleEventKind::BlastTriggered)&&world.package_events().back().kind==BorgBattleEventKind::Retired&&
          world.package_events().back().value==3,"unknown floor neither fabricates a blast nor hits");
    terrain.kind=PullGround::Flat;config.packages[0]=bomber;check(world.start(config,&terrain),"pending fuse restart fixture");
    pull_step(false,true);pull_step();pull_step();
    check(world.shots_spawned()==1&&world.start(config,&terrain),"restart while fuse is live");
    for(unsigned i=0;i<8;++i)pull_step();
    check(!world.shots_spawned()&&!world.hits()&&world.actors()[1].health==500,"old fuse cannot detonate in replacement world");

    const auto remotes=replace_one(replace_one(bombs,"20|0|0|0|8|5|0|ignore-floor","20|-80|0|0|8|25|0|land-on-floor"),
        "blast=bomb|expiry","blast=bomb|remote")+"move=trigger|b|50|any|6|0:1\ndetonate=trigger|2|bomb|landed\n";
    const auto remote=parse(remotes);
    for(auto bad:{"detonate=trigger|3|bomb|landed","detonate=trigger|1|shot|any","detonate=unknown|1|bomb|any"})
        check(!borg_read_gameplay_profile(remotes+bad,&unchanged,&error),"duplicate or unresolved remote command");
    check(!borg_read_gameplay_profile(replace_one(remotes,"blast=bomb|remote","blast=bomb|expiry"),&unchanged,&error),
        "a remote marker cannot arm a timed fuse");
    check(!borg_read_gameplay_profile(replace_one(remotes,"land-on-floor","stop-on-floor"),&unchanged,&error),
        "landed filter cannot be paired with retirement on floor");
    const auto request=[&](u8 left=0,u8 right=0){
        check(world.step({},false,&terrain,nullptr,nullptr,nullptr,{BorgBattleInputs{left,0,0},BorgBattleInputs{right,0,0}}),
            "deployable battle step");
    };
    const auto trigger_result=[&](unsigned owner,u16 count){
        const auto events=world.package_events();
        return std::any_of(events.begin(),events.end(),[&](auto e){
            return e.kind==BorgBattleEventKind::Detonation&&e.actor==owner&&e.value==count;
        });
    };
    config.packages={remote,remote};config.spawn[1]={0,120};
    check(world.start(config,&terrain),"opposing owners with identical package identity");
    request(x_bit,x_bit);request();request();
    check(world.shots_spawned()==2&&world.projectiles()[0].landed&&world.projectiles()[1].landed&&
          has(world,BorgBattleEventKind::ProjectileLanded)&&has(world,BorgBattleEventKind::ProjectileLanded,1)&&!world.hits(),
          "both charges land without dealing damage");
    const auto resting=world.projectiles()[0].position;
    for(unsigned i=0;i<4;++i)request();
    check(world.projectiles()[0].position==resting&&world.projectiles()[0].velocity==BattleMvpVec{},
        "landed carrier holds position");
    request(b_bit);request();
    check(!world.hits()&&world.projectiles()[0].active,"physical detonation press cannot fire before the marker");
    request();
    check(trigger_result(0,1)&&has(world,BorgBattleEventKind::BlastHit)&&world.actors()[1].health==222&&
          world.actors()[0].health==250&&!world.projectiles()[0].active&&world.projectiles()[1].active&&
          world.package_action(0).stocks[0].current==1,"trigger retires only the matching owner payload, with no second debit");
    for(unsigned i=0;i<4;++i)request();
    request(b_bit);request();request();
    check(trigger_result(0,0)&&world.hits()==1&&world.projectiles()[1].active,"repeat signal cannot reuse old charge or touch opponent charge");

    config.packages={remote,t};check(world.start(config,&terrain),"landed charge lifetime");
    request(x_bit);for(unsigned i=0;i<26;++i){request();check(!has(world,BorgBattleEventKind::BlastTriggered),"expired remote charge does not blast");}
    check(!world.projectiles()[0].active&&!world.hits(),"expiry clears landed remote");
    request(b_bit);request();request();check(trigger_result(0,0),"expired charge refuses subsequent marker");
    check(world.start(config,&terrain),"multiple eligible charges");
    for(unsigned n=0;n<2;++n){request(x_bit);for(unsigned i=0;i<6;++i)request();}
    request(b_bit);request();request();
    check(trigger_result(0,2)&&world.hits()==2&&world.actors()[1].health==444&&
           !world.projectiles()[0].active&&!world.projectiles()[1].active,
           "one signal consumes the complete eligible owner set, once per charge");
    const auto single=remotes+"detonation-policy=trigger|first-eligible\n";
    check(!borg_read_gameplay_profile(single+"detonation-policy=trigger|first-eligible\n",&unchanged,&error)&&
          !borg_read_gameplay_profile(remotes+"detonation-policy=bomb-throw|first-eligible\n",&unchanged,&error),
          "single-use policy requires exactly one declared detonation");
    config.packages[0]=parse(single);
    check(world.start(config,&terrain),"consumable detonation fixture");
    for(unsigned n=0;n<2;++n){request(x_bit);for(unsigned i=0;i<6;++i)request();}
    request(b_bit);request();request();
    check(trigger_result(0,1)&&world.hits()==1&&!world.projectiles()[0].active&&world.projectiles()[1].active,
          "first eligible projectile visit consumes the command before the blast");
    for(unsigned i=0;i<4;++i){request();check(world.projectiles()[1].active&&!has(world,BorgBattleEventKind::BlastTriggered),
                                              "same command cannot carry into later ticks");}
    request(b_bit);request();request();
    check(trigger_result(0,1)&&world.hits()==2&&!world.projectiles()[1].active,"a fresh marker can detonate the survivor");
    config.packages[0]=remote;
    check(world.start(config,&terrain),"support-change fixture");
    request(x_bit);for(unsigned i=0;i<6;++i)request();
    request(b_bit);request();
    terrain.kind=PullGround::Unknown;request();terrain.kind=PullGround::Flat;
    check(trigger_result(0,0)&&!world.projectiles()[0].active&&!world.hits(),"a grounded charge that lost support cannot detonate");
    check(world.start(config,&terrain),"restart with planted charge");
    request(x_bit);request();request();
    check(world.projectiles()[0].active&&world.start(config,&terrain),"replace round");
    request(b_bit);request();request();
    check(trigger_result(0,0)&&!world.hits()&&!world.shots_spawned(),"new round signal has no authority over an old charge");

    config.packages[0]=parse(replace_one(remotes,"20|-80|0|0","20|0|0|0"));
    check(world.start(config,&terrain),"airborne charge test");
    request(x_bit);for(unsigned i=0;i<6;++i)request();
    request(b_bit);request();request();
    check(trigger_result(0,0)&&world.projectiles()[0].active&&!world.projectiles()[0].landed,"landed selector refuses airborne charge");
    config.packages[0]=parse(replace_one(replace_one(remotes,"20|-80|0|0","20|0|0|0"),
        "detonate=trigger|2|bomb|landed","detonate=trigger|2|bomb|any"));
    check(world.start(config,&terrain),"explicit midair trigger fixture");
    request(x_bit);for(unsigned i=0;i<6;++i)request();
    request(b_bit);request();request();
    check(trigger_result(0,1)&&has(world,BorgBattleEventKind::BlastTriggered)&&
        !world.projectiles()[0].active,"any selector deliberately admits an airborne charge");
    config.packages[0]=parse(replace_one(replace_one(remotes,"blast=bomb|remote","blast=bomb|expiry"),
        "move=trigger|b|50|any|6|0:1\ndetonate=trigger|2|bomb|landed\n",""));
    check(world.start(config,&terrain),"land-and-fuse fixture");
    request(x_bit);request();request();
    check(world.projectiles()[0].landed&&!world.hits(),"timer can continue on the floor");
    for(unsigned i=0;i<24;++i)request();
    check(has(world,BorgBattleEventKind::BlastHit)&&world.hits()==1&&!world.projectiles()[0].active,
        "timed stationary bomb expires with a pulse without remote input");
    const auto returns=replace_one(remotes,"release=bomb-throw|2|primary|1|bomb","release=bomb-throw|2|charge-pool|1|bomb")+
        "stock=charge-pool|1|on-return\nreturn-stock=bomb|remote\n";
    const auto return_profile=parse(returns);
    for(const auto& bad:{
            replace_one(returns,"on-return","10"),
            replace_one(returns,"|charge-pool|1|bomb","|none|0|bomb"),
            replace_one(returns,"projectile=bomb|bullet|1","projectile=bomb|bullet|2"),
            replace_one(returns,"return-stock=bomb|remote","return-stock=bomb|floor"),
            replace_one(returns,"return-stock=bomb|remote\n",""),
            returns+"return-stock=bomb|remote"})
        check(!borg_read_gameplay_profile(bad,&unchanged,&error),"mismatched stock policy or unqualified return refuses");
    config.packages={return_profile,t};check(world.start(config,&terrain),"return-only stock fixture");
    request(x_bit);request();request();
    check(world.projectiles()[0].package_return_stock==1&&world.package_action(0).stocks[1].current==0&&
          world.package_action(0).stocks[1].refill_clock==0,"live object carries the paid channel; no depletion timer");
    for(unsigned i=0;i<4;++i)request();
    request(x_bit);request();request();
    check(!world.package_action(0).stocks[1].current&&has(world,BorgBattleEventKind::StockRefused)&&world.shots_spawned()==1,
          "stock cannot be reused while its charge is active");
    for(unsigned i=0;i<4;++i)request();
    request(b_bit);request();request();
    const auto returned=world.package_events().back();
    check(trigger_result(0,1)&&returned.kind==BorgBattleEventKind::StockReturned&&returned.object==1&&returned.value==1&&
          world.package_action(0).stocks[1].current==1&&world.package_action(0).stocks[0].current==2,
          "remote retirement restores exactly the charged channel after the blast");
    for(unsigned i=0;i<4;++i)request();
    request(b_bit);request();request();
    check(trigger_result(0,0)&&!has(world,BorgBattleEventKind::StockReturned),"duplicate signal cannot return stock twice");
    check(world.start(config,&terrain),"nonmatching expiry fixture");
    request(x_bit);for(unsigned i=0;i<38;++i)request();
    check(!world.projectiles()[0].active&&!world.package_action(0).stocks[1].current&&!world.package_action(0).stocks[1].refill_clock,
          "expiry under remote-only policy neither returns nor replenishes");
    const auto expiry_returns=parse(replace_one(returns,"return-stock=bomb|remote","return-stock=bomb|expiry"));
    config.packages[0]=expiry_returns;check(world.start(config,&terrain),"explicit expiry return fixture");
    request(x_bit);for(unsigned i=0;i<26;++i)request();
    check(has(world,BorgBattleEventKind::StockReturned)&&!has(world,BorgBattleEventKind::BlastTriggered)&&
          world.package_action(0).stocks[1].current==1,"stock-return disposition is independent of blast trigger");
    config.packages[0]=parse(replace_one(replace_one(replace_one(returns,
        "projectile=bomb|bullet|1","projectile=bomb|bullet|2"),"charge-pool|1|on-return","charge-pool|2|on-return"),
        "|charge-pool|1|bomb","|charge-pool|2|bomb"));
    check(world.start(config,&terrain),"one paid unit per volley carrier");
    request(x_bit);for(unsigned i=0;i<6;++i)request();
    check(world.shots_spawned()==2&&world.package_action(0).stocks[1].current==0,"two carriers consume two units");
    request(b_bit);request();request();
    const auto return_events=world.package_events();
    check(trigger_result(0,2)&&world.package_action(0).stocks[1].current==2&&
          std::count_if(return_events.begin(),return_events.end(),[](auto e){return e.kind==BorgBattleEventKind::StockReturned;})==2,
          "one return per distinct owned object");
    action.reset(*return_profile);
    unsigned failed=0;
    const auto refuse_allocation=[&](u8 mask){
        trace.clear();
        action.visit(*return_profile,{mask,0,0},true,false,[&](const auto&,u8,u8 channel){
            check(channel==1,"paid channel offered to allocator");++failed;return u32(0);
        },[&](auto kind,u8,u16,u32,u16){trace.push_back(kind);});
    };
    refuse_allocation(x_bit);refuse_allocation(0);refuse_allocation(0);
    for(unsigned i=0;i<32;++i)refuse_allocation(0);
    check(failed==1&&!action.stocks[1].current&&!action.stocks[1].refill_clock,"allocation failure creates no return or timer");
    const auto guided=replace_one(std::string(player),"60|0|0|0|8|30","18|0|0|0|8|30")+
        "guidance=shot|tracking|0.14|25\n";
    // Build from the bounded text view; priority and contact remain those of
    // the ordinary action, only its emitted object's travel policy differs.
    for(const auto& bad:{guided+"guidance=shot|tracking|0.14|25",guided+"guidance=unknown|tracking|0.14|25",
                         replace_one(guided,"0.14|25","0.14|31"),replace_one(guided,"0.14|25","1.1|25")})
        check(!borg_read_gameplay_profile(bad,&unchanged,&error),"invalid, duplicate or unresolved guidance refuses");
    const auto follow=parse(guided),snapshot=parse(replace_one(guided,"|tracking|","|snapshot|"));
    const auto short_follow=parse(replace_one(guided,"0.14|25","0.01|2"));
    const auto follow_case=[&](std::shared_ptr<const BorgGameplayProfile> profile,bool should_hit){
        config.packages={std::move(profile),p};config.spawn[1]={0,360};
        check(world.start(config,&terrain),"planar guidance fixture");
        request(b_bit);request();request();
        auto shot=world.projectiles()[0];
        check(shot.active&&shot.package_guide_point==BattlePoint{0,360}&&shot.package_guide_target==1&&
              has(world,BorgBattleEventKind::GuidanceBound)&&!world.hits(),"registered aim target isn't a hit");
        const auto turn=world.config().packages[0]->projectiles[0].guidance->turn;
        bool curved=false,ended=false;
        for(unsigned i=0;i<30;++i){
            GamePadState moving;moving.dpad_right=true;
            check(world.step({GamePadState{},moving},false,&terrain),"target movement during guidance");
            const auto& next=world.projectiles()[0];
            if(shot.active&&next.active){
                const BattlePoint before{shot.velocity[0],shot.velocity[2]},after{next.velocity[0],next.velocity[2]};
                const auto angle=std::abs(native_borg_aim_delta(before,after));
                check(angle<=(shot.package_guide_ticks?turn+.00001f:.00001f)&&
                    std::abs(std::hypot(after.x,after.z)-18)<.0001f&&next.velocity[1]==0,
                    "bounded planar turn preserves speed and vertical velocity; expired guide coasts");
                curved|=angle>.001f;
            }
            ended|=has(world,BorgBattleEventKind::GuidanceEnded);
            shot=next;
        }
        check(bool(world.hits())==should_hit&&world.shots_spawned()==1,"real overlap, not guided aim, determines damage");
        return std::pair{curved,ended};
    };
    check(follow_case(follow,true).first,"tracking catches the moving target");
    check(follow_case(snapshot,false).second,"frozen point misses and the guide eventually expires");
    check(follow_case(short_follow,false)==std::pair{true,true},"brief capped turn ends without continued steering");
    check(world.start(config,&terrain),"restart guided battle");
    request(b_bit);request();request();
    check(world.projectiles()[0].active&&world.start(config,&terrain),"restart with a live guided projectile");
    request();
    check(!world.shots_spawned()&&!world.hits()&&world.package_events().empty(),"no target link survives round replacement");
    auto fragile_target=*t;fragile_target.health=1;
    config.packages={parse(replace_one(guided,"shot|beam|1|18","shot|beam|2|140")),
                     std::make_shared<const BorgGameplayProfile>(fragile_target)};
    config.spawn[1]={0,120};
    check(world.start(config,&terrain),"target loss within a volley");
    request(b_bit);request();request();
    const auto loss=world.package_events();
    check(world.hits()==1&&world.projectiles()[1].active&&!world.projectiles()[1].package_guide_ticks&&
          std::any_of(loss.begin(),loss.end(),[](auto e){
              return e.kind==BorgBattleEventKind::GuidanceEnded&&e.object==2&&e.recipient==1&&e.value==2;
          }),"a defeated target ends guidance and does not transfer the second shot");
    const auto guard_text=std::string(player)+"move=guard|x|50|grounded|18|0:1\nguard=guard|1|12|0.5|1|shots\n";
    const auto guard=parse(guard_text);
    for(const auto& bad:{guard_text+"guard=guard|1|12|0.5|2|shots",replace_one(guard_text,"|0.5|1|shots","|4|1|shots"),
                         replace_one(guard_text,"|1|12|0.5","|1|18|0.5"),guard_text+"repeat=guard|2"})
        check(!borg_read_gameplay_profile(bad,&unchanged,&error),"invalid, duplicate or incompatible guard window");
    const auto guard_direct=parse(replace_one(guard_text,"|shots","|direct"));
    const auto guard_all=parse(replace_one(guard_text,"|shots","|all"));
    config.packages={parse(contact_bombs),guard};config.spawn[1]={0,120};
    check(world.start(config,&terrain),"front guard against contact blast");
    request(x_bit,x_bit);request();
    check(has(world,BorgBattleEventKind::GuardArmed,1)&&!world.hits(),"guard arms on first animation frame");
    request();
    check(has(world,BorgBattleEventKind::GuardBlocked,1)&&has(world,BorgBattleEventKind::GuardBroken,1)&&
          !has(world,BorgBattleEventKind::ProjectileContact)&&!has(world,BorgBattleEventKind::BlastTriggered)&&
          !world.hits()&&world.actors()[1].health==250&&!world.actors()[1].hit_flash,
          "guarded actor contact retires the shot without direct hit or contact blast");
    config.packages[0]=p;check(world.start(config,&terrain),"guard budget on a volley");
    request(x_bit,x_bit);request();request();
    const auto volley_guard=world.package_events();
    check(world.hits()==1&&world.actors()[1].health==240&&
          std::count_if(volley_guard.begin(),volley_guard.end(),[](auto e){return e.kind==BorgBattleEventKind::GuardBlocked;})==1&&
          std::none_of(volley_guard.begin(),volley_guard.end(),[](auto e){return e.kind==BorgBattleEventKind::ModifierApplied&&e.object==1;}),
          "budget blocks only one round and guarded effects do not leak");
    for(const auto& [defense,blocked]:{std::pair{guard,false},std::pair{guard_direct,true}}){
        config.packages={blade,defense};check(world.start(config,&terrain),"melee guard mask comparison");
        request(b_bit,x_bit);for(unsigned i=0;i<4;++i)request();
        check(has(world,BorgBattleEventKind::GuardBlocked,1)==blocked&&world.hits()==unsigned(!blocked),
            "contact policy is independent for shots and actor-bound melee");
        for(unsigned i=0;i<6;++i)request();
        check(world.hits()==unsigned(!blocked),"a blocked cut cannot hit again in the same window");
    }
    for(const auto& [defense,blocked]:{std::pair{guard_direct,false},std::pair{guard_all,true}}){
        config.packages={parse(floor_bombs),defense};check(world.start(config,&terrain),"area guard mask comparison");
        request(x_bit,x_bit);request();request();
        check(has(world,BorgBattleEventKind::BlastTriggered)&&has(world,BorgBattleEventKind::GuardBlocked,1)==blocked&&
            has(world,BorgBattleEventKind::BlastHit)!=blocked,"explosion life is independent of a recipient blocking it");
    }
    config.packages={p,guard};config.spawn[1]={0,280};
    check(world.start(config,&terrain),"side pass outside cone");
    for(unsigned i=0;i<5;++i){
        GamePadState side;side.dpad_right=true;
        check(world.step({GamePadState{},side},false,&terrain),"defender turns its body away");
    }
    request(b_bit,x_bit);
    for(unsigned i=0;i<10;++i){
        request();check(!has(world,BorgBattleEventKind::GuardBlocked),"aim direction cannot turn the guard cone");
    }
    check(world.hits()==1&&world.actors()[1].health==231,"shot outside body-facing cone bypasses guard");
    const auto stage_text=replace_one(std::string(player),"60|0|0|0|8|30|19|ignore-floor","60|0|0|0|8|30|0|stop-on-stage")+
        "blast=shot|impact|160|19|opponent\n";
    const auto stage_profile=parse(stage_text);
    const auto target_only=parse(replace_one(stage_text,"blast=shot|impact","blast=shot|actor"));
    const auto stage_only=parse(replace_one(stage_text,"blast=shot|impact","blast=shot|stage"));
    check(!borg_read_gameplay_profile(replace_one(stage_text,"blast=shot|impact","blast=shot|floor"),&unchanged,&error),
        "stage segment is not the legacy endpoint-floor policy");
    check(!borg_read_gameplay_profile(replace_one(stage_text,"blast=shot|impact","blast=shot|stage")+
        "return-stock=twin|stage\n",&unchanged,&error),"stage return requires a stage-solid carrier");
    WallGround wall;
    config.packages={stage_profile,t};config.spawn[1]={0,120};
    check(!world.start(config,&terrain),"missing stage geometry prevents admission, even if a floor exists");
    const auto stage_fire=[&](std::shared_ptr<const BorgGameplayProfile> profile){
        config.packages[0]=std::move(profile);
        check(world.start(config,&wall),"supported stage fixture");
        for(unsigned n=0;n<3;++n)
            check(world.step({},false,&wall,nullptr,nullptr,nullptr,{BorgBattleInputs{u8(!n?b_bit:0),0,0},{}}),
                "stage projectile update");
    };
    stage_fire(stage_profile);
    auto events=world.package_events();
    const auto& wall_contact=world.projectiles()[0].position;
    check(has(world,BorgBattleEventKind::StageImpact)&&has(world,BorgBattleEventKind::BlastHit)&&
          !has(world,BorgBattleEventKind::ProjectileContact)&&std::abs(wall_contact[0])<.001f&&
          std::abs(wall_contact[1]-60)<.001f&&std::abs(wall_contact[2]-60)<.001f&&
          events.back().value==8&&world.actors()[1].health==481,"wall earlier than body supplies blast centre and layer");
    stage_fire(target_only);
    check(has(world,BorgBattleEventKind::StageImpact)&&!has(world,BorgBattleEventKind::BlastTriggered)&&
          world.actors()[1].health==500,"target-only blast still retires silently at a stage hit");
    wall.plane=95;
    stage_fire(stage_only);
    check(has(world,BorgBattleEventKind::ProjectileContact)&&!has(world,BorgBattleEventKind::StageImpact)&&
          !has(world,BorgBattleEventKind::BlastTriggered)&&world.package_events().back().value==1,
          "an earlier actor contact wins and cannot trigger a stage-only blast");
    wall.plane=70;
    stage_fire(stage_profile);
    check(has(world,BorgBattleEventKind::StageImpact)&&!has(world,BorgBattleEventKind::ProjectileContact),
          "exact contact tie gives static geometry precedence");
    wall.plane=500;
    stage_fire(target_only);
    check(has(world,BorgBattleEventKind::ProjectileContact)&&has(world,BorgBattleEventKind::BlastHit)&&
          !has(world,BorgBattleEventKind::StageImpact),"a computed clear stage segment can still hit the actor");
    wall.available=false;
    stage_fire(stage_profile);
    check(!has(world,BorgBattleEventKind::ProjectileContact)&&!has(world,BorgBattleEventKind::BlastTriggered)&&
          world.package_events().back().value==9&&world.actors()[1].health==500,
          "unavailable segment does not masquerade as a miss, actor hit or blast");
    {
        const auto attacker=parse(std::string(player)+
            "move=hit|b|30|grounded|18|0:0\nrange=hit|145\n"
            "melee=hit|4|8|90|40|60|22|20\n"
            "damage-vs=10|0.867|1.13|1.15|1.0\n"
            "damage-chain=1.0|0.8|0.5|0.25\n");
        auto battle=[&](const std::shared_ptr<const BorgGameplayProfile>& opponent){
            NativeBattleMvp world;BattleMvpConfig config;
            config.packages={attacker,opponent};
            config.spawn={BattlePoint{0,0},BattlePoint{0,90}};
            check(world.start(config),"damage factor battle fixture");
            for(unsigned i=0;i<12;++i)
                check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                    {BorgBattleInputs{u8(i<2?BorgBattleInputs::b:0),0,0},{}}),"damage factor step");
            check(world.hits()==1,"damage factor battle hit");
            return world.actors()[1].health;
        };
        check(battle(parse(std::string(target)+"damage-model=10\n"))==478,
              "damage-vs row scales the melee base 20 to 22 against model 10");
        check(battle(parse(target))==480,
              "a receiver without a damage-vs row keeps the melee base 20");
    }

    {
        // A package may declare only damage rows; no default factors or chain
        // are needed to make them apply.
        const auto row_only=parse(std::string(player)+
            "move=hit|b|30|grounded|18|0:0\nrange=hit|145\n"
            "melee=hit|4|8|90|40|60|22|20\n"
            "damage-vs=10|0.867|1.13|1.15|1.0\n");
        const auto row_target=parse(std::string(target)+"damage-model=10\n");
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={row_only,row_target};
        config.spawn={BattlePoint{0,0},BattlePoint{0,90}};
        check(world.start(config),"damage-row-only battle fixture");
        for(unsigned i=0;i<12;++i)
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(i<2?BorgBattleInputs::b:0),0,0},{}}),"damage-row-only step");
        check(world.hits()==1&&world.actors()[1].health==478,
              "a damage-vs row applies without a default factor block");
    }

    {
        // `damage-side` follows the attacker's team, not the actor index.
        const auto sided=parse(std::string(player)+
            "move=hit|b|30|grounded|18|0:0\nrange=hit|145\n"
            "melee=hit|4|8|90|40|60|22|20\n"
            "damage-side=0|1|1|1|1\ndamage-side=1|0.5|1|1|1\n");
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={sided,parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,90}};
        config.teams={1,0};config.teams_declared=true;
        check(world.start(config),"damage-side team battle fixture");
        for(unsigned i=0;i<12;++i)
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(i<2?BorgBattleInputs::b:0),0,0},{}}),"damage-side team step");
        check(world.hits()==1&&world.actors()[1].health==490,
              "damage-side selects the row for the attacker's team");
    }

    {
        const auto keyed=parse(std::string(player)+
            "move=hit|b|30|grounded|18|0:0\nrange=hit|145\n"
            "melee=hit|4|8|90|40|60|22|20\n"
            "damage-attack-key=7\n");
        auto relation_battle=[&](const std::shared_ptr<const BorgGameplayProfile>& opponent){
            NativeBattleMvp world;BattleMvpConfig config;
            config.packages={keyed,opponent};
            config.spawn={BattlePoint{0,0},BattlePoint{0,90}};
            check(world.start(config),"pair relation battle fixture");
            for(unsigned i=0;i<12;++i)
                check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                    {BorgBattleInputs{u8(i<2?BorgBattleInputs::b:0),0,0},{}}),"pair relation step");
            return world.actors()[1].health;
        };
        check(relation_battle(parse(target))==480,
              "undeclared target accepts the base-20 hit");
        check(relation_battle(parse(std::string(target)+"damage-immunity=7\n"))==500,
              "declared immunity key refuses the hit");
        check(relation_battle(parse(std::string(target)+"damage-mask=2\n"))==500,
              "target mask bit 2 refuses the hit");
        check(relation_battle(parse(std::string(target)+"damage-mask=1\n"))==480,
              "unrelated target mask bit keeps the hit");
    }

    {
        const auto ledger_attacker=parse(std::string(player)+
            "move=hit|b|30|grounded|18|0:0\nrange=hit|145\n"
            "melee=hit|4|8|90|40|60|22|20\n");
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={ledger_attacker,parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,90}};
        config.team_force={500,500};
        check(world.start(config),"damage ledger fixture");
        for(unsigned i=0;i<12;++i)
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                {BorgBattleInputs{u8(i<2?BorgBattleInputs::b:0),0,0},{}}),"damage ledger step");
        check(world.actors()[1].damage_taken==20&&world.actors()[0].damage_credited==20&&
              world.actors()[1].hits_taken==1&&world.actors()[0].hits_dealt==1&&
              world.team_force()[1]==480&&world.team_force()[0]==500&&
              world.team_tally()[0]==100&&world.actors()[0].hit_history_index==1&&
              world.actors()[0].hit_history[0]==BattleMvpHitRecord{3,1}&&
              world.actors()[1].hit_history_index==0,
              "recovered damage ledger, team force, tally and history ring track the hit");
        auto run=[&](BattleMvpConfig c,const std::shared_ptr<const BorgGameplayProfile>& opponent,
                     std::array<unsigned,2> force={500,500}){
            c.packages={ledger_attacker,opponent};
            c.spawn={BattlePoint{0,0},BattlePoint{0,90}};
            c.team_force=force;
            check(world.start(c),"force gate fixture");
            for(unsigned i=0;i<12;++i)
                check(world.step({},false,nullptr,nullptr,nullptr,nullptr,
                    {BorgBattleInputs{u8(i<2?BorgBattleInputs::b:0),0,0},{}}),"force gate step");
        };
        BattleMvpConfig gate;
        gate.force_policy[1]={true,2};
        run(gate,parse(target));
        check(world.team_force()[1]==500,"mode-2 without 3E6 keeps force");
        gate.actor_flag3e6[1]=true;
        run(gate,parse(target));
        check(world.team_force()[1]==480,"mode-2 with 3E6 decrements force");
        gate={};gate.force_policy[1]={true,0};
        run(gate,parse(target));
        check(world.team_force()[1]==500,"mode-0 without flag108 keeps force");
        gate.team_ledger[1].flag108=true;
        run(gate,parse(target));
        check(world.team_force()[1]==480,"mode-0 with flag108 decrements force");
        gate={};gate.force_policy[1]={true,0};
        gate.team_ledger[1].flag109=true;gate.team_ledger[1].counter10a=1;
        gate.actor_flag1ea[1]=true;
        run(gate,parse(target));
        check(world.team_force()[1]==500&&world.force_counter10a()[1]==0&&
              world.last_attacker()==0&&world.last_receiver()==1,
              "mode-0 counter branch writes the last pair without a force change");
        gate={};run(gate,parse(target));
        check(world.last_attacker()==255&&world.last_receiver()==255,
              "unreached force zero leaves the last pair unset");
        BattleMvpConfig empty;empty.team_force={500,20};
        run(empty,parse(target),{500,20});
        check(world.team_force()[1]==0&&world.last_attacker()==0&&world.last_receiver()==1,
              "force reaching zero records the last pair");
        run(BattleMvpConfig{},parse(std::string(target)+"damage-kind=1\n"),{0,0});
        check(world.actors()[1].health==480&&world.actors()[1].damage_taken==0&&
              world.team_force()[1]==0&&world.team_force()[0]==0&&world.team_tally()[0]==0,
              "nonzero defender kind skips the ledger but keeps the damage");
    }
    const std::string damage_text=std::string(player)+
        "damage-factors=0.867|1.13|1.15|1.0\n"
        "damage-chain=1.0|0.8|0.5|0.25\n";
    const auto damage=parse(damage_text);
    check(damage->damage_factors_declared&&damage->damage_chain_count==4&&
          std::abs(damage->damage_factors[0]-0.867f)<1e-6f&&
          borg_damage_amount(*damage,20,0)==22&&
          borg_damage_amount(*damage,30,0)==33&&
          borg_damage_amount(*damage,30,1)==27&&
          borg_damage_amount(*damage,30,2)==16&&
          borg_damage_amount(*parse(player),30,2)==30,
          "recovered damage factors and hit-chain row apply without changing undeclared packages");
    check(!borg_read_gameplay_profile(damage_text+"damage-factors=1|1|1|1\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(damage_text+"damage-chain=1|1|1|1\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(std::string(player)+"damage-factors=0|1|1|1\n",&invalid_scope,&scope_error),
          "damage factors and chain refuse duplicates and out-of-range values");
    const auto per_model=parse(std::string(player)+
        "damage-vs=10|0.5|1|1|1\ndamage-vs=20|2|1|1|1\n");
    check(borg_damage_amount(*per_model,20,0,10)==10&&
          borg_damage_amount(*per_model,20,0,20)==40&&
          borg_damage_amount(*per_model,20,0,30)==20,
          "damage-vs selects the receiver model and falls back to neutral");
    check(!borg_read_gameplay_profile(std::string(player)+
              "damage-vs=10|0.5|1|1|1\ndamage-vs=10|1|1|1|1\n",
              &invalid_scope,&scope_error),
          "duplicate damage-vs model is refused");
    const auto sides=parse(std::string(player)+
        "damage-side=0|0.867|1.13|1.15|1.0\ndamage-side=1|0.5|1|1|1\n");
    check(borg_damage_amount(*sides,20,0,99,0)==22&&
          borg_damage_amount(*sides,20,0,99,1)==10,
          "damage-side selects the paired credit row by attacker side");
    const auto precedence=parse(std::string(player)+
        "damage-side=1|0.5|1|1|1\ndamage-vs=10|2|1|1|1\n");
    check(borg_damage_amount(*precedence,20,0,10,1)==40,
          "a receiver damage-vs row takes precedence over the side row");
    check(!borg_read_gameplay_profile(std::string(player)+
              "damage-side=0|1|1|1|1\ndamage-side=0|1|1|1|1\n",
              &invalid_scope,&scope_error),
          "duplicate damage-side team is refused");
    const auto scaled=parse(std::string(player)+"damage-vs=10|0.867|1.15|1|1\n");
    check(borg_damage_amount(*scaled,20,0,10,0,1.13f)==22,
          "the battle scalar multiplies the recovered factors");

    const auto relation=parse(std::string(player)+
        "damage-kind=16\ndamage-attack-key=7\ndamage-mask=2\n"
        "damage-immunity=7\ndamage-immunity=9\n");
    check(relation->damage_kind==16&&relation->damage_attack_key==7&&
          relation->damage_target_mask==2&&relation->damage_immunity.size()==2&&
          relation->damage_immunity[0]==7&&relation->damage_immunity[1]==9,
          "declared pair-relation fields parse");
    check(!borg_read_gameplay_profile(std::string(player)+"damage-kind=256\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(std::string(player)+"damage-kind=1\ndamage-kind=2\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(std::string(player)+"damage-immunity=7\ndamage-immunity=7\n",&invalid_scope,&scope_error)&&
          !borg_read_gameplay_profile(std::string(player)+"damage-mask=65536\n",&invalid_scope,&scope_error),
          "pair-relation fields refuse out-of-range and duplicates");
    std::string full_immunity=std::string(player);
    for(unsigned i=0;i<49;++i)full_immunity+="damage-immunity="+std::to_string(i)+"\n";
    check(!borg_read_gameplay_profile(full_immunity,&invalid_scope,&scope_error),
          "more than 48 immunity keys are refused");

    {
        const auto presence=parse(target);
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={presence,presence,presence,presence};
        config.declared_actors=4;
        config.teams={0,1,0,1};config.teams_declared=true;
        config.spawn={BattlePoint{-200,0},BattlePoint{200,0},
                      BattlePoint{0,200},BattlePoint{0,-200}};
        check(world.start(config),"four actor fixture");
        check(world.actor_count()==4,"four actors start");
        check(world.actors()[0].team==0&&world.actors()[1].team==1&&
              world.actors()[2].team==0&&world.actors()[3].team==1,
              "declared teams are assigned to the four actors");
        check(world.target_of(0)==3&&world.target_of(1)==2&&
              world.target_of(2)==1&&world.target_of(3)==0,
              "each actor targets the nearest living enemy");
        std::array<GamePadState,4> pads{};
        std::array<BorgBattleInputs,4> inputs{};
        check(world.step_roster(pads,inputs,false),
              "four actors step through the roster path");
        check(world.tick()==1&&world.actor_count()==4,
              "roster tick advances with four actors");
        check(world.target_of(0)==3&&world.target_of(1)==2,
              "roster targets survive a tick");
    }

    {
        const auto fighter=parse(player);
        const auto dummy=parse(target);
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={fighter,dummy,fighter,dummy};
        config.declared_actors=4;
        config.teams={0,1,0,1};config.teams_declared=true;
        config.team_force={500,500};
        config.spawn={BattlePoint{-200,0},BattlePoint{200,0},
                      BattlePoint{0,200},BattlePoint{0,-200}};
        check(world.start(config),"four actor combat fixture");
        std::array<GamePadState,4> pads{};
        std::array<BorgBattleInputs,4> inputs{};
        for(unsigned tick=0;tick<40;++tick){
            inputs[0].pressed=u8(tick<2?BorgBattleInputs::b:0);
            inputs[0].released=u8(tick==2?BorgBattleInputs::b:0);
            check(world.step_roster(pads,inputs,false),"four actor combat step");
        }
        check(world.hits()>=1&&(world.actors()[1].health<500||world.actors()[3].health<500),
              "four-actor combat reaches an enemy");
        check(world.team_force()[1]<500&&world.team_tally()[0]>0&&
              (world.actors()[1].damage_taken>0||world.actors()[3].damage_taken>0),
              "four-actor combat updates the team force, tally and receiver ledger");
    }

    {
        const auto fighter=parse(player);
        const auto glass=parse(replace_one(std::string(target),"health=500","health=1"));
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={fighter,glass,fighter,glass};
        config.declared_actors=4;
        config.teams={0,1,0,1};config.teams_declared=true;
        config.spawn={BattlePoint{-200,0},BattlePoint{200,0},
                      BattlePoint{0,200},BattlePoint{0,-200}};
        check(world.start(config),"four actor team result fixture");
        std::array<GamePadState,4> pads{};
        std::array<BorgBattleInputs,4> inputs{};
        for(unsigned tick=0;tick<140&&world.result()==BattleMvpResult::Fighting;++tick){
            const unsigned cycle=tick%22;
            inputs[0].pressed=u8(cycle<2?BorgBattleInputs::b:0);
            inputs[0].released=u8(cycle==2?BorgBattleInputs::b:0);
            check(world.step_roster(pads,inputs,false),"four actor team result step");
        }
        check(world.result()==BattleMvpResult::GRedWins&&
              world.actors()[1].health==0&&world.actors()[3].health==0,
              "a four-actor team is eliminated and the surviving team wins");
    }
    {
        const f32 forward[3]{0,0,1},right[3]{1,0,0},up[3]{0,1,0},none[3]{0,0,0};
        const f32 tiny[3]{0.05f,0,0},small[3]{0.2f,0,0};
        auto reaction=native_battle_reaction_angles(forward,BattlePoint{0,1});
        check(std::abs(reaction.yaw)<1e-5f&&std::abs(reaction.pitch)<1e-5f,
              "a direction along the receiver heading has zero relative angles");
        reaction=native_battle_reaction_angles(right,BattlePoint{0,1});
        check(std::abs(reaction.yaw-1.5707964f)<1e-4f,
              "a receiver on +x turns +90 degrees");
        reaction=native_battle_reaction_angles(up,BattlePoint{0,1});
        check(std::abs(reaction.pitch+1.5707964f)<1e-4f,
              "an upward direction pitches the receiver down");
        reaction=native_battle_reaction_angles(none,BattlePoint{0,1});
        check(std::abs(std::abs(reaction.yaw)-3.1415927f)<1e-4f&&
              std::abs(reaction.pitch)<1e-5f,
              "a degenerate direction uses the source (0,0,-1) fallback");
        reaction=native_battle_reaction_angles(tiny,BattlePoint{0,1});
        check(std::abs(std::abs(reaction.yaw)-3.1415927f)<1e-4f,
              "a direction below squared 0.01 uses the fallback");
        reaction=native_battle_reaction_angles(small,BattlePoint{0,1});
        check(std::abs(reaction.yaw-1.5707964f)<1e-4f,
              "a direction above squared 0.01 keeps its own yaw");
        check(native_battle_reaction_mode_valid(0)&&native_battle_reaction_mode_valid(1)&&
              native_battle_reaction_mode_valid(2)&&native_battle_reaction_mode_valid(3)&&
              native_battle_reaction_mode_valid(4)&&!native_battle_reaction_mode_valid(5),
              "mode 4 is known; higher modes are refused");
        const f32 origin[3]{0,0,0},target[3]{0,0,-1};
        f32 direction[3];
        native_battle_reaction_direction(2,origin,BattlePoint{1,0},target,direction);
        check(direction[0]==1&&direction[1]==0&&direction[2]==0,
              "mode 2 uses the attacker velocity as the direction");
        native_battle_reaction_direction(1,origin,BattlePoint{1,0},target,direction);
        check(direction[2]==-1,"mode 1 uses receiver minus attacker");
        check(!native_battle_reaction_direction(4,origin,{1,0},target,direction),
              "mode 4 requires a direct body basis");
        check(native_battle_reaction_direction(4,origin,{1,0},target,direction,
                                              NativeBattleReactionContact{BattlePoint{.6f,.8f},{}})&&
              direction[0]==.6f&&direction[1]==0&&direction[2]==.8f,
              "mode 4 uses body forward, not travel velocity or receiver position");
        NativeBattleReactionContact contact;
        contact.motion=NativeBattleReactionMotion{{0,0,0},{0,.05f,0},{0,10,60}};
        check(native_battle_reaction_direction(0,origin,{1,0},target,direction,contact)&&
              direction[0]==0&&direction[1]==10&&direction[2]==60,
              "a zero object delta uses the live three-dimensional object vector, not its caster velocity");
        check(native_battle_reaction_direction(2,origin,{1,0},target,direction,contact)&&
              direction[0]==0&&direction[1]==.05f&&direction[2]==0&&
              native_battle_reaction_angles(direction,{0,1}).pitch==0,
              "a nonzero small pair delta reaches the final epsilon gate before any vector fallback");
    }

    {
        BorgGameplayProfile rejected;std::string error;
        check(!borg_read_gameplay_profile(std::string(player)+"reaction-mode=b-shot|4\n",
                                          &rejected,&error)&&error.find("melee-only")!=error.npos,
              "reaction mode 4 cannot bind a projectile");
        check(!borg_read_gameplay_profile(std::string(player)+"reaction-mode=b-shot|5\n",
                                          &rejected,&error),
              "reaction mode 5 stays unsupported");
        const auto velocity=parse(std::string(player)+"reaction-mode=b-shot|2\n");
        check(velocity->moves.size()>0&&velocity->moves[0].reaction_mode==2,
              "reaction-mode declares the velocity analogue");
        const auto centre=parse(std::string(player)+"reaction-mode=b-shot|3\n");
        check(centre->moves.size()>0&&centre->moves[0].reaction_mode==3,
              "reaction-mode declares the recovered centre-to-centre mode");
        const auto base=parse(player);
        check(base->moves.size()>0&&base->moves[0].reaction_mode==1,
              "a move defaults to the attacker-to-receiver mode");
        check(base->moves.size()>0&&base->moves[0].reaction_yaw_offset==0&&
              base->moves[0].reaction_pitch_offset==0,
              "reaction offsets default to zero");
        const auto shifted=parse(std::string(player)+"reaction-offset=b-shot|64|-32\n");
        check(shifted->moves.size()>0&&shifted->moves[0].reaction_yaw_offset==64&&
              shifted->moves[0].reaction_pitch_offset==-32,
              "reaction-offset declares the signed attack-table offsets");
        check(!borg_read_gameplay_profile(std::string(player)+"reaction-offset=b-shot|200|0\n",
                                          &rejected,&error),
              "reaction-offset refuses an out-of-range value");
        check(!borg_read_gameplay_profile(std::string(player)+
              "reaction-offset=b-shot|1|0\nreaction-offset=b-shot|2|0\n",&rejected,&error),
              "reaction-offset needs one row per move");
    }

    {
        const std::string slash=std::string(player)+
            "move=root-test|b|30|grounded|18|0:0\nrange=root-test|145\n"
            "melee=root-test|4|8|90|40|60|22|20\n"
            "reaction-mode=root-test|4\nreaction-offset=root-test|0|24\n";
        BorgGameplayProfile rejected;std::string error;
        check(!borg_read_gameplay_profile(slash+"release=root-test|4|primary|1|shot\n",&rejected,&error)&&
              error.find("melee-only")!=error.npos,"reaction mode 4 refuses a mixed melee and projectile move");
        auto mutated=*parse(player);mutated.moves.front().reaction_mode=kBorgReactionBodyRoot;
        check(!borg_gameplay_profile_valid(mutated),"programmatic profiles enforce the same reaction scope");
        const auto attacker=parse(slash);
        check(attacker->moves.back().reaction_mode==4,"an actor-bound melee move accepts mode 4");
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={attacker,parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,90}};
        check(world.start(config),"body-root reaction fixture");
        const NativeBorgMovementFrame frame{{0,1},{1,0}};
        for(unsigned tick=0;tick<16&&!world.hits();++tick){
            std::array<GamePadState,2> pads{};
            pads[0].dpad_right=tick<2;
            check(world.step(pads,false,nullptr,nullptr,&frame,nullptr,
                {BorgBattleInputs{u8(tick==2?BorgBattleInputs::b:0),0,0},{}}),"body-root reaction step");
        }
        const auto& from=world.actors()[0];const auto& to=world.actors()[1];
        const f32 receiver_yaw=std::atan2(to.facing.x,to.facing.z);
        const f32 root_yaw=std::atan2(from.facing.x,from.facing.z);
        const f32 ray_yaw=std::atan2(to.position[0]-from.position[0],to.position[2]-from.position[2]);
        check(world.hits()==1&&to.health==480&&to.reaction_ticks>0&&
              std::abs(native_battle_reaction_wrap(root_yaw-ray_yaw))>.15f,
              "body-root test lands a direct melee hit with a distinct off-centre target ray");
        check(std::abs(native_battle_reaction_wrap(to.reaction_yaw-(root_yaw-receiver_yaw)))<1e-4f&&
              std::abs(to.reaction_pitch+24*kNativeBattleReactionUnit)<1e-4f,
              "direct mode 4 uses the contact-time body root and keeps the recovered pitch offset");
    }

    {
        const std::string rules=std::string(player)+
            "reaction-root=b-shot|linked-owner\nreaction-mode=b-shot|4\nreaction-offset=b-shot|0|24\n";
        BorgGameplayProfile rejected;std::string error;
        for(const auto& invalid:{
                std::string(player)+"reaction-root=b-shot|linked-owner\n",
                rules+"reaction-root=b-shot|linked-owner\n",
                rules+"blast=shot|actor|160|19|opponent\n",
                rules+"melee=b-shot|1|2|90|40|60|22|20\n"})
            check(!borg_read_gameplay_profile(invalid,&rejected,&error),
                  "linked-owner mode requires one explicit direct projectile move");
        const auto linked=parse(rules);
        auto invalid=*linked;
        invalid.projectiles[0].blast_children=1;
        check(!borg_battle_reaction_scope_valid(invalid,invalid.moves[0]),
              "a linked-owner move refuses a child-producing projectile");
        BattleMvpConfig config;
        config.packages={linked,parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,550}};
        NativeBattleMvp world;
        check(world.start(config),"linked-owner reaction fixture");
        const NativeBorgMovementFrame frame{{0,1},{1,0}};
        BattlePoint at_launch{};
        for(unsigned tick=0;tick<20&&!world.hits();++tick){
            std::array<GamePadState,2> pads{};
            pads[0].dpad_right=world.shots_spawned()>0;
            const unsigned before=world.shots_spawned();
            check(world.step(pads,false,nullptr,nullptr,&frame,nullptr,
                {BorgBattleInputs{u8(tick==0?BorgBattleInputs::b:0),0,0},{}}),"linked-owner reaction step");
            if(world.shots_spawned()!=before)at_launch=world.actors()[0].facing;
        }
        const auto& caster=world.actors()[0];const auto& victim=world.actors()[1];
        const f32 root=std::atan2(caster.facing.x,caster.facing.z)-
                       std::atan2(victim.facing.x,victim.facing.z);
        check(world.hits()==1&&victim.health==481&&victim.reaction_ticks&&
              caster.package_move==BorgBattleActionState::none&&std::abs(caster.facing.x-at_launch.x)>.2f&&
              std::abs(native_battle_reaction_wrap(victim.reaction_yaw-root))<1e-4f&&
              std::abs(victim.reaction_pitch+24*kNativeBattleReactionUnit)<1e-4f,
              "a separated shot uses the live caster heading at contact after its original move has ended");

        config.declared_actors=3;
        config.packages[0]=parse(rules+"damage-credit=0|1|1\ndamage-credit=1|1|1\n"
            "damage-matchup-group=linked-caster\ndamage-credit-ladders=b-shot\n"+
            damage_ladder("damage-credit-hp",31,"2"));
        config.packages[1]=parse(replace_one(std::string(player),"|1|60|0|0|0|8|30|19|","|1|140|0|0|0|8|30|300|")+
            "damage-receive=0|1|1\ndamage-receive=1|1|1\n"
            "damage-matchup-group=opponent\ndamage-matchup-from=linked-caster|2\n");
        config.packages[2]=parse(target);
        config.spawn[2]={800,900}; // living caster team-mate keeps the battle open
        check(world.start(config),"linked-owner loss fixture");
        for(unsigned tick=0;tick<20&&world.hits()<2;++tick){
            const BorgBattleInputs press{u8(tick==0?BorgBattleInputs::b:0),0,0};
            check(world.step_roster(std::array<GamePadState,kBattleMvpMaxActors>{},
                std::array<BorgBattleInputs,kBattleMvpMaxActors>{press,press},false),"linked-owner loss step");
        }
        check(world.hits()==2&&!world.actors()[0].health&&world.actors()[1].health==231&&
              world.actors()[1].reaction_ticks&&std::abs(world.actors()[1].reaction_pitch)<1e-5f,
              "losing the linked owner keeps shot damage but omits its live matchup, outgoing curves, root and offsets");
    }

    {
        // At 130 units the default muzzle starts at (0,60,54).
        // The combined radius is 50; contact clips the shot at z=80,
        // but the segment submitted to the pair solver spans 60.
        const auto rising=replace_one(std::string(player),"shot|beam|1|60|0|","shot|beam|1|60|18|");
        for(const int mode:{-1,0,1,2,3}){
            const auto fighter=parse(mode<0?rising:rising+"reaction-mode=b-shot|"+std::to_string(mode)+"\n");
            BattleMvpConfig config;config.packages={fighter,parse(target)};
            config.spawn={BattlePoint{0,0},BattlePoint{0,130}};
            NativeBattleMvp world;
            check(world.start(config),"direct projectile displacement fixture");
            for(unsigned tick=0;tick<12&&!world.hits();++tick){
                const BorgBattleInputs press{u8(tick==0?BorgBattleInputs::b:0),0,0};
                check(world.step({},false,nullptr,nullptr,nullptr,nullptr,{press,{}}),
                      "direct projectile displacement step");
            }
            const auto& recipient=world.actors()[1];
            const f32 rise=18.f*26.f/60.f;
            f32 pitch=0;
            if(mode==0)pitch=-std::atan2(rise,26.f*26.f);
            if(mode==1)pitch=std::atan2(60.f+rise,50.f*50.f);
            if(mode==2)pitch=-std::atan2(18.f,60.f*60.f);
            if(mode==3)pitch=std::atan2(60.f+rise-50.f,50.f*50.f);
            check(world.hits()==1&&recipient.health==481&&recipient.reaction_ticks&&
                  std::abs(std::abs(recipient.reaction_yaw)-kNativeBattleReactionPi)<1e-4f&&
                  std::abs(recipient.reaction_pitch-pitch)<1e-4f,
                  "a rising shot distinguishes motion, object origin, pair centre and undeclared legacy reactions");
        }
    }

    {
        const auto fighter=parse(std::string(player)+
            "move=centre-slash|b|30|grounded|18|0:0\nrange=centre-slash|145\n"
            "melee=centre-slash|4|8|90|40|65|22|20\nreaction-mode=centre-slash|3\n");
        BattleMvpConfig config;config.packages={fighter,parse(target)};
        config.spawn={BattlePoint{0,0},BattlePoint{0,90}};
        NativeBattleMvp world;
        check(world.start(config),"melee pair centres fixture");
        for(unsigned tick=0;tick<12&&!world.hits();++tick){
            const BorgBattleInputs press{u8(tick==0?BorgBattleInputs::b:0),0,0};
            check(world.step({},false,nullptr,nullptr,nullptr,nullptr,{press,{}}),"melee pair centres step");
        }
        const auto& recipient=world.actors()[1];
        check(world.hits()==1&&recipient.health==480&&
              std::abs(recipient.reaction_pitch-std::atan2(15.f,45.f*45.f))<1e-4f,
              "mode 3 uses the melee capsule midpoint and target cylinder centre");
    }

    {
        const auto fighter=parse(player);
        const auto dummy=parse(target);
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={fighter,dummy};
        config.declared_actors=2;
        config.teams={0,1};config.teams_declared=true;
        config.spawn={BattlePoint{0,0},BattlePoint{0,-200}};
        check(world.start(config),"reaction hit fixture");
        check(world.actors()[1].facing.z>0,"the receiver starts facing the attacker");
        std::array<GamePadState,4> pads{};
        std::array<BorgBattleInputs,4> inputs{};
        bool saw=false;f32 base_yaw=0,base_pitch=0;
        for(unsigned tick=0;tick<80&&!saw;++tick){
            inputs[0].pressed=u8(tick<2?BorgBattleInputs::b:0);
            inputs[0].released=u8(tick==2?BorgBattleInputs::b:0);
            const auto before=world.hits();
            check(world.step_roster(pads,inputs,false),"reaction combat step");
            if(world.hits()!=before){
                saw=true;
                base_yaw=world.actors()[1].reaction_yaw;
                base_pitch=world.actors()[1].reaction_pitch;
                check(world.actors()[1].reaction_ticks>=1&&
                      world.actors()[1].reaction_ticks<=BattleMvpActor::reaction_duration,
                      "a resolved hit opens the reaction window");
                check(std::abs(std::abs(world.actors()[1].reaction_yaw)-3.14159265f)<1e-3f,
                      "the receiver turns away from the attacker");
                check(std::abs(world.actors()[1].reaction_pitch)<1e-5f,
                      "a level attacker and receiver produce no pitch");
            }
        }
        check(saw,"the reaction fixture resolves a hit");
        for(unsigned i=0;i<BattleMvpActor::reaction_duration;++i)
            check(world.step_roster(pads,inputs,false),"reaction decay step");
        check(world.actors()[1].reaction_ticks==0&&world.actors()[1].reaction_yaw==0&&
              world.actors()[1].reaction_pitch==0,
              "the reaction window closes to rest");

        const auto offsets=parse(std::string(player)+"reaction-offset=b-shot|64|-32\n");
        NativeBattleMvp shifted;BattleMvpConfig offset_config=config;
        offset_config.packages={offsets,dummy};
        check(shifted.start(offset_config),"reaction offset fixture");
        bool shifted_hit=false;
        for(unsigned tick=0;tick<80&&!shifted_hit;++tick){
            inputs[0].pressed=u8(tick<2?BorgBattleInputs::b:0);
            inputs[0].released=u8(tick==2?BorgBattleInputs::b:0);
            const auto before=shifted.hits();
            check(shifted.step_roster(pads,inputs,false),"reaction offset step");
            if(shifted.hits()!=before){
                shifted_hit=true;
                const f32 yaw=native_battle_reaction_wrap(
                    shifted.actors()[1].reaction_yaw-base_yaw);
                const f32 pitch=native_battle_reaction_wrap(
                    shifted.actors()[1].reaction_pitch-base_pitch);
                check(std::abs(native_battle_reaction_wrap(
                          yaw+64.f*kNativeBattleReactionUnit))<1e-4f,
                      "reaction-offset subtracts the yaw table byte");
                check(std::abs(native_battle_reaction_wrap(
                          pitch-32.f*kNativeBattleReactionUnit))<1e-4f,
                      "reaction-offset subtracts the pitch table byte");
            }
        }
        check(shifted_hit,"the reaction offset fixture resolves a hit");
    }
    {
        const auto fighter=parse(player);const auto dummy=parse(target);
        NativeBattleMvp world;BattleMvpConfig config;
        config.packages={fighter,dummy};config.declared_actors=2;
        config.teams={0,1};config.teams_declared=true;
        config.spawn={BattlePoint{0,0},BattlePoint{0,-120}};
        check(world.start(config),"impact cooldown fixture");
        std::array<GamePadState,4> pads{};std::array<BorgBattleInputs,4> inputs{};
        unsigned peak=0;
        for(unsigned tick=0;tick<40;++tick){
            inputs[0].pressed=u8(tick==0?BorgBattleInputs::x:0);
            inputs[0].held=u8(tick<2?BorgBattleInputs::x:0);
            inputs[0].released=u8(tick==2?BorgBattleInputs::x:0);
            check(world.step_roster(pads,inputs,false),"impact cooldown step");
            unsigned rings=0;for(const auto& effect:world.impacts())rings+=effect.ticks>0;
            peak=std::max(peak,rings);
        }
        check(world.hits()==3,"two bullets and one beam hit the target");
        check(peak==1,"the recovered 4-tick state suppresses the rapid impact rings");
        check(world.actors()[1].impact_state==0,"the impact state drains to zero");
    }
    std::puts("Borg gameplay API: guards, guidance, blast arbitration, remotes, stock returns and restart PASS");
}
