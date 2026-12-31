#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/native_battle_mvp.hpp"
#include "engine/gameplay/borg_mobility_hud.hpp"

namespace {
using namespace gf;

const std::string mover=R"(GFBORG-GAMEPLAY 1
variant=normal
health=180
movement=grounded-v1|5.00|13|15
rig-prefix=visual/body.prefix
pose-profile=visual/body.pose
idle=0:0
walk=0:1
air=0:7
dash=0:2
move=kick|b|10|grounded|14|1:1
melee=kick|4|6|88|20|52|44|12
)";
const std::string jump_points="air-jump-points=3\n";
const std::string policy="air-dash-point=seed-if-zero\nair-point-reset=next-grounded-update\n";

void check(bool value,const char* what){
    if(!value){std::fprintf(stderr,"native air-point policy: %s\n",what);std::abort();}
}
std::shared_ptr<const BorgGameplayProfile> load(std::string_view rules){
    BorgGameplayProfile p;
    std::string error;
    if(!borg_read_gameplay_profile(rules,&p,&error)){std::fputs(error.c_str(),stderr);std::abort();}
    return std::make_shared<const BorgGameplayProfile>(std::move(p));
}
struct Ledge final:IBattleMvpTerrain {
    f32 upper=100;
    f32 second_drop=2000;
    bool height(f32 x,f32,f32,f32* out)const override{*out=x<20?upper:x<second_drop?0.f:-200.f;return true;}
    bool static_surface(f32 x,f32 z,f32 y,NativeBorgStaticSurface* out)const override{
        *out={};return height(x,z,y,&out->height);
    }
};

void step(NativeBattleMvp& world,GamePadState pad={},const IBattleMvpTerrain* terrain=nullptr){
    std::array<GamePadState,kBattleMvpMaxActors> pads{};
    pads[0]=pad;
    const std::array<BorgBattleInputs,kBattleMvpMaxActors> actions{};
    check(world.step_roster(pads,actions,false,terrain),"native movement visit");
}
BattleMvpConfig config(std::string_view rows){
    BattleMvpConfig c;
    c.packages={load(mover+std::string(rows)),load(mover)};
    c.spawn={BattlePoint{0,0},BattlePoint{0,800}};
    return c;
}

void refuse(){
    BorgGameplayProfile p;
    for(const auto& rules:std::array{
          mover+policy,mover+"air-action-budget=3\n"+policy,mover+jump_points+policy+policy,
          mover+jump_points+"air-dash-point=spend\n",mover+jump_points+"air-point-reset=immediate\n",
          mover+jump_points+policy+"air-dash=none\n",
        })check(!borg_read_gameplay_profile(rules,&p,nullptr),"unowned, mixed or duplicate policy accepted");
}

void jumps_and_landing(bool counted,const BattleMvpConfig* installed=nullptr){
    NativeBattleMvp world;
    check(world.start(installed?*installed:config(counted?jump_points+policy:"air-action-budget=3\n")),"jump fixture starts");
    GamePadState jump{};jump.b=true;
    for(unsigned used=1;used<=3;++used){
        step(world,jump);
        check(world.actors()[0].package_air_points_used==used&&!world.actors()[0].grounded,
              "accepted ground launch and airborne jump count once");
        step(world);
    }
    step(world,jump);
    check(world.actors()[0].package_air_points_used==3&&
          !(world.actors()[0].package_movement_cues&u8(BorgMovementCue::AirJump)),
          "fresh jump at cap is refused");
    GamePadState dash{};dash.l=true;dash.dpad_right=true;
    step(world,dash);
    const auto dashes=world.actors()[0].air_dashes_used;
    check(dashes==unsigned(counted)&&world.actors()[0].package_air_points_used==3,
          "separate dash at cap leaves the jump count unchanged");
    for(unsigned i=0;i<200&&!world.actors()[0].grounded;++i)step(world);
    const auto at_landing=world.actors()[0].package_air_points_used;
    check(world.actors()[0].grounded&&world.actors()[0].landing_ticks&&at_landing==(counted?3u:0u),
          "floor contact and authored reset order differ only when requested");
    step(world);
    check(world.actors()[0].package_air_points_used==0,"next grounded update resets used points");
    step(world,jump);
    check(world.actors()[0].package_air_points_used==1,"fresh takeoff can use the reset count");
    std::printf("native-air-jump: %u 1 2 3 3 %u %u 0 1\n",unsigned(counted),dashes,at_landing);
}

void ledge_dash(bool counted){
    NativeBattleMvp world;
    Ledge terrain;
    check(world.start(config(jump_points+(counted?policy:"")),&terrain),"raised-floor fixture starts");
    GamePadState right{};right.dpad_right=true;
    for(unsigned i=0;i<24&&world.actors()[0].grounded;++i)step(world,right,&terrain);
    check(!world.actors()[0].grounded&&world.actors()[0].package_air_points_used==0,
          "walk-off leaves an unspent airborne count");
    step(world,right,&terrain);
    check(!world.actors()[0].grounded&&world.actors()[0].package_air_points_used==0,
          "airborne visit without dash keeps zero");
    right.l=true;step(world,right,&terrain);
    const auto used=world.actors()[0].package_air_points_used;
    check(world.actors()[0].air_dashes_used==1&&used==unsigned(counted),"only opted-in air dash seeds zero");
    step(world,right,&terrain);
    check(world.actors()[0].package_air_points_used==used,"holding the dash does not seed again");
    check(world.actors()[0].dash_ticks>1,"relaunch starts from an active native dash");
    right.b=true;step(world,right,&terrain);
    check(world.actors()[0].package_air_points_used==used+1&&!world.actors()[0].dash_ticks&&
          (world.actors()[0].package_movement_cues&u8(BorgMovementCue::AirJump)),
          "accepted relaunch spends one point and cuts the native dash");
    std::printf("native-air-ledge: %u 0 %u\n",unsigned(counted),used);
}

