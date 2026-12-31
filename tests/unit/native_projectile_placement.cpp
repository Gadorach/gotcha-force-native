#include <cstdio>
#include <cstdlib>
#include <bit>
#include "engine/gameplay/native_battle_mvp.hpp"

namespace {
using namespace gf;
using Event=BorgBattleEventKind;
using Phase=BattlePlacementPhase;
using AreaPhase=BattlePlacementAreaPhase;

void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"native placement: %s\n",why);std::abort();}
}

const std::string base=
    "GFBORG-GAMEPLAY 1\nvariant=normal\nhealth=100\nmovement=grounded-v1|5|13|15\n"
    "rig-prefix=body.prefix\npose-profile=body.pose\nidle=0:0\nwalk=0:1\nair=0:2\ndash=0:3\n";
const std::string paid=base+
    "stock=stock|2|on-return\nprojectile=parent|orb|1|5|0|0|0|28|60|9|ignore-floor\n"
    "move=place|b|10|grounded|4|1:0\nentry-stock=place|stock|1\nrelease=place|1|stock|1|parent\n";
const std::string probe=base+
    "projectile=probe|bullet|1|90|0|0|0|5|30|3|ignore-floor\n"
    "move=shoot|b|10|grounded|4|1:0\nrelease=shoot|1|none|0|probe\n";
const std::string carrier="projectile-placement=parent|dual-role-v1|7\n";
const std::string receive="placement-hit=probe\n";
const std::string launch="placement-launch=parent|8|32.116|25.874|0|1|-16384\n";
const std::string even="placement-launch-even=parent|4|-32.116|25.874|0|1|16384\n";
const std::string cooldown="placement-cooldown=place|5\n";
const std::string command="placement-command=x|stock|parent|first-placed-v1\n";
const std::string expiry_area="placement-terminal-area=parent|expiry|108|76|200|2|11\n";
const std::string command_area="placement-terminal-area=parent|command|108|76|200|2|11\n";
const std::string scaled_area="placement-terminal-area-scaled=parent|command|310|0.01|0.1|1.25|16|11\n";
const std::string area_tail="placement-terminal-area-tail=parent|33\n";
const std::string area_owned_hit="placement-terminal-area-hit=parent|owned|4\n";
const std::string combo_area="placement-terminal-area=parent|command-or-area-destroyed|108|76|200|2|11\n";
const std::string sounds="placement-sounds=parent|audio/paid.pcm|audio/bound.pcm\n";
const std::string area_friendly="placement-terminal-area-friendly=parent|5|7\n";
const std::string area_pose="placement-terminal-area-body=parent|pose-v1\n";
const std::string area_reaction="placement-terminal-area-reaction=parent|above-floor-v1|20|45|1|2|30\n";
const std::string area_origin_reaction="placement-terminal-area-reaction=parent|above-floor-origin-v1|20|-1|32|1|2|30\n";
const std::string area_retention="placement-terminal-area-reaction-pose=parent|retained-local-v1|4\n";
const std::string area_landing="area-reaction-landing=flat-pose-v1|12|16|19|0|0|1\n";
const std::string area_amount="placement-terminal-area-amount=parent|ordered-v1|1|tier|quarter\n";
const std::string area_recovery="area-reaction-recovery=flat-program-v1|0:0|5|9|0:1|10|15|0:2|20|30|23|25\n";
const std::string look_tail="pose-look-tail=carry-v1|12|3|20480|-20480|-8192|8192|14336|-14336|-8192|2048\n";
const std::string recovery_look_reset="pose-look-tail-reset=area-recovery-v1\n";
const std::string receiver_sphere="area-receiver-sphere=1|0|10|20|10|50\n";
const std::string receiver_capsule="area-receiver-capsule=2|-30|0|0|30|0|0|10|50\n";
const std::string receiver_root="area-receiver-root-sphere=-16|0|10|20|10|50\n";
const std::string filler=base+
    "projectile=fill|bullet|8|1|0|0|0|1|600|1|ignore-floor\n"
    "move=fill|b|10|grounded|3|1:0\nrelease=fill|1|none|0|fill\n";

std::shared_ptr<const BorgGameplayProfile> profile(std::string_view text){
    auto result=std::make_shared<BorgGameplayProfile>();
    std::string error;
    if(!borg_read_gameplay_profile(text,result.get(),&error))check(false,error.c_str());
    return result;
}

std::string changed(std::string text,std::string_view before,std::string_view after){
    const auto at=text.find(before);
    check(at!=text.npos,"find fixture row");
    text.replace(at,before.size(),after);return text;
}

