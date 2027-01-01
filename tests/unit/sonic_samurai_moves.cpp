#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "engine/gameplay/borg_gameplay.hpp"
#include "engine/gameplay/borg_shot_aim.hpp"
#include "engine/gameplay/borg_shot_travel.hpp"
#include "engine/gameplay/borg_step_dash.hpp"
#include "engine/gameplay/borg_swing.hpp"
#include "engine/gameplay/battle_strike_ring.hpp"

namespace {
using namespace gf;
unsigned checks=0;
void check(bool ok,const char* why){
    ++checks;
    if(!ok){std::fprintf(stderr,"Sonic Samurai moves: %s\n",why);std::abort();}
}
const char* profile_text=R"(GFBORG-GAMEPLAY 1
variant=normal
health=250
movement=grounded-v1|4.58|13|15
rig-prefix=visual/body.prefix
pose-profile=visual/body.pose
idle=0:0
walk=0:1
air=0:24
dash=0:2
stock=shot-stock|5|300
stock-clock=shot-stock|add-on-debit
projectile=shinkuu-giri|shuriken|1|20|0|0|0|20|600|30|stop-on-stage
projectile-speed-ramp=shinkuu-giri|4|80
socket-guidance=shinkuu-giri|3|4|200|5500|warn
socket-retirement=shinkuu-giri|2
flight-capsule=shinkuu-giri|-100|-60|0|100|60|0|20
flight-capsule=shinkuu-giri|100|-60|0|-100|60|0|20
projectile-heading-record=shinkuu-giri|3|100
projectile-team-material=shinkuu-giri|0|1
origin=shinkuu-giri|1|0|50|150|fixed
launch-heading=shinkuu-giri|socket
pose-segment=shinkuu-giri|0|3:0|0|hold|5
pose-segment=shinkuu-giri|17|3:11|0
pose-segment=shinkuu-giri|37|3:22|0
move=shinkuu-giri|b|5|grounded|61|3:0
full-body-action=shinkuu-giri
shot-aim=shinkuu-giri|1|3072|0.9
shot-phases=shinkuu-giri|20|11|19|23|60|8|0.8|0.95
shot-travel=shinkuu-giri|1|1|1|40|175
release=shinkuu-giri|23|shot-stock|1|shinkuu-giri
reaction-mode=shinkuu-giri|2
reaction-offset=shinkuu-giri|0|24
slash-arc=shinkuu-giri|17|31|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
slash-arc=shinkuu-giri|17|31|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
pose-segment=shinkuu-giri-air|0|3:0|0|hold|5
pose-segment=shinkuu-giri-air|17|3:11|0
pose-segment=shinkuu-giri-air|37|3:22|0
move=shinkuu-giri-air|b|4|airborne|61|3:0
full-body-action=shinkuu-giri-air
shot-aim=shinkuu-giri-air|1|3072|0.9
shot-phases=shinkuu-giri-air|20|11|19|23|60|8|0.8|0.95
shot-travel=shinkuu-giri-air|1|1|1|40|175
release=shinkuu-giri-air|23|shot-stock|1|shinkuu-giri
reaction-mode=shinkuu-giri-air|2
reaction-offset=shinkuu-giri-air|0|24
slash-arc=shinkuu-giri-air|17|31|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
slash-arc=shinkuu-giri-air|17|31|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
move=opening-slash|b|20|grounded|57|1:1
range=opening-slash|1000
melee=opening-slash|11|16|185|40|60|80|30
reaction-mode=opening-slash|4
reaction-offset=opening-slash|0|24
combo-next=opening-slash|nitoryu-2|19
full-body-action=opening-slash
chain-strike=opening-slash|2560|60|20|2.5|1|50|150|0.92|0.8|0|0
swing-volume=opening-slash|11|16|capsule|11|0|0|5|0|0|185|20
swing-volume=opening-slash|11|13|sphere|0|0|60|50|0|0|0|80
swing-volume=opening-slash|11|13|sphere|0|0|60|150|0|0|0|80
slash-arc=opening-slash|10|19|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
move=nitoryu-2|b|19|grounded|59|1:2
chain-only=nitoryu-2
range=nitoryu-2|1000
full-body-action=nitoryu-2
chain-strike=nitoryu-2|2560|0|20|2.5|1|50|150|0.92|0.8|0|0
swing-volume=nitoryu-2|17|22|capsule|11|0|0|5|0|0|185|20
swing-volume=nitoryu-2|17|20|sphere|0|0|60|60|0|0|0|80
swing-volume=nitoryu-2|17|20|sphere|0|0|60|180|0|0|0|80
melee=nitoryu-2|17|22|185|40|60|80|30
reaction-mode=nitoryu-2|4
reaction-offset=nitoryu-2|0|24
combo-next=nitoryu-2|nitoryu-3|27
slash-arc=nitoryu-2|11|27|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
move=nitoryu-3|b|18|grounded|79|1:3
chain-only=nitoryu-3
range=nitoryu-3|1000
full-body-action=nitoryu-3
chain-strike=nitoryu-3|2560|0|20|2.5|1|50|150|0.92|0.8|44|28
swing-volume=nitoryu-3|22|30|capsule|11|0|0|5|0|0|185|20
swing-volume=nitoryu-3|38|44|capsule|7|0|0|5|0|0|185|20
swing-volume=nitoryu-3|22|25|sphere|0|0|100|100|0|0|0|120
swing-volume=nitoryu-3|38|42|sphere|0|0|100|100|0|0|0|120
melee=nitoryu-3|22|30|185|40|60|80|30
melee-window=nitoryu-3|38|44|185|40|60|80|30
reaction-mode=nitoryu-3|4
reaction-offset=nitoryu-3|0|24
slash-arc=nitoryu-3|11|27|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
slash-arc=nitoryu-3|35|43|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
move=x-musou|x|30|grounded|121|4:0
pose-segment=x-musou|0|4:0|0|hold|6
pose-segment=x-musou|20|4:1|0
pose-segment=x-musou|77|4:2|0|advance|2
melee-sphere=x-musou|25|35|100|40|100|80
attached-swing=x-musou|10|audio/hit.pcm
reaction-mode=x-musou|4
reaction-offset=x-musou|0|64
full-body-action=x-musou
rush=x-musou|27|20|100|30|0.5|60|0.25|3|0.9|21|14.0625|0.95
rush-aim=x-musou|1|1000|momentum
rush-rest=x-musou|22|42|0.8|4
rush-flash=x-musou|30|255|255|255
rush-pass-bodies=x-musou
swing-volume=x-musou|25|35|placed-sphere|1|0|0|0|0|0|0|100
swing-volume=x-musou|25|35|placed-sphere|1|0|0|-200|0|0|0|100
slash-arc=x-musou|25|39|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0
slash-arc=x-musou|25|39|7|7.6|-3.4|204.2|-6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0
move=x-musou-air|x|29|airborne|121|4:3
pose-segment=x-musou-air|0|4:3|0|hold|6
pose-segment=x-musou-air|20|4:4|0
pose-segment=x-musou-air|77|4:2|0|advance|2
melee-sphere=x-musou-air|25|35|100|40|100|80
attached-swing=x-musou-air|10|none
reaction-mode=x-musou-air|4
reaction-offset=x-musou-air|0|64
full-body-action=x-musou-air
rush=x-musou-air|27|20|100|30|0.5|60|0.25|3|0.9|21|14.0625|0.95
rush-aim=x-musou-air|1|1000|momentum
rush-rest=x-musou-air|22|42|0.8|4
rush-flash=x-musou-air|30|255|255|255
rush-pass-bodies=x-musou-air
swing-volume=x-musou-air|25|35|placed-sphere|1|0|0|0|0|0|0|100
swing-volume=x-musou-air|25|35|placed-sphere|1|0|0|-200|0|0|0|100
slash-arc=x-musou-air|25|39|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0
slash-arc=x-musou-air|25|39|7|7.6|-3.4|204.2|-6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0
move=nitoryu-air|b|17|airborne|67|1:6
full-body-action=nitoryu-air
range=nitoryu-air|1000
pose-segment=nitoryu-air|0|1:6|0|hold|5
pose-segment=nitoryu-air|51|0:24|0|hold|15
air-strike=nitoryu-air|3|2560|60|20|50|150|0.25|0.92|0.95|8|27|40|0.8|40|175|1
melee=nitoryu-air|17|20|185|40|60|80|30
melee-window=nitoryu-air|29|33|185|40|60|80|30
swing-volume=nitoryu-air|29|33|capsule|11|0|0|5|0|0|185|20
swing-volume=nitoryu-air|17|20|capsule|7|0|0|5|0|0|185|20
swing-volume=nitoryu-air|17|20|sphere|0|0|80|60|0|0|0|90
swing-volume=nitoryu-air|29|31|sphere|0|0|80|80|0|0|0|110
reaction-mode=nitoryu-air|4
reaction-offset=nitoryu-air|0|24
slash-arc=nitoryu-air|14|22|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
slash-arc=nitoryu-air|28|39|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
landing-clip=0:9
landing-sequence=24
move=nitoryu-land|b|21|grounded|49|1:14
full-body-action=nitoryu-land
range=nitoryu-land|1000
landing-strike=nitoryu-land|2560|60|20|2.5|1|50|150|0.95|0.5|13|18|-0.125
melee=nitoryu-land|12|14|185|40|60|80|30
reaction-mode=nitoryu-land|4
reaction-offset=nitoryu-land|0|32
slash-arc=nitoryu-land|7|19|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
swing-volume=nitoryu-land|12|14|capsule|7|0|0|5|0|0|185|20
swing-volume=nitoryu-land|12|13|sphere|0|0|60|60|0|0|0|80
swing-volume=nitoryu-land|12|13|sphere|0|0|60|170|0|0|0|80
ground-drive=6|11|20
dash-back=0:3
dash-left=0:4
dash-right=0:5
ground-dash-timing=forward|15|10|0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
ground-dash-timing=back|15|10|0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
ground-dash-timing=left|15|10|0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
ground-dash-timing=right|15|10|0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
step-dash=31|400|2000|30|20|0.2
move=nitoryu-step|b|22|grounded|74|1:18
range=nitoryu-step|1000
full-body-action=nitoryu-step
pose-segment=nitoryu-step|0|1:18|0|advance|4
pose-segment=nitoryu-step|21|1:18|20
step-strike=nitoryu-step|2560|60|20|20|500|40|0.98|20|0.15|10|11|26
melee=nitoryu-step|11|20|220|30|0|90|8
reaction-mode=nitoryu-step|4
reaction-offset=nitoryu-step|0|24
swing-volume=nitoryu-step|11|20|capsule|7|10|0|0|10|0|220|30|6
swing-volume=nitoryu-step|11|20|capsule|11|10|0|0|10|0|220|30|6
swing-volume=nitoryu-step|11|20|sphere|1|0|0|0|0|0|0|90|6
slash-arc=nitoryu-step|10|20|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
slash-arc=nitoryu-step|10|20|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
)";
}
int main(){
    BorgGameplayProfile p;std::string error;
    if(!borg_read_gameplay_profile(profile_text,&p,&error)){
        std::fprintf(stderr,"Sonic Samurai moves: profile parse: %s\n",error.c_str());
        std::abort();
    }
    check(p.moves.size()==10,"ten declared moves");
    const auto move_index=[&](std::string_view name){
        for(unsigned i=0;i<p.moves.size();++i)if(p.moves[i].id==name)return i;
        return unsigned(p.moves.size());
    };
    const auto shot=move_index("shinkuu-giri"),shot_air=move_index("shinkuu-giri-air");
    const auto opening=move_index("opening-slash"),n2=move_index("nitoryu-2"),n3=move_index("nitoryu-3");
    const auto x=move_index("x-musou"),x_air=move_index("x-musou-air");
    const auto air=move_index("nitoryu-air");
    const auto landing=move_index("nitoryu-land");
    const auto step=move_index("nitoryu-step");
    check(shot<10&&shot_air<10&&opening<10&&n2<10&&n3<10&&x<10&&x_air<10&&air<10&&landing<10&&step<10,
          "all move identities");
    check(p.moves[opening].combo_next&&p.moves[opening].combo_next->next==u8(n2)&&p.moves[opening].combo_next->open==19&&
          !p.moves[opening].combo_next->requires_hit&&
          p.moves[n2].combo_next&&p.moves[n2].combo_next->next==u8(n3)&&p.moves[n2].combo_next->open==27&&
          !p.moves[n2].combo_next->requires_hit&&!p.moves[n3].combo_next&&p.moves[n2].chain_only&&p.moves[n3].chain_only&&
          !p.moves[opening].chain_only&&p.moves[opening].entry_range==1000&&
          p.moves[opening].chain_strike&&p.moves[n2].chain_strike&&p.moves[n3].chain_strike&&
          p.moves[opening].chain_strike->cap==50&&p.moves[n3].chain_strike->renew==28&&
          p.moves[opening].chain_strike->near_reach==150&&p.moves[opening].melee->volumes.size()==3,
          "three-stage close-B source chain, near range and driven slide");
    check(p.moves[n3].extra_melee.size()==1&&p.moves[n3].extra_melee[0].first==38&&p.moves[n3].extra_melee[0].last==44,
          "third Nitoryu keeps its second source hit window");
    check(p.moves[opening].slash_arcs.size()==1&&p.moves[opening].slash_arcs[0].joint==11&&
          p.moves[opening].slash_arcs[0].r==240&&p.moves[opening].slash_arcs[0].g==240&&
          p.moves[opening].slash_arcs[0].b==240&&p.moves[opening].slash_arcs[0].segments==8&&
          p.moves[opening].slash_arcs[0].opacity==0.5f&&p.moves[opening].slash_arcs[0].picture==1&&
          p.moves[opening].slash_arcs[0].blend==BorgBattleTrailBlend::Additive&&
          p.moves[opening].slash_arcs[0].follows_unit&&!p.moves[opening].slash_arcs[0].lies_across&&
          p.moves[n3].slash_arcs.size()==2,
          "white source slash rows 29/30 and close-B arc counts");
    const auto& shinkuu=p.projectiles[p.moves[shot].releases[0].projectile];
    check(p.moves[shot].shot_aim&&p.moves[shot_air].shot_aim&&p.moves[shot].full_body_action&&
          p.moves[shot_air].full_body_action&&p.moves[shot].shot_aim->turn==3072,"whole-body shot aim");
    const auto& aim=*p.moves[shot].shot_aim;
    BorgShotAimState steering;
    const BorgShotAimState::Point joint{0,100,0},above{100,300,0},below{100,-100,0};
    check(steering.advance(aim,true,{},&joint,&above)&&steering.pitch==-3072&&steering.yaw==3072&&!steering.yaw_aligned,
          "steep upward target advances negative pitch and positive yaw");
    check(steering.advance(aim,true,{},&joint,&below)&&steering.pitch==308&&steering.yaw==6144,
          "downward turn uses the same signed cap after decay");
    check(steering.advance(aim,false,{},nullptr,nullptr)&&steering.pitch==277&&steering.yaw==6144,
          "release phase damps pitch while holding heading");
    check(!steering.advance(aim,true,{},nullptr,&above)&&steering.pitch==277,
          "missing prior joint does not invent an origin");
    check(steering.advance(aim,true,{},nullptr,nullptr)&&steering.pitch==224&&steering.yaw_aligned,
          "lost target takes the wrapper and missing-target damping visits");
    check(p.moves[shot].pose_segments.size()==3&&p.moves[shot].releases[0].frame==23&&
          p.moves[shot].shot_phases&&p.moves[shot_air].shot_phases&&p.moves[shot].shot_phases->turn_budget==20&&
          p.moves[shot].pose_segments[0].wait_visit(11)==17&&p.moves[shot].pose_segments[1].wait_visit(5)==6&&
          p.moves[shot_air].shot_phases->gravity==.8f&&p.moves[shot].shot_phases->retention==.95f&&
          p.moves[shot].releases[0].stock==0&&p.moves[shot].releases[0].cost==1&&
          p.moves[shot_air].context==BorgBattleContext::Airborne&&
          shinkuu.speed==20&&shinkuu.speed_ramp&&shinkuu.speed_ramp->gain==4&&
          shinkuu.speed_ramp->cap==80&&shinkuu.guidance&&shinkuu.launch_bone_heading&&
          shinkuu.guidance->socket&&shinkuu.guidance->socket->degrees==3&&
          shinkuu.guidance->socket->period==4&&shinkuu.guidance->socket->clearance==200&&
          shinkuu.guidance->socket->lock_range==5500&&shinkuu.guidance->socket->warn&&shinkuu.socket_return_visits()==2&&
          shinkuu.flight_capsules.size()==2&&shinkuu.flight_capsules[1].last[0]==-100&&
          !shinkuu.launch_body_heading&&shinkuu.record_look&&shinkuu.record_look->record==3&&
          shinkuu.record_look->velocity_basis&&shinkuu.record_look->scale_percent==100&&
          shinkuu.record_look->team_material==std::array<u16,2>{0,1}&&
          shinkuu.damage==30&&p.stocks[0].add_on_debit&&p.stocks[0].refill_ticks==300&&
          p.moves[shot].slash_arcs.size()==2&&p.moves[shot].slash_arcs[0].segments==8,
          "Shinkuu Giri stock, release, speed ramp, emission heading and source record");
    check(p.moves[x].context==BorgBattleContext::Grounded&&p.moves[x_air].context==BorgBattleContext::Airborne&&
          p.moves[x].pose_segments.size()==3&&p.moves[x_air].pose_segments.size()==3&&
          p.moves[x].pose_segments[0].hold&&p.moves[x].pose_segments[0].blend==6&&
          p.moves[x].pose_segments[1].start==20&&p.moves[x].pose_segments[2].start==77&&
          !p.moves[x].pose_segments[2].hold&&p.moves[x].pose_segments[2].blend==2&&
          p.moves[x].melee&&p.moves[x].melee->centered&&p.moves[x].melee->first==25&&p.moves[x].melee->last==35&&
          p.moves[x].attached_swing&&p.moves[x].attached_swing->extra_visits==10&&
          p.moves[x].attached_swing->hit_sound=="audio/hit.pcm"&&p.moves[x_air].attached_swing->hit_sound.empty()&&
          p.moves[x].rush&&p.moves[x].rush->flash&&p.moves[x].rush->flash->duration==30&&
          p.moves[x_air].rush&&p.moves[x_air].rush->flash&&p.moves[x_air].rush->flash->rgb==std::array<u8,3>{255,255,255}&&
          p.moves[x].rush->pass_bodies&&p.moves[x_air].rush->pass_bodies&&
          p.moves[x].melee->damage==80&&p.moves[x].reaction_mode==4&&
          p.moves[x].reaction_pitch_offset==64&&p.moves[x_air].melee&&p.moves[x_air].melee->damage==80&&
          p.moves[x].slash_arcs.size()==2&&p.moves[x].slash_arcs[0].first==25&&p.moves[x].slash_arcs[0].last==39&&
          p.moves[x].slash_arcs[0].segments==15&&
          p.moves[x].slash_arcs[0].opacity==0.5f&&p.moves[x].slash_arcs[0].picture==2&&
          p.moves[x].slash_arcs[0].blend==BorgBattleTrailBlend::Additive&&
          !p.moves[x].slash_arcs[0].follows_unit&&!p.moves[x].slash_arcs[0].lies_across&&
          p.moves[x].slash_arcs[0].r==64&&p.moves[x].slash_arcs[0].g==64&&p.moves[x].slash_arcs[0].b==255&&
          p.moves[x].rush&&p.moves[x].rush->start==27&&p.moves[x].rush->travel==20&&
          p.moves[x].rush->aim&&p.moves[x].rush->aim->range==1000&&p.moves[x].rush->turn_word()==2560&&
          p.moves[x].rush->aim->momentum&&p.moves[x_air].rush->aim&&p.moves[x_air].rush->aim->momentum&&
          p.moves[x].rush->tail&&p.moves[x].rush->tail->land_mark==22&&p.moves[x].rush->tail->gravity==.8f&&
          p.moves[x].rush->brake==30&&p.moves[x].rush->damping==0.9f&&
          p.moves[x].rush->share==0.5f&&p.moves[x].duration==121&&p.moves[x].melee->volumes.size()==2&&
          p.moves[x].melee->volumes[1].shape.first[2]==-200,
           "Onsoku Musou Ken grounded/air clips, placed-swing window, pitch and thrust/rest drive");
    for(const auto move:{x,x_air}){
        CharacterWorldPose pose;
        pose.matrices={mat4_rotation_y(1.57079633f),mat4_rotation_x(-1.57079633f)};
        auto& root=pose.matrices[0];auto& socket=pose.matrices[1];
        root.at(0,3)=900;
        socket.at(0,3)=30;socket.at(1,3)=50;socket.at(2,3)=80;
        BorgSwingSample child;
        check(child.sample(*p.moves[move].melee,25,pose)&&child.count==2&&
              child.volumes[0].centre==BorgSwingSample::Point{30,50,80}&&
              std::abs(child.volumes[1].centre[0]+170)<.001f&&child.volumes[1].centre[1]==50&&
              std::abs(child.volumes[1].centre[2]-80)<.001f,
              "X child follows joint one but rotates the rear sphere with joint zero");
        socket=mat4_rotation_x(1.57079633f);
        socket.at(0,3)=40;socket.at(1,3)=50;socket.at(2,3)=80;
        check(child.sample(*p.moves[move].melee,26,pose)&&
              std::abs(child.volumes[1].centre[0]+160)<.001f&&child.volumes[1].centre[1]==50,
              "a new pitch cannot tip the rear sphere as the socket moves");
    }
    BorgGameplayProfile refused;
    for(const auto* row:{"shot-travel=shinkuu-giri|1|1|1|40|175","shot-travel=opening-slash|1|1|1|40|175",
                         "shot-trail=shinkuu-giri|3","shot-trail=missing|3","shot-travel=x-musou|0|1|1|40|175"}){
        check(!borg_read_gameplay_profile(std::string(profile_text)+row+"\n",&refused,nullptr),
              "duplicate, missing motion owner or absent ground trail refuses");
    }
    for(const auto* replacement:{"1|1|1|0|175","1|0|2|40|175","1|1|1|40|0"}){
        auto invalid=std::string(profile_text);
        invalid.replace(invalid.find("1|1|1|40|175"),12,replacement);
        check(!borg_read_gameplay_profile(invalid,&refused,nullptr),"invalid shot travel operands");
    }
    for(const auto* row:{"combo-next=nitoryu-3|nitoryu-2|30","strike-slide=nitoryu-2|0.125|50|14|150|0.92|0.8|0",
                         "chain-strike=nitoryu-2|2560|0|20|2.5|1|50|150|0.92|0.8|0|0"}){
        check(!borg_read_gameplay_profile(std::string(profile_text)+row+"\n",&refused,nullptr),
              "chain cycles, mixed controllers and duplicate stages refuse");
    }
    for(const auto* replacement:{"2560|60|20|2.5|1|50|150|0.92|0.8|44|28","2560|0|20|2.5|1|50|150|0.92|0.8|44|44",
                                 "2560|0|20|2.5|1|50|150|0.92|0.8|79|28"}){
        auto invalid=std::string(profile_text);
        const auto at=invalid.find("2560|0|20|2.5|1|50|150|0.92|0.8|44|28");
        invalid.replace(at,invalid.find('\n',at)-at,replacement);
        check(!borg_read_gameplay_profile(invalid,&refused,nullptr),"invalid continuation clock refuses");
    }
    check(!borg_read_gameplay_profile(std::string(profile_text)+"move=overflow|x|60|any|8|1:2\nmelee=overflow|1|2|40|5|20|10|5\n",
                                      &refused,nullptr),"move capacity remains bounded");
    for(const auto* row:{"step-dash=", "ground-dash-timing=left", "dash-right=", "full-body-action=nitoryu-step",
                         "range=nitoryu-step", "pose-segment=nitoryu-step|21"}){
        auto invalid=std::string(profile_text);
        const auto at=invalid.find(row);
        invalid.erase(at,invalid.find('\n',at)+1-at);
        check(!borg_read_gameplay_profile(invalid,&refused,nullptr),"incomplete step plan refuses");
    }
    for(const auto* replacement:{"4|11|26","10|10|26","10|12|26","10|11|21","10|11|74"}){
        auto invalid=std::string(profile_text);
        invalid.replace(invalid.find("10|11|26"),8,replacement);
        check(!borg_read_gameplay_profile(invalid,&refused,nullptr),"invalid mark, repeat or brake refuses");
    }
    for(const auto* row:{"landing-sequence=24","landing-strike=opening-slash|2560|60|20|2.5|1|50|150|0.95|0.5|13|18|-0.125",
                         "landing-strike=nitoryu-land|2560|60|20|2.5|1|50|150|0.95|0.5|13|18|-0.125"}){
        check(!borg_read_gameplay_profile(std::string(profile_text)+row+"\n",&refused,nullptr),"duplicate or mixed stance");
    }
    for(const auto* row:{"landing-clip=0:9","landing-sequence=24","range=nitoryu-land|1000","full-body-action=nitoryu-land"}){
        auto invalid=std::string(profile_text);
        const auto at=invalid.find(row);
        invalid.erase(at,invalid.find('\n',at)+1-at);
        check(!borg_read_gameplay_profile(invalid,&refused,nullptr),"landing strike needs clip, clock, range and body");
    }
    for(const auto* replacement:{"8|8|40","5|27|40","14|27|40","8|27|51","8|27|27"}){
        auto invalid=std::string(profile_text);
        invalid.replace(invalid.find("8|27|40"),7,replacement);
        check(!borg_read_gameplay_profile(invalid,&refused,nullptr),"bad strike clock refuses");
    }
    for(const auto* replacement:{"0|11|19|23|60|8|0.8|0.95","20|12|19|23|60|8|0.8|0.95",
            "20|11|18|23|60|8|0.8|0.95","20|11|19|24|60|8|0.8|0.95","20|11|19|23|0|8|0.8|0.95"}){
        auto invalid=std::string(profile_text);
        const auto at=invalid.find("20|11|19|23|60|8|0.8|0.95");
        invalid.replace(at,invalid.find('\n',at)-at,replacement);
        check(!borg_read_gameplay_profile(invalid,&refused,nullptr),"invalid clip clock or visit budget refuses");
    }
    const auto camera_base=std::string(profile_text)+
        "body-record=0\ntarget-anchor=7|3|0|3|0|30\ncamera-follow=165|430|500|0.02|0.045|0.02|0.045\n";
    const std::string camera="rush-hit-camera=x-musou|600|10|-2048|12288|12288|-12288|-12288\n";
    const auto with_camera=camera_base+"camera-body=175|67\n"+camera+
        "rush-hit-camera=x-musou-air|600|10|-2048|12288|12288|-12288|-12288\n";
    BorgGameplayProfile camera_profile;
    check(borg_read_gameplay_profile(with_camera,&camera_profile,&error)&&camera_profile.camera_body&&
          camera_profile.target_anchor->sphere_radius==30&&camera_profile.camera_body->width==67&&camera_profile.moves[x].rush->hit_camera&&
          camera_profile.moves[x_air].rush->hit_camera->pitch==-2048,"duel camera on both qualified rushes");
    check(!borg_read_gameplay_profile(camera_base+camera,&refused,nullptr)&&
          !borg_read_gameplay_profile(with_camera+camera,&refused,nullptr),"unbound and duplicate cameras refuse");
    for(const auto* row:{"camera-body=0|67","camera-body=175|4001","rush-hit-camera=opening-slash|4|2|0|1|2|3|4",
                         "rush-hit-camera=x-musou|601|1|0|0|0|0|0","rush-hit-camera=x-musou|2|1|-16384|0|0|0|0",
                         "rush-hit-camera=x-musou|2|1|0|-32768|0|0|0","rush-hit-camera=x-musou|2|1|0|1|2|3"}){
        check(!borg_read_gameplay_profile(camera_base+"camera-body=175|67\n"+row+"\n",&refused,nullptr),
              "invalid camera binding refuses");
    }
    for(const auto* row:{"shot-aim=shinkuu-giri|2|3072|0.9","shot-aim=shinkuu-giri|1|0|0.9",
                         "shot-aim=shinkuu-giri|1|3072|1.1","shot-aim=x-musou|1|3072|0.9"}){
        auto invalid=std::string(profile_text);
        const auto at=invalid.find("shot-aim=shinkuu-giri|");
        invalid.replace(at,invalid.find('\n',at)-at,row);
        check(!borg_read_gameplay_profile(invalid,&refused,nullptr),"mismatched joint, rate or action refuses");
    }
    const auto textured=std::string(profile_text)+"trail-atlas=visual/trails.tpl|visual/trails.uv\n";
    check(borg_read_gameplay_profile(textured,&refused,&error)&&refused.trail_picture_count()==2,
          "two picture keys bind one package-local atlas");
    for(const auto* row:{"trail-atlas=../trails.tpl|visual/trails.uv\n","trail-atlas=a.tpl|a.tpl\n",
                         "trail-atlas=a.tpl|a.uv\ntrail-atlas=b.tpl|b.uv\n"})
        check(!borg_read_gameplay_profile(std::string(profile_text)+row,&refused,nullptr),"invalid trail assets refuse");
    std::string bad=profile_text;
    bad+="slash-arc=x-musou|74|200|11|0|0|0|0|0|0|64|64|255|15\n";
    check(!borg_read_gameplay_profile(bad,&refused,nullptr),"slash arc outside move refuses");
    bad=profile_text;
    bad+="slash-arc=x-musou|25|39|11|0|0|0|0|0|0|64|64|255|15|0.5|2|screen|0|0\n";
    check(!borg_read_gameplay_profile(bad,&refused,nullptr),"unknown extended trail blend refuses");
    std::vector<std::pair<BorgBattleEventKind,u8>> events;
    auto trace=[&](BorgBattleEventKind kind,u8 move,u16,u32,u16){events.emplace_back(kind,move);};
    const auto has=[&](BorgBattleEventKind kind,u8 move){
        for(const auto& e:events)if(e.first==kind&&e.second==move)return true;
        return false;
    };
    BorgBattleActionState state;state.reset(p);
    auto emit=[](const BorgBattleProjectileDefinition&,u8,u8){return 1u;};
    const std::optional<f32> near=f32(90);
    BorgBattleInputs press{};press.pressed=press.held=BorgBattleInputs::b;
    BorgBattleInputs none{};BorgBattleInputs buffered{};buffered.pressed=BorgBattleInputs::b;
    BorgVolleyVisit ground;
    const auto ground_visit=[&](BorgBattleInputs input){
        state.visit(p,input,true,false,emit,trace,near,0,nullptr,{},&ground);
    };
    for(const auto gap:{-1.f,1001.f}){
        state.reset(p);ground.strike_gap=gap;ground_visit(press);
        check(state.move==shot,"near planar range cannot replace the prepared 3D admission");
    }
    ground.strike_gap=450;ground.strike_aim={0,0,450,450};
    state.reset(p);
    for(unsigned t=0;t<=128;++t){
        ground_visit(t==0?press:t==1||t==2||t==48?buffered:none);
        const auto& plan=state.planned_strike;
        if(t==128)break;
        const auto expected=t<21?opening:t<49?n2:n3;
        const unsigned frame=t<21?(t?t-1:0):t<49?t-21:t-49;
        check(state.move==expected&&state.frame==frame&&!state.hit_latched,"all chain visits, including a miss");
        if(t==1)check(!state.combo_latched&&plan.starts_drive(),"alignment ignores fresh B");
        if(t==2)check(state.combo_latched,"first driven visit accepts fresh B");
        if(t==21||t==49)check(plan.starts_drive()&&!plan.travel&&!state.combo_latched,
                              "link changes sequence without turning or moving");
        if(t==2||t==22||t==50||t==77)check(plan.travel==46,"first drive or frame 28 renews before damping");
        if(t==76)check(plan.travel<6,"third strike cannot renew on the frame 27 sample");
    }
    check(state.move==255&&has(BorgBattleEventKind::Chained,u8(n2))&&has(BorgBattleEventKind::Chained,u8(n3))&&
          has(BorgBattleEventKind::Completed,u8(n3)),"terminal wait observes the last sample");
    for(bool last_press:{false,true}){
        state.reset(p);ground_visit(press);
        for(unsigned t=1;t<=58;++t)ground_visit(t==1||(last_press&&t==58)?buffered:BorgBattleInputs{0,1,0});
        check(state.move==(last_press?n2:255),"aim press and held B cannot chain; final link beats completion");
    }
    {
        BorgPlannedStrikeState phase;
        const auto& plan=*p.moves[n3].chain_strike;
        phase.link();
        phase.tick(plan,{0,0,149},1000,0);
        check(phase.travel==149*.125f*.8f*.92f,"strict near damping before ordinary damping");
        phase.tick(plan,{},1000,27);
        check(phase.travel==46,"blind renewal uses range, cap and damping");
        phase.tick(plan,{0,100,150},1000,42);
        phase.tick(plan,{0,200,150},1000,43);
        check(phase.facing==100,"third sequence clears aim on visit 44");
    }
    {
        using Stage=BorgStepStrikeState::Stage;
        const auto& move=p.moves[step];
        check(p.step_dash&&move.step_strike&&move.melee->volumes.size()==3&&move.melee->repeats()&&
              move.slash_arcs.size()==2&&move.melee->damage==8,"two swords and body repeat together");
        BorgVolleyVisit visit;
        visit.stepping=true;visit.strike_aim={0,0,450,460};
        for(const auto gap:{-1.f,1001.f,450.f}){
            visit.strike_gap=gap;
            state.reset(p);state.visit(p,press,true,false,emit,trace,near,0,nullptr,{},&visit);
            check(state.move==(gap==450?step:shot),"stepping near role requires prepared 3D range");
        }
        events.clear();
        float last=0;
        for(unsigned tick=1;tick<=84;++tick){
            state.visit(p,tick==21?press:none,true,false,emit,trace,near,0,nullptr,{},&visit);
            auto& spin=state.step_strike;
            if(tick==84)break;
            check(state.move==step&&state.frame==(tick<21?tick:tick-10),"one loop then continuous exit");
            check(spin.stage==(tick<=2?Stage::Approach:tick<31?Stage::Spin:
                              tick<36?Stage::Exit:Stage::Brake),"stage changes on previous-sample waits");
            if(tick==1)check(!spin.travel&&!spin.stage_ticks,"aim seeds speed before moving");
            if(tick==2){
                check(spin.travel==50,"approach covers at least range / way_ticks");
                spin.after_travel(*move.step_strike,500);
            }
            if(tick==3)check(spin.travel==40*.98f,"first spin visit damps");
            if(tick>=4)check(std::abs(spin.travel-last*(tick==36?.15f:1.f)*.98f)<.0001f,
                             "US drive takes the brake share once before damping on the signal");
            last=spin.travel;
        }
        check(state.move==255&&!state.step_strike.stage_ticks&&!has(BorgBattleEventKind::Started,step)&&
              has(BorgBattleEventKind::Completed,step),"restarting the clip cannot restart the move");
        BorgStepStrikeState course;
        u16 frame=0;
        for(unsigned tick=0;tick<=80;++tick){
            const auto before=course.facing;
            const auto heading=source_heading_wrap(int(before)+16384);
            frame=course.tick(*move.step_strike,{0,heading,700,tick==60?1200.f:800.f},1000,frame,21);
            check(frame==std::min(10u,tick),"positive mark holds through aim and approach");
            if(tick==59)check(course.stage==Stage::Aim,"moving target uses complete turn budget");
            if(tick==60)check(course.facing==before&&!course.travel,"expired aim timer skips the turn");
            if(tick>60){
                check(course.stage==Stage::Approach&&course.travel==60,"last gap and full travel budget");
                course.after_travel(*move.step_strike,501);
            }
        }
        for(unsigned i=1;i<=20;++i){
            frame=course.tick(*move.step_strike,{},1000,frame,21);
            if(i==1)check(course.stage==Stage::Spin&&frame==11,"first spin visit releases held pose");
            if(i==11)check(course.stage==Stage::Spin&&frame==11,"early restart retains the timer");
        }
        check(course.stage==Stage::Spin&&frame==20,"timer expiry alone cannot exit");
        frame=course.tick(*move.step_strike,{},1000,frame,21);
        check(course.stage==Stage::Exit&&frame==21,"first repeat after expiry requests the exit");
        BorgStepStrikeState contact;
        contact.stage=Stage::Approach;
        contact.after_travel(*move.step_strike,700,true);
        check(!contact.reached,"step approach must travel before it can consume a target touch");
        contact.stage_ticks=1;
        contact.after_travel(*move.step_strike,700,true);
        check(contact.reached,"target touch short-circuits the post-travel planar test");
        course.stage=Stage::Spin;course.stage_ticks=19;
        check(course.tick(*move.step_strike,{},1000,20,21)==21&&course.stage==Stage::Exit,
              "repeat on the twentieth movement visit sees the debited timer");
        state.reset(p);
        for(unsigned i=0;i<3;++i)state.visit(p,i?none:press,true,false,emit,trace,near,0,nullptr,{},&visit);
        visit.strike_aim={};
        state.visit(p,none,true,false,emit,trace,near,0,nullptr,{},&visit);
        check(state.step_strike.reached&&state.step_strike.travel==50,"loss still moves on the last approach visit");
        state.visit(p,none,true,false,emit,trace,near,0,nullptr,{},&visit);
        check(state.step_strike.stage==Stage::Spin,"lost target ends travel");
        state.visit(p,none,true,true,emit,trace);
        check(state.move==255&&!state.step_strike.stage_ticks,"interruption clears the step plan");
    }
    const auto& land_move=p.moves[landing];
    check(p.landing_end==24&&land_move.landing_strike&&land_move.reaction_pitch_offset==32&&
          land_move.melee->volumes.size()==3&&land_move.melee->volumes[2].last==13,"landing sequence and group 5");
    using Stance=BorgLand::Stance;
    for(unsigned left=0;left<=BorgLand::duration(p.landing_end);++left){
        const auto stance=BorgLand::stance(p.landing_end,left);
        check(stance==(left==27?Stance::Airborne:left>1?Stance::Landing:Stance::Standing),
              "land entry still attacks in air, terminal hold then idle");
        BorgVolleyVisit target;
        target.landing=stance==Stance::Landing;target.strike_gap=450;target.strike_aim={0,0,450};
        state.reset(p);state.recovery_left=8;
        state.visit(p,press,stance!=Stance::Airborne,false,emit,trace,450,0,nullptr,{},&target);
        check(state.move==(left==27?air:left>1?landing:opening),"stance selects the correct near role");
    }
    BorgVolleyVisit target;
    target.landing=true;target.strike_gap=1001;
    state.reset(p);state.visit(p,press,true,false,emit,trace,near,0,nullptr,{},&target);
    check(state.move==shot,"outside 3D landing reach keeps the ranged move, even with a near planar gap");
    for(const float gap:{149.f,150.f,450.f}){
        target.strike_gap=gap;target.strike_aim={0,0,gap};
        state.reset(p);
        for(unsigned tick=0;tick<=50;++tick){
            state.visit(p,tick==0||tick==10?press:none,true,false,emit,trace,gap,0,nullptr,{},&target);
            if(tick==50)break;
            const auto& plan=state.planned_strike;
            check(state.move==landing&&state.frame==(tick?tick-1:0),"aim holds once; no link on a repeated press");
            if(tick<2)check(!plan.travel,"entry and aim check stay still");
            if(tick==2)check(plan.travel==std::min(gap*.125f,50.f)*(gap<150?.5f:1.f)*.95f,"driven capped approach");
            if(tick==18)check(plan.acceleration==0,"drive waits for previous clip sample 17");
            if(tick==19&&gap==450)check(std::abs(plan.acceleration+50*std::pow(.95f,17)*.125f)<.0001f&&
                plan.speed==plan.travel+plan.acceleration,"brake takes pre-damping share and applies after travel");
        }
        check(state.move==255&&!state.planned_strike.stage_ticks&&state.stocks[0].current==5,"landing exit clears plan");
    }
    BorgPlannedStrikeState turn;
    const auto& spec=*land_move.landing_strike;
    for(unsigned i=0;i<=61;++i){
        const s16 moving=source_heading_wrap(int(turn.facing)+16384);
        const auto prior=turn.facing;
        check(turn.tick(spec,{0,moving,200},1000,0)==(i==61),"aim timer starts after entry");
        if(i==60)check(turn.facing==prior&&turn.starts_drive(),"timeout bypasses the final turn");
    }
    const s16 heading=turn.facing;
    turn.tick(spec,{0,s16(heading+100),200},1000,11);
    turn.tick(spec,{0,s16(heading+500),200},1000,12);
    check(turn.facing==s16(heading+100),"aims flag clears after the frame 12 wait");
    BorgPlannedStrikeState blind;
    for(int i=0;i<3;++i)blind.tick(spec,{0,{},0},400,0);
    check(blind.travel==19,"blind drive uses reach and blind share, without near damping");
    target.strike_gap=450;state.reset(p);
    state.visit(p,press,true,false,emit,trace,450,0,nullptr,{},&target);
    state.visit(p,none,true,true,emit,trace);
    check(state.move==255&&!state.planned_strike.stage_ticks,"interruption clears alignment");
    const auto& aerial=p.moves[air];
    const auto& strike=*aerial.air_strike;
    {
        const auto art=std::string(profile_text)+"impact-record-bank=visual/impact.hsd\n";
        const std::string keys="air-strike-ring-key=nitoryu-air|1|38|0|1|1\n"
                               "air-strike-ring-key=nitoryu-air|1|38|10|2.5|1\n"
                               "air-strike-ring-key=nitoryu-air|1|38|20|4|0\n";
        BorgGameplayProfile with_ring;
        check(borg_read_gameplay_profile(art+keys,&with_ring,&error)&&with_ring.moves[air].strike_ring,
              "static placed ring bound to the airborne approach");
        const auto& spec=*with_ring.moves[air].strike_ring;
        const auto half=borg_area_visual_sample(spec.art,15);
        check(half&&half->scale[0]==3.25f&&half->alpha==.5f&&spec.joint==1&&spec.art.record==38,
              "scale and opacity use the two original tracks");
        for(auto invalid:{std::string(profile_text)+keys,art+keys+keys,art+keys.substr(keys.find('\n')+1),
                          art+keys+"air-strike-ring-key=nitoryu-air|1|39|21|4|0\n",
                          art+keys+"air-strike-ring-key=opening-slash|1|38|0|1|1\n"})
            check(!borg_read_gameplay_profile(invalid,&refused,nullptr),"ring requires a bank, unique timeline and air owner");
        BattleStrikeRing effect;
        SourceByteRngState rng{0xc3,1},expected=rng;
        auto joint=mat4_identity();
        joint.at(0,3)=25;joint.at(1,3)=50;joint.at(2,3)=-3;
        auto parallel=joint;parallel.at(1,1)=0;parallel.at(2,1)=1;
        check(!effect.start(0,1,u8(air),spec,parallel,0,rng)&&rng==expected&&!effect.visible(),
              "degenerate up hint refuses without consuming roll");
        source_byte_rng_step(expected);
        check(effect.start(0,1,u8(air),spec,joint,16384,rng)&&rng==expected&&effect.visible()&&
              effect.basis.at(0,3)==25&&effect.basis.at(1,3)==50&&effect.basis.at(2,3)==-3&&
              std::abs(effect.basis.at(0,2)-1)<.0001f,"snapshot joint, travel yaw and one random roll");
        const auto saved=effect.basis;
        for(unsigned age=1;age<=20;++age){
            effect.advance();
            check(effect.visible()&&effect.age==age&&effect.basis==saved,"placed transform stays fixed through end key");
        }
        effect.advance();
        check(!effect.visible()&&effect.generation&&!effect.start(0,2,u8(air),spec,joint,0,rng)&&rng==expected,
              "hidden visit retains ownership");
        effect.advance();
        check(!effect.generation&&effect.start(0,2,u8(air),spec,joint,0,rng),"release precedes reuse");
    }
    check(strike.joint==3&&strike.turn==2560&&strike.speed(1200)==50&&
          aerial.pose_segments[0].wait_visit(2)==strike.hold&&aerial.pose_segments[0].wait_visit(45)==51&&
          aerial.melee->volumes.size()==2&&aerial.extra_melee.front().volumes[1].last==31,
          "joint 3, frame waits and independently retiring group 4 shapes");
    for(const float scale:{.5f,1.f,2.f})for(const bool outside:{false,true}){
        state.reset(p);BorgVolleyVisit selected;
        selected.strike_scale=scale;selected.strike_gap=(scale==2?1250:1000*scale)+float(outside);
        state.visit(p,press,false,false,emit,trace,near,0,nullptr,{},&selected);
        check(state.move==(outside?shot_air:air),"prepared 3D distance takes precedence over planar range");
    }
    state.reset(p);state.visit(p,press,false,false,emit,trace,near);
    check(state.move==shot_air,"no prepared near bit cannot authorize an air strike");
    for(bool aligned:{false,true})for(bool early:{false,true})for(unsigned land:{0u,51u,58u,80u}){
        state.reset(p);BorgVolleyVisit selected;selected.strike_gap=450;
        state.visit(p,press,false,false,emit,trace,near,0,nullptr,{},&selected);
        using Phase=BorgAirStrikeState::Phase;
        auto& flight=state.air_strike;flight.aim.yaw_aligned=aligned;
        const unsigned aim_ticks=aligned?1:60,approach=early?1:20;
        for(unsigned i=1;i<=aim_ticks;++i){
            state.visit(p,none,false,false,emit,trace);
            check(state.frame==std::min(5u,i)&&flight.phase==(i==aim_ticks?Phase::Approach:Phase::Align),
                  "alignment advances the blend and spends exactly its own budget");
        }
        for(unsigned i=1;i<=approach;++i){
            flight.near=early;
            const auto delta=flight.travel(strike,1000,flight.next_frame(strike,5,state.frame),{},{}).value();
            state.visit(p,none,false,false,emit,trace);
            check(delta[2]==50&&state.frame==std::min(8u,std::min(5u,aim_ticks)+i),
                  "positive upper mark holds the pose while travel continues");
        }
        check(flight.phase==Phase::Strike&&flight.planar==12.5f,"approach exits once at gap or timeout");
        const auto end=std::clamp(land,51u,67u);
        for(unsigned n=state.frame+1;n<=end;++n){
            const auto delta=flight.travel(strike,1000,u16(n),{},{}).value();
            if(n==27)check(delta[2]==46,"renewal precedes damping");
            if(n==40)check(delta[1]==0&&flight.vertical==-.8f,"gravity begins after the displacement");
            if(n==41)check(std::abs(delta[1]+.736f)<.0001f,"fall still damps");
            state.visit(p,none,n>=land,false,emit,trace);
            if(n<end)check(state.move==air&&state.frame==n,"strike continues to landing mark or elapsed wait");
        }
        check(state.move==255&&state.recovery_left==(land<=67?2:0)&&state.stocks[0].current==5,
              "only a grounded negative mark requests landing recovery");
    }
    BorgAirStrikeState lost;lost.begin(strike);
    check(lost.steer(strike,{},&joint,&above,true)&&lost.aim.pitch==-2560&&lost.aim.bearing==16384&&
          lost.steer(strike,{},nullptr,nullptr,true)&&lost.aim.pitch==-2304&&lost.aim.yaw==2560&&
          lost.aim.bearing==lost.aim.yaw,"loss decays pitch and clears the remaining yaw");
    lost.phase=BorgAirStrikeState::Phase::Approach;lost.aim.pitch=16384;
    check(lost.travel(strike,1000,6,{},{}).value()[1]==-50&&lost.vertical==-40,
          "downward cap applies after moving and before taking the strike share");
    lost.aim.pitch=-16384;
    const CharacterMovementCeiling ceiling{CharacterMovementCeilingMode::DeclaredStatic,200,strike.height,0,false};
    check(!lost.travel(strike,1000,6,{},{})&&lost.travel(strike,1000,6,{},ceiling).value()[1]==25&&
          !lost.vertical,"ascending approach needs a stage ceiling and uses the configured height");
    for(unsigned interrupt:{1u,4u,20u,44u}){
        state.reset(p);BorgVolleyVisit selected;selected.strike_gap=450;
        state.visit(p,press,false,false,emit,trace,near,0,nullptr,{},&selected);
        state.air_strike.aim.yaw_aligned=true;
        for(unsigned i=1;i<=interrupt;++i)state.visit(p,none,false,i==interrupt,emit,trace);
        check(state.move==255&&!state.air_strike.remaining&&!state.recovery_left,"interrupt clears all flight clocks");
    }
    {
        auto wave=p.moves[shot_air];
        check(wave.shot_travel()&&wave.shot_travel()->height==175&&wave.shot_travel()->fall_limit==40,
              "shot inherits bounded movement operands");
        auto& travel=*wave.shot_phases->travel;
        travel.trail_speed=3;
        using From=BorgShotMotion::From;
        for(auto from:{From::Standing,From::Moving,From::Stepping,From::Airborne}){
            BorgShotMotion m{16384,12,4,-1,-.5f};
            m.begin(travel,from);
            check(m.speed==(from==From::Standing?0:12)&&m.heading==16384,"motion selected by incoming stance");
            const auto next=m.advance(*wave.shot_phases,false,false,{},ceiling);
            if(from==From::Standing){
                check(next&&(*next)[0]==0&&(*next)[1]==4&&!m.acceleration&&m.vertical==3.5f,
                      "standing clears only planar speed and acceleration");
            }else{
                check(next&&(*next)[0]==12&&(*next)[1]==4&&m.speed==11&&m.vertical==3.5f,
                      "saved heading and both speeds move before inherited acceleration");
                const auto landed=m.advance(*wave.shot_phases,false,true,*next,ceiling);
                check(landed&&(*landed)[1]==7.5f&&m.vertical==2.7f,"fall replaces only vertical acceleration");
            }
        }
        auto stopped=travel;
        stopped.moving=stopped.stepping=stopped.airborne=false;
        for(auto from:{From::Moving,From::Stepping,From::Airborne}){
            BorgShotMotion m{16384,12,4,-1,-.5f};
            m.begin(stopped,from);
            check(!m.speed&&!m.vertical&&!m.gravity&&!m.acceleration,"authored roles can decline carry");
        }
        BorgShotMotion m{0,3,0,0,0};
        check(!m.trail(wave,0,1),"trail threshold is strict");
        m.speed=3.01f;
        check(m.trail(wave,0,1)&&m.trail(wave,16,16)&&!m.trail(wave,16,17)&&m.trail(wave,17,18)&&
              m.trail(wave,36,36)&&m.trail(wave,36,37)&&!m.trail(wave,37,38),"effect follows the running handler");
        m={0,20,-50,0,-.5f};
        const auto rest=m.advance(*wave.shot_phases,true,false,{},ceiling);
        check(rest&&(*rest)[2]==19&&(*rest)[1]==-47.5f&&m.vertical==-40,"rest damps then moves before the fall clamp");
        m={0,0,30,0,-.5f};
        check(!m.advance(*wave.shot_phases,false,false,{},{})&&m.vertical==30,"missing ceiling refuses ascent");
        check(m.advance(*wave.shot_phases,false,false,{},ceiling).value()[1]==25&&m.vertical==-.5f,
              "shot ceiling clamps before acceleration");
    }
    for(unsigned delay:{0u,2u,3u,9u})for(unsigned land:{0u,37u,38u,70u,97u,100u}){
        BorgBattleActionState ranged;ranged.reset(p);
        BorgVolleyVisit turn;
        const unsigned start=delay==9?26:17+delay;
        const unsigned release=start+6,rest=start+20;
        const unsigned end=land<=37?rest+24:rest+std::min(60u,land-37);
        unsigned emissions=0;
        for(unsigned visit=0;visit<=end;++visit){
            turn.shot_yaw_aligned=delay==9?(visit<=6):(visit>=start);
            const bool grounded=land==0||visit>=land+(start-17);
            ranged.visit(p,visit?none:press,grounded,false,[&](const auto&,u8,u8){
                check(visit==release&&ranged.frame==23,"debit and launch move with the terminal wait");
                ++emissions;return 1u;
            },trace,1200.f,0,nullptr,{},&turn);
            if(visit==end)break;
            check(ranged.move==(land?shot_air:shot),"ranged B retains its entry move");
            if(visit>=16&&visit<start)check(ranged.frame==16,"failed yaw holds the opening clip end");
            if(visit==start)check(ranged.frame==17,"turn or budget opens the release clip");
            if(visit>=rest&&land>37)check(ranged.frame==36&&ranged.shot_fall_left==60-(visit-rest),
                                          "airborne recovery holds the release pose");
            if(visit==rest&&land<=37)check(ranged.frame==37&&!ranged.shot_fall_left,"floor at terminal selects rest");
        }
        check(ranged.move==255&&emissions==1&&ranged.stocks[0].current==4&&!ranged.shot_turn_left&&
              !ranged.shot_fall_left&&ranged.recovery_left==(land>37&&land<=97?9:0),
              "single paid shot, grounded finish, landing recovery or fall timeout");
    }
    for(unsigned interrupt:{17u,23u,38u}){
        BorgBattleActionState ranged;ranged.reset(p);
        for(unsigned visit=0;visit<=interrupt;++visit)
            ranged.visit(p,visit?none:press,false,visit==interrupt,emit,trace,1200.f);
        check(ranged.move==255&&!ranged.shot_turn_left&&!ranged.shot_fall_left&&!ranged.recovery_left&&
              ranged.stocks[0].current==(interrupt<=23?5:4),"interruption precedes the release marker and clears clocks");
    }
    BorgBattleActionState xstate;xstate.reset(p);
    std::vector<std::pair<BorgBattleEventKind,u8>> xevents;
    auto xtrace=[&](BorgBattleEventKind kind,u8 move,u16,u32,u16){xevents.emplace_back(kind,move);};
    BorgBattleInputs xpress{};xpress.pressed=xpress.held=BorgBattleInputs::x;
    xstate.visit(p,xpress,true,false,emit,xtrace,near);
    check(xstate.move==x&&xstate.frame==0,"grounded X enters Onsoku Musou Ken");
    for(const bool ground:{false,true})for(const unsigned hit:{0u,25u,32u,35u})
    for(const unsigned land:{0u,31u,100u}){
        xstate.reset(p);
        xstate.visit(p,xpress,ground,false,emit,xtrace,near);
        const auto selected=ground?x:x_air;
        const auto& rush=*p.moves[selected].rush;
        const unsigned change=hit?std::max(27u,hit)+1:0;
        const unsigned rest=hit?change+60:77;
        const unsigned end=rest+std::min(44u,std::max(24u,land));
        for(unsigned frame=0;frame<end;++frame){
            check(xstate.move==selected&&xstate.frame==frame,"rush keeps the entry context until recovery finishes");
            if(hit&&frame==hit)xstate.hit_latched=true;
            if(frame>=change)check(xstate.rush_rest(rush)==rest,"rest begins relative to the hit or travel limit");
            xstate.visit(p,none,frame+1>=rest+land,false,emit,xtrace,near);
        }
        check(xstate.move==255&&!xstate.rush_hit_frame&&!xstate.hit_latched&&xstate.recovery_left==5,
              "landed negative mark or terminal wait selects recovery and clears hit state");
        for(unsigned tick=0;tick<5;++tick)xstate.visit(p,none,ground,false,emit,xtrace,near);
        check(!xstate.recovery_left,"recovery countdown at unit rate");
    }
    std::printf("Sonic Samurai portable move declarations: %u checks PASS\n",checks);
}