void ground_dash_does_not_seed(){
    NativeBattleMvp world;
    check(world.start(config(jump_points+policy)),"ground dash fixture starts");
    GamePadState pad{};pad.l=true;pad.dpad_right=true;
    step(world,pad);
    const auto& actor=world.actors()[0];
    check(actor.grounded&&actor.dash_ticks&&!actor.dash_airborne&&!actor.package_air_points_used,
           "seed applies only to accepted airborne dashes");
}

void active_air_dash_drive(){
    const std::string drive="air-dash=0:23|0\nair-dash-drive=31|30|0.180000007|0.200000003|5\n";
    const auto c=config(jump_points+policy+drive);
    const auto close=[](f32 actual,f32 expected){return std::abs(actual-expected)<.001f;};
    NativeBattleMvp takeoff;
    check(takeoff.start(c),"simultaneous jump and dash fixture starts");
    GamePadState jump_dash{};jump_dash.b=jump_dash.l=true;
    step(takeoff,jump_dash);
    check(!takeoff.actors()[0].grounded&&!takeoff.actors()[0].dash_ticks&&
          takeoff.actors()[0].package_air_points_used==1,"ground launch takes priority over the air dash");
    Ledge terrain;terrain.upper=300;
    for(bool relaunch:{false,true}){
        NativeBattleMvp world;
        check(world.start(c,&terrain),"active air-dash fixture starts");
        GamePadState right{};right.dpad_right=true;
        for(unsigned i=0;i<24&&world.actors()[0].grounded;++i)step(world,right,&terrain);
        step(world,{},&terrain);
        const auto& actor=world.actors()[0];
        check(!actor.grounded&&actor.vertical_speed<0&&actor.package_air_points_used==0,"falling zero-point inlet");
        const f32 dash_y=actor.position[1];
        f32 y=dash_y,vertical=0,speed=30;
        for(unsigned visit=0;visit<(relaunch?3u:31u);++visit){
            right.l=visit==0;step(world,right,&terrain);
            y+=vertical;vertical-=.2f;
            check(actor.package_air_dash_speed&&actor.dash_ticks==31-visit&&actor.package_air_points_used==1&&
                  close(actor.position[1],y)&&close(actor.vertical_speed,vertical)&&close(actor.movement_speed,speed),
                  "active entry resets Y speed before moving; subsequent visits apply falling and planar loss");
            speed-=.18f;
        }
        if(relaunch){
            GamePadState jump{};jump.b=true;
            step(world,jump,&terrain);
            check(!actor.package_air_dash_speed&&!actor.dash_ticks&&actor.package_air_points_used==2&&
                  close(actor.position[1],y+c.packages[0]->jump),"relaunch owns the visit before active dash integration");
        }else{
            check(close(dash_y-actor.position[1],93),"thirty post-entry visits drop 93 units");
            step(world,{},&terrain);
            check(!actor.package_air_dash_speed&&!actor.dash_ticks&&close(actor.vertical_speed,vertical-c.gravity),
                  "ordinary fall resumes with the active phase's outgoing velocity");
            for(unsigned i=0;i<100&&!actor.grounded;++i)step(world,{},&terrain);
            check(actor.grounded&&actor.package_air_points_used==1,"native contact cancels air motion and retains the point");
            step(world,{},&terrain);
            check(actor.package_air_points_used==0,"grounded update resets the point");
        }
    }
    BorgGameplayProfile invalid;
    check(!borg_read_gameplay_profile(mover+"air-dash-drive=31|30|.18|.2|5\n",&invalid,nullptr)&&
          !borg_read_gameplay_profile(mover+drive+drive,&invalid,nullptr)&&
          !borg_read_gameplay_profile(mover+"air-dash=0:23|0\nair-dash-drive=31|1|.18|.2|5\n",&invalid,nullptr),
          "unbound, duplicate, and reversing air-dash drives refuse");
}