void parser(){
    auto parsed=profile(paid+carrier);
    const auto& look=look_tail;
    const std::string anchor="pose-look-anchor=0\n";
    const auto opted=profile(probe+look+anchor+receiver_sphere);
    check(!parsed->pose_look&&!parsed->pose_look_anchor&&opted->pose_look->joint==12&&opted->pose_look->reference==3&&
          opted->pose_look->row[1]==-20480&&opted->pose_look_anchor==0,"explicit look and anchor rows bind independently of order");
    for(const auto& bad:{probe+look+look,probe+anchor,probe+anchor+receiver_capsule,probe+anchor+receiver_root,
                         probe+anchor+receiver_sphere+anchor,probe+look+changed(anchor,"=0","=1")+receiver_sphere,
                         probe+changed(look,"|12|3|","|12|12|"),probe+changed(look,"|-20480|","|0|"),
                         probe+changed(look,"|2048\n","|32768\n"),changed(probe,"variant=normal","variant=edited")+look}){
        auto unchanged=*parsed;
        check(!borg_read_gameplay_profile(bad,&unchanged,nullptr)&&!unchanged.pose_look&&!unchanged.pose_look_anchor,
              "foreign or malformed look profiles refuse transactionally");
    }
    const auto recurring=profile(probe+recovery_look_reset+look+area_recovery+area_landing);
    check(recurring->pose_look_recovery_tail_reset&&!opted->pose_look_recovery_tail_reset,
          "recurring reset is an explicit opt-in on a recovering look recipient");
    for(const auto& bad:{probe+recovery_look_reset,probe+look+recovery_look_reset,
                         probe+area_landing+area_recovery+recovery_look_reset,
                         probe+look+area_landing+area_recovery,
                         probe+look+area_landing+area_recovery+recovery_look_reset+recovery_look_reset}){
        auto unchanged=*parsed;
        check(!borg_read_gameplay_profile(bad,&unchanged,nullptr)&&!unchanged.pose_look_recovery_tail_reset,
              "unbound, undeclared or duplicate recurring reset is refused");
    }
    const std::string spring="ground-pose=flat-legs-v1|15.86|40|10\n"
                             "ground-leg=14|15|16|-2|3|1|2|3\n";
    const std::string exclusive="ground-pose-recovery=clip-exclusive-v1\n";
    const std::string damped="ground-pose-reaction=damped-y-v1|0.8\n";
    const auto reacting=profile(probe+damped+spring);
    check(!parsed->ground_pose_reaction_damping&&reacting->ground_pose_reaction_damping&&
          f32_to_bits(*reacting->ground_pose_reaction_damping)==0x3F4CCCCDu,
          "reaction pose damping is separate and keeps the exact binary32 factor");
    for(const auto& bad:{probe+damped,probe+spring+damped+damped,
                         probe+spring+changed(damped,"|0.8","|1.01"),
                         probe+spring+changed(damped,"|0.8","|nan"),
                         probe+spring+changed(damped,"damped-y-v1","other")}){
        auto unchanged=*parsed;
        check(!borg_read_gameplay_profile(bad,&unchanged,nullptr)&&!unchanged.ground_pose_reaction_damping,
              "invalid or unbound reaction spring policies are transactional");
    }
    const auto joined=profile(probe+exclusive+area_landing+spring+area_recovery+look+recovery_look_reset);
    check(!parsed->ground_pose_recovery_clip_exclusive&&joined->ground_pose_recovery_clip_exclusive&&
          joined->ground_pose&&joined->area_reaction_recovery,"clip pose exclusivity explicitly binds both declarations");
    for(const auto& bad:{probe+exclusive,probe+spring+exclusive,probe+area_landing+area_recovery+exclusive,
                         probe+spring+area_landing+area_recovery,
                         probe+spring+area_recovery+exclusive,
                         probe+spring+area_landing+area_recovery+exclusive+exclusive,
                         probe+spring+area_landing+area_recovery+changed(exclusive,"clip-exclusive-v1","blend-v1")}){
        auto unchanged=*parsed;
        check(!borg_read_gameplay_profile(bad,&unchanged,nullptr)&&!unchanged.ground_pose_recovery_clip_exclusive,
              "missing, ambiguous or undeclared spring/program ownership is refused");
    }
    check(!parsed->area_reaction_landing&&profile(probe+area_landing)->area_reaction_landing->feet[1]==19,
          "landing is receiver-owned and opt-in");
    const std::string heading="area-reaction-heading=sector-turn-v1|116|1.5\n";
    const auto turning=profile(probe+heading);
    check(!parsed->area_reaction_heading&&turning->area_reaction_heading&&
          turning->area_reaction_heading->duration==116&&turning->area_reaction_heading->pose_rate==1.5f&&
          !turning->area_reaction_landing,"body-turn row is receiver-owned and independent of landing");
    for(const auto& bad:{probe+heading+heading,probe+changed(heading,"sector-turn-v1","other"),
                         probe+changed(heading,"|116|","|0|"),probe+changed(heading,"|116|","|601|"),
                         probe+changed(heading,"|1.5","|2.01"),probe+changed(heading,"|1.5","|nan"),
                         changed(probe,"variant=normal","variant=edited")+heading}){
        auto unchanged=*parsed;
        check(!borg_read_gameplay_profile(bad,&unchanged,nullptr)&&!unchanged.area_reaction_heading&&
              unchanged.projectiles[0].id=="parent","unsupported reaction turn is refused transactionally");
    }
    BattleMvpActor aiming;
    aiming.package_move=0;
    battle_mvp_reaction_facing(aiming,{1,0});
    check(aiming.facing==BattlePoint{1,0}&&aiming.aim_facing==BattlePoint{0,1}&&
          std::abs(aiming.upper_body_yaw+1.5707963f)<.000001f,
          "a live attack's relative torso angle preserves its world-space aim");
    for(const auto& bad:{probe+area_landing+area_landing,probe+changed(area_landing,"flat-pose-v1","other"),
                         probe+changed(area_landing,"|12|16|19","|1|16|19"),
                         probe+changed(area_landing,"|12|16|19","|12|16|16"),
                         probe+changed(area_landing,"|0|0|1","|0|-1|1"),
                         probe+changed(area_landing,"|0|0|1","|0|0|1.1"),
                         changed(probe,"variant=normal","variant=edited")+area_landing}){
        BorgGameplayProfile unchanged=*parsed;
        check(!borg_read_gameplay_profile(bad,&unchanged,nullptr)&&!unchanged.area_reaction_landing&&
              unchanged.projectiles[0].id=="parent","unsupported landing declarations are transactional");
    }
    check(profile(probe+area_recovery+area_landing)->area_reaction_recovery->idle_frame==23,
          "recovery windows and markers bind independently of row order");
    for(const auto& bad:{probe+area_recovery,probe+area_landing+area_recovery+area_recovery,
                         probe+area_landing+changed(area_recovery,"|5|9","|9|9"),
                         probe+area_landing+changed(area_recovery,"|23|25","|25|23"),
                         probe+area_landing+changed(area_recovery,"|23|25","|23|29"),
                         probe+area_landing+changed(area_recovery,"|20|30","|20|601")}){
        BorgGameplayProfile unchanged=*parsed;
        check(!borg_read_gameplay_profile(bad,&unchanged,nullptr)&&!unchanged.area_reaction_recovery,
              "unbound, repeated, reversed, empty, or unbounded recovery is transactional");
    }
    check(parsed->projectiles[0].placement_hp==7&&!parsed->projectiles[0].hits_placements&&
          profile(probe+receive)->projectiles[0].hits_placements,"two explicit roles parsed independently");
    const auto pose=profile(paid+carrier+launch);
    check(pose->projectiles[0].placement_launch&&pose->projectiles[0].placement_launch->point_bone==8&&
          pose->projectiles[0].placement_launch->direction_bone==1&&pose->projectiles[0].placement_launch->yaw==-16384,
          "launch roles and signed yaw remain separate profile inputs");
    BorgGameplayProfile canary=*parsed;
    for(auto bad:{paid+carrier+carrier,paid+carrier+"placement-hit=parent\n",paid+"placement-hit=unknown\n",
                  paid+"projectile-placement=parent|wrong|1\n",paid+"projectile-placement=parent|dual-role-v1|0\n",
                  paid+"projectile-placement=parent|dual-role-v1|1001\n",
                  changed(paid,"on-return","180")+carrier,changed(paid,"|stock|1|parent","|stock|2|parent")+carrier,
                  changed(paid,"parent|orb|1","parent|orb|2")+carrier,
                  changed(paid,"grounded|4","any|4")+carrier,
                  changed(paid,"variant=normal","variant=edited")+carrier,
                  paid+carrier+"return-stock=parent|expiry\n",paid+carrier+"blast=parent|expiry|80|12|all\n",
                  probe+receive+"projectile-placement=probe|dual-role-v1|1\n"}){
        std::string error;
        check(!borg_read_gameplay_profile(bad,&canary,&error)&&!error.empty()&&canary.projectiles[0].placement_hp==7,
              "unsupported role, stock, trigger, effect or duplicate leaves prior output untouched");
    }
    canary.projectiles[0].hits_placements=true;
    check(!borg_gameplay_profile_valid(canary),"programmatically contradictory roles also refuse");
    for(auto bad:{paid+"return-stock=parent|expiry\n"+launch,paid+carrier+launch+launch,
                  paid+carrier+changed(launch,"parent","unknown"),paid+carrier+changed(launch,"|8|","|32|"),
                  paid+carrier+changed(launch,"|1|-16384","|32|-16384"),
                  paid+carrier+changed(launch,"32.116","nan"),paid+carrier+changed(launch,"32.116","501"),
                  paid+carrier+changed(launch,"-16384","-32769"),paid+carrier+changed(launch,"-16384","32768"),
                  changed(paid,"|5|0|0|0|28","|5|1|0|0|28")+carrier+launch,
                  paid+carrier+launch+"launch-heading=parent|body\n"}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"invalid launch spec or conflicting launch policy refused");
    }
    const auto schedule=profile(paid+carrier+even+cooldown+launch);
    check(schedule->moves[0].placement_cooldown==5&&schedule->projectiles[0].placement_launch_even&&
          schedule->projectiles[0].placement_launch_even->point_bone==4&&
          schedule->projectiles[0].placement_launch_even->yaw==16384,"bounded opt-ins bind independent of row order");
    for(const auto& bad:{paid+cooldown,paid+carrier+cooldown+cooldown,
                        paid+carrier+changed(cooldown,"|5","|4"),paid+carrier+changed(cooldown,"|5","|601"),
                        paid+carrier+changed(cooldown,"place|","missing|"),
                        changed(paid,"entry-stock=place|stock|1\n","")+carrier+cooldown,
                        changed(paid,"entry-stock=place|stock|1","entry-stock=place|stock|2")+carrier+cooldown,
                        paid+carrier+cooldown+"move=other|b|5|grounded|4|1:0\nrelease=other|1|stock|1|parent\n",
                        paid+carrier+even,paid+carrier+launch+even+even,
                        paid+carrier+launch+changed(even,"|4|","|32|")}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"unbound, ambiguous or out-of-scope schedule refused");
    }
    canary=*schedule;
    canary.moves[0].placement_cooldown=4;
    check(!borg_gameplay_profile_valid(canary),"constructed cooldown must outlast completion");
    canary=*schedule;
    canary.projectiles[0].placement_launch.reset();
    check(!borg_gameplay_profile_valid(canary),"constructed even route must have a base pose");
    const auto armed=profile(paid+command+carrier+cooldown);
    check(armed->placement_command&&armed->placement_command->stock==0&&armed->placement_command->projectile==0,
          "command binds the exact paying stock and parent independently of row order");
    for(const auto& bad:{paid+command,paid+carrier+command+command,
                        paid+carrier+changed(command,"|stock|","|unknown|"),paid+carrier+changed(command,"|parent|","|unknown|"),
                        paid+carrier+changed(command,"=x|","=b|"),paid+carrier+changed(command,"first-placed-v1","all"),
                        paid+carrier+"stock=other|2|on-return\n"+changed(command,"|stock|","|other|"),
                        paid+carrier+command+"move=other|b|5|grounded|4|1:0\nrelease=other|1|stock|1|parent\n",
                        paid+carrier+command+"move=brace|x|10|grounded|4|1:0\nguard=brace|1|2|1|2|all\n",
                        changed(paid,"variant=normal","variant=edited")+carrier+command}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"out-of-scope or ambiguous command row refused");
    }
    canary=*armed;
    canary.moves[0].button=BorgBattleButton::X;
    check(!borg_gameplay_profile_valid(canary),"an in-memory command cannot replace its paid B source");
    canary=*armed;
    canary.placement_command->stock=255;
    check(!borg_gameplay_profile_valid(canary),"an in-memory command cannot address an unbound stock");
    const auto with_area=profile(paid+command_area+carrier+command);
    check(with_area->projectiles[0].placement_terminal_area&&
          with_area->projectiles[0].placement_terminal_area->trigger==BorgPlacementAreaTrigger::Command,
          "command-area binding is independent of row order");
    check(profile(paid+carrier+expiry_area)->projectiles[0].placement_terminal_area->queries==2,
          "expiry area does not require an X command");
    for(const auto& bad:{paid+expiry_area,paid+carrier+command_area,paid+carrier+expiry_area+expiry_area,
                        paid+carrier+changed(expiry_area,"=parent|","=missing|"),
                        paid+carrier+changed(expiry_area,"|expiry|","|actor|"),
                        paid+carrier+changed(expiry_area,"|76|","|0|"),
                        paid+carrier+changed(expiry_area,"|200|","|108|"),
                        paid+carrier+changed(expiry_area,"|2|11","|61|11"),
                        paid+carrier+changed(expiry_area,"|2|11","|2|0"),
                        paid+carrier+expiry_area+"blast=parent|expiry|80|12|all\n"}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"unsupported or combined placement area refused");
    }
    canary=*with_area;
    canary.placement_command.reset();
    check(!borg_gameplay_profile_valid(canary),"an in-memory terminal command cannot bypass its exact X binding");
    const auto shape_clock=profile(paid+carrier+command+area_tail+scaled_area);
    const auto& spec=*shape_clock->projectiles[0].placement_terminal_area;
    check(spec.clock.base_radius==310&&spec.clock.value==.01f&&spec.clock.gain==.1f&&spec.clock.cap==1.25f&&
          spec.retire_delay==33&&spec.queries==16,"scaled area and independent tail bind in either row order");
    check(profile(paid+carrier+expiry_area+area_tail)->projectiles[0].placement_terminal_area->retire_delay==33,
          "an authored linear-radius row can also opt into the tail without changing its clock");
    for(const auto& bad:{paid+carrier+scaled_area,paid+carrier+area_tail,
                        paid+carrier+command+scaled_area+command_area,paid+carrier+command+scaled_area+scaled_area,
                        paid+carrier+command+scaled_area+area_tail+area_tail,
                        paid+carrier+command+scaled_area+changed(area_tail,"|33","|1"),
                        paid+carrier+command+scaled_area+changed(area_tail,"|33","|121"),
                        paid+carrier+command+changed(scaled_area,"|310|","|0|"),
                        paid+carrier+command+changed(scaled_area,"|310|","|1200|"),
                        paid+carrier+command+changed(scaled_area,"|0.1|","|1|"),
                        paid+carrier+command+changed(scaled_area,"|1.25|","|4|")}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"unbound, duplicate or out-of-budget area clock refused");
    }
    canary=*shape_clock;
    canary.projectiles[0].placement_terminal_area->retire_delay=121;
    check(!borg_gameplay_profile_valid(canary),"an in-memory tail cannot evade its visit budget");
    const auto owned_hit=profile(paid+carrier+area_owned_hit+combo_area+command);
    const auto mounts=paid+carrier+command+launch+even+
        "part-placement=left|odd|0.05\npart-record=left|8|5\npart-record=right|4|5\npart-placement=right|even|0.05\n";
    check(profile(mounts)->part_slots[1].placement->parity==0,"stock mounts resolve forward references");
    for(const auto& bad:{changed(mounts,"right|even","right|odd"),changed(mounts,"left|8","left|4"),
                         changed(mounts,"|odd|0.05","|odd|0"),changed(mounts,command,""),changed(mounts,even,""),
                         changed(mounts,"left|odd","missing|odd"),mounts+"part-swap=place|left|1|2|1\n"}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"stock mount requires a unique, fixed matching paid bone");
    }
    check(owned_hit->projectiles[0].placement_terminal_area->owned_placement_damage==4&&
          owned_hit->projectiles[0].placement_terminal_area->trigger==BorgPlacementAreaTrigger::CommandOrAreaDestroyed,
          "owned placement HP and command-or-zero trigger bind independently of row order");
    for(const auto& bad:{paid+carrier+area_owned_hit,paid+carrier+combo_area+area_owned_hit,
                        paid+carrier+combo_area+command,paid+carrier+combo_area+command+area_owned_hit+area_owned_hit,
                        paid+carrier+expiry_area+changed(area_owned_hit,"|owned|","|allied|"),
                        paid+carrier+expiry_area+changed(area_owned_hit,"|owned|","|opposing|"),
                        paid+carrier+expiry_area+changed(area_owned_hit,"|4","|1001"),
                        paid+carrier+changed(expiry_area,"|expiry|","|area-destroyed|")+area_owned_hit}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"unbound, ambiguous or unreachable area hit scope refused");
    }
    const auto with_separate_source=paid+carrier+expiry_area+area_owned_hit+
        "projectile=other|orb|1|5|0|0|0|28|60|9|ignore-floor\nprojectile-placement=other|dual-role-v1|1\n"
        "move=other|b|11|grounded|4|1:0\nrange=other|30\nrelease=other|1|stock|1|other\n"
        "placement-terminal-area=other|area-destroyed|108|76|200|2|11\n";
    check(profile(with_separate_source)->projectiles[1].placement_terminal_area->trigger==BorgPlacementAreaTrigger::AreaDestroyed,
          "a receiver can opt in to the zero-HP trigger without a command when another area can hit it");
    const auto with_friendly=profile(paid+carrier+area_friendly+expiry_area+area_owned_hit);
    const auto& friendly_spec=*with_friendly->projectiles[0].placement_terminal_area;
    check(friendly_spec.friendly.self_damage==5&&friendly_spec.friendly.ally_damage==7&&friendly_spec.damage==11&&
          friendly_spec.owned_placement_damage==4,"body relation rows do not change opponent or placement damage");
    for(const auto& bad:{paid+carrier+area_friendly,paid+carrier+expiry_area+area_friendly+area_friendly,
                        paid+carrier+expiry_area+changed(area_friendly,"=parent|","=missing|"),
                        paid+carrier+expiry_area+changed(area_friendly,"|5|7","|0|0"),
                        paid+carrier+expiry_area+changed(area_friendly,"|5|7","|-1|7"),
                        paid+carrier+expiry_area+changed(area_friendly,"|5|7","|5|10001")}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"unbound or invalid friendly body scope refused");
    }
    canary=*with_friendly;
    canary.projectiles[0].placement_terminal_area->friendly.self_damage=10001;
    check(!borg_gameplay_profile_valid(canary),"in-memory friendly row must respect the same damage budget");
    const auto pose_receivers=profile(paid+carrier+area_pose+receiver_capsule+expiry_area+receiver_sphere);
    check(pose_receivers->projectiles[0].placement_terminal_area->pose_receivers&&
          pose_receivers->area_receivers.size()==2&&pose_receivers->area_receivers[0].bone==2&&
          pose_receivers->area_receivers[0].kind==BorgAreaReceiverKind::Capsule&&
          pose_receivers->area_receivers[1].first==BattleMvpVec{0,10,20}&&
          pose_receivers->area_receivers[1].radius==10&&pose_receivers->area_receivers[1].broad_padding==50&&
          !profile(paid+carrier+expiry_area+receiver_capsule)->projectiles[0].placement_terminal_area->pose_receivers,
          "a terminal query and its receiver layout are independently authored");
    for(const auto& bad:{paid+carrier+area_pose,paid+carrier+expiry_area+area_pose+area_pose,
                        paid+carrier+expiry_area+changed(area_pose,"pose-v1","pose-v2"),
                        paid+carrier+expiry_area+changed(area_pose,"parent","missing"),
                        probe+changed(receiver_sphere,"=1|","=32|"),
                        probe+changed(receiver_sphere,"|10|20","|nan|20"),
                        probe+changed(receiver_sphere,"|10|50","|0|50"),
                        probe+changed(receiver_sphere,"|10|50","|10|1001"),
                        probe+changed(receiver_capsule,"|-30|","|30|"),
                        changed(probe,"variant=normal","variant=edited")+receiver_sphere}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"unsupported area receiver binding must refuse");
    }
    auto oversized=probe;
    for(unsigned i=0;i<=kBorgAreaReceivers;++i)oversized+=receiver_sphere;
    check(!borg_read_gameplay_profile(oversized,&canary,nullptr),"receiver rows cannot exceed the fixed budget");
    canary=*pose_receivers;
    canary.area_receivers[0].last=canary.area_receivers[0].first;
    check(!borg_gameplay_profile_valid(canary),"programmatic degenerate capsule refused");
    const auto root=profile(probe+changed(receiver_root,"=-16","=0")+changed(receiver_sphere,"=1|","=0|"));
    check(root->area_receivers[0].collider_root_y==0&&root->area_receivers[0].kind==BorgAreaReceiverKind::Sphere&&
          !root->area_receivers[1].collider_root_y&&root->area_receivers[0].first==root->area_receivers[1].first,
          "explicit zero collider-root shift is distinct from logical bone zero");
    for(const auto& bad:{probe+receiver_root+receiver_root,probe+changed(receiver_root,"-16","501"),
                         probe+changed(receiver_root,"-16","-501"),probe+changed(receiver_root,"-16","nan"),
                         probe+changed(receiver_root,"root-sphere","root-capsule"),
                         changed(probe,"variant=normal","variant=edited")+receiver_root}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"invalid or out-of-scope collider-root shape refused");
    }
    canary=*root;canary.area_receivers[0].bone=1;
    check(!borg_gameplay_profile_valid(canary),"a collider-root shape cannot also bind a logical joint");
    canary=*root;canary.area_receivers[0].kind=BorgAreaReceiverKind::Capsule;canary.area_receivers[0].last={1,10,20};
    check(!borg_gameplay_profile_valid(canary),"collider-root capsules remain unsupported");
    const auto flight=profile(paid+carrier+area_reaction+expiry_area);
    check(flight->projectiles[0].placement_terminal_area->reaction_flight->elevation==45&&
          !flight->projectiles[0].placement_terminal_area->reaction_flight->origin_angles,
          "area reaction is explicitly bound to the declared terminal area independent of row order");
    for(const auto& bad:{paid+carrier+area_reaction,paid+carrier+expiry_area+area_reaction+area_reaction,
                         paid+carrier+expiry_area+changed(area_reaction,"parent|","missing|"),
                         paid+carrier+expiry_area+changed(area_reaction,"above-floor-v1","above-floor-v2"),
                         paid+carrier+expiry_area+changed(area_reaction,"|20|45|","|81|45|"),
                         paid+carrier+expiry_area+changed(area_reaction,"|20|45|","|20|90|"),
                         paid+carrier+expiry_area+changed(area_reaction,"|1|2|30","|-1|2|30"),
                         paid+carrier+expiry_area+changed(area_reaction,"|1|2|30","|1|0|30"),
                         paid+carrier+expiry_area+changed(area_reaction,"|1|2|30","|1|2|nan")}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"invalid authored area reaction refused");
    }
    canary=*flight;
    canary.projectiles[0].placement_terminal_area->reaction_flight->max_fall_speed=0;
    check(!borg_gameplay_profile_valid(canary),"programmatic area reaction needs a positive fall-speed limit");
    const auto origin=profile(paid+carrier+area_retention+area_origin_reaction+expiry_area);
    const auto& aim=*origin->projectiles[0].placement_terminal_area->reaction_flight;
    check(aim.origin_angles&&aim.origin_angles->yaw==-1&&aim.origin_angles->pitch==32&&
          aim.elevation==0&&aim.retained_pose_ticks==4,"one origin policy takes signed offsets and preserves independent retention");
    const auto signed_limits=profile(paid+carrier+expiry_area+changed(area_origin_reaction,"|-1|32|","|-128|127|"));
    check(signed_limits->projectiles[0].placement_terminal_area->reaction_flight->origin_angles->yaw==-128&&
          signed_limits->projectiles[0].placement_terminal_area->reaction_flight->origin_angles->pitch==127,
          "signed byte endpoints are admitted");
    canary=*flight;
    for(const auto& bad:{paid+carrier+area_origin_reaction,paid+carrier+expiry_area+area_reaction+area_origin_reaction,
                         paid+carrier+expiry_area+area_origin_reaction+area_origin_reaction,
                         paid+carrier+expiry_area+changed(area_origin_reaction,"|-1|32|","|-129|32|"),
                         paid+carrier+expiry_area+changed(area_origin_reaction,"|-1|32|","|-1|128|"),
                         paid+carrier+expiry_area+changed(area_origin_reaction,"|-1|32|","|-1|31.5|"),
                         paid+carrier+expiry_area+changed(area_origin_reaction,"|-1|32|","|32|"),
                         paid+carrier+expiry_area+changed(area_origin_reaction,"origin-v1","v1")}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr)&&
              !canary.projectiles[0].placement_terminal_area->reaction_flight->origin_angles,
              "mixed or invalid origin reaction leaves the old definition untouched");
    }
    canary=*origin;
    canary.projectiles[0].placement_terminal_area->reaction_flight->elevation=45;
    check(!borg_gameplay_profile_valid(canary),"a programmatic origin policy cannot also declare elevation");
    const auto retained=profile(paid+carrier+area_retention+expiry_area+area_reaction);
    check(borg_package_retains_area_pose(*retained)&&!borg_package_retains_area_pose(*flight)&&
          retained->projectiles[0].placement_terminal_area->reaction_flight->retained_pose_ticks==4,
          "retained-local pose is a separate duration on one declared reaction");
    for(const auto& bad:{paid+carrier+expiry_area+area_retention,
                         paid+carrier+expiry_area+area_reaction+area_retention+area_retention,
                         paid+carrier+expiry_area+area_reaction+changed(area_retention,"|4","|0"),
                         paid+carrier+expiry_area+area_reaction+changed(area_retention,"|4","|65"),
                         paid+carrier+expiry_area+area_reaction+changed(area_retention,"parent|","missing|"),
                         paid+carrier+expiry_area+area_reaction+changed(area_retention,"retained-local-v1","other")}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"missing, duplicate or invalid retained-local declaration refused");
    }
    canary=*retained;canary.projectiles[0].placement_terminal_area->reaction_flight->retained_pose_ticks=65;
    check(!borg_gameplay_profile_valid(canary),"programmatic retention uses the same visit budget");
}

BattleMvpConfig setup(std::string_view left,std::string_view right,f32 gap=220){
    BattleMvpConfig c;
    c.packages={profile(left),profile(right)};
    c.spawn={BattlePoint{0,0},BattlePoint{0,gap}};
    return c;
}

