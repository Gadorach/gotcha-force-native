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
    if(!ok){std::fprintf(stderr,"normal Samurai moves: %s\n",why);std::abort();}
}
const char* profile_text=R"(GFBORG-GAMEPLAY 1
variant=normal
health=220
movement=grounded-v1|4.58|13|15
rig-prefix=visual/body.prefix
pose-profile=visual/body.pose
idle=0:0
walk=0:1
air=0:24
dash=0:2
stock=shot-stock|5|300
stock-clock=shot-stock|add-on-debit
projectile=cross-slash|shuriken|1|15|0|0|0|20|600|30|stop-on-stage
projectile-speed-ramp=cross-slash|4|60
guidance=cross-slash|tracking|0.013089969|600
projectile-heading-record=cross-slash|3|100
origin=cross-slash|1|0|50|150|fixed
launch-heading=cross-slash|socket
move=opening-slash|b|10|grounded|56|1:1
range=opening-slash|150
melee=opening-slash|11|16|185|40|60|80|30
reaction-mode=opening-slash|4
reaction-offset=opening-slash|0|24
combo-next=opening-slash|nitoryu-2|19
slash-arc=opening-slash|9|18|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|8
move=nitoryu-2|b|9|grounded|58|1:2
chain-only=nitoryu-2
range=nitoryu-2|150
melee=nitoryu-2|17|22|185|40|60|80|30
reaction-mode=nitoryu-2|4
reaction-offset=nitoryu-2|0|24
combo-next=nitoryu-2|nitoryu-3|27
move=nitoryu-3|b|8|grounded|78|1:3
chain-only=nitoryu-3
range=nitoryu-3|150
melee=nitoryu-3|22|30|185|40|60|80|30
melee-window=nitoryu-3|38|44|185|40|60|80|30
reaction-mode=nitoryu-3|4
reaction-offset=nitoryu-3|0|24
move=x-slash|x|20|grounded|143|4:0
pose-segment=x-slash|0|4:0|0
pose-segment=x-slash|60|4:1|0
pose-segment=x-slash|75|4:2|0
melee=x-slash|76|78|140|40|90|90|50
melee-sphere=x-slash|69|112|180|0|180|10
reaction-mode=x-slash|4
reaction-offset=x-slash|0|24
move-drive=x-slash|60|53|30|0.832727273|12.4909091|0.9
slash-arc=x-slash|64|142|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|8
move=cross-slash|b|5|grounded|62|3:0
pose-segment=cross-slash|0|3:0|0
pose-segment=cross-slash|20|3:11|0
pose-segment=cross-slash|39|3:22|0
release=cross-slash|25|shot-stock|1|cross-slash
reaction-mode=cross-slash|2
reaction-offset=cross-slash|0|24
)";
}
int main(){
    BorgGameplayProfile p;std::string error;
    if(!borg_read_gameplay_profile(profile_text,&p,&error)){
        std::fprintf(stderr,"normal Samurai moves: profile parse: %s\n",error.c_str());
        std::abort();
    }
    check(p.moves.size()==5,"five declared moves");
    const auto move_index=[&](std::string_view name){
        for(unsigned i=0;i<p.moves.size();++i)if(p.moves[i].id==name)return i;
        return unsigned(p.moves.size());
    };
    const auto slash=move_index("opening-slash"),second=move_index("nitoryu-2"),third=move_index("nitoryu-3");
    const auto x=move_index("x-slash"),shot=move_index("cross-slash");
    check(slash<5&&second<5&&third<5&&x<5&&shot<5,"all move identities");
    check(p.moves[slash].combo_next&&p.moves[slash].combo_next->next==u8(second)&&
          p.moves[slash].combo_next->open==19&&p.moves[second].chain_only&&p.moves[third].chain_only&&
          !p.moves[slash].chain_only,"close-B stage chain targets and chain-only gates");
    check(p.moves[third].extra_melee.size()==1&&p.moves[third].extra_melee[0].first==38&&
          p.moves[third].extra_melee[0].last==44,"third Nitoryu has its second source hit window");
    check(p.moves[x].pose_segments.size()==3&&p.moves[x].pose_segments[0].start==0&&
          p.moves[x].pose_segments[1].clip.group==4&&p.moves[x].pose_segments[1].clip.choice==1&&
          p.moves[x].pose_segments[2].start==75&&p.moves[x].melee&&p.moves[x].extra_melee.size()==1&&
          p.moves[x].extra_melee[0].centered&&p.moves[x].extra_melee[0].radius==180&&
          p.moves[x].move_drive&&p.moves[x].move_drive->first==60&&p.moves[x].slash_arcs.size()==1,
          "X Kaiten Giri segments, centered sphere, drive and slash arc");
    const auto& slash_shot=p.projectiles[p.moves[shot].releases[0].projectile];
    check(p.moves[shot].pose_segments.size()==3&&p.moves[shot].releases[0].frame==25&&
          p.moves[shot].releases[0].stock==0&&p.moves[shot].releases[0].cost==1&&
          slash_shot.speed==15&&slash_shot.speed_ramp&&slash_shot.speed_ramp->gain==4&&
          slash_shot.speed_ramp->cap==60&&slash_shot.guidance&&slash_shot.launch_bone_heading&&
          !slash_shot.launch_body_heading&&slash_shot.record_look&&slash_shot.record_look->record==3&&
          slash_shot.record_look->velocity_basis&&slash_shot.record_look->scale_percent==100&&
          slash_shot.damage==30&&p.stocks[0].add_on_debit&&p.stocks[0].refill_ticks==300,
          "B cross-slash stock, release, speed ramp, emission heading and source record");
    BorgGameplayProfile refused;
    std::string bad=profile_text;
    bad+="slash-arc=cross-slash|60|200|11|0|0|0|0|0|0|64|64|255|8\n";
    check(!borg_read_gameplay_profile(bad,&refused,nullptr),"slash arc outside move refuses");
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
    check(state.move==slash&&state.frame==0,"fresh B enters opening-slash");
    BorgBattleInputs none{};
    for(unsigned i=0;i<5;++i)state.visit(p,none,true,false,emit,trace,near);
    check(state.frame==5,"action clock advances");
    BorgBattleInputs buffered{};buffered.pressed=BorgBattleInputs::b;
    state.visit(p,buffered,true,false,emit,trace,near);
    check(state.combo_latched,"fresh B during Nitoryu latches the chain request");
    for(unsigned i=0;i<20&&state.move==slash;++i)state.visit(p,none,true,false,emit,trace,near);
    check(state.move==second&&state.frame==0&&has(BorgBattleEventKind::Chained,second),
          "buffered B advances to the second Nitoryu program after the open tick");
    state.visit(p,none,true,false,emit,trace,near);
    for(unsigned i=0;i<30;++i)state.visit(p,none,true,false,emit,trace,near);
    check(state.move==second,"without another fresh press the chain stays on stage two");
    BorgBattleActionState xstate;xstate.reset(p);
    std::vector<std::pair<BorgBattleEventKind,u8>> xevents;
    auto xtrace=[&](BorgBattleEventKind kind,u8 move,u16,u32,u16){xevents.emplace_back(kind,move);};
    BorgBattleInputs xpress{};xpress.pressed=xpress.held=BorgBattleInputs::x;
    xstate.visit(p,xpress,true,false,emit,xtrace,near);
    check(xstate.move==x&&xstate.frame==0,"X enters Kaiten Giri");
    std::printf("normal Samurai portable move declarations: %u checks PASS\n",checks);
}