void air_dash_windup(){
    const std::string windup="air-dash-windup=0:14|0.5|5|6|7|8|9\n";
    const auto c=config(jump_points+policy+"air-dash=0:23|0\nair-dash-drive=31|30|0.18|0.2|5\n"+windup+
                        "air-dash-sound=audio/burst.pcm\nair-dash-blend=2|4|0|0\n");
    const auto requests=[](const NativeBattleMvp& world){
        const auto e=world.package_events();
        return std::count_if(e.begin(),e.end(),[](const auto& row){
            return row.kind==BorgBattleEventKind::AirDashSound&&row.actor==0&&row.move==255&&!row.object;
        });
    };
    const auto close=[](f32 actual,f32 expected){return std::abs(actual-expected)<.001f;};
    const std::array<std::array<s8,2>,5> axes{{{0,60},{60,60},{60,0},{60,-60},{0,-60}}};
    for(unsigned sector=0;sector<axes.size();++sector){
        NativeBattleMvp world;
        check(world.start(c),"air dash windup fixture starts");
        GamePadState jump{};jump.b=true;
        step(world,jump);step(world);
        const auto& actor=world.actors()[0];
        const auto entry=actor.position;
        const auto entry_facing=actor.facing;
        f32 vertical=actor.vertical_speed*.5f;
        const unsigned turns=5+sector;
        GamePadState dash{};dash.l=true;dash.stick_x=axes[sector][0];dash.stick_y=axes[sector][1];
        step(world,dash);
        check(requests(world)==1,"one wind-up cue for every turn sector");
        check(actor.package_air_blend&&actor.package_air_blend->duration==2&&!actor.package_air_blend->visits,
              "windup freezes the target from its first visit");
        check(actor.package_air_dash_windup&&!actor.package_air_dash_speed&&actor.dash_ticks==turns+1&&
              actor.position==entry&&actor.facing==entry_facing&&actor.package_air_points_used==1&&
              close(actor.vertical_speed,vertical),"windup enters without moving, rotating or spending another point");
        f32 y=entry[1];
        for(unsigned visit=1;visit<=turns;++visit){
            step(world);
            check(!requests(world),"wind-up updates stay silent");
            check(actor.package_air_blend&&actor.package_air_blend->visits==visit&&
                  actor.package_air_blend->held_samples()==(visit>2?visit-2:0),"windup re-request at frame zero");
            y+=vertical;vertical-=.2f;
            check(actor.package_air_dash_windup&&!actor.package_air_dash_speed&&actor.dash_ticks==turns+1-visit&&
                  close(actor.position[1],y)&&close(actor.vertical_speed,vertical)&&actor.movement_speed==0,
                  "windup keeps carried travel and applies gravity for its turn sector");
        }
        const auto goal=actor.dash_direction;
        check(actor.facing.x*goal.x+actor.facing.z*goal.z>.99999f,"signed turn reaches the captured dash direction");
        step(world);
        check(!requests(world),"active handoff does not replay wind-up sound");
        check(actor.package_air_blend&&actor.package_air_blend->duration==4&&!actor.package_air_blend->visits,
              "drive begins a fresh transition");
        check(!actor.package_air_dash_windup&&actor.package_air_dash_speed&&actor.dash_ticks==31&&
              close(actor.position[1],y)&&close(actor.movement_speed,30)&&close(actor.vertical_speed,-.2f),
              "active entry follows the last windup update at level altitude");
    }
    NativeBattleMvp ledge;
    Ledge terrain;
    check(ledge.start(c,&terrain),"windup ledge fixture starts");
    GamePadState right{};right.dpad_right=true;
    for(unsigned visit=0;visit<24&&ledge.actors()[0].grounded;++visit)step(ledge,right,&terrain);
    step(ledge,right,&terrain);
    const auto& actor=ledge.actors()[0];
    check(!actor.grounded&&actor.package_air_points_used==0&&actor.movement_speed>0,"moving walk-off inlet");
    const auto entry=actor.position;
    const auto inlet_velocity=actor.velocity;
    const f32 vertical=actor.vertical_speed;
    right.l=true;step(ledge,right,&terrain);
    check(actor.position==entry&&actor.package_air_points_used==1,"stationary windup entry seeds an empty counter once");
    step(ledge,{},&terrain);
    check(close(actor.position[0]-entry[0],inlet_velocity.x*.5f)&&close(actor.position[1]-entry[1],vertical*.5f)&&
          close(actor.position[2]-entry[2],inlet_velocity.z*.5f),"windup carries the halved planar and vertical inlet");
    GamePadState jump{};jump.b=true;
    step(ledge,jump,&terrain);
    check(!actor.package_air_dash_windup&&!actor.package_air_blend&&!actor.dash_ticks&&actor.package_air_points_used==2,
          "accepted native relaunch cancels the pending burst");
    BorgGameplayProfile invalid;
    check(!borg_read_gameplay_profile(mover+windup,&invalid,nullptr)&&
          !borg_read_gameplay_profile(mover+"air-dash=0:23|0\nair-dash-drive=31|30|.18|.2|5\n"+windup+windup,&invalid,nullptr),
          "a windup must bind an active burst exactly once");
}