void tick(NativeBattleMvp& world,bool left=false,bool right=false,const IBattleMvpTerrain* terrain=nullptr){
    const auto b=[](bool enabled){return enabled?BorgBattleInputs{BorgBattleInputs::b,BorgBattleInputs::b,0}:BorgBattleInputs{};};
    check(world.step({},false,terrain,nullptr,nullptr,nullptr,{b(left),b(right)}),"advance ordinary shared tick");
}

const BorgBattleEvent* event(const NativeBattleMvp& world,Event kind,u32 object=0){
    for(const auto& e:world.package_events())if(e.kind==kind&&(!object||e.object==object))return &e;
    return nullptr;
}

bool ordered(const NativeBattleMvp& world,std::initializer_list<Event> expected){
    auto next=expected.begin();
    for(const auto& e:world.package_events())if(next!=expected.end()&&e.kind==*next)++next;
    return next==expected.end();
}

void no_carrier(bool placement,bool sound=false){
    NativeBattleMvp world;
    auto rules=paid+(placement?carrier:"return-stock=parent|expiry\n");
    if(sound)rules+=command+area_owned_hit+changed(combo_area,"command-or-area-destroyed","command-damage-expiry")+sounds;
    const auto c=setup(rules,filler,800);
    check(world.start(c),"start paid release with eventual carrier exhaustion");
    for(unsigned i=0;i<NativeBattleMvp::max_projectiles/8;++i){
        tick(world,false,true);tick(world);tick(world);tick(world);
    }
    check(world.shots_spawned()==NativeBattleMvp::max_projectiles&&
          std::none_of(world.projectiles().begin(),world.projectiles().end(),[](const auto& v){return v.slot_free();}),
          "ordinary authored projectiles fill the real pool");
    tick(world,true);tick(world);
    check(world.shots_spawned()==NativeBattleMvp::max_projectiles&&
          ordered(world,{Event::StockSpent,Event::EmitRefused})&&!event(world,Event::PlacementPublished)&&!event(world,Event::ProjectileShapeRefused),
          "no capacity means no new carrier or shape");
    const auto* returned=event(world,Event::StockReturned);
    check(world.package_action(0).stocks[0].current==(placement?2:1)&&
          (placement?(returned&&returned->object==0&&ordered(world,{Event::StockSpent,Event::EmitRefused,Event::StockReturned})):!returned),
           "only placement returns a refused debit on the same visit, naming no object");
    check(bool(event(world,Event::ReleaseSound))==sound&&!event(world,Event::ImpactSound)&&
          (!sound||ordered(world,{Event::StockSpent,Event::EmitRefused,Event::StockReturned,Event::ReleaseSound})),
          "paid placement sounds after a failed factory; no child cue");
}

void no_shape(bool swept=false){
    NativeBattleMvp world;
    const auto rules=paid+carrier+(swept?"placement-shape=parent|swept-sphere-v1|0.5\n":"");
    auto c=setup(rules,rules,800);
    c.impact_shape_slots=1;
    check(world.start(c),"same shape pool for both paid carriers");
    tick(world,true,true);tick(world);
    const auto& accepted=world.projectiles()[0];
    const auto& refused=world.projectiles()[1];
    const auto a=accepted.id,b=refused.id;
    const auto shape=world.placement_shape(a);
    check(shape&&shape->object==a&&shape->hp==7&&shape->radius==28&&shape->owner==0&&
          (swept?shape->kind==NativePlacementShapeKind::Capsule&&shape->endpoints[1]==accepted.position:
                 shape->centre==accepted.position)&&!refused.placement_publication&&
          !world.placement_shape(b)&&refused.placement==Phase::StockDue&&!refused.active&&!refused.slot_free()&&
          world.package_action(1).stocks[0].current==1&&world.shots_spawned()==2&&
          event(world,Event::PlacementPublished,a)&&event(world,Event::ProjectileShapeRefused,b)&&
          event(world,Event::PlacementClosed,b)&&!event(world,Event::StockReturned)&&!event(world,Event::Retired,b),
          "one published shape consumes one cell; the other carrier is allocated but not usable");
    tick(world);
    check(world.package_action(1).stocks[0].current==2&&refused.placement==Phase::CellDue&&
          !refused.slot_free()&&event(world,Event::StockReturned,b)&&!world.placement_shape(b)&&!event(world,Event::Retired,b),
          "next visit returns the paid unit but still owns the carrier cell");
    tick(world);
    const auto* closed=event(world,Event::Retired,b);
    check(closed&&refused.slot_free()&&!event(world,Event::StockReturned)&&world.placement_shape(a),
          "third visit returns only the refused carrier; survivor shape is unchanged");
    tick(world);
    check(!event(world,Event::Retired,b)&&!event(world,Event::StockReturned)&&world.hits()==0,"no automatic retry, second return or damage");
}

void receives(bool admitted){
    NativeBattleMvp world;
    check(world.start(setup(paid+carrier,probe+(admitted?receive:""))),"start shared carrier contact");
    tick(world,true);tick(world);
    const auto id=world.projectiles()[0].id;
    check(world.placement_shape(id)&&world.projectiles()[0].life==60,"birth keeps the declared countdown");
    tick(world,false,true);tick(world);
    auto shape=world.placement_shape(id);
    if(!admitted){
        tick(world);
        check(!event(world,Event::PlacementHit)&&world.placement_shape(id)->hp==7&&world.actors()[0].health==97,
              "ordinary unopted shot passes the shape and keeps its body rule");
        return;
    }
    check(shape&&shape->hp==4&&world.hits()==0&&world.actors()[0].health==100&&world.actors()[1].damage_credited==0&&
          event(world,Event::PlacementHit,id)&&event(world,Event::PlacementHit,id)->value==3,
          "explicit direct shot consumes itself on the same shape, with no actor credit");
    for(unsigned n=0;n<2;++n){
        tick(world);tick(world);tick(world);tick(world,false,true);tick(world);
    }
    check(!world.placement_shape(id)&&!world.projectiles()[0].slot_free()&&event(world,Event::PlacementHit,id)&&
          event(world,Event::PlacementHit,id)->value==1&&event(world,Event::PlacementClosed,id)&&world.hits()==0,
          "lethal carrier hit spends neither actor HP nor accounting and immediately closes both roles");
    tick(world);
    check(event(world,Event::StockReturned,id)&&!world.projectiles()[0].slot_free(),"return the paying actor's stock after close");
    tick(world);
    check(event(world,Event::Retired,id)&&world.projectiles()[0].slot_free()&&!world.placement_shape(id),"return the cell separately");
}

void outgoing_and_expiry(){
    NativeBattleMvp world;
    check(world.start(setup(paid+carrier,probe,100)),"close body contact during publication");
    tick(world,true);tick(world);
    const auto object=world.projectiles()[0].id;
    check(ordered(world,{Event::PlacementPublished,Event::Hit,Event::PlacementClosed})&&event(world,Event::Hit,object)&&
          world.actors()[1].health==91&&!world.placement_shape(object),"outgoing uses the same newly admitted object, then both roles close");
    tick(world);tick(world);
    check(world.projectiles()[0].slot_free()&&world.package_action(0).stocks[0].current==2,"close returns once");

    check(world.start(setup(changed(paid,"|28|60|","|28|3|")+carrier,probe,800)),"short authored lifetime");
    tick(world,true);tick(world);
    const auto& shot=world.projectiles()[0];
    check(shot.life==3&&shot.placement_published(),"opening visit is not a countdown tick");
    tick(world);check(shot.life==2&&shot.placement_published(),"first active decrement");
    tick(world);check(shot.life==1&&shot.placement_published(),"second active decrement");
    tick(world);check(shot.life==0&&!shot.placement_published()&&shot.placement==Phase::StockDue,"expiry closes before return");
}

void stage_precedes_receiving(){
    struct Wall final:IBattleMvpTerrain {
        bool height(f32,f32,f32,f32* out)const override{*out=0;return true;}
        bool supports_projectile_stage()const override{return true;}
        bool projectile_stage(const BattleMvpVec&,const BattleMvpVec&,NativeBorgStageProjectileHit* out)const override{
            *out={true,.25f,1,7};return true;
        }
    } wall;
    NativeBattleMvp world;
    const auto c=setup(paid+carrier,changed(probe,"ignore-floor","stop-on-stage")+receive);
    check(!world.start(c)&&world.start(c,&wall),"a stage-shot still requires a supported stage");
    tick(world,true,false,&wall);tick(world,false,false,&wall);
    const auto id=world.projectiles()[0].id;
    tick(world,false,true,&wall);tick(world,false,false,&wall);
    const auto shape=world.placement_shape(id);
    check(shape&&shape->hp==7&&event(world,Event::StageImpact)&&!event(world,Event::PlacementHit)&&world.hits()==0,
          "an earlier stage contact occludes the shared shape and cannot debit its HP");
}

void launch_policy(){
    struct Origins final:IBorgBattleOrigins {
        BattleMvpPlacementLaunch sample{{3,60,10},{0,.6f,.8f}};
        mutable unsigned calls=0;
        bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{
            check(false,"placement query must not silently use an ordinary socket");return false;
        }
        bool placement_launch(const BattleMvpPlacementQuery& query,BattleMvpPlacementLaunch* out)const override {
            check(query.world().placement_query_current(query)&&query.world().tick()==2&&query.owner()==0&&
                  query.move()==0&&query.frame()==1&&query.spec().yaw==-16384,"exact paid marker grants a current query");
            ++calls;*out=sample;return true;
        }
    } origins;
    NativeBattleMvp world;
    const auto config=setup(paid+carrier+launch,probe,800);
    const auto attempt=[&](const IBorgBattleOrigins* provider){
        check(world.start(config),"start exact placement launch definition");
        tick(world,true);
        check(world.step({},false,nullptr,nullptr,nullptr,nullptr,{},provider),"ordinary paid marker dispatch");
    };
    attempt(&origins);
    const auto& shot=world.projectiles()[0];
    const auto* bound=event(world,Event::PlacementPoseLaunch,shot.id);
    check(origins.calls==1&&shot.placement_published()&&shot.previous==origins.sample.point&&
          shot.velocity==BattleMvpVec{0,3,4}&&bound&&bound->value==2049&&
          ordered(world,{Event::StockSpent,Event::PlacementPoseLaunch,Event::Emitted,Event::PlacementPublished})&&
          world.package_action(0).stocks[0].current==1,"full normalized pose direction drives the real shared carrier");
    for(bool missing:{false,true}){
        origins.sample.direction={0,0,2};
        attempt(missing?nullptr:&origins);
        check(!world.shots_spawned()&&!event(world,Event::PlacementPublished)&&
              ordered(world,{Event::StockSpent,Event::PlacementPoseRefused,Event::EmitRefused,Event::StockReturned})&&
              world.package_action(0).stocks[0].current==2,
              "invalid or missing pose creates no carrier and returns the paid unit without a proxy fallback");
    }
}

constexpr u8 b=BorgBattleInputs::b;
constexpr BorgBattleInputs press{b,b,0},hold{0,b,0};
constexpr u8 x=BorgBattleInputs::x;
constexpr BorgBattleInputs command_press{x,x,0},command_hold{0,x,0};
struct GateOrigins final:IBorgBattleOrigins {
    struct Choice {unsigned owner;u8 bone;s16 yaw,paid;};
    u8 channel=0;
    f32 offset_x=0;
    mutable std::vector<Choice> seen;
    bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{return false;}
    bool placement_launch(const BattleMvpPlacementQuery& q,BattleMvpPlacementLaunch* out)const override{
        check(q.world().placement_query_current(q)&&q.frame()==1,"each selected pose is queried only at the paid marker");
        const auto& spec=q.spec();
        seen.push_back({q.owner(),spec.point_bone,spec.yaw,q.world().package_action(q.owner()).stocks[channel].current});
        *out={{300+offset_x,150,0},{spec.yaw<0?-1.f:1.f,0,0}};
        return true;
    }
};
void gated_tick(NativeBattleMvp& world,const GateOrigins& origins,BorgBattleInputs a={},BorgBattleInputs b={}){
    check(world.step({},false,nullptr,nullptr,nullptr,nullptr,{a,b},&origins),"advance gated placement tick");
}

void gated_sequence(){
    const auto config=setup(changed(paid,"stock=stock|2|on-return\n","stock=decoy|2|on-return\nstock=stock|2|on-return\n")+
                            carrier+launch+even+cooldown,probe,800);
    NativeBattleMvp world;
    GateOrigins provider;
    provider.channel=1;
    check(world.start(config),"start independent placement gate with another stock channel");
    const auto& action=world.package_action(0);
    gated_tick(world,provider,press);
    check(ordered(world,{Event::PlacementCooldownArmed,Event::Started})&&!event(world,Event::StockSpent)&&
          action.placement_cooldown[0]==5&&action.stocks[1].current==2,"arm at accepted input, not at the marker");
    gated_tick(world,provider,hold);
    check(provider.seen.size()==1&&provider.seen[0].bone==8&&provider.seen[0].yaw==-16384&&provider.seen[0].paid==1&&
          action.stocks[0].current==2&&action.placement_cooldown[0]==4&&world.projectiles()[0].velocity[0]==-5,
          "one debit selects the odd pose from its paying channel, not the untouched even pool");
    gated_tick(world,provider);gated_tick(world,provider);
    gated_tick(world,provider,press);
    const auto* blocked=event(world,Event::PlacementCooldownRefused);
    check(blocked&&blocked->value==1&&!event(world,Event::Started)&&!event(world,Event::StockSpent),
          "fresh B with one unit remaining is refused even on the completion visit");
    gated_tick(world,provider,hold);
    check(!action.placement_cooldown[0]&&!event(world,Event::Started)&&provider.seen.size()==1,
          "keeping a refused edge held through zero does not retry it");
    gated_tick(world,provider);gated_tick(world,provider,press);gated_tick(world,provider);
    check(provider.seen.size()==2&&provider.seen[1].bone==4&&provider.seen[1].yaw==16384&&provider.seen[1].paid==0&&
          world.projectiles()[1].velocity[0]==5&&world.shots_spawned()==2,"post-debit zero selects the even pose");
    for(unsigned i=0;i<3;++i)gated_tick(world,provider);
    gated_tick(world,provider,press);
    check(ordered(world,{Event::PlacementCooldownArmed,Event::EntryStockRefused})&&!event(world,Event::Started)&&
          action.placement_cooldown[0]==5&&provider.seen.size()==2,"open fresh B with empty stock arms but has no action");
    gated_tick(world,provider);
    gated_tick(world,provider,press);
    check(event(world,Event::PlacementCooldownRefused)&&!event(world,Event::EntryStockRefused)&&
          action.placement_cooldown[0]==3,"positive cooldown is checked before stock and is never rearmed by a blocked edge");
    const auto before=world.tick();
    check(world.set_paused(true),"pause active round");
    gated_tick(world,provider);
    check(world.tick()==before&&action.placement_cooldown[0]==3,"game pause advances no actor visits");
    check(world.start(config)&&!action.placement_cooldown[0],"new round does not inherit the placement clock");
}

