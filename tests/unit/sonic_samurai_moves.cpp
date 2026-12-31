#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "engine/gameplay/borg_gameplay.hpp"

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
guidance=shinkuu-giri|tracking|0.013089969|600
projectile-heading-record=shinkuu-giri|3|100
origin=shinkuu-giri|1|0|50|150|fixed
launch-heading=shinkuu-giri|socket
pose-segment=shinkuu-giri|0|3:0|0
pose-segment=shinkuu-giri|20|3:11|0
pose-segment=shinkuu-giri|39|3:22|0
move=shinkuu-giri|b|5|grounded|62|3:0
release=shinkuu-giri|25|shot-stock|1|shinkuu-giri
reaction-mode=shinkuu-giri|2
reaction-offset=shinkuu-giri|0|24
slash-arc=shinkuu-giri|20|33|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
slash-arc=shinkuu-giri|20|33|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
pose-segment=shinkuu-giri-air|0|3:0|0
pose-segment=shinkuu-giri-air|20|3:11|0
pose-segment=shinkuu-giri-air|39|3:22|0
move=shinkuu-giri-air|b|4|airborne|62|3:0
release=shinkuu-giri-air|25|shot-stock|1|shinkuu-giri
reaction-mode=shinkuu-giri-air|2
reaction-offset=shinkuu-giri-air|0|24
slash-arc=shinkuu-giri-air|20|33|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
slash-arc=shinkuu-giri-air|20|33|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
move=opening-slash|b|20|grounded|56|1:1
range=opening-slash|1000
melee=opening-slash|11|16|185|40|60|80|30
reaction-mode=opening-slash|4
reaction-offset=opening-slash|0|24
combo-next-hit=opening-slash|nitoryu-2|19
move-approach=opening-slash|1|20|20.8181818|150|14.0625
slash-arc=opening-slash|9|18|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
move=nitoryu-2|b|19|grounded|58|1:2
chain-only=nitoryu-2
range=nitoryu-2|1000
move-approach=nitoryu-2|1|20|20.8181818|150|14.0625
melee=nitoryu-2|17|22|185|40|60|80|30
reaction-mode=nitoryu-2|4
reaction-offset=nitoryu-2|0|24
combo-next-hit=nitoryu-2|nitoryu-3|27
slash-arc=nitoryu-2|10|26|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
move=nitoryu-3|b|18|grounded|78|1:3
chain-only=nitoryu-3
range=nitoryu-3|1000
move-approach=nitoryu-3|1|20|20.8181818|150|14.0625
melee=nitoryu-3|22|30|185|40|60|80|30
melee-window=nitoryu-3|38|44|185|40|60|80|30
reaction-mode=nitoryu-3|4
reaction-offset=nitoryu-3|0|24
slash-arc=nitoryu-3|10|26|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
slash-arc=nitoryu-3|34|42|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0
move=x-musou|x|30|grounded|120|4:0
pose-segment=x-musou|0|4:0|0
pose-segment=x-musou|21|4:1|0
pose-segment=x-musou|78|4:2|0
melee-sphere=x-musou|25|34|220|40|100|80
reaction-mode=x-musou|4
reaction-offset=x-musou|0|64
move-drive=x-musou|28|20|30|41.6363636|41.6363636|0.9
move-drive-decay-share=x-musou|0.5
slash-arc=x-musou|25|39|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0
slash-arc=x-musou|25|39|7|7.6|-3.4|204.2|-6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0
move=x-musou-air|x|29|airborne|120|4:3
pose-segment=x-musou-air|0|4:3|0
pose-segment=x-musou-air|21|4:4|0
pose-segment=x-musou-air|78|4:2|0
melee-sphere=x-musou-air|25|34|220|40|100|80
reaction-mode=x-musou-air|4
reaction-offset=x-musou-air|0|64
move-drive=x-musou-air|28|20|30|41.6363636|41.6363636|0.9
move-drive-decay-share=x-musou-air|0.5
slash-arc=x-musou-air|25|39|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0
slash-arc=x-musou-air|25|39|7|7.6|-3.4|204.2|-6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0
)";
}
int main(){
    BorgGameplayProfile p;std::string error;
    if(!borg_read_gameplay_profile(profile_text,&p,&error)){
        std::fprintf(stderr,"Sonic Samurai moves: profile parse: %s\n",error.c_str());
        std::abort();
    }
    check(p.moves.size()==7,"seven declared moves");
    const auto move_index=[&](std::string_view name){
        for(unsigned i=0;i<p.moves.size();++i)if(p.moves[i].id==name)return i;
        return unsigned(p.moves.size());
    };
    const auto shot=move_index("shinkuu-giri"),shot_air=move_index("shinkuu-giri-air");
    const auto opening=move_index("opening-slash"),n2=move_index("nitoryu-2"),n3=move_index("nitoryu-3");
    const auto x=move_index("x-musou"),x_air=move_index("x-musou-air");
    check(shot<7&&shot_air<7&&opening<7&&n2<7&&n3<7&&x<7&&x_air<7,
          "all move identities");
    check(p.moves[opening].combo_next&&p.moves[opening].combo_next->next==u8(n2)&&p.moves[opening].combo_next->open==19&&
          p.moves[opening].combo_next->requires_hit&&
          p.moves[n2].combo_next&&p.moves[n2].combo_next->next==u8(n3)&&p.moves[n2].combo_next->open==27&&
          p.moves[n2].combo_next->requires_hit&&!p.moves[n3].combo_next&&p.moves[n2].chain_only&&p.moves[n3].chain_only&&
          !p.moves[opening].chain_only&&p.moves[opening].entry_range==1000&&
          p.moves[opening].move_approach&&p.moves[n2].move_approach&&p.moves[n3].move_approach&&
          p.moves[opening].move_approach->first==1&&p.moves[opening].move_approach->ticks==20&&
          p.moves[opening].move_approach->stop_distance==150,
          "three-stage close-B source chain, hit gate, near range and approach");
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
    check(p.moves[shot].pose_segments.size()==3&&p.moves[shot].releases[0].frame==25&&
          p.moves[shot].releases[0].stock==0&&p.moves[shot].releases[0].cost==1&&
          p.moves[shot_air].context==BorgBattleContext::Airborne&&
          shinkuu.speed==20&&shinkuu.speed_ramp&&shinkuu.speed_ramp->gain==4&&
          shinkuu.speed_ramp->cap==80&&shinkuu.guidance&&shinkuu.launch_bone_heading&&
          !shinkuu.launch_body_heading&&shinkuu.record_look&&shinkuu.record_look->record==3&&
          shinkuu.record_look->velocity_basis&&shinkuu.record_look->scale_percent==100&&
          shinkuu.damage==30&&p.stocks[0].add_on_debit&&p.stocks[0].refill_ticks==300&&
          p.moves[shot].slash_arcs.size()==2&&p.moves[shot].slash_arcs[0].segments==8,
          "Shinkuu Giri stock, release, speed ramp, emission heading and source record");
    check(p.moves[x].context==BorgBattleContext::Grounded&&p.moves[x_air].context==BorgBattleContext::Airborne&&
          p.moves[x].pose_segments.size()==3&&p.moves[x_air].pose_segments.size()==3&&
          p.moves[x].pose_segments[1].start==21&&p.moves[x].pose_segments[2].start==78&&
          p.moves[x].melee&&p.moves[x].melee->centered&&p.moves[x].melee->first==25&&p.moves[x].melee->last==34&&
          p.moves[x].melee->damage==80&&p.moves[x].reaction_mode==4&&
          p.moves[x].reaction_pitch_offset==64&&p.moves[x_air].melee&&p.moves[x_air].melee->damage==80&&
          p.moves[x].slash_arcs.size()==2&&p.moves[x].slash_arcs[0].first==25&&p.moves[x].slash_arcs[0].last==39&&
          p.moves[x].slash_arcs[0].segments==15&&
          p.moves[x].slash_arcs[0].opacity==0.5f&&p.moves[x].slash_arcs[0].picture==2&&
          p.moves[x].slash_arcs[0].blend==BorgBattleTrailBlend::Additive&&
          !p.moves[x].slash_arcs[0].follows_unit&&!p.moves[x].slash_arcs[0].lies_across&&
          p.moves[x].slash_arcs[0].r==64&&p.moves[x].slash_arcs[0].g==64&&p.moves[x].slash_arcs[0].b==255&&
          p.moves[x].move_drive&&p.moves[x].move_drive->first==28&&p.moves[x].move_drive->accelerate_ticks==20&&
          p.moves[x].move_drive->decay_ticks==30&&p.moves[x].move_drive->decay==0.9f&&
          p.moves[x].move_drive->decay_share==0.5f&&p.moves[x].duration==120,
          "Onsoku Musou Ken grounded/air clips, placed-swing window, pitch and thrust/rest drive");
    BorgGameplayProfile refused;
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
    state.visit(p,press,true,false,emit,trace,near);
    check(state.move==opening&&state.frame==0,"fresh close B enters opening-slash");
    BorgBattleInputs none{};BorgBattleInputs buffered{};buffered.pressed=BorgBattleInputs::b;
    for(unsigned stage=0;stage<2;++stage){
        state.visit(p,none,true,false,emit,trace,near);
        state.visit(p,buffered,true,false,emit,trace,near);
        state.hit_latched=true; // world melee contact is required for the source chain
        check(state.combo_latched,"fresh B latches the next Nitoryu request");
        for(unsigned i=0;i<70&&state.move!=u8(opening+stage+1);++i)state.visit(p,none,true,false,emit,trace,near);
        check(state.move==u8(opening+stage+1)&&state.frame==0&&has(BorgBattleEventKind::Chained,u8(opening+stage+1)),
              "buffered B advances through the three-stage Nitoryu chain");
    }
    check(state.move==n3,"chain reaches the third Nitoryu strike");
    BorgBattleActionState xstate;xstate.reset(p);
    std::vector<std::pair<BorgBattleEventKind,u8>> xevents;
    auto xtrace=[&](BorgBattleEventKind kind,u8 move,u16,u32,u16){xevents.emplace_back(kind,move);};
    BorgBattleInputs xpress{};xpress.pressed=xpress.held=BorgBattleInputs::x;
    xstate.visit(p,xpress,true,false,emit,xtrace,near);
    check(xstate.move==x&&xstate.frame==0,"grounded X enters Onsoku Musou Ken");
    std::printf("Sonic Samurai portable move declarations: %u checks PASS\n",checks);
}