void air_dash_recovery(){
    const std::string drive="air-dash=0:23|0\nair-dash-drive=31|30|0.18|0.2|5\n";
    const std::string recovery="air-dash-recovery=0:25|5|0.99|1|5\n";
    const std::string offset="air-dash-floor-offset=55\n";
    auto c=config(jump_points+policy+drive+recovery+offset);
    c.step_height=10;
    const auto close=[](f32 actual,f32 expected){return std::abs(actual-expected)<.001f;};
    GamePadState right{};right.dpad_right=true;
    GamePadState drift{};drift.dpad_down=true;
    GamePadState jump{};jump.b=true;
    const std::string blends="air-dash-blend=0|4|4|10\n";
    for(int mode=0;mode<9;++mode){
        NativeBattleMvp world;
        Ledge terrain;
        terrain.upper=mode==2||mode==4||mode==7?20.f:mode==3?60.f:300.f;
        auto setup=c;
        if(mode==4)terrain.second_drop=855;
        if(mode==1||mode>=6)setup.packages[0]=load(mover+jump_points+policy+drive+recovery+offset+blends);
        if(mode==7)setup.arena_half=900;
        if(mode==8)setup.air_dashes=2;
        if(mode==5)setup.packages[0]=load(mover+jump_points+policy+drive+recovery+offset+blends+
            "move=charge-move|x|80|any|20|none\n"
            "field=charge-move|1|sphere|90|90|90|30|60|40|190|90|220|120\n"
            "field-follow=charge-move|source\nfield-core-damage=charge-move|enemies|90|10|6\n"
            "move-charge=charge-move|20\n");
        check(world.start(setup,&terrain),"air dash recovery fixture starts");
        const auto& actor=world.actors()[0];
        for(unsigned i=0;i<24&&actor.grounded;++i)step(world,right,&terrain);
        check(!actor.grounded,"recovery fixture walks off the ledge");
        auto dash=right;dash.l=true;
        for(unsigned i=0;i<31;++i){
            step(world,i?right:dash,&terrain);
            if(mode==7&&i==30)break;
            check(actor.package_floor_offset==55&&!actor.grounded&&actor.dash_ticks==31-i,
                  "active dash keeps the lower-lane collider offset");
            if(mode==2&&i>=28)
                check(actor.position[1]==-55&&actor.package_landing_pending==(i==30),
                      "snap without callback holds the active dash until expiry");
        }
        if(mode==7){
            check(actor.package_landing_pending&&actor.package_floor_offset==55&&!actor.dash_ticks&&
                  !actor.package_air_blend,"wall stop releases the clip while preserving the pending plane");
            step(world,{},&terrain);
            check(actor.grounded&&!actor.package_floor_offset,"pending plane survives a blocked dash");
            continue;
        }
        if(mode==4){
            check(actor.package_landing_pending&&actor.position[0]>terrain.second_drop,
                  "last active step leaves the contacted plane");
            step(world,{},&terrain);
            check(!actor.package_landing_pending&&!actor.grounded&&actor.package_air_dash_recovery&&
                  actor.position[1]>-100,"old landing callback cannot teleport the actor to the lower plane");
            continue;
        }
        if(mode==2){
            step(world,{},&terrain);
            check(actor.grounded&&actor.position[1]==0&&!actor.package_floor_offset&&actor.package_air_points_used==1&&
                  !actor.package_air_dash_recovery,"landing clears the offset and cancels recovery before the point reset");
            step(world,{},&terrain);
            check(!actor.package_air_points_used,"resource reset follows landing entry");
            continue;
        }
        auto position=actor.position;
        const auto facing=actor.facing;
        f32 speed=24.6f,vertical=-6.2f;
        for(unsigned i=0;i<(mode==6?11u:7u);++i){
            step(world,drift,&terrain);
            speed*=.99f;
            position[0]+=speed;position[1]+=vertical;position[2]+=5;vertical-=1;
            check(actor.package_air_dash_recovery&&actor.package_air_dash_recovery->frame==i&&
                  !actor.dash_ticks&&actor.facing==facing&&actor.package_floor_offset==55&&
                  close(actor.position[0],position[0])&&close(actor.position[2],position[2])&&
                  close(actor.position[1],std::max(position[1],-55.f))&&close(actor.vertical_speed,vertical),
                   "recovery retains dash momentum, adds drift without turning and switches gravity");
            if(mode==6)check(!actor.package_air_dash_recovery->falling&&actor.package_air_blend&&
                actor.package_air_blend->visits==i&&actor.package_air_blend->held_samples()==(i>4?i-4:0),
                "recovery holds the target and waits one full visit past frame five");
            if(mode==1){
                step(world,jump,&terrain);
                check(!actor.package_air_dash_recovery&&!actor.package_air_blend&&!actor.package_floor_offset&&actor.package_air_points_used==2,
                      "relaunch cancels recovery and resets its height");
                break;
            }
            if(mode==8&&i==1){
                step(world,dash,&terrain);
                check(!actor.package_air_dash_recovery&&actor.dash_ticks==31&&actor.package_air_blend&&
                      !actor.package_air_blend->visits,"a new drive replaces the in-progress recovery blend");
                break;
            }
            if(mode==5){
                const std::array<GamePadState,kBattleMvpMaxActors> pads{};
                std::array<BorgBattleInputs,kBattleMvpMaxActors> commands{};
                commands[0].pressed=BorgBattleInputs::x;
                check(world.step_roster(pads,commands,false,&terrain)&&actor.dash_ticks==20&&
                       !actor.package_air_dash_recovery&&!actor.package_air_blend&&!actor.package_floor_offset&&!actor.package_landing_pending,
                      "accepted charge takes complete ownership of the airborne burst");
                step(world,{},&terrain);
                check(actor.dash_ticks==19&&!actor.package_air_dash_recovery,"old momentum cannot resume during charge");
                break;
            }
            if(mode==3&&position[1]<=-55){
                check(actor.package_landing_pending&&!actor.grounded,"recovery requests landing at the offset plane");
                step(world,{},&terrain);
                check(actor.grounded&&!actor.package_air_dash_recovery&&actor.position[1]==0,
                      "recovery landing entry restores the standing root");
                break;
            }
        }
        if(!mode||mode==6){
            step(world,{},&terrain);
            if(mode==6)check(actor.package_air_blend&&actor.package_air_blend->duration==10&&
                             !actor.package_air_blend->visits,"momentum fall has a distinct transition");
            check(actor.package_air_dash_recovery&&actor.package_air_dash_recovery->falling&&
                  !actor.package_floor_offset&&!actor.grounded&&close(actor.movement_speed,speed*.99f)&&
                  close(actor.vertical_speed,vertical-1),"fall clears the offset but preserves gravity and momentum");
            for(unsigned i=0;i<40&&!actor.package_landing_pending;++i)step(world,{},&terrain);
            check(actor.package_landing_pending&&actor.position[1]==0&&!actor.grounded,"fall selects landing on contact");
            step(world,{},&terrain);
            check(actor.grounded&&!actor.package_air_dash_recovery&&!actor.package_air_blend,
                  "landing entry terminates the carried fall and its transition");
        }
    }
    BorgGameplayProfile invalid;
    for(const auto& rows:{blends,drive+blends,drive+recovery+blends+blends,
            drive+"air-dash-blend=0|0|0|0\n",drive+"air-dash-blend=0|61|0|0\n",
            drive+"air-dash-blend=2|4|0|0\n",drive+"air-dash-blend=0|4|0|2\n",
            drive+"air-dash-blend=0|4|0\n"})
        check(!borg_read_gameplay_profile(mover+rows,&invalid,nullptr),"invalid or unowned air transition");
    for(const auto& rules:std::array{recovery,drive+offset,drive+recovery+recovery,drive+recovery+offset+offset,
            drive+"air-dash-recovery=0:25|5|1.1|1|5\n",drive+recovery+"air-dash-floor-offset=-1\n"})
        check(!borg_read_gameplay_profile(mover+rules,&invalid,nullptr),"invalid recovery/offset accepted");
}