void gated_refunds(){
    NativeBattleMvp world;
    GateOrigins provider;
    const auto placement=paid+carrier+launch+even+cooldown;
    check(world.start(setup(placement,filler,800)),"open no-carrier retry control");
    for(unsigned i=0;i<NativeBattleMvp::max_projectiles/8;++i){
        gated_tick(world,provider,{},press);
        for(unsigned n=0;n<3;++n)gated_tick(world,provider);
    }
    gated_tick(world,provider,press);gated_tick(world,provider);
    check(ordered(world,{Event::StockSpent,Event::EmitRefused,Event::StockReturned})&&
          world.package_action(0).stocks[0].current==2&&world.package_action(0).placement_cooldown[0]==4,
          "no carrier returns the paid unit during the marker without resetting the input clock");
    for(unsigned n=0;n<3;++n)gated_tick(world,provider);
    gated_tick(world,provider,press);gated_tick(world,provider);
    check(event(world,Event::StockReturned)&&provider.seen.size()==2&&provider.seen[0].bone==8&&
          provider.seen[1].bone==8&&provider.seen[0].paid==1&&provider.seen[1].paid==1,
          "earliest repeat payment after a no-carrier refund selects the same odd pose");

    auto config=setup(changed(paid,"|28|60|","|28|3|")+carrier,placement,800);
    config.impact_shape_slots=1;
    provider.seen.clear();
    check(world.start(config),"open no-shape retry control");
    gated_tick(world,provider,press,press);gated_tick(world,provider);
    check(event(world,Event::ProjectileShapeRefused)&&world.package_action(1).stocks[0].current==1&&
          world.package_action(1).placement_cooldown[0]==4,"the first paid carrier has no shape while another owns the pool");
    gated_tick(world,provider);
    check(event(world,Event::StockReturned)&&world.package_action(1).stocks[0].current==2&&
          world.package_action(1).placement_cooldown[0]==3,"delayed shape refund also leaves the clock alone");
    gated_tick(world,provider);gated_tick(world,provider);
    gated_tick(world,provider,{},press);
    check(event(world,Event::PlacementCooldownArmed)&&event(world,Event::Started)&&!event(world,Event::StockSpent),
          "the first zero visit admits a new press without moving its release marker");
    gated_tick(world,provider);
    check(event(world,Event::PlacementPublished)&&provider.seen.size()==2&&provider.seen[0].owner==1&&
          provider.seen[1].owner==1&&provider.seen[0].bone==8&&provider.seen[1].bone==8&&provider.seen[1].paid==1,
          "the retry publishes with the same post-refund pose, not a per-attempt toggle");
}

void command_tick(NativeBattleMvp& world,BorgBattleInputs left={},BorgBattleInputs right={},bool jump=false){
    std::array<GamePadState,2> pads{};
    pads[0].b=jump;
    check(world.step(pads,false,nullptr,nullptr,nullptr,nullptr,{left,right}),"advance placement command tick");
}
bool command_refused(const NativeBattleMvp& world,BorgPlacementCommandRefusal reason){
    const auto* refusal=event(world,Event::PlacementCommandRefused);
    return refusal&&refusal->value==u16(reason)&&!refusal->object&&!event(world,Event::PlacementCommand);
}
void command_order(){
    NativeBattleMvp world;
    const auto config=setup(paid+carrier+cooldown+command,probe,800);
    check(world.start(config),"open opt-in command");
    const auto& action=world.package_action(0);
    command_tick(world,command_press);
    check(command_refused(world,BorgPlacementCommandRefusal::StockFull)&&action.stocks[0].current==2&&
          !event(world,Event::Started)&&!world.shots_spawned(),"full stock refuses without starting any move");

    command_tick(world,press);command_tick(world);
    const auto first=world.projectiles()[0].id;
    command_tick(world);command_tick(world);command_tick(world);command_tick(world,press);command_tick(world);
    const auto second=world.projectiles()[1].id;
    check(world.placement_shape(first)&&world.placement_shape(second)&&action.stocks[0].current==0,
          "pay two held-in-world placements before the command");
    command_tick(world,command_press);
    const auto* selected=event(world,Event::PlacementCommand,first);
    check(selected&&selected->move==BorgBattleActionState::none&&selected->value==0&&
          ordered(world,{Event::PlacementCommand,Event::PlacementClosed})&&event(world,Event::PlacementClosed,first)&&
          !event(world,Event::Started)&&!event(world,Event::StockSpent)&&!event(world,Event::StockReturned)&&
          !world.placement_shape(first)&&world.placement_shape(second)&&world.projectiles()[0].placement==Phase::StockDue&&
          action.move==0&&action.frame==2&&action.placement_cooldown[0]==3&&action.stocks[0].current==0,
          "fresh X closes only the first parent during active B, without occupying the actor's move or clock");
    command_tick(world,command_hold);
    check(event(world,Event::StockReturned,first)&&!event(world,Event::PlacementCommand)&&
          world.projectiles()[0].placement==Phase::CellDue&&world.placement_shape(second)&&action.stocks[0].current==1,
          "next visit returns the first parent's unit without freeing its cell or consuming held X");
    command_tick(world,command_hold);
    check(event(world,Event::Retired,first)&&!event(world,Event::StockReturned)&&!event(world,Event::PlacementCommand)&&
          world.projectiles()[0].slot_free()&&world.placement_shape(second),
          "third visit frees only the first cell with no second command");

    command_tick(world,press);command_tick(world);
    const auto third=world.projectiles()[0].id;
    check(third>second&&world.placement_shape(third)&&world.placement_shape(second),
          "next placement recycles the earlier storage slot but not its order");
    command_tick(world,command_press);
    check(event(world,Event::PlacementCommand,second)&&world.placement_shape(third)&&!world.placement_shape(second),
          "fresh X selects the older object in the higher slot, not the newest in the recycled slot");
    command_tick(world);
    check(event(world,Event::StockReturned,second),"second parent owns its own return token");
    command_tick(world,command_press);
    check(event(world,Event::PlacementCommand,third)&&event(world,Event::Retired,second)&&
          !event(world,Event::StockSpent)&&action.stocks[0].current==1,"fresh X can close the remaining parent without any debit");
    command_tick(world,command_hold);
    check(event(world,Event::StockReturned,third)&&!event(world,Event::PlacementCommand)&&action.stocks[0].current==2,
          "all paid units return exactly once, including the recycled cell");
    command_tick(world,command_hold);
    check(event(world,Event::Retired,third)&&world.projectiles()[0].slot_free()&&world.shots_spawned()==3&&!world.hits(),
          "commands never create a child, blast or contact credit");
}

void command_refusals_and_owner(){
    NativeBattleMvp world;
    const auto policy=paid+carrier+command;
    check(world.start(setup(policy,policy,800)),"open two independent owners using the same local projectile index");
    command_tick(world,{u8(b|x),u8(b|x),0});
    check(command_refused(world,BorgPlacementCommandRefusal::SimultaneousPress)&&event(world,Event::Started),
          "simultaneous fresh buttons refuse X without replacing normal B");

    check(world.start(setup(policy,policy,800)),"reset the simultaneous-edge control");
    command_tick(world,{},press);command_tick(world,press);
    const auto rival=world.projectiles()[0].id;
    command_tick(world,command_press);
    const auto own=world.projectiles()[1].id;
    check(command_refused(world,BorgPlacementCommandRefusal::NoPublishedParent)&&event(world,Event::StockSpent)&&
          event(world,Event::PlacementPublished,own)&&world.placement_shape(rival),
          "the command cannot use a newborn before publication or choose the other owner");
    command_tick(world,command_hold);
    check(!event(world,Event::PlacementCommand)&&world.placement_shape(own),"refusal never queues a request for the next visit");
    command_tick(world);
    command_tick(world,command_press);
    check(event(world,Event::PlacementCommand,own)&&world.placement_shape(rival),
          "a later fresh command still chooses only its owner, even with an older rival");
    command_tick(world,{},command_press);
    check(event(world,Event::PlacementCommand,rival)&&event(world,Event::StockReturned,own)&&
          world.package_action(0).stocks[0].current==2&&world.package_action(1).stocks[0].current==1,
          "both actors retain separate stock and command custody");

    check(world.start(setup(policy,probe,800)),"restart for grounded-only command control");
    command_tick(world,press);command_tick(world);
    const auto active=world.projectiles()[0].id;
    command_tick(world,command_press,{},true);
    check(!world.actors()[0].grounded&&command_refused(world,BorgPlacementCommandRefusal::OwnerUnavailable)&&
          world.placement_shape(active),"jump and fresh X do not command from the unqualified airborne context");
    command_tick(world,command_hold);
    check(!event(world,Event::PlacementCommand)&&world.placement_shape(active),"airborne refusal does not queue");
}

void command_damage_expiry(){
    no_carrier(true,true);
    using Cause=BattlePlacementAreaCause;
    const auto recipe=paid+changed(carrier,"|7\n","|1\n")+command+area_owned_hit+
        changed(combo_area,"command-or-area-destroyed","command-damage-expiry")+
        "impact-record-bank=effects.hsd\narea-visual-key=parent|18|static|0|1|1|1|1\n";
    NativeBattleMvp world;
    for(bool incoming:{false,true})for(bool fresh:{false,true}){
        check(world.start(setup(recipe,probe+receive,incoming?220:100)),"open contact latch test");
        tick(world,true);tick(world);
        const auto& parent=world.projectiles()[0];
        if(incoming){tick(world,false,true);tick(world);}
        check(event(world,incoming?Event::PlacementHit:Event::Hit,parent.id)&&parent.placement_published()&&
              parent.placement_contact_pending==!incoming&&parent.placement_hp==unsigned(!incoming)&&
              !event(world,Event::PlacementAreaRequested),"contact writes one pending exit without closing early");
        const auto root=parent.position;
        command_tick(world,fresh?command_press:BorgBattleInputs{});
        const auto* request=event(world,Event::PlacementAreaRequested,parent.id);
        check(request&&request->value==u16(fresh?Cause::Command:incoming?Cause::DirectDestroyed:Cause::Outgoing)&&
              event(world,Event::PlacementAreaBound)&&world.shots_spawned()==(incoming?3:2)&&
              world.impact_records()[0].position==root&&world.impact_records()[0].ticks==1&&
              parent.placement==Phase::StockDue,"X beats either contact and only one child binds at the retained root");
        tick(world);
        check(event(world,Event::StockReturned,parent.id)&&!world.impact_records()[0].ticks,
              "short artwork can expire before the child shape");
    }
    struct Wall final:IBattleMvpTerrain {
        bool height(f32,f32,f32,f32* out)const override{*out=0;return true;}
        bool supports_projectile_stage()const override{return true;}
        bool projectile_stage(const BattleMvpVec& a,const BattleMvpVec& b,NativeBorgStageProjectileHit* out)const override{
            *out={a!=b,.25f,1,7};return true;
        }
    } wall;
    const auto staged=changed(recipe,"ignore-floor","stop-on-stage");
    BorgGameplayProfile rejected;
    for(const auto& bad:{paid+carrier+sounds,paid+carrier+command+command_area+sounds,recipe+sounds+sounds,
                         recipe+changed(sounds,"audio/bound","../bound"),recipe+changed(sounds,"parent","absent"),
                         recipe+sounds+"release-sound=place|1|audio/other.pcm\n"})
        check(!borg_read_gameplay_profile(bad,&rejected,nullptr),"placement pair requires one unambiguous command/damage/expiry route");
    check(!borg_read_gameplay_profile(staged,&rejected,nullptr),"stage exit requires placement flight");
    for(bool full:{false,true}){
        auto c=setup(staged+sounds+"placement-flight=parent|speed-first-bob-v1|0.1|0|384|40|150|0.125\n",probe,800);
        if(full)c.impact_shape_slots=1;
        check(!world.start(c)&&world.start(c,&wall),"stage placement needs a supported terrain");
        tick(world,true,false,&wall);tick(world,false,false,&wall);
        check(ordered(world,{Event::StockSpent,Event::Emitted,Event::ReleaseSound})&&
              !event(world,Event::ImpactSound),"caller cue follows the paid attempt");
        const auto& parent=world.projectiles()[0];
        const auto start=parent.position;
        tick(world,false,false,&wall);
        const auto* request=event(world,Event::PlacementAreaRequested,parent.id);
        check(request&&request->value==u16(Cause::Stage)&&event(world,Event::StageImpact,parent.id)&&
              std::abs(parent.position[2]-start[2]-4.9f*.25f)<.001f&&world.projectiles()[1].position==parent.position&&
              event(world,full?Event::PlacementAreaRefused:Event::PlacementAreaBound)&&
               bool(world.impact_records()[0].ticks)==!full,"stage contact clips the root; refused shape cannot start artwork");
        const auto* sound=event(world,Event::ImpactSound);
        check(!event(world,Event::ReleaseSound)&&(full?!sound:
              sound&&sound->object==world.projectiles()[1].id&&sound->source_object==parent.id&&
              ordered(world,{Event::PlacementAreaBound,Event::ImpactSound,Event::PlacementClosed})),
              "only a bound child can play the explosion cue");
        tick(world,false,false,&wall);
        check(event(world,Event::StockReturned,parent.id)&&!event(world,Event::ImpactSound),
              "either shape outcome preserves stock timing without replaying the cue");
    }
}

void terminal_area_lifecycle(bool via_command){
    const auto route=via_command?paid+command+command_area:changed(paid,"|28|60|","|28|3|")+expiry_area;
    NativeBattleMvp world;
    check(world.start(setup(route+carrier,probe,225)),"start authored terminal area control");
    command_tick(world,press);command_tick(world);
    const auto& parent=world.projectiles()[0];
    check(parent.placement_published()&&!event(world,Event::PlacementAreaRequested),"opening a parent is not a terminal trigger");
    if(via_command)command_tick(world,command_press);
    else for(unsigned i=0;i<3;++i)command_tick(world);
    const auto& area=world.projectiles()[1];
    const auto parent_id=parent.id,area_id=area.id;
    check(ordered(world,{Event::PlacementAreaRequested,Event::PlacementAreaAllocated,Event::PlacementAreaBound,Event::PlacementClosed})&&
          event(world,Event::PlacementAreaRequested,parent_id)&&event(world,Event::PlacementAreaBound,area_id)&&
          parent.placement==Phase::StockDue&&area.placement_area==AreaPhase::Bound&&area.placement_area_parent==parent_id&&
          area.owner==0&&area.position==parent.position&&area.package_return_stock==255&&area.life==2&&
          !area.placement_area_published()&&!area.active&&!world.placement_shape(area_id)&&!event(world,Event::Hit)&&
          !event(world,Event::StockReturned)&&world.package_action(0).stocks[0].current==1&&world.shots_spawned()==2,
          "separate child binds at the terminal point without publication, contact, or stock return this visit");
    const auto born=world.tick();
    command_tick(world,via_command?command_hold:BorgBattleInputs{});
    const auto* hit=event(world,Event::Hit,area_id);
    check(world.tick()==born+1&&event(world,Event::StockReturned,parent_id)&&
          ordered(world,{Event::PlacementAreaPublished,Event::Hit})&&area.placement_area_published()&&
          area.package_radius==184&&area.life==1&&hit&&hit->actor==0&&hit->recipient==1&&hit->value==11&&
          world.actors()[0].health==100&&world.actors()[0].damage_credited==11&&world.package_action(0).stocks[0].current==2,
          "first publication uses the shared opponent contact and the child's own ID, independent of parent stock");
    command_tick(world);
    check(event(world,Event::Retired,parent_id)&&parent.slot_free()&&area.placement_area_published()&&
          area.placement_area_parent==parent_id&&area.package_radius==200&&area.life==0&&!event(world,Event::Hit)&&
          world.actors()[1].health==89,"same child persists past the parent's cell return and contacts each opponent once");
    command_tick(world);
    check(event(world,Event::PlacementAreaClosed,area_id)&&!area.placement_area_published()&&!area.slot_free()&&
          !event(world,Event::StockReturned),"authored query budget closes the area shape without a stock token");
    command_tick(world);
    check(event(world,Event::PlacementAreaRetired,area_id)&&area.slot_free()&&world.shots_spawned()==2&&
          world.package_action(0).stocks[0].current==2&&!event(world,Event::StockReturned),"only the child cell remains to return");
}