void timed_air_dash(){
    const std::string drive="air-dash=0:23|0\nair-dash-drive=31|30|0.05|0.07|hold:9\n";
    const std::string windup="air-dash-windup=0:14|0.5|5|6|7|8|9\n";
    const std::string turn="air-dash-turn=0.02\n";
    const std::string recovery="air-dash-recovery=0:23|10:34|0.99|0.8|6\n";
    const auto c=config(jump_points+policy+drive+windup+turn+recovery+"air-dash-blend=4|5|0|10\n");
    const auto& p=*c.packages[0];
    check(p.air_dash_drive->hold_frame==9&&p.air_dash_recovery->start_frame==10&&p.air_dash_turn==.02f,
          "timed drive holds the frame preceding its recovery range");
    Ledge terrain;terrain.upper=600;
    GamePadState right{};right.dpad_right=true;
    GamePadState down{};down.dpad_down=true;
    for(bool cancel:{false,true}){
        NativeBattleMvp world;
        check(world.start(c,&terrain),"timed dash starts");
        const auto& a=world.actors()[0];
        for(unsigned i=0;i<24&&a.grounded;++i)step(world,right,&terrain);
        auto dash=right;dash.l=true;step(world,dash,&terrain);
        check(bool(a.package_air_dash_windup),"accepted timed wind-up");
        while(a.dash_ticks>1)step(world,{},&terrain);
        s16 body=a.package_air_dash_windup->turn.body72;
        for(unsigned i=0;i<31;++i){
            // +Z input is heading zero. No input after two visits.
            if(i<2)body=s16(body+int(-body*.02f));
            step(world,i<2?down:GamePadState{},&terrain);
            check(a.package_air_dash_turn&&a.package_air_dash_turn->body72==body&&
                  a.dash_ticks==31-i&&a.facing==a.dash_direction&&
                  std::abs(a.movement_speed-(30-.05f*i))<.001f,
                  "active correction truncates each signed step and keeps neutral travel");
            if(cancel){
                GamePadState jump{};jump.b=true;step(world,jump,&terrain);
                check(!a.package_air_dash_turn&&!a.package_air_dash_speed&&!a.dash_ticks,"relaunch releases turn");
                break;
            }
        }
        if(cancel)continue;
        const auto heading=a.facing;
        for(unsigned age=0;age<26;++age){
            step(world,{},&terrain);
            check(a.package_air_dash_recovery&&!a.package_air_dash_recovery->falling&&
                  a.package_air_dash_recovery->frame==age&&!a.package_air_dash_turn&&a.facing==heading,
                  "recovery 10..34 and one terminal wait retain the outgoing heading");
        }
        step(world,{},&terrain);
        check(a.package_air_dash_recovery&&a.package_air_dash_recovery->falling&&a.package_air_blend&&
              !a.package_air_blend->visits,"fall starts at recovery age 26");
    }
    NativeBattleMvp rotated;
    check(rotated.start(config(jump_points+policy+drive+windup+turn+recovery+
          "ground-walk=6|5.5|5|4.5|4|11|0.038|11|19|clear\nwalk-stick=30\n")),"local steering fixture");
    GamePadState jump{};jump.b=true;
    step(rotated,jump);step(rotated);
    down.l=true;step(rotated,down);
    const auto& actor=rotated.actors()[0];
    for(unsigned i=0;i<6;++i)step(rotated);
    check(actor.package_air_dash_turn&&actor.package_air_dash_turn->body72==0,"forward active heading");
    const NativeBorgMovementFrame camera{{1,0},{0,1}};
    std::array<GamePadState,kBattleMvpMaxActors> pads{};
    const std::array<BorgBattleInputs,kBattleMvpMaxActors> commands{};
    pads[0].stick_x=29;
    check(rotated.step_roster(pads,commands,false,nullptr,{},&camera)&&actor.package_air_dash_turn->body72==0,
          "camera turn and subthreshold stick leave body unchanged");
    pads[0]={};pads[0].dpad_up=true;
    check(rotated.step_roster(pads,commands,false,nullptr,{},&camera)&&actor.package_air_dash_turn->body72==327,
          "rotated forward input turns only two percent of a quarter turn");
    BorgGameplayProfile invalid;
    for(const auto& rows:{drive+turn,drive+windup+turn+turn,drive+windup+"air-dash-turn=1.01\n",
                          drive+"air-dash-recovery=0:23|34:34|0.99|0.8|6\n",
                          drive+"air-dash-recovery=0:23|35:34|0.99|0.8|6\n",
                          drive+"air-dash-recovery=0:23|2:3:4|0.99|0.8|6\n",
                          std::string("air-dash=0:23|10\nair-dash-drive=31|30|0.05|0.07|hold:9\n"),
                          std::string("air-dash=0:23|0\nair-dash-drive=31|30|0.05|0.07|hold:601\n")})
        check(!borg_read_gameplay_profile(mover+rows,&invalid,nullptr),"invalid turn, hold or recovery range");
}

void air_recovery_followup(){
    const std::string drive="air-dash=0:23|0\nair-dash-drive=31|20|0.05|0.1|hold:20\n";
    const std::string windup="air-dash-windup=0:23@5|0.5|5|6|7|8|9\n";
    const std::string recovery="air-dash-recovery=0:25|14|0.99|0.7|6\n";
    const std::string blend="air-dash-blend=5|0|0|10\n";
    const std::string follow="air-dash-recovery-followup=1|20\n";
    const auto c=config(jump_points+policy+drive+windup+recovery+blend+follow);
    Ledge terrain;terrain.upper=1200;
    GamePadState right{};right.dpad_right=true;
    for(bool interrupt:{false,true}){
        NativeBattleMvp world;
        check(world.start(c,&terrain),"two-clip dash recovery fixture");
        const auto& a=world.actors()[0];
        for(unsigned i=0;i<24&&a.grounded;++i)step(world,right,&terrain);
        auto dash=right;dash.l=true;step(world,dash,&terrain);
        for(unsigned i=0;i<10&&a.package_air_dash_windup;++i)step(world,{},&terrain);
        check(a.dash_ticks==31&&a.package_air_dash_speed,"active phase after elapsed wait");
        for(unsigned i=0;i<30;++i)step(world,{},&terrain);
        f32 speed=18.5f;
        for(unsigned age=0;age<38;++age){
            step(world,{},&terrain);
            speed*=.99f;
            const auto& r=a.package_air_dash_recovery;
            check(r&&!r->falling&&r->frame==age&&r->following==(age>=15)&&
                  std::abs(r->speed-speed)<.001f,"followup keeps recovery age and momentum");
            if(age<15)check(!a.package_air_blend,"initial recovery runs through frame 14");
            else check(a.package_air_blend&&a.package_air_blend->duration==20&&
                       a.package_air_blend->visits==age-15,"second request starts on the nonterminal wait visit");
            if(interrupt&&age==17){
                GamePadState jump{};jump.b=true;
                step(world,jump,&terrain);
                check(!a.package_air_dash_recovery&&!a.package_air_blend&&a.package_air_points_used==2,
                      "relaunch releases the followup clock");
                break;
            }
        }
        if(interrupt)continue;
        step(world,{},&terrain);
        check(a.package_air_dash_recovery&&a.package_air_dash_recovery->falling&&
              !a.package_air_dash_recovery->following&&a.package_air_blend&&
              a.package_air_blend->duration==10&&!a.package_air_blend->visits,
              "terminal wait starts a distinct fall request at age 38");
    }
    BorgGameplayProfile bad;
    for(const auto& rows:{drive+blend+follow,drive+recovery+follow,drive+recovery+blend+follow+follow,
            drive+recovery+blend+"air-dash-recovery-followup=1|0\n",
            drive+recovery+blend+"air-dash-recovery-followup=121|20\n",
            drive+windup,drive+windup+"air-dash-blend=6|0|0|0\n",
            drive+"air-dash-windup=0:23@0|0.5|5|6|7|8|9\n"+blend+recovery})
        check(!borg_read_gameplay_profile(mover+rows,&bad,nullptr),"unowned or invalid second recovery and windup waits");
}