void terminal_area_no_shape(bool via_command,bool scaled_tail=false){
    const auto route=via_command?paid+command+(scaled_tail?scaled_area+area_tail:command_area):
                                 changed(paid,"|28|60|","|28|3|")+expiry_area;
    auto cfg=setup(route+carrier,probe,225);
    cfg.impact_shape_slots=1;
    NativeBattleMvp world;
    check(world.start(cfg),"start terminal request with one shared shape");
    command_tick(world,press);command_tick(world);
    const auto& parent=world.projectiles()[0];
    check(parent.placement_published(),"parent owns the only shape before the terminal event");
    if(via_command)command_tick(world,command_press);
    else for(unsigned i=0;i<3;++i)command_tick(world);
    const auto& child=world.projectiles()[1];
    const auto refused=event(world,Event::PlacementAreaRefused,child.id);
    check(refused&&refused->value==u16(BorgPlacementAreaRefusal::NoShape)&&
          ordered(world,{Event::PlacementAreaRequested,Event::PlacementAreaAllocated,Event::PlacementAreaRefused,Event::PlacementClosed})&&
          child.placement_area==AreaPhase::ShapeRefused&&!child.package_impact_shape&&!child.slot_free()&&
          parent.placement==Phase::StockDue&&world.package_action(0).stocks[0].current==1,
          "child cell is real but no shape can be borrowed before parent closure");
    command_tick(world);
    check(event(world,Event::StockReturned,parent.id)&&child.placement_area==AreaPhase::CellDue&&!child.placement_area_published()&&
          !event(world,Event::PlacementAreaBound)&&!event(world,Event::PlacementAreaPublished),
          "freed parent shape does not retry child binding and does not delay parent stock");
    command_tick(world);
    check(event(world,Event::Retired,parent.id)&&event(world,Event::PlacementAreaRetired,child.id)&&parent.slot_free()&&
          child.slot_free()&&!world.hits()&&world.package_action(0).stocks[0].current==2,
          "refused child frees its own cell once, without returning stock or damage");
}

void terminal_area_no_carrier(){
    const auto tails=filler+"projectile=tail|bullet|7|1|0|0|0|1|600|1|ignore-floor\n"
                           "move=last|x|11|grounded|3|1:0\nrelease=last|1|none|0|tail\n";
    const auto place=changed(paid,"|28|60|","|28|600|")+carrier+command+command_area;
    NativeBattleMvp world;
    check(world.start(setup(place,tails,1000)),"start shared carrier pool control");
    for(unsigned i=0;i<NativeBattleMvp::max_projectiles/8;++i){
        if(i==0)command_tick(world,press,press);
        else if(i+1==NativeBattleMvp::max_projectiles/8)command_tick(world,{},command_press);
        else command_tick(world,{},press);
        for(unsigned n=0;n<3;++n)command_tick(world);
    }
    const auto& parent=world.projectiles()[0];
    check(parent.placement_published()&&world.shots_spawned()==NativeBattleMvp::max_projectiles&&
          std::none_of(world.projectiles().begin(),world.projectiles().end(),[](const auto& obj){return obj.slot_free();}),
          "paid parent and ordinary authored filler exhaust the real carrier pool");
    command_tick(world,command_press);
    const auto* refused=event(world,Event::PlacementAreaRefused,parent.id);
    check(refused&&refused->value==u16(BorgPlacementAreaRefusal::NoCarrier)&&
          ordered(world,{Event::PlacementCommand,Event::PlacementAreaRequested,Event::PlacementAreaRefused,Event::PlacementClosed})&&
          !event(world,Event::PlacementAreaAllocated)&&world.package_action(0).stocks[0].current==1,
          "full carrier pool refuses before giving the child an ID, without changing parent closure");
    command_tick(world,command_hold);check(event(world,Event::StockReturned,parent.id),"parent return is independent of child refusal");
    command_tick(world,command_hold);
    check(event(world,Event::Retired,parent.id)&&parent.slot_free()&&!event(world,Event::PlacementAreaAllocated)&&
          world.shots_spawned()==NativeBattleMvp::max_projectiles&&world.package_action(0).stocks[0].current==2,
          "availability on a later visit never retries the request");
}

void terminal_area_trigger_refusals(){
    NativeBattleMvp world;
    const auto short_paid=changed(paid,"|28|60|","|28|3|")+carrier;
    check(world.start(setup(short_paid+command+command_area,probe,800)),"a command-only parent can expire");
    command_tick(world,press);command_tick(world);
    for(unsigned i=0;i<3;++i)command_tick(world);
    check(event(world,Event::PlacementClosed)&&!event(world,Event::PlacementAreaRequested)&&world.shots_spawned()==1,
          "natural expiry does not run the command-only trigger");
    check(world.start(setup(short_paid+command+expiry_area,probe,800)),"an expiry-only parent can be commanded");
    command_tick(world,press);command_tick(world);command_tick(world,command_press);
    check(event(world,Event::PlacementCommand)&&event(world,Event::PlacementClosed)&&!event(world,Event::PlacementAreaRequested),
          "command does not run the expiry-only trigger");
    auto cfg=setup(paid+carrier,short_paid+expiry_area,800);
    cfg.impact_shape_slots=1;
    check(world.start(cfg),"a refused opening is never a terminal area producer");
    command_tick(world,press,press);command_tick(world);
    check(event(world,Event::ProjectileShapeRefused)&&!event(world,Event::PlacementAreaRequested)&&world.shots_spawned()==2,
          "only already-published parents are eligible for a terminal request");
}

void terminal_area_scaled_clock(){
    // Complete key-20 bound-radius sequence from the original loaded receipt.
    constexpr std::array<u32,17> radii{
        0x40466666,0x42086666,0x42823334,0x42C03333,0x42FE3333,0x431E1999,0x433D199A,0x435C199A,
        0x437B199B,0x438D0CCE,0x439C8CCE,0x43AC0CCE,0x43BB8CCE,0x43C1C000,0x43C1C000,0x43C1C000,0x43C1C000};
    auto config=setup(paid+carrier+command+scaled_area+area_tail,probe,520);
    config.impact_shape_slots=2;
    NativeBattleMvp world;
    check(world.start(config),"start authored scale clock and inert carrier tail");
    command_tick(world,press);command_tick(world);command_tick(world,command_press);
    const auto origin=world.tick();
    const auto& parent=world.projectiles()[0];
    const auto& area=world.projectiles()[1];
    const auto parent_id=parent.id,area_id=area.id;
    check(area.placement_area==AreaPhase::Bound&&std::bit_cast<u32>(area.package_radius)==radii[0]&&
          area.life==16&&area.placement_area_tail_left==33&&!area.placement_area_published(),
          "bound visit uses initial scaled radius, no query or tail decrement");
    for(unsigned n=2;n<=17;++n){
        command_tick(world);
        check(world.tick()==origin+n-1&&area.placement_area_published()&&area.life==17-n&&
              std::bit_cast<u32>(area.package_radius)==radii[n-1]&&area.placement_area_tail_left==33&&
              !event(world,Event::Hit)&&!world.placement_shape(area_id),
              "all sixteen published radii use binary32 scale growth and one radius multiply, not world addition");
        if(n==2)check(event(world,Event::StockReturned,parent_id)&&!parent.slot_free(),
                      "child publication leaves the parent stock return unchanged");
        if(n==3)check(event(world,Event::Retired,parent_id)&&parent.slot_free(),"parent retires even with child published");
    }
    command_tick(world); // visit 18
    check(event(world,Event::PlacementAreaClosed,area_id)&&area.placement_area==AreaPhase::Tail&&
          !area.package_impact_shape&&!area.slot_free()&&area.placement_area_tail_left==33,
          "shape drops on visit 18; the inert tail keeps only its occupied carrier cell");
    for(unsigned n=19;n<=51;++n){
        std::array<GamePadState,2> pads{};
        pads[1].dpad_up=true; // this opponent enters the old radius during the tail
        const auto input=n==19||n==24?press:BorgBattleInputs{};
        check(world.step(pads,false,nullptr,nullptr,nullptr,nullptr,{input,{}}),"advance the inert tail control");
        check(!event(world,Event::Hit)&&!event(world,Event::StockReturned,area_id)&&!area.placement_area_published()&&
              !area.package_impact_shape&&area.placement_area_parent==parent_id,"tail neither participates nor changes credit");
        if(n<51)check(area.placement_area==AreaPhase::Tail&&!area.slot_free()&&area.placement_area_tail_left==51-n&&
                      !event(world,Event::PlacementAreaRetired,area_id),"inert tail holds exactly its declared visits");
        if(n==25)check(world.projectiles()[0].placement_published()&&world.projectiles()[2].placement_published()&&
                       parent.id!=parent_id&&area.id==area_id,
                       "two fresh parents reuse both released shapes, but cannot reuse the tail's carrier cell");
    }
    const auto& opponent=world.actors()[1];
    check(event(world,Event::PlacementAreaRetired,area_id)&&world.tick()==origin+50&&area.slot_free()&&
          std::hypot(opponent.position[0]-area.position[0],opponent.position[2]-area.position[2])<area.package_radius&&
          opponent.health==100&&world.shots_spawned()==4&&world.package_action(0).stocks[0].current==0,
          "visit 51 releases only the inert cell after a living opponent has entered its old radius");
}

void owned_area_hit_lethal(bool fresh_x,bool full_shapes){
    const auto fragile=changed(carrier,"|7\n","|1\n");
    auto config=setup(paid+fragile+launch+command+combo_area+area_owned_hit,paid+carrier+launch,800);
    config.impact_shape_slots=3;
    NativeBattleMvp world;
    GateOrigins poses;
    check(world.start(config),"start authored own-placement cascade");
    gated_tick(world,poses,press);gated_tick(world,poses);
    for(unsigned n=0;n<3;++n)gated_tick(world,poses);
    gated_tick(world,poses,press);gated_tick(world,poses);
    const auto& first=world.projectiles()[0];const auto& sibling=world.projectiles()[1];
    const auto first_id=first.id,sibling_id=sibling.id;
    gated_tick(world,poses,command_press,full_shapes?press:BorgBattleInputs{});
    const auto& area=world.projectiles()[2];
    check(area.placement_area==AreaPhase::Bound&&!event(world,Event::PlacementAreaHit),"bound area cannot yet damage its sibling");
    gated_tick(world,poses);
    const auto* hit=event(world,Event::PlacementAreaHit,sibling_id);
    check(hit&&hit->value==1&&hit->recipient==0&&hit->source_object==area.id&&sibling.placement_area_zero_pending&&
          sibling.placement_published()&&world.placement_shape(sibling_id)->hp==0&&
          !event(world,Event::PlacementClosed,sibling_id)&&!event(world,Event::StockReturned,sibling_id)&&
          event(world,Event::StockReturned,first_id)&&world.package_action(0).stocks[0].current==1&&
          !world.hits()&&!world.actors()[0].damage_credited&&!world.actors()[0].damage_taken,
          "lethal placement HP write keeps the shape and debt through the hit visit, never credits a body");
    if(full_shapes){
        const auto& other=world.projectiles()[3];
        check(other.owner==1&&other.placement_published()&&other.placement_hp==7&&
              std::hypot(area.position[0]-other.position[0],area.position[1]-other.position[1],
                         area.position[2]-other.position[2])<=area.package_radius+other.package_radius&&
              !event(world,Event::PlacementAreaHit,other.id),
              "an overlapping foreign published placement is excluded");
    }
    gated_tick(world,poses,fresh_x?command_press:BorgBattleInputs{});
    const auto* requested=event(world,Event::PlacementAreaRequested,sibling_id);
    const auto* allocated=event(world,Event::PlacementAreaAllocated);
    check(requested&&allocated&&requested->value==u16(fresh_x?BattlePlacementAreaCause::Command:BattlePlacementAreaCause::AreaDestroyed)&&
          bool(event(world,Event::PlacementCommand,sibling_id))==fresh_x&&
          ordered(world,{Event::PlacementAreaRequested,Event::PlacementAreaAllocated,Event::PlacementClosed})&&
          event(world,Event::PlacementClosed,sibling_id)&&!event(world,Event::PlacementAreaHit,sibling_id)&&
          sibling.placement==Phase::StockDue&&!sibling.placement_area_zero_pending&&!world.placement_shape(sibling_id)&&
          world.package_action(0).stocks[0].current==1&&!event(world,Event::StockReturned,sibling_id),
          "next visit picks one terminal cause, with fresh accepted X first");
    const auto second_id=allocated->object;
    const auto second=std::find_if(world.projectiles().begin(),world.projectiles().end(),
                                   [&](const auto& obj){return obj.id==second_id;});
    check(second!=world.projectiles().end()&&second->placement_area_parent==sibling_id&&second->owner==0&&
          second->position==sibling.position&&
          second->placement_area==(full_shapes?AreaPhase::ShapeRefused:AreaPhase::Bound),
          "child has the sibling root and a separate carrier and shape outcome");
    if(full_shapes)check(event(world,Event::PlacementAreaRefused,second_id),"full independent shape pool refuses the second child");
    gated_tick(world,poses);
    check(event(world,Event::StockReturned,sibling_id)&&sibling.placement==Phase::CellDue&&
          world.package_action(0).stocks[0].current==2&&bool(event(world,Event::PlacementAreaPublished,second_id))==!full_shapes,
          "stock returns next even if the second area cannot publish");
    gated_tick(world,poses);
    check(sibling.slot_free()&&event(world,Event::Retired,sibling_id)&&!event(world,Event::StockReturned,sibling_id)&&
          (!full_shapes||(second->slot_free()&&event(world,Event::PlacementAreaRetired,second_id)))&&
          !world.hits()&&!world.actors()[0].damage_credited,"carrier and failed child release without extra stock or body credit");
}

void owned_area_hit_once(bool enabled,bool beyond,bool self=false){
    const auto config=setup(paid+carrier+launch+command+command_area+(enabled?area_owned_hit:"")+
                            (self?"placement-terminal-area-friendly=parent|5|0\n":""),probe,800);
    NativeBattleMvp world;GateOrigins poses;
    if(self)poses.offset_x=-200.f;
    check(world.start(config),"open nonlethal owned-hit controls");
    gated_tick(world,poses,press);gated_tick(world,poses);
    const auto first_id=world.projectiles()[0].id;
    for(unsigned n=0;n<3;++n)gated_tick(world,poses);
    if(beyond)poses.offset_x=600.f;
    gated_tick(world,poses,press);gated_tick(world,poses);
    const auto& sibling=world.projectiles()[1];
    gated_tick(world,poses,command_press);gated_tick(world,poses);
    const auto* hit=event(world,Event::PlacementAreaHit,sibling.id);
    check((enabled&&!beyond)?(hit&&hit->value==4&&sibling.placement_hp==3):(!hit&&sibling.placement_hp==7),
           "only an opted-in overlapping placement is debited");
    check(world.actors()[0].damage_taken==(self?5u:0u)&&world.hits()==unsigned(self)&&
          event(world,Event::StockReturned,first_id)&&world.package_action(0).stocks[0].current==1,
          "simultaneous self contact leaves the owned placement debit and parent return independent");
    gated_tick(world,poses);
    check(!event(world,Event::Hit)&&!event(world,Event::PlacementAreaHit)&&sibling.placement_published()&&
          sibling.placement_hp==(enabled&&!beyond?3:7)&&
          !sibling.placement_area_zero_pending,"one area cannot debit the same surviving placement again");
}

void owned_area_hit_recycled_slot(){
    const auto fragile=changed(carrier,"|7\n","|1\n");
    const auto hold_area=changed(command_area,"|2|11","|16|11");
    const auto config=setup(paid+fragile+launch+command+hold_area+area_owned_hit,probe,800);
    NativeBattleMvp world;GateOrigins poses;
    check(world.start(config),"open reusable receiver cell control");
    gated_tick(world,poses,press);gated_tick(world,poses);gated_tick(world,poses,command_press);
    const auto& area=world.projectiles()[1];
    const auto& receiver=world.projectiles()[0];
    gated_tick(world,poses);gated_tick(world,poses);
    check(receiver.slot_free()&&area.placement_area_published(),"first parent leaves the standing area before cell reuse");
    u32 previous=area.placement_area_parent;
    for(unsigned repeat=0;repeat<2;++repeat){
        gated_tick(world,poses,press);gated_tick(world,poses);
        const auto* hit=event(world,Event::PlacementAreaHit,receiver.id);
        check(receiver.id!=previous&&hit&&hit->source_object==area.id&&receiver.placement_area_zero_pending,
              "same area can hit a new receiver identity in a recycled physical cell");
        previous=receiver.id;
        gated_tick(world,poses);
        check(event(world,Event::PlacementClosed,receiver.id)&&!event(world,Event::PlacementAreaRequested,receiver.id),
              "a command-only declaration cannot spawn a child from automatic area HP closure");
        gated_tick(world,poses);gated_tick(world,poses);
        check(receiver.slot_free()&&area.placement_area_published()&&world.package_action(0).stocks[0].current==2,
              "recycled receiver independently returns its own stock and carrier");
    }
}

BattleMvpConfig area_body_roster(std::string_view owner,std::string_view ally,std::string_view foe){
    auto config=setup(owner,ally,220);
    config.declared_actors=3;config.teams_declared=true;config.teams={0,0,1};
    config.actor_radius=30;
    config.spawn={BattlePoint{0,0},BattlePoint{80,60},BattlePoint{0,220}};
    config.packages[2]=profile(foe);
    config.team_force={200,200};
    return config;
}
void area_body_tick(NativeBattleMvp& world,BorgBattleInputs source={},BorgBattleInputs ally={}){
    const std::array<GamePadState,kBattleMvpMaxActors> pads{};
    const std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{source,ally};
    check(world.step_roster(pads,inputs,false),"advance authored friendly area roster");
}
void area_body_recipients(bool self,bool ally,bool masked=false,bool guarded=false){
    auto root=paid+carrier+command+command_area+"damage-attack-key=42\n";
    if(self||ally)root+=changed(area_friendly,"|5|7","|"+std::to_string(self?5:0)+"|"+std::to_string(ally?7:0));
    if(masked)root+="damage-mask=2\n";
    const auto teammate=probe+(masked?"damage-immunity=42\n":"")+
        (guarded?"move=brace|x|11|grounded|4|1:0\nguard=brace|1|1|3.14|1|all\n":"");
    NativeBattleMvp world;
    check(world.start(area_body_roster(root,teammate,probe)),"admit authored three-body area scopes");
    area_body_tick(world,press);area_body_tick(world);
    const auto parent=world.projectiles()[0].id;
    area_body_tick(world,command_press,guarded?command_press:BorgBattleInputs{});
    const auto area=world.projectiles()[1].id;
    check(!world.hits()&&world.projectiles()[1].placement_area==AreaPhase::Bound,"friendly declaration does not hit on binding");
    area_body_tick(world);
    const std::array<u16,3> expected{u16(self&&!masked?5:0),u16(ally&&!masked&&!guarded?7:0),11};
    unsigned mask=0,last=0;
    for(const auto& e:world.package_events())if(e.kind==Event::Hit){
        check(e.object==area&&e.actor==0&&e.recipient<3&&expected[e.recipient]&&e.value==expected[e.recipient]&&
              !(mask&(1u<<e.recipient))&&(!mask||e.recipient>last),"one shared body event per eligible relation in seat order");
        mask|=1u<<e.recipient;last=e.recipient;
    }
    for(unsigned i=0;i<3;++i){
        const auto& receiver=world.actors()[i];
        check(bool(mask&(1u<<i))==bool(expected[i])&&receiver.health==100u-expected[i]&&
              receiver.damage_taken==expected[i]&&receiver.hits_taken==bool(expected[i]),
              "body HP and received ledger match the selected relation; masks and guard still refuse");
    }
    const auto& owner=world.actors()[0];
    check(owner.damage_credited==11&&owner.hits_dealt==1&&owner.ally_damage_credited==expected[1]&&
          owner.ally_hits_dealt==bool(expected[1])&&world.team_tally()==std::array<u32,2>{100,0}&&
          world.team_force()==std::array<unsigned,2>{200,189}&&bool(event(world,Event::GuardBlocked,area))==guarded,
          "self gives no credit, ally has its own ledger and guard, and only the opponent affects per-hit Force and tally");
    check(event(world,Event::StockReturned,parent)&&world.package_action(0).stocks[0].current==2&&
          !event(world,Event::PlacementAreaHit),"body relations do not change parent or placement HP bookkeeping");
    area_body_tick(world);
    check(!event(world,Event::Hit)&&!event(world,Event::GuardBlocked,area),"a blocked or accepted body is not retried");
}

std::string area_amount_rows(bool credit,bool tier=true){
    std::string text;
    for(std::string_view role:{"receive","credit"}){
        if(role=="credit"&&!credit)continue;
        const auto base="damage-"+std::string(role);
        for(unsigned bank=0;bank<2;++bank){
            const auto header="="+std::to_string(bank);
            text+=base+header+"|1|1\n";
            for(const auto& [suffix,cells]:{std::pair{"-setting",kBorgDamageSettings},
                                            std::pair{"-rank",kBorgDamageRanks},std::pair{"-hp",kBorgDamageLadderCells},
                                            std::pair{"-force",kBorgDamageLadderCells}}){
                text+=base+suffix+header;
                for(unsigned i=0;i<cells;++i)text+="|1";
                text+='\n';
            }
        }
    }
    if(tier){
        text+="damage-tier-receive=30";
        for(unsigned i=0;i<kBorgDamageTierCells;++i)text+=i?"|0.5":"|1";
        text+='\n';
    }
    return text;
}

enum class AmountCase {Ordinary,Guard,Overflow};
void ordered_area_amount(AmountCase mode){
    const auto rich=area_amount_rows(true),defender=area_amount_rows(false);
    const auto source=paid+changed(carrier,"|7\n","|1\n")+command+
        "placement-terminal-area=parent|command|500|1|510|4|20\n"
        "placement-terminal-area-hit=parent|owned|20\n"
        "placement-terminal-area-friendly=parent|20|0\n";
    if(mode==AmountCase::Ordinary){
        BorgGameplayProfile canary;
        for(const auto& bad:{source+area_amount, paid+carrier+rich+area_amount, source+rich+area_amount+area_amount,
                             source+rich+changed(area_amount,"|tier|","|fallback|"),
                             source+rich+changed(area_amount,"|1|","|17|")}){
            check(!borg_read_gameplay_profile(bad,&canary,nullptr)&&canary.projectiles.empty(),
                  "ordered amount needs one parent area, complete rows and bounded explicit options");
        }
    }
    auto a=std::make_shared<BorgGameplayProfile>(*profile(source+area_amount+rich+
        "damage-matchup-group=area-source\ndamage-matchup-from=area-source|2\n"));
    auto b=std::make_shared<BorgGameplayProfile>(*profile(changed(probe,"health=100\n","health=4\n")+defender+
        (mode==AmountCase::Guard?"move=brace|x|11|grounded|4|1:0\nguard=brace|1|1|3.14|1|all\n":"")));
    auto c=std::make_shared<BorgGameplayProfile>(*profile(probe+defender+"area-damage-receive-relative=2\n"));
    a->damage_credit_indexed.setting.sides[1][5]=1.25f;
    for(auto& cell:a->damage_credit_hp.sides[1])cell=2;
    a->damage_credit_hp.sides[1][0]=1;
    b->damage_receive_indexed.setting.sides[0][11]=2;
    b->damage_receive_indexed.rank.sides[0][2]=.5f;
    c->damage_receive_hp.sides[1][7]=1.5f;
    c->damage_receive_indexed.rank.sides[1][3]=2;
    c->damage_receive_force.sides[1].fill(2);
    c->damage_receive_force.sides[1][0]=1;
    if(mode==AmountCase::Overflow){
        const auto high=[](auto& table){for(auto& row:table.sides)row.fill(4);};
        high(a->damage_credit_indexed.setting);high(a->damage_credit_indexed.rank);
        high(a->damage_credit_hp);high(a->damage_credit_force);
        for(const auto& receiver:{a,b,c}){
            high(receiver->damage_receive_indexed.setting);high(receiver->damage_receive_indexed.rank);
            high(receiver->damage_receive_hp);high(receiver->damage_receive_force);
        }
    }
    BattleMvpConfig config;
    config.packages={a,b,c};config.declared_actors=3;config.teams_declared=true;config.teams={0,1,1};
    config.spawn={BattlePoint{0,0},BattlePoint{0,225},BattlePoint{200,0}};
    config.damage_indices=BattleMvpDamageIndices{{5,11},{1,2,3},3,{1,0,1},3};
    config.team_force={100,100};
    NativeBattleMvp world;
    if(mode==AmountCase::Ordinary){
        auto bad=config;bad.damage_indices->bank_count=0;
        check(!world.start(bad),"area amount never infers an actor bank from its team");
        bad=config;bad.team_force[1]=0;
        check(!world.start(bad),"untracked Force cap cannot become a neutral row");
        bad=config;bad.packages[2]=profile(probe+area_amount_rows(false,false));
        check(!world.start(bad),"missing live tier profile refuses a nonexempt route");
        bad=config;bad.packages[2]=profile(probe);
        check(!world.start(bad),"no defense fallback on a declared route");
    }
    check(world.start(config)&&world.has_ordered_area_amount(),"start ordered area with explicit actor and team sources");
    area_body_tick(world,press);
    for(unsigned n=0;n<4;++n)area_body_tick(world);
    area_body_tick(world,press);area_body_tick(world);
    const auto sibling=world.projectiles()[1].id;
    area_body_tick(world,command_press,mode==AmountCase::Guard?command_press:BorgBattleInputs{});
    const auto area=world.projectiles()[2].id;
    check(world.projectiles()[2].placement_area==AreaPhase::Bound&&!event(world,Event::PlacementAreaAmountRequested),
          "binding an area does not request damage");
    area_body_tick(world);
    std::vector<std::pair<u8,u16>> body;
    for(const auto& e:world.package_events())if(e.kind==Event::PlacementAreaAmountRequested&&e.object==area)
        body.emplace_back(e.recipient,e.value);
    if(mode==AmountCase::Overflow){
        const auto refusals=[&](){return std::count_if(world.package_events().begin(),world.package_events().end(),
            [](const auto& e){return e.kind==Event::PlacementAreaAmountRefused;});};
        check(body.empty()&&refusals()==4&&!world.hits()&&world.placement_shape(sibling)->hp==1,
              "overflow cannot write HP or fall back to authored raw damage");
        area_body_tick(world);
        check(refusals()==4&&!world.hits(),"refusal did not spend body contact or a placement hit token");
        return;
    }
    const bool guarded=mode==AmountCase::Guard;
    using Hit=std::pair<u8,u16>;
    check(body==(guarded?std::vector<Hit>{{0,12},{2,50}}:std::vector<Hit>{{0,12},{1,25},{2,50}})&&
          bool(event(world,Event::GuardBlocked,area))==guarded,
          "actor banks and ranks use seat, settings and frozen Force use team, and guard precedes the numeric request");
    const auto* linked=event(world,Event::PlacementAreaAmountRequested,sibling);
    const auto* write=event(world,Event::PlacementAreaHit,sibling);
    check(linked&&linked->value==6&&linked->recipient==0&&linked->source_object==area&&write&&write->value==1&&
          world.placement_shape(sibling)->hp==0,"owned placement reads linked defense without fighter matchup or body HP");
    check(world.actors()[0].health==88&&world.actors()[1].health==(guarded?4u:0u)&&world.actors()[2].health==50&&
          world.actors()[0].damage_credited==(guarded?50u:54u)&&!world.actors()[0].ally_damage_credited&&
          world.actors()[1].damage_taken==(guarded?0u:4u)&&world.team_force()==std::array<unsigned,2>{100,guarded?50u:46u},
          "split request from live HP clamp and preserve native removed-HP ledger and Force");
    area_body_tick(world);
    check(!event(world,Event::PlacementAreaAmountRequested)&&!event(world,Event::Hit),
          "accepted and guarded contacts keep the existing once-per-area token");
}

void area_body_ko(){
    const auto owner=changed(paid,"health=100\n","health=3\n")+carrier+command+command_area+area_friendly+"ko-force-cost=40\n";
    const auto ally=changed(probe,"health=100\n","health=2\n")+"ko-force-cost=70\n";
    auto config=area_body_roster(owner,ally,probe+"ko-force-cost=90\n");
    config.ko_force_pools=BattleKoForcePools{150,100};
    NativeBattleMvp world;
    check(!world.start(config),"explicit KO Force still refuses mixed legacy Force pools");
    config.team_force={};
    check(world.start(config),"admit authored lethal same-team contact and independent KO Force");
    area_body_tick(world,press);area_body_tick(world);area_body_tick(world,command_press);
    check(world.ko_force_remaining()==config.ko_force_pools,"no KO Force debit at area bind");
    area_body_tick(world);
    const auto& a=world.actors();
    const auto& debits=world.ko_force_debits();
    check(!a[0].health&&!a[1].health&&a[2].health==89&&world.hits()==3&&
          a[0].damage_taken==3&&a[1].damage_taken==2&&a[0].damage_credited==11&&a[0].ally_damage_credited==2,
          "an admitted query finishes its body scan after self-KO, crediting only actual HP removed");
    check(debits[0]&&debits[1]&&!debits[2]&&debits[0]->source==0&&debits[1]->source==0&&
          debits[0]->team==0&&debits[1]->team==0&&debits[0]->before==150&&debits[0]->after==110&&
          debits[1]->before==110&&debits[1]->after==40&&world.ko_force_remaining()==BattleKoForcePools{40,100}&&
          world.team_tally()==std::array<u32,2>{100,0}&&world.result()==BattleMvpResult::SasukeWins,
          "victim-owned KO debits are not friendly outgoing credit or a new result rule");
    const auto ended=world.tick();
    area_body_tick(world);
    check(world.tick()==ended&&world.hits()==3&&world.ko_force_remaining()==BattleKoForcePools{40,100},
          "ended rounds do not repeat either KO debit");
}

void pose_receiver_geometry(){
    const auto body=profile(probe+receiver_capsule+receiver_sphere);
    const auto capsule=battle_mvp_area_receiver_shape(body->area_receivers[0],{{-30,0,0},{30,0,0}});
    const auto sphere=battle_mvp_area_receiver_shape(body->area_receivers[1],{{0,0,0}});
    check(capsule&&sphere&&capsule->broad_overlap({0,25,0},5)&&sphere->broad_overlap({0,25,0},5)&&
          !capsule->overlaps({0,25,0},5)&&!sphere->overlaps({0,25,0},5)&&!capsule->broad_overlap({0,0,100},5),
          "broad overlap is not narrow capsule or sphere contact");
    check(capsule->overlaps({10,15,0},5)&&capsule->overlaps({45,0,0},5)&&
          !capsule->overlaps({45.01f,0,0},5)&&!capsule->overlaps({0,15.01f,0},5)&&
          sphere->overlaps({0,15,0},5)&&!sphere->overlaps({0,15.01f,0},5),
          "narrow contact is inclusive at the capsule side, end cap and sphere");
    auto spec=body->area_receivers[0];
    const f32 nan=std::numeric_limits<f32>::quiet_NaN();
    check(!battle_mvp_area_receiver_shape(spec,{{1,2,3},{1,2,3}})&&
          !battle_mvp_area_receiver_shape(spec,{{1,2,3},{1,nan,3}}),
          "collapsed or nonfinite world capsules cannot publish");
}