void metered_air(){
    const std::string meter="air-meter=10000|0|2000|200|100|450|100\n";
    const std::string lift="metered-lift=4|4|0.4|4096|0.05|6|5|15|30|0.98|0.8|20|11|13|15|17|19\n";
    const std::string clips="metered-lift-clips=0:6|4|0:7|0:8|1|15|25\n";
    const std::string paired="metered-relaunch-clips=0:14|1|10|5|15|9\n";
    const std::string dash="air-dash=0:23|0\nair-dash-drive=31|30|0.05|0.05|hold:36\n"
        "air-dash-windup=0:14|0.5|5|6|7|8|9\nair-dash-turn=0.02\n"
        "air-dash-recovery=0:24|1|0.99|0.6|3\nair-dash-blend=10|8|40|40\n";
    const auto c=config(meter+lift+clips+dash);
    GamePadState jump{};jump.b=true;
    GamePadState right{};right.dpad_right=true;
    auto burst=right;burst.l=true;
    const auto close=[](f32 x,f32 y){return std::abs(x-y)<.001f;};
    NativeBattleMvp world;
    check(world.start(c),"metered takeoff starts");
    const auto& actor=world.actors()[0];
    const auto& fuel=actor.package_air_meter;
    check(borg_mobility_hud(*c.packages[0],actor)==BorgMobilityHud{BorgMobilityKind::Flight,10000,10000},
          "meter initialized independently of jump counts");
    for(int n=0;n<6;++n){
        step(world,jump);
        check(actor.grounded&&actor.takeoff_ticks==unsigned(6-n)&&actor.position[1]==0&&fuel.value736==10000,
              "ground takeoff through old-frame wait costs no fuel");
    }
    step(world,jump);
    check(!actor.grounded&&actor.package_lift&&actor.position[1]==4&&close(actor.vertical_speed,4.4f)&&
          fuel.value736==9800,"first lift pays slot zero and moves before acceleration");
    step(world,jump);
    check(close(actor.position[1],8.4f)&&close(actor.vertical_speed,4.8f)&&fuel.value736==9700,
          "held lift pays slot one");
    step(world);
    check(actor.package_lift->falling&&actor.package_air_blend->duration==15&&fuel.value736==9700,
          "release selects fall without an extra debit");
    step(world,jump);
    check(actor.package_lift->falling&&fuel.value736==9700,"early relaunch held off by the prior ready latch");
    for(unsigned n=0;n<60&&!actor.grounded;++n)step(world);
    check(actor.grounded&&!actor.package_lift&&!actor.package_air_blend&&fuel.value736==9700,
          "landing releases the lift without immediate refill");
    step(world);
    check(fuel.value736==10000,"first subsequent grounded update refills up to capacity");
    for(unsigned attempt:{20u,21u}){
        check(world.start(c),"fall readiness fixture");
        for(unsigned n=0;n<7;++n)step(world,jump);
        for(unsigned age=1;age<attempt;++age)step(world,age<12?jump:GamePadState{});
        const auto left=fuel.value736;
        step(world,jump);
        check(actor.package_lift&&actor.package_lift->relaunch==(attempt==21)&&
              fuel.value736==left-(attempt==21?200:0),"fall publishes readiness after its timer reaches zero");
    }
    for(unsigned held:{2u,13u,20u}){
        check(world.start(config(meter+lift+clips+dash+paired)),"paired relaunch fixture");
        for(unsigned i=0;i<30;++i)step(world,jump);
        step(world);
        const auto left=fuel.value736;
        for(unsigned age=0;age<held;++age){
            step(world,jump);
            const auto stage=age<12?1u:age==12?2u:3u;
            check(actor.package_lift&&actor.package_lift->relaunch&&actor.package_lift->age==age&&
                  actor.package_lift->stages.lower_stage==stage&&actor.package_lift->stages.upper_stage==stage&&
                  actor.package_air_blend&&actor.package_air_blend->duration==(age<13?10u:5u)&&
                  actor.package_air_blend->visits==(age<13?age:age-13)&&fuel.value736==int(left)-200-100*int(age),
                  "both requests advance after the old-frame wait with one debit per lower visit");
        }
        const auto remaining=fuel.value736;
        for(unsigned age=0;age<29;++age){
            step(world);
            check(actor.package_lift&&actor.package_lift->falling&&!actor.package_lift->stages.lower_stage&&
                  !actor.package_lift->stages.upper_stage&&actor.package_lift->tail==(age>=17)&&
                  actor.package_air_blend&&actor.package_air_blend->duration==(age<17?15u:9u)&&
                  actor.package_air_blend->visits==(age<17?age:age-17)&&fuel.value736==remaining,
                  "release discards both latches and uses the relaunch fall continuation");
        }
    }
    {
        check(world.start(c),"directed lift fixture");
        auto steer=jump;steer.dpad_right=true;
        for(unsigned n=0;n<7;++n)step(world,steer);
        check(actor.package_lift&&actor.package_lift->turn.body72==0&&actor.package_lift->travel==16384&&
              close(actor.velocity.x,6)&&close(actor.package_lift->speed,5),
              "entry moves along the chosen heading before positive acceleration clamps speed");
        step(world,jump);
        check(actor.package_lift->turn.body72==16384/15&&close(actor.velocity.x,5),
              "initial turn retains travel despite released stick");
        for(unsigned i=0;i<15;++i)step(world,jump);
        check(actor.package_lift->turn.body72==16384&&!actor.package_lift->turning&&close(actor.velocity.x,5),
              "signed turn consumes the residual before steering");
        step(world,jump);
        check(close(actor.velocity.x,4.9f)&&close(actor.package_lift->speed,4.9f),
              "neutral damping applies before displacement");
    }
    for(unsigned attack:{1u,4u}){
        auto setup=c;setup.spawn[1]={0,100};
        check(world.start(setup),"metered hit interruption fixture");
        for(unsigned n=1;n<=attack+4;++n){
            std::array<GamePadState,kBattleMvpMaxActors> pads{};
            std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{};
            pads[0].b=n<8;
            if(n==attack)inputs[1].pressed=inputs[1].held=BorgBattleInputs::b;
            check(world.step_roster(pads,inputs,false),"incoming melee");
        }
        check(actor.hit_flash&&actor.health==168&&(attack==1?bool(actor.takeoff_ticks):bool(actor.package_lift)),
              "incoming hit overlaps takeoff or airborne fall");
        const auto left=fuel.value736;
        step(world,jump);
        check(!actor.takeoff_ticks&&!actor.package_lift&&!actor.package_air_blend&&fuel.value736==left,
              "interruption cancels takeoff or fall without readmitting a fresh lift");
    }
    {
        Ledge terrain;
        check(world.start(c,&terrain),"negative relaunch snap fixture");
        for(unsigned n=0;n<24&&actor.grounded;++n)step(world,right,&terrain);
        for(unsigned n=0;n<19;++n)step(world,{},&terrain);
        const auto previous=actor.vertical_speed;
        step(world,jump,&terrain);
        check(actor.package_lift&&actor.package_lift->relaunch&&!actor.grounded&&!actor.package_landing_pending&&
              actor.position[1]==0&&actor.vertical_speed<0&&close(actor.vertical_speed,(previous+4.4f)*.8f),
              "descending relaunch damps after acceleration and flat snap without a landing callback");
    }
    check(world.start(c),"held lift restart");
    for(int n=0;n<105;++n)step(world,jump);
    check(!fuel.value736&&actor.package_lift&&!actor.package_lift->falling&&actor.vertical_speed==15,
          "held lift saturates the rising speed and integrates the depleting visit");
    step(world,jump);
    check(actor.package_lift->falling,"zero fuel releases lift before the next debit");
    step(world,burst);
    check(!actor.dash_ticks&&!actor.package_air_dash_windup,"empty meter refuses dash");
    for(unsigned n=0;n<200&&!actor.grounded;++n)step(world);
    check(actor.grounded&&!fuel.value736,"long fall reaches ground without replenishment");
    for(int n=1;n<=5;++n){
        step(world);check(fuel.value736==n*2000,"ground refill increments");
    }
    for(int mode=0;mode<5;++mode){
        auto setup=c;setup.arena_half=6000;
        Ledge terrain;terrain.upper=1000;terrain.second_drop=5500;
        if(mode==0)setup.air_dashes=2;
        if(mode==2)setup.packages[0]=load(mover+"air-meter=800|0|200|200|100|450|100\n"+lift+clips+dash);
        if(mode==3)setup.packages[0]=load(mover+"air-meter=450|0|200|200|100|450|100\n"+lift+clips+dash);
        if(mode==4){
            terrain.upper=20;setup.step_height=5;
            setup.packages[0]=load(mover+"air-meter=3550|0|200|200|100|450|100\n"+lift+clips+dash);
        }
        const int capacity=setup.packages[0]->air_meter->capacity;
        check(world.start(setup,&terrain),"metered ledge fixture");
        for(unsigned n=0;n<24&&actor.grounded;++n)step(world,right,&terrain);
        check(!actor.grounded&&fuel.value736==capacity,"ledge keeps full fuel");
        step(world,burst,&terrain);
        check(actor.package_air_dash_windup&&fuel.value736==capacity,"windup entry has no charge");
        while(actor.dash_ticks>1){
            step(world,right,&terrain);
            check(fuel.value736==capacity-(actor.dash_ticks==1?450:0),"handoff paid only on final windup visit");
        }
        const unsigned visits=mode==3?1:mode==2?4:mode==1?35:31;
        for(unsigned n=0;n<visits;++n){
            step(world,mode==0?GamePadState{}:right,&terrain);
            check(actor.package_air_dash_speed&&close(actor.movement_speed,30-.05f*std::min(n,30u))&&
                  fuel.value736==std::max(0,capacity-450-int(n+1)*100),
                  "active spends before travel, speed holds after release opens");
        }
        const auto remaining=fuel.value736;
        if(mode==1){
            const auto old=actor.vertical_speed;
            step(world,jump,&terrain);
            check(actor.package_lift&&actor.package_lift->relaunch&&!actor.package_air_dash_speed&&
                  !actor.package_air_dash_recovery&&fuel.value736==remaining-200&&
                  close(actor.vertical_speed,old+4.4f),"relaunch beats release and adds to vertical velocity");
        }else if(mode==4){
            check(!remaining&&actor.position[1]==0&&!actor.package_landing_pending,
                  "depletion at expiry clears landing callback before contact");
            step(world,{},&terrain);
            check(actor.package_air_dash_recovery&&actor.package_landing_pending&&!actor.grounded,
                  "recovery reinstalls the callback and requests landing");
            step(world,{},&terrain);
            check(actor.grounded&&!actor.package_air_dash_recovery&&!fuel.value736,"landing precedes refill");
        }else{
            step(world,{},&terrain);
            check(actor.package_air_dash_recovery&&!actor.dash_ticks&&fuel.value736==remaining,
                  "direction release or depletion selects recovery without further charge");
            if(mode==0){
                GamePadState drift{};drift.dpad_down=true;
                step(world,drift,&terrain);
                const auto speed=actor.package_air_dash_recovery->speed;
                const auto heading=actor.dash_direction;
                check(close(actor.velocity.z,heading.z*speed+3),"recovery adds the independent drift");
                step(world,burst,&terrain);
                check(actor.package_air_dash_windup&&close(actor.package_air_dash_windup->travel.x,heading.x*speed*.5f)&&
                      close(actor.package_air_dash_windup->travel.z,heading.z*speed*.5f),"new windup excludes recovery stick drift");
            }else{
                f32 speed=30-.05f*visits;
                for(unsigned age=0;age<=44;++age){
                    if(age)step(world,{},&terrain);
                    speed*=.99f;
                    check(close(actor.movement_speed,speed),"early depletion retains loss through recovery only");
                    if(age<43)speed-=.05f;
                }
            }
        }
    }
    BorgGameplayProfile bad;
    for(const auto& text:{meter+dash,lift+clips+dash,meter+lift+dash,meter+lift+clips,paired,
                         meter+lift+clips+dash+paired+paired,
                         meter+lift+clips+dash+"metered-relaunch-clips=0:14|1|0|5|15|9\n",
                         meter+lift+clips+dash+meter,meter+lift+clips+dash+jump_points,
                         meter+lift+clips+dash+"air-action-budget=5\n",meter+lift+clips+dash+"air-dash-floor-offset=5\n",
                         lift+clips+dash+"air-meter=10000|0|2000|200|100|450|0\n"})
        check(!borg_read_gameplay_profile(mover+text,&bad,nullptr),"incomplete, duplicate or conflicting air meter");
}