struct AreaReceiverOrigins final:IBorgBattleOrigins {
    enum Mode {Miss,Hit,Refused,Incomplete,Collapsed};
    Mode mode=Miss;
    const NativeBattleMvp foreign{};
    mutable unsigned calls=0;
    mutable u32 seen_tick=0;
    bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{return false;}
    bool area_receivers(const BattleMvpAreaReceiverQuery& query,std::span<BattleMvpAreaReceiverPoints> out)const override{
        const auto& world=query.world();
        check(world.area_receiver_query_current(query)&&!foreign.area_receiver_query_current(query)&&query.target()==1&&
              out.size()==2&&query.specs().data()==world.config().packages[1]->area_receivers.data()&&seen_tick!=world.tick(),
              "only a current receiver query supplies one complete sample per visit");
        seen_tick=world.tick();++calls;
        if(mode==Refused)return false;
        const auto& pos=world.projectiles()[1].position;
        out[0].first={pos[0]-30,pos[1]+(mode==Miss?220.f:120.f),pos[2]};
        out[0].last=out[0].first;
        if(mode!=Collapsed)out[0].last[0]+=60;
        if(mode!=Incomplete)out[1].first={pos[0],out[0].first[1],pos[2]};
        return true;
    }
};
void placement_area_pose_receivers(bool opt_in,bool has_rows,bool has_provider,AreaReceiverOrigins::Mode mode){
    using Refusal=BattleMvpAreaReceiverRefusal;
    const auto rules=paid+carrier+command+changed(command_area,"|108|76|200|2|11","|184|16|200|3|11")+(opt_in?area_pose:"");
    const auto target=probe+(has_rows?receiver_capsule+receiver_sphere:"");
    NativeBattleMvp world;
    AreaReceiverOrigins origins;origins.mode=mode;
    check(world.start(setup(rules,target)),"start with independently declared pose receive shapes");
    const auto tick=[&](BorgBattleInputs a={}){
        check(world.step({},false,nullptr,nullptr,nullptr,nullptr,{a,{}},has_provider?&origins:nullptr),"advance pose area tick");
    };
    tick(press);tick();tick(command_press);
    const auto parent=world.projectiles()[0].id,area=world.projectiles()[1].id;
    check(!origins.calls&&world.projectiles()[1].placement_area==AreaPhase::Bound&&!world.hits(),
          "binding does not sample or hit receivers before publication");
    tick();
    const auto* refused=event(world,Event::PlacementAreaReceiverRefused,area);
    auto reason=Refusal::None;
    if(opt_in){
        if(!has_rows)reason=Refusal::NoProfile;
        else if(!has_provider||mode==AreaReceiverOrigins::Refused)reason=Refusal::Unavailable;
        else if(mode==AreaReceiverOrigins::Incomplete||mode==AreaReceiverOrigins::Collapsed)reason=Refusal::InvalidPoints;
    }
    check((refused?refused->value:0)==u16(reason)&&(!refused||refused->recipient==1)&&
          origins.calls==unsigned(opt_in&&has_rows&&has_provider),
          "a missing, invalid or partial pose refuses without using the legacy proxy");
    const bool hit=!opt_in||(mode==AreaReceiverOrigins::Hit&&reason==Refusal::None);
    check(world.hits()==unsigned(hit)&&world.actors()[1].health==(hit?89u:100u)&&
          event(world,Event::StockReturned,parent)&&world.package_action(0).stocks[0].current==2&&
          world.projectiles()[1].package_radius==200.f&&world.projectiles()[1].placement_area_published(),
          "separate receiver outcome leaves the parent return and area radius/life unchanged");
    // Keep the very same area radius and token; only the published sample moves.
    if(opt_in&&reason==Refusal::None&&mode==AreaReceiverOrigins::Miss){
        origins.mode=AreaReceiverOrigins::Hit;
        tick();
        check(world.hits()==1&&world.actors()[1].health==89&&event(world,Event::Hit,area)&&
              world.projectiles()[1].package_radius==200.f&&origins.calls==2,
              "fresh points can hit where the previous broad-pass/narrow-miss did not");
        tick();
        check(world.hits()==1&&!event(world,Event::Hit,area)&&origins.calls==3,
              "multiple overlapping shapes and repeated visits debit body HP just once");
    }
}
enum class AirCase {Floor,Pose,Limit,Wall,Body,Bounds,Stage,Guard,Lethal,Origin,OriginRefused};
void placement_area_reaction(AirCase mode){
    struct Floor : IBattleMvpTerrain {
        bool tilted=false,blocked=false;
        std::array<StageBodyPartition,1> wall{{{"stop", -100,275,100,285,false}}};
        bool height(f32,f32,f32,f32* value)const override{*value=0;return true;}
        bool static_surface(f32,f32,f32,NativeBorgStaticSurface* surface)const override{
            *surface={0,tilted?BattleMvpVec{.1f,1,0}:BattleMvpVec{0,1,0},0};return true;
        }
        std::span<const StageBodyPartition> body_partitions()const override{
            return blocked?std::span<const StageBodyPartition>(wall):std::span<const StageBodyPartition>{};
        }
    } terrain,other;
    const auto policy=mode==AirCase::Origin?area_origin_reaction:
        mode==AirCase::OriginRefused?changed(area_origin_reaction,"|-1|32|","|-1|-32|"):
        mode==AirCase::Limit?changed(area_reaction,"|2|30","|2|1"):area_reaction;
    const auto attack=paid+carrier+command+command_area+policy+
        (mode==AirCase::Pose?area_pose:"");
    auto target=changed(probe,"move=shoot|b|10|grounded","move=shoot|b|10|any");
    if(mode==AirCase::Lethal)target=changed(target,"health=100","health=1");
    if(mode==AirCase::Guard)target+="move=brace|x|11|grounded|4|1:0\nguard=brace|1|1|3.14|1|all\n";
    if(mode==AirCase::Pose)target+=receiver_capsule+receiver_sphere;
    auto config=setup(attack,target,225);
    if(mode==AirCase::Body){
        config.declared_actors=3;config.teams_declared=true;config.teams={0,1,0};
        config.spawn[2]={0,320};
        config.packages[2]=profile(probe);
    }
    if(mode==AirCase::Bounds)config.arena_half=275;
    NativeBattleMvp world;
    AreaReceiverOrigins poses;
    poses.mode=AreaReceiverOrigins::Hit;
    check(!world.start(config)&&world.start(config,&terrain)&&world.has_area_reaction(),"authored area reaction needs its round terrain");
    check(!world.step({},false,&other)&&world.tick()==0,"a different terrain cannot advance the opted round");
    const auto update=[&](BorgBattleInputs a={},BorgBattleInputs b={},GamePadState pad={}){
        check(world.step_roster(std::array<GamePadState,3>{GamePadState{},pad,{}},
                                std::array<BorgBattleInputs,3>{a,b,{}},false,&terrain,{},nullptr,nullptr,
                                mode==AirCase::Pose?&poses:nullptr),
              "visit authored area reaction world");
    };
    update(press);update();update(command_press,mode==AirCase::Guard?command_press:BorgBattleInputs{});
    const auto parent=world.projectiles()[0].id,area=world.projectiles()[1].id;
    const auto centre=world.projectiles()[1].position;
    const auto initial=world.actors()[1].position;
    const auto heading=world.actors()[1].facing;
    check(!event(world,Event::PlacementAreaReactionQueued),"a bound area isn't an accepted hit");
    update();
    const auto queued=event(world,Event::PlacementAreaReactionQueued,area);
    if(mode==AirCase::OriginRefused){
        const auto* refused=event(world,Event::PlacementAreaReactionRefused,area);
        check(!queued&&refused&&refused->value==u16(BattleAreaReactionRefusal::Direction)&&
              ordered(world,{Event::Hit,Event::PlacementAreaReactionRefused})&&
              world.actors()[1].health==89&&world.actors()[1].position==initial&&world.actors()[1].grounded&&
              world.actors()[1].facing==heading,"downward origin pitch refuses only motion after the normal hit");
        update();
        check(!event(world,Event::PlacementAreaReactionStarted)&&!event(world,Event::PlacementAreaReactionRefused)&&
              world.actors()[1].position==initial&&world.hits()==1,"unsupported flight does not retry or fall back");
        return;
    }
    if(mode==AirCase::Guard||mode==AirCase::Lethal){
        check(!queued&&!event(world,Event::PlacementAreaReactionStarted)&&world.actors()[1].position==initial&&
              (mode==AirCase::Guard?bool(event(world,Event::GuardBlocked,area)):!world.actors()[1].health),
              "blocked or lethal contact never grants flight");
        return;
    }
    check(queued&&queued->recipient==1&&ordered(world,{Event::Hit,Event::PlacementAreaReactionQueued})&&
          event(world,Event::StockReturned,parent)&&world.actors()[1].position==initial&&world.actors()[1].grounded&&
          world.actors()[1].health==89&&!event(world,Event::PlacementAreaReactionStarted),
          "surviving HP debit queues but does not move the body or change stock");
    if(mode==AirCase::Pose)check(poses.calls==1&&!event(world,Event::PlacementAreaReceiverRefused),
                                "current registered pose can admit the hit independently of flight");
    const auto present_tick=world.tick();
    check(world.set_paused(true),"pause before motion consumes the reaction");
    update();
    check(world.tick()==present_tick&&world.actors()[1].position==initial&&world.set_paused(false),
          "paused visits cannot consume a queued flight");
    if(mode==AirCase::Stage||mode==AirCase::Wall||mode==AirCase::Body||mode==AirCase::Bounds){
        terrain.tilted=mode==AirCase::Stage;terrain.blocked=mode==AirCase::Wall;
        update();
        const auto* ended=event(world,Event::PlacementAreaReactionHandoff,area);
        check(ended&&ended->value==u16(mode==AirCase::Stage?BattleAreaReactionHandoff::Stage:BattleAreaReactionHandoff::Contact)&&
              !event(world,Event::PlacementAreaReactionStarted)&&world.actors()[1].position==initial&&world.actors()[1].grounded,
              "stage, partition, solid ally or arena rejection cannot publish even vertical motion from the pending step");
        update();
        check(!event(world,Event::PlacementAreaReactionStarted)&&!event(world,Event::PlacementAreaReactionHandoff),
              "flight does not retry a declined movement proposal");
        return;
    }
    const f32 dx=initial[0]-centre[0],dz=initial[2]-centre[2];
    const f32 dist=std::hypot(dx,dz),angle=45.f*0.017453292519943295f;
    BattleAirborneReaction sample;
    if(mode==AirCase::Origin){
        BattleContactOriginAngles contact;
        check(battle_contact_origin_angles(centre,initial,-1,32,&contact)&&
              battle_airborne_reaction_seed_from_angles(initial,contact,20,&sample)&&sample.movement_axis.x>0,
              "signed origin yaw yields a different movement axis from planar outward");
    }else check(battle_airborne_reaction_seed(initial,{{dx/dist,dz/dist},20,std::cos(angle),std::sin(angle)},&sample),
                "explicit movement axis and elevation for exact unit-rate control");
    GamePadState try_steer;
    try_steer.stick_x=127;try_steer.b=true;try_steer.l=true;
    bool ended=false,saw_retired_area=false;
    for(unsigned i=0;i<40;++i){
        const auto step=battle_airborne_reaction_above_floor(sample,{-1,-2},{0,mode==AirCase::Limit?-1.f:-30.f},&sample);
        update({},step==BattleAirborneStep::AboveFloorProposal?press:BorgBattleInputs{},
               step==BattleAirborneStep::AboveFloorProposal?try_steer:GamePadState{});
        saw_retired_area|=std::none_of(world.projectiles().begin(),world.projectiles().end(),[&](const auto& s){
            return s.id==area&&!s.slot_free();
        });
        const auto& body=world.actors()[1];
        if(step==BattleAirborneStep::AboveFloorProposal){
            check(body.position==sample.root&&body.vertical_speed==sample.vertical_speed&&body.facing==heading&&
                  !body.grounded&&!event(world,Event::Started)&&!event(world,Event::PlacementAreaReactionHandoff)&&
                  bool(event(world,Event::PlacementAreaReactionStarted,area))==(i==0),
                  "authorized contact-free step uses the old speeds, beats steering and leaves body heading alone");
            continue;
        }
        const auto* handoff=event(world,Event::PlacementAreaReactionHandoff,area);
        check(handoff&&handoff->value==u16(mode==AirCase::Limit?BattleAreaReactionHandoff::SpeedLimit:BattleAreaReactionHandoff::Floor)&&
              !event(world,Event::PlacementAreaReactionStarted)&&(mode==AirCase::Limit?
                 (step==BattleAirborneStep::SpeedLimitHandoff&&!body.grounded&&!body.landing_ticks):
                 (step==BattleAirborneStep::FloorHandoff&&body.grounded&&body.landing_ticks&&body.position[1]==0)),
              "handoff leaves grounding and landing to ordinary native movement");
        ended=true;break;
    }
    check(ended&&saw_retired_area&&world.hits()==1&&world.package_action(0).stocks[0].current==2,
          "actor-owned flight outlives its source carrier without another hit or debit");

    check(world.start(config,&terrain),"restart after completed reaction");
    update(press);update();update(command_press);update();
    check(event(world,Event::PlacementAreaReactionQueued),"fresh round can hold a new seed");
    check(world.start(config,&terrain),"restart with a queued reaction");
    update();
    check(!event(world,Event::PlacementAreaReactionStarted)&&world.actors()[1].grounded&&world.actors()[1].position==initial,
          "round restart discards the pending seed");
}
enum class PoseFloorCase {Delayed, Missing, Invalid, Wall, ChangedFloor};
void placement_area_pose_floor(PoseFloorCase mode){
    struct Plane final:IBattleMvpTerrain {
        bool wall=false,changed=false;
        bool height(f32,f32,f32,f32* out)const override{*out=changed?-1.f:0.f;return true;}
        bool static_surface(f32,f32,f32,NativeBorgStaticSurface* out)const override{*out={};return true;}
        bool body_partition_sweep(BattlePoint,BattlePoint,f32,f32* portion)const override{
            *portion=wall?0.f:1.f;return true;
        }
    } terrain;
    if(mode==PoseFloorCase::Delayed){
        const NativeBorgContactRequest under{{0,-150,0},{0,0,130},{0,130},500,20,100,40,false,true,-170.f,0.f};
        NativeBorgContactResult solid;
        check(native_borg_resolve_contact(under,&terrain,&solid)&&solid.body_hit&&!solid.terrain_blocked,
              "a below-plane pose root cannot travel through a native standing peer");
    }
    struct Heights final:IBorgBattleOrigins {
        PoseFloorCase mode=PoseFloorCase::Delayed;
        Plane* terrain=nullptr;
        mutable unsigned visits=0;
        mutable BattleMvpVec attempted{};
        bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{return false;}
        bool area_landing_heights(const BattleMvpAreaLandingQuery& q,BattleMvpAreaLandingHeights* out)const override{
            const auto& world=q.world();
            check(world.area_landing_query_current(q)&&!world.bound_pose_publishable()&&q.seat()==1&&
                  q.attempted()[1]<=0&&!world.actors()[1].grounded,"only the active speculative crossing can request heights");
            ++visits;attempted=q.attempted();
            if(mode==PoseFloorCase::Missing)return false;
            if(mode==PoseFloorCase::Invalid){out->bone_one_y=0;return true;}
            if(visits==2&&mode==PoseFloorCase::ChangedFloor)terrain->changed=true;
            const f32 y=visits==1?100.f:q.attempted()[1];
            *out={y,y,{y,y}};
            return true;
        }
    } poses;
    poses.mode=mode;poses.terrain=&terrain;
    auto config=setup(paid+carrier+command+command_area+changed(area_reaction,"|1|2|30","|0.25|2|40"),probe+area_landing,225);
    NativeBattleMvp world;
    check(world.start(config,&terrain),"start explicit receiver landing");
    const auto tick=[&](BorgBattleInputs b={},GamePadState pad={}){
        check(world.step_roster(std::array<GamePadState,2>{{{},pad}},std::array<BorgBattleInputs,2>{{b,{}}},
                                false,&terrain,{},nullptr,nullptr,&poses),"visit selected pose-floor round");
    };
    tick(press);tick();tick(command_press);tick();
    check(world.hits()==1&&world.actors()[1].health==89&&event(world,Event::PlacementAreaReactionQueued)&&!poses.visits,
          "landing policy does not affect hit admission or queue sampling");
    const auto heading=world.actors()[1].facing;
    for(unsigned i=0;i<35;++i){
        const auto before=world.actors()[1].position;
        if(poses.visits==1&&mode==PoseFloorCase::Wall)terrain.wall=true;
        tick();
        const auto& body=world.actors()[1];
        const auto* handoff=event(world,Event::PlacementAreaReactionHandoff);
        if(!poses.visits){
            check(!handoff&&body.position[1]>0&&!body.grounded,"no pose request during ordinary above-plane flight");
            continue;
        }
        if(mode==PoseFloorCase::Missing||mode==PoseFloorCase::Invalid){
            check(poses.visits==1&&handoff&&handoff->value==u16(BattleAreaReactionHandoff::Pose)&&
                  body.position[2]!=poses.attempted[2]&&body.grounded,
                  "missing/incomplete pose falls back without publishing speculative travel");
            return;
        }
        if(poses.visits==1){
            check(!handoff&&!body.grounded&&body.position==poses.attempted&&body.position[1]<0&&body.facing==heading,
                  "root-height crossing with collider still above the plane keeps flight");
            continue;
        }
        check(poses.visits==2&&handoff&&world.hits()==1&&body.grounded&&body.landing_ticks==BattleMvpActor::landing_duration&&
              body.action==BattleMvpAction::Land&&body.vertical_speed==0&&body.facing==heading,
              "one landing or ordinary fallback reuses native landing state without another hit");
        if(mode==PoseFloorCase::Delayed)
            check(handoff->value==u16(BattleAreaReactionHandoff::PoseFloor)&&body.position[1]==0&&
                  body.position[2]==poses.attempted[2],"accepted crossing commits checked X/Z and native standing height");
        else
            check(handoff->value==u16(BattleAreaReactionHandoff::Contact)&&
                  (mode!=PoseFloorCase::Wall||body.position[2]==before[2])&&
                  body.position[2]!=poses.attempted[2],"a wall or changed contact height cannot commit the landing proposal");
        return;
    }
    check(false,"pose-floor visit did not finish in the bounded window");
}
enum class RecoveryCase {Clean,Wall,MissingPose,MissingEntry,RefuseGetUp,InterruptGetUp};
void placement_area_recovery(RecoveryCase mode,bool look=false,unsigned locals=0){
    struct Plane final:IBattleMvpTerrain {
        bool wall=false;
        bool height(f32,f32,f32,f32* out)const override{*out=0;return true;}
        bool static_surface(f32,f32,f32,NativeBorgStaticSurface* out)const override{*out={};return true;}
        bool look_publication_current(const NativeBattleMvp&)const override{return true;} // detached scheduler test
        bool body_partition_sweep(BattlePoint,BattlePoint,f32,f32* portion)const override{*portion=wall?0.f:1.f;return true;}
    } terrain;
    struct Origins final:IBorgBattleOrigins {
        bool refuse=false;
        mutable unsigned visits=0;
        bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{return false;}
        bool area_landing_heights(const BattleMvpAreaLandingQuery& q,BattleMvpAreaLandingHeights* out)const override{
            const auto y=q.attempted()[1];
            *out={y,y,{y,y}};return true;
        }
        bool area_recovery_pose_ready(const BattleMvpAreaRecoveryQuery& q)const override{
            check(q.world().area_recovery_query_current(q)&&!q.world().bound_pose_publishable()&&q.seat()==1,
                  "only the current contact-approved cursor may borrow the view");
            ++visits;return !refuse;
        }
    } poses;
    poses.refuse=mode==RecoveryCase::MissingEntry;
    auto config=setup(paid+carrier+command+command_area+changed(area_reaction,"|1|2|30","|0.25|2|40"),
                       probe+area_landing+area_recovery+(look?look_tail+recovery_look_reset:""),225);
    if(locals){
        config.local_aim_cycle=true;config.roster_local_players=u8(locals);
        config.declared_actors=3;config.spawn[2]={400,500};config.packages[2]=profile(probe);
    }
    NativeBattleMvp world;
    check(world.start(config,&terrain),"start authored area recovery round");
    const auto tick=[&](BorgBattleInputs a={},BorgBattleInputs b={},GamePadState pad={},BorgBattleInputs c={}){
        check(world.step_roster(std::array<GamePadState,3>{{{},pad,{}}},std::array<BorgBattleInputs,3>{{a,b,c}},
                                false,&terrain,{},nullptr,nullptr,&poses),"advance authored recovery round");
    };
    tick(press);tick();tick(command_press);tick();
    check(world.actors()[1].hit_flash&&!world.actors()[1].ordinary_protected(),"hit flash gives no get-up protection");
    check(world.area_look_tail_reset_active(1)==look&&!world.area_look_tail_reset_active(0),
          "the admitted area seed owns the recipient tail only when authored");
    for(unsigned n=0;n<40&&!event(world,Event::PlacementAreaReactionHandoff);++n)tick();
    const auto* landed=event(world,Event::PlacementAreaReactionHandoff);
    check(landed&&landed->value==u16(BattleAreaReactionHandoff::PoseFloor)&&world.hits()==1&&
          world.actors()[1].grounded&&world.actors()[1].position[1]==0&&poses.visits==1,"flight hands off once after surviving HP");
    if(mode==RecoveryCase::MissingEntry){
        check(!event(world,Event::PlacementAreaRecoveryPhase)&&event(world,Event::PlacementAreaRecoveryHandoff)&&
              world.actors()[1].landing_ticks==BattleMvpActor::landing_duration&&!world.actors()[1].package_recovery_sample,
               "missing first clip sample leaves ordinary native landing intact");
        check(!world.area_look_tail_reset_active(1),"a refused entry cannot keep the tail after landing");
        return;
    }
    const auto initial=world.actors()[1];
    const auto at=world.tick();
    check(initial.package_recovery_sample==BattleLandingProgramSample{BorgLandingProgramSlot::Drag,10}&&!initial.landing_ticks&&
           event(world,Event::PlacementAreaRecoveryPhase)&&world.set_paused(true),"bound landing opens at the first frame, not a timer");
    check(world.area_look_tail_reset_active(1)==look,"accepted landing transfers the tail to recovery");
    tick();
    check(world.tick()==at&&world.actors()[1].package_recovery_sample==initial.package_recovery_sample&&poses.visits==1&&
          world.set_paused(false),"paused world cannot sample or consume recovery");
    if(mode==RecoveryCase::Wall||mode==RecoveryCase::MissingPose){
        terrain.wall=mode==RecoveryCase::Wall;poses.refuse=mode==RecoveryCase::MissingPose;
        tick();
        const auto* handoff=event(world,Event::PlacementAreaRecoveryHandoff);
        check(handoff&&handoff->value==u16(terrain.wall?BattleAreaRecoveryHandoff::Contact:BattleAreaRecoveryHandoff::Pose)&&
              !event(world,Event::PlacementAreaRecoveryPhase)&&!world.actors()[1].package_recovery_sample&&
              poses.visits==(terrain.wall?1u:2u)&&(!terrain.wall||world.actors()[1].position==initial.position),
               "contact and scoped pose refusal cannot publish a slide or advance its cursor");
        check(!world.area_look_tail_reset_active(1),"a refused recovery step releases the tail immediately");
        return;
    }
    GamePadState steer;steer.stick_x=127;
    const std::array<unsigned,6> change_at{1,4,5,10,11,19};
    for(unsigned n=1;n<=19;++n){
        const auto previous=world.actors()[1].position;
        poses.refuse=(mode==RecoveryCase::RefuseGetUp&&n==11)||(mode==RecoveryCase::InterruptGetUp&&n==13);
        tick({},press,steer,locals&&n==11?press:BorgBattleInputs{});
        const auto& actor=world.actors()[1];
        if(poses.refuse){
            check(event(world,Event::PlacementAreaRecoveryHandoff)&&!actor.package_recovery_sample&&
                  actor.invulnerability720==(n==11?0:59),"failed pose cannot start or refresh a get-up timer");
            return;
        }
        const bool protected_now=n>=11&&(n<19||locals==2);
        check(actor.invulnerability720==(protected_now?60:0)&&actor.ordinary_protected()==protected_now&&
              world.aim_target_of(0)==1,"only accepted get-up visits refresh protection, preserving aim");
        if(n==12){
            const auto now=world.tick();
            check(world.set_paused(true),"pause during get-up");
            tick();
            check(world.tick()==now&&actor.invulnerability720==60&&world.set_paused(false),"pause holds protection");
        }
        if(locals&&n==18)check(std::any_of(world.projectiles().begin(),world.projectiles().end(),
            [](const auto& p){return p.active&&p.owner==2&&p.position[0]<0;}),
            "an ordinary projectile crosses the protected target without an impact or retirement");
        check(actor.grounded&&actor.position[1]==0&&actor.facing==initial.facing&&actor.action==BattleMvpAction::Land&&
              actor.package_recovery_sample&&(!event(world,Event::Started)||(locals&&n==11))&&world.hits()==1,
               "active recovery owns motion, and refuses new input including on its completion visit");
        check(world.area_look_tail_reset_active(1)==(look&&n!=19),
              "only program completion releases the tail, not grounding or pose markers");
        check((n<=4)==(actor.position!=previous)&&(!actor.velocity.x||n<=4),"only the drag windows travel");
        const auto* phase=event(world,Event::PlacementAreaRecoveryPhase);
        const auto phase_at=std::find(change_at.begin(),change_at.end(),n);
        check(bool(phase)==(phase_at!=change_at.end())&&(!phase||phase->value==unsigned(phase_at-change_at.begin()+1)),
              "phase advances at clip completion, not the source visit schedule");
        const auto* pose=event(world,Event::PlacementAreaRecoveryPose);
        check(bool(pose)==(n==13||n==14)&&(!pose||pose->value==(n==13?1:2)),
              "idle and ground pose markers remain separate from input admission");
    }
    check(world.actors()[1].package_recovery_sample->frame()==30,"completion still publishes the terminal clip frame");
    tick({},press);
    check(!world.actors()[1].package_recovery_sample&&event(world,Event::Started)&&!event(world,Event::PlacementAreaRecoveryPhase),
          "only a fresh action on the following native visit is admitted");
    if(!locals)return;
    for(unsigned age=1;age<=60;++age){
        if(age>1)tick();
        check(world.actors()[1].invulnerability720==(locals==2?60-age:0),"only a local seat keeps the 60-visit tail");
        if(age==15){
            check(world.set_paused(true),"pause after get-up");tick();
            check(world.actors()[1].invulnerability720==(locals==2?45:0)&&world.set_paused(false),
                  "post-recovery countdown follows simulation visits");
        }
    }
    const auto hp=world.actors()[1].health;
    tick({},{},{},press);
    for(unsigned n=0;n<10&&world.actors()[1].health==hp;++n)tick();
    check(world.actors()[1].health+3==hp,"same shot connects after protection expires");
}
void superseded_area_reaction(bool look=false){
    struct Plane : IBattleMvpTerrain {
        bool height(f32,f32,f32,f32* out)const override{*out=0;return true;}
        bool static_surface(f32,f32,f32,NativeBorgStaticSurface* out)const override{
            *out={0,{0,1,0},0};return true;
        }
        bool look_publication_current(const NativeBattleMvp&)const override{return true;}
    } terrain;
    const auto config=setup(paid+carrier+command+changed(command_area,"|108|76|200|","|250|10|270|")+area_reaction+area_retention,
                            probe+(look?area_landing+area_recovery+look_tail+recovery_look_reset:""),225);
    NativeBattleMvp world;
    check(world.start(config,&terrain),"start two separate area carriers");
    const auto step=[&](BorgBattleInputs input={}){
        check(world.step({},false,&terrain,nullptr,nullptr,nullptr,{input,{}}),"advance the two-hit reaction control");
    };
    step(press);step();step();step();step();
    step(press);step();
    step(command_press);step();
    const auto* first=event(world,Event::PlacementAreaReactionQueued);
    check(first,"first admitted hit queues a seed");
    check(world.area_look_tail_reset_active(1)==look,"first seed owns the authored tail");
    const auto source=first->object;
    const auto retention=world.area_retained_pose(1);
    check(retention&&retention->area==source&&retention->born==world.tick()&&retention->generation==world.actor_generation(1),
          "pose capture belongs to the current area hit and receiver body");
    step(command_press);
    check(event(world,Event::PlacementAreaReactionStarted,source)&&!world.actors()[1].grounded&&
          world.area_retained_pose(1)==retention,
          "first flight owns the visit before the second area publishes");
    step();
    const auto* ended=event(world,Event::PlacementAreaReactionHandoff,source);
    const auto* hit=event(world,Event::Hit);
    check(ended&&ended->value==u16(BattleAreaReactionHandoff::Superseded)&&hit&&hit->object!=source&&
          event(world,Event::PlacementAreaReactionRefused,hit->object)&&!event(world,Event::PlacementAreaReactionQueued)&&
           !world.area_retained_pose(1)&&world.actors()[1].health==78,
           "later positive debit ends both owners; currently airborne receiver cannot reseed");
    check(!world.area_look_tail_reset_active(1),"supersession without a replacement seed does not keep the tail");
    const auto before=world.actors()[1];
    step();
    check(!event(world,Event::PlacementAreaReactionStarted)&&
          world.actors()[1].vertical_speed==before.vertical_speed-config.gravity,
          "ordinary air motor gets the last admitted velocity after supersession");
}
}