void installed_p125(){
    const auto peer=load(mover);
    constexpr std::array hp{150u,180u,180u};
    for(unsigned i=0;i<hp.size();++i)for(bool counted:{false,true}){
        std::array<u8,4> header{};
        check(std::fread(header.data(),1,header.size(),stdin)==header.size(),"bounded installed profile prefix");
        const unsigned length=unsigned(header[0])*16777216+unsigned(header[1])*65536+unsigned(header[2])*256+header[3];
        check(length&&length<=kBorgGameplayBytes,"bounded installed profile length");
        std::string text(length,'\0');
        check(std::fread(text.data(),1,text.size(),stdin)==text.size(),"complete installed profile");
        const auto p=load(text);
        check(p->variant=="normal"&&p->movement==BorgBattleMovement::Grounded&&p->health==hp[i]&&
              p->air_jump_points==(counted?3u:0u)&&p->air_action_budget==(counted?0u:3u)&&
              p->air_dash_seeds_point==counted&&p->air_points_reset_next_grounded==counted&&
              !p->flight_ticks&&!p->cruise&&!p->air_dash_disabled,"installed p125 has only the scoped point policy");
        BattleMvpConfig config;
        config.packages={p,peer};config.spawn={BattlePoint{0,0},BattlePoint{0,800}};
        std::printf("native-p125-profile: %u %u\n",i,unsigned(counted));
        jumps_and_landing(counted,&config);
    }
    check(std::getc(stdin)==EOF&&!std::ferror(stdin),"exact installed p125 profile extent");
}
} // namespace

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--p125-installed"){installed_p125();return 0;}
    check(argc==1,"expected no arguments or bounded p125 profiles");
    refuse();
    timed_air_dash();
    air_recovery_followup();
    metered_air();
    jumps_and_landing(false);
    jumps_and_landing(true);
    ledge_dash(false);
    ledge_dash(true);
    ground_dash_does_not_seed();
    active_air_dash_drive();
    air_dash_windup();
    air_dash_recovery();
}