int main(){
    parser();
    no_carrier(false);no_carrier(true);
    no_shape();no_shape(true);
    receives(false);receives(true);
    outgoing_and_expiry();
    stage_precedes_receiving();
    launch_policy();
    gated_sequence();
    gated_refunds();
    command_order();
    command_refusals_and_owner();
    command_damage_expiry();
    terminal_area_lifecycle(false);terminal_area_lifecycle(true);
    terminal_area_no_shape(false);terminal_area_no_shape(true);
    terminal_area_no_shape(true,true);
    terminal_area_no_carrier();
    terminal_area_trigger_refusals();
    terminal_area_scaled_clock();
    owned_area_hit_lethal(false,false);owned_area_hit_lethal(true,false);owned_area_hit_lethal(false,true);
    owned_area_hit_once(false,false);owned_area_hit_once(true,false);owned_area_hit_once(true,true);
    owned_area_hit_once(true,false,true);
    owned_area_hit_recycled_slot();
    area_body_recipients(false,false);area_body_recipients(true,false);area_body_recipients(false,true);
    area_body_recipients(true,true);area_body_recipients(true,true,true);area_body_recipients(true,true,false,true);
    for(auto mode:{AmountCase::Ordinary,AmountCase::Guard,AmountCase::Overflow})ordered_area_amount(mode);
    area_body_ko();
    pose_receiver_geometry();
    using Mode=AreaReceiverOrigins;
    placement_area_pose_receivers(false,true,true,Mode::Miss);
    placement_area_pose_receivers(true,true,true,Mode::Miss);
    placement_area_pose_receivers(true,true,true,Mode::Hit);
    placement_area_pose_receivers(true,false,true,Mode::Hit);
    placement_area_pose_receivers(true,true,false,Mode::Hit);
    placement_area_pose_receivers(true,true,true,Mode::Refused);
    placement_area_pose_receivers(true,true,true,Mode::Incomplete);
    placement_area_pose_receivers(true,true,true,Mode::Collapsed);
    for(auto mode:{AirCase::Floor,AirCase::Pose,AirCase::Limit,AirCase::Wall,AirCase::Body,AirCase::Bounds,
                   AirCase::Stage,AirCase::Guard,AirCase::Lethal,AirCase::Origin,AirCase::OriginRefused})
        placement_area_reaction(mode);
    superseded_area_reaction();
    superseded_area_reaction(true);
    for(auto mode:{PoseFloorCase::Delayed,PoseFloorCase::Missing,PoseFloorCase::Invalid,PoseFloorCase::Wall,PoseFloorCase::ChangedFloor})
        placement_area_pose_floor(mode);
    for(auto mode:{RecoveryCase::Clean,RecoveryCase::Wall,RecoveryCase::MissingPose,RecoveryCase::MissingEntry}){
        placement_area_recovery(mode);
        placement_area_recovery(mode,true);
    }
    placement_area_recovery(RecoveryCase::RefuseGetUp);
    placement_area_recovery(RecoveryCase::InterruptGetUp);
    for(unsigned locals:{1,2})placement_area_recovery(RecoveryCase::Clean,false,locals);
}
