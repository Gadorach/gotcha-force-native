#include "engine/gameplay/borg_melee_ground.hpp"
#include "engine/gameplay/borg_melee_hand.hpp"
#include "engine/gameplay/battle_reaction_selection.hpp"
#include "engine/gameplay/battle_reaction_playback.hpp"
#include "engine/gameplay/battle_neutral_duel.hpp"
#include "engine/gameplay/battle_neutral_impact.hpp"
#include "engine/gameplay/battle_ground_pulse.hpp"
#include "engine/gameplay/battle_protection.hpp"
#include "engine/gameplay/character_program_height_control.hpp"
#include "engine/core/headless_backends.hpp"
#include "engine/gameplay/borg_projected_slash_view.hpp"
#include "engine/gameplay/borg_melee_resolve.hpp"
#include "engine/gameplay/model_pass_queue.hpp"
#include "tests/unit/character_motion_directional_fixture.hpp"
#include "tests/unit/collider_initial_fixture.hpp"
#include "tests/unit/projectile_grid_fixture.hpp"
#include "tests/unit/stage_ground_fixture.hpp"
#include <cstdio>
#include <cstdlib>
#include <iostream>

namespace {
using namespace gf;
using Phase=BorgMeleePhase;
std::string error;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"melee: %s (%s)\n",why,error.c_str());std::abort();}
}
ByteView view(const std::vector<u8>& b){return {b.data(),b.size()};}
std::vector<u8> block(unsigned limit){
    u8 size[4];
    check(bool(std::cin.read(reinterpret_cast<char*>(size),4)),"block length");
    const auto n=load_be32(size);
    check(n&&n<=limit,"block extent");
    std::vector<u8> b(n);
    check(bool(std::cin.read(reinterpret_cast<char*>(b.data()),n)),"block");
    return b;
}
void admission(){
    using enum BorgNeutralRoute;
    BorgNeutralB in;in.requests5d4=0x60;in.attacker3e5=2;
    in.ranges={100,120,140};in.reach=100;in.scale=1;
    in.selected=BorgMeleeTarget{{4,3,1},{60,80,0}};
    BorgNeutralProbe out;
    auto probe=[&](BorgNeutralRoute route,bool near){
        check(borg_neutral_b_probe(in,&out)&&out.route==route&&out.close_bit==near,"neutral B probe");
    };
    probe(Close,true);check(out.retained==in.selected->id&&out.distance==100,"inclusive selected XYZ");
    in.counter6b8=1;probe(Close,true);check(!out.retained,"recipient spin clears retained owner only");
    in.counter6b8=0;in.selected->center64[1]=81;probe(ProbeRanged,false);
    in.mode748=2;probe(Close,false);
    in.mode748=1;in.selected->center64[1]=80;probe(ProbeRanged,true);
    in.requests5d4=0x40;probe(Refused,true);
    in.mode748=0;in.requests5d4=0x60;in.disabled58e=2;probe(ProbeRanged,true);
    in.disabled58e=3;probe(Refused,true);
    in.disabled58e=0;in.cooldown694=1;probe(ProbeRanged,true);
    in.cooldown694=0;in.requests5d4=0;probe(Refused,true);
    in.requests5d4=0x60;in.scale=.5f;in.selected->center64={0,0,50};probe(Close,true);
    in.scale=2;in.selected->center64[2]=125;probe(Close,true);
    in.selected->center64[2]=126;probe(ProbeRanged,false);
    in.flags5e0=0x40;in.selected->center64[2]=151;
    bool close=false;f32 distance=0;
    check(borg_melee_close_bit(in,&distance,&close)&&!close,"second movement range");
    in.flags5e0=0xc0;
    check(borg_melee_close_bit(in,&distance,&close)&&close&&!borg_neutral_b_probe(in,&out),
          "third range takes priority but special action refuses");
    in.flags5e0=0;in.selected.reset();probe(ProbeRanged,false);
    in.disabled58e=1;probe(Close,false);
    check(!out.retained&&out.distance==20000,"forced close without owner");
    in.requests5d4|=0x80;
    check(!borg_neutral_b_probe(in,&out),"higher priority requests need upstream resolution");
}
void parallel_axes(){
    using namespace collider_segment_detail;
    Segment a;
    check(segment({0,0,0},{10,0,0},&a),"perimeter direction");
    auto check_pair=[&](f32 start,f32 end,f32 ax,f32 bx){
        Segment b;Vec p{},q{};bool nudged=false;
        check(segment({start,2,0},{end,2,0},&b)&&closest_directed(a,b,&p,&q,&nudged)&&
              !nudged,"parallel directed contact");
        check(p==Vec{ax,0,0}&&q==Vec{bx,2,0},"parallel projections");
    };
    check_pair(-4,-1,0,-1);check_pair(14,11,10,11);
    check_pair(-2,12,.5f,.5f);check_pair(12,-2,.5f,.5f);
    check_pair(-2,6,3,3);check_pair(6,-2,3,3);
    check_pair(4,12,7,7);check_pair(12,4,7,7);
    check_pair(2,8,2.5f,2.5f);check_pair(8,2,7.5f,7.5f);
    check_pair(0,10,.5f,.5f);
    Vec p{},q{};bool nudged=false;
    check(closest_directed(a,a,&p,&q,&nudged)&&nudged&&p==Vec{2.5f,0,0}&&q==Vec{.5f,0,0},
          "coincident parallel points nudge first X only");
}
void quad_pairs(){
    using Vec=ColliderAttackQuadFields::Vec;
    using enum ColliderQuadContact::Route;
    ColliderAttackQuadFields q;
    q.radius88=1;
    q.vertices={Vec{10,0,0},Vec{10,10,0},Vec{},Vec{0,10,0},Vec{},Vec{10,10,0}};
    ColliderQuadPair pair;ColliderQuadContact hit;
    check(!pair.sphere({},1,&hit)&&pair.prepare(q,1,{}),"scratch preparation required");
    auto sphere=[&](Vec center,ColliderQuadContact::Route route,u8 index,Vec point){
        check(pair.sphere(center,2,&hit)&&hit.route==route&&hit.index==index&&
              source_paired_squared_distance(hit.point,point)<1e-8f,"sphere contact route and offset");
    };
    sphere({8,2,3},Face,0,{8,2,1});
    sphere({2,8,-3},Face,1,{2,8,-1});
    sphere({5,5,0},Face,0,{5,5,1});
    sphere({5,5,3.01f},Miss,0,{});
    sphere({13,5,0},Miss,0,{});
    sphere({12,5,0},Edge,0,{11,5,0});
    sphere({5,12,0},Edge,1,{5,11,0});
    sphere({-2,5,0},Edge,2,{-1,5,0});
    sphere({5,-2,0},Edge,3,{5,-1,0});
    sphere({11.5f,12,0},Edge,0,{10.6f,10.8f,0});
    auto capsule=[&](Vec start,Vec end,Vec offset={}){
        collider_segment_detail::Segment axis;
        check(collider_segment_detail::segment(start,end,&axis),"capsule axis");
        return pair.capsule(axis,2,offset,&hit);
    };
    check(capsule({8,2,-6},{8,2,6})&&hit.route==Face&&hit.index==0&&hit.point==Vec{8,2,-1},
          "capsule enters first triangle from behind");
    check(capsule({2,8,6},{2,8,-6})&&hit.route==Face&&hit.index==1&&hit.point==Vec{2,8,1},
          "capsule enters second triangle from front");
    check(capsule({12,5,-6},{12,5,6})&&hit.route==Edge&&hit.index==0&&hit.point==Vec{11,5,0},
          "capsule closest edge");
    check(capsule({13,5,-6},{13,5,6})&&hit.route==Miss,"strict capsule edge tangency");
    check(capsule({11,4,0},{11,6,0})&&hit.route==Edge&&hit.index==0&&hit.point==Vec{11,4.5f,0},
          "parallel capsule uses directed half-unit offset");
    check(capsule({13,4,0},{13,6,0})&&hit.route==Miss,"parallel strict tangency");
    check(!pair.capsule({},1,{},&hit)&&hit.route==Miss,"incomplete capsule refuses");
    check(pair.prepare(q,1,{20,0,0})&&q.vertices[0]==Vec{10,0,0},"scratch leaves registered quad intact");
    sphere({8,2,3},Miss,0,{});
    sphere({28,2,3},Face,0,{28,2,1});
    check(capsule({8,2,-6},{8,2,6},{20,0,0})&&hit.route==Face&&hit.point==Vec{28,2,-1},
          "independent capsule displacement");
    check(!pair.prepare(q,0x41,{})&&!pair.sphere({},1,&hit)&&hit.route==Miss,"directional flags invalidate preparation");
    q.vertices[3]=q.vertices[4];
    check(!pair.prepare(q,1,{}),"degenerate second triangle refuses");
}
void direct_pairs(){
    using Vec=ColliderAttackQuadFields::Vec;
    ColliderPlaneLifecycleOwnerFields owner;
    owner.lifecycle_declared=owner.generation_declared=owner.clock_declared=true;
    owner.registration.declared=owner.registration.present=true;
    owner.registration.active00=1;owner.registration.active76c=3;
    owner.generation1cec=3;owner.generation1ced=1;
    CharacterCollisionDescriptor d;d.declared=true;d.flags2=1;d.parameter4=2;d.end8=5;
    store_be_f32(d.source.data()+24,2);
    ColliderAttackSphere hand;ColliderAttackCounters counters;ColliderAttackVisit visit;
    Mat4 frame;
    const auto p=collider_initial_fixture::profile();
    auto update=[&](){
        check(hand.visit(p.geometry(),owner,frame,1,&counters,&visit,&error),"direct contact update");
    };
    check(hand.bind(d,3,1,1,0),"direct contact bind");update();
    BorgMeleeSender a;a.actor=a.credit=1;a.token26c=counters.token26c;a.membership=visit.membership;
    a.row={2,4,1,2,1,0,0};
    BorgMeleeRecipient b;b.actor=2;b.team=1;
    std::array<BorgMeleeBody,2> bodies;
    auto body=[&](u8 i,Vec center,bool capsule){
        CharacterCollisionDescriptor r;
        r.declared=true;r.shape=capsule?2:0;r.flags2=2;r.end8=-1;r.local_point=center;r.binding1=i;
        store_be_f32(r.source.data()+24,3);store_be_f32(r.source.data()+36,3);
        bodies[i]={u8(i+10),i,2,{}};
        check(collider_initial_plan(p,r,owner,{},Mat4{},1,&bodies[i].plan,&error),"synthetic receiver");
    };
    std::optional<BorgMeleeContact> hit;
    auto scan=[&](){return borg_melee_contact(hand,a,b,bodies,&hit,&error);};
    body(0,{5,0,0},false);body(1,{0,0,0},false);
    check(scan()&&hit&&hit->descriptor==10&&hit->point==Vec{2,0,0}&&hit->receiver.rank71c==4,
          "first direct contact includes sphere tangency ahead of nearer body");
    bodies[0].plan.membership={};
    check(scan()&&hit&&hit->descriptor==11&&hit->point==Vec{}&&hit->receiver.binding71a==1,
          "unlisted descriptor skipped; coincident sphere centre");
    body(0,{0,5,0},true);body(1,{100,0,0},false);
    check(scan()&&!hit,"unswept hand and capsule reject strict tangency");
    body(0,{0,4,0},true);
    check(scan()&&hit&&hit->point==Vec{0,2,0},"sphere attack contact uses its own surface against capsule");
    frame.at(0,3)=10;owner.clock1cdc=1;update();a.membership=visit.membership;
    body(0,{5,5,0},true);
    check(scan()&&hit&&hit->point==Vec{2.5f,2,0},"swept hand accepts parallel capsule tangency");
    body(0,{12,0,0},false);
    check(scan()&&hit&&hit->point==Vec{9,0,0},"sweep crossing uses sphere radius");
    a.membership={};
    check(scan()&&!hit,"absent attack registration");
    a.membership=visit.membership;b.actor=1;
    check(scan()&&!hit,"self pair declined");
    b.actor=2;b.tokens20c[47]=a.token26c;bodies[0].plan.fields.conditional_complete=false;
    check(scan()&&!hit,"history precedes narrow query");
    b.tokens20c[47]=0;check(!scan()&&!hit,"incomplete eligible geometry refuses");
    body(0,{100,0,0},true);bodies[0].plan.fields.capsule={};
    check(scan()&&!hit,"broad miss skips malformed capsule axis");
    bodies[0].plan.fields.center64={};
    check(!scan()&&!hit,"broad overlap cannot turn invalid axis into miss");
}
void continuations(BorgMeleeContact pair,const BorgMeleeResponseInput& in,u16 model){
    // Both teams have distinct physical slots and +3E4 identities.
    BorgMeleeLedger before;
    before.current1c6=7;before.max1c4=150;before.credit_cursor484=7;before.team_total=65500;
    before.counters={200,200,100,150};
    StoryRewardCounters counters;
    BorgMeleeKoInput ko;
    ko.single_key_declared=true;ko.rewards=&counters;ko.credit_actor=pair.sender.credit;ko.receiver_actor=pair.receiver.actor;
    auto& cost=ko.cost;
    cost.direct_mode_zero_declared=true;cost.credit_slot=3;cost.receiver_slot=2;
    cost.credit_team88=pair.sender.team;cost.receiver_team88=pair.receiver.team;cost.context32=0;
    cost.credit_team_bonus=before.team_total;cost.receiver_cost4aa=150;cost.receiver_team_remaining118=140;
    cost.debit108=cost.reserve_enabled109=cost.receiver_flag1ea=1;cost.reserves10a=2;
    auto& slots=ko.observers.slots;
    ko.observers.six_physical_slots_declared=true;
    slots[3]={1,pair.sender.team,in.credit_seat,7};slots[2]={1,pair.receiver.team,in.receiver_seat};
    slots[5]={1,pair.receiver.team,4,2};
    auto& tally=ko.tally;
    tally.caller_and_rng_declared=true;tally.credit_slot=3;tally.receiver_slot=2;tally.receiver_model3ea=model;
    tally.context32=tally.credit_selector3e6=tally.credit_kind83=tally.receiver_kind83=0;
    tally.receiver_link4a0=tally.receiver_variant3ed=0;tally.rng={5,1};
    BorgMeleeCueInput cues{0,0,1,true};
    BorgMeleeResolution out;
    auto run=[&](){return borg_melee_resolve(pair,in,before,cues,&ko,&out);};
    check(!borg_melee_resolve(pair,in,before,cues,nullptr,&out)&&run()&&out.knockout&&!out.block,
          "lethal response requires complete KO context");
    const auto& end=*out.knockout;
    const auto& s=out.response.ledger;
    check(out.response.reaches_zero&&!s.current1c6&&s.previous1c8==7&&s.credit418==40&&s.receiver41c==40&&
          !out.response.reaction.visited&&s.counters.impact6c6==150&&end.cost.team_debited&&end.cost.team_zero_store&&
          end.cost.receiver_team_remaining118==0&&end.cost.reserve_decremented&&end.cost.reserves10a==1&&
          end.cost.scene_credit_b4==3&&end.cost.scene_receiver_b8==2&&!end.cost.observer_scan_pending&&
          end.cost.credit_ko_cost420==150&&end.cost.receiver_loss_cost424==150&&s.team_total==164&&
          s.team_total==end.cost.credit_team_bonus,"raw damage, separate Force cost, reserve and combined tally");
    check(s.credit464[7]==BattleKoObserverEvent{1,1}&&s.credit464[0]==BattleKoObserverEvent{3,1}&&
          s.credit_cursor484==1&&s.credit464==end.observers.slots[3].queue464&&
          end.observers.slots[3].cursor484==1&&end.observers.slots[5].queue464[2]==BattleKoObserverEvent{4,1}&&
          end.observers.slots[5].ally_loss_cost430==150&&end.observers.queue_write_mask==0x28&&
          end.observers.ally_stat_mask==0x20,"KO appends after contact in the same ring");
    check(end.tally.appended&&end.tally.stored_word==~((u32(model)<<16)|9u)&&end.tally.receiver_credit5a4_slot==3&&
          end.tally.rng==SourceByteRngState{8,3}&&!counters.active_count&&tally.rng==SourceByteRngState{5,1}&&
          out.cues.visual_request==pair.sender.row.visual9&&out.cues.sound_lane==0,"KO tally and subsequent ordinary cues");
    slots[5].cursor484=8;
    check(!run()&&out.knockout&&out.response.ledger.team_total==164,"late observer refusal leaves proposal intact");
    slots[5].cursor484=2;slots[3].cursor484=0;
    check(!run(),"stale credit ring");slots[3].cursor484=7;
    ko.credit_actor=99;check(!run(),"carrier cannot replace credit");ko.credit_actor=pair.sender.credit;
    ko.single_key_declared=false;check(!run(),"unknown tally route");ko.single_key_declared=true;
    counters.active_count=kStoryRewardCounterCapacity;counters.active.fill(~0x10000000u);
    check(!run()&&out.knockout&&out.knockout->tally.active_count==1,"tally overflow refuses whole transaction");
    counters.active_count=0;before.sender_mask2ad=2;before.current1c6=40;cost.debit108=0;
    check(run()&&out.knockout&&!out.knockout->cost.team_debited&&out.knockout->cost.reserve_decremented&&
          !out.response.ledger.credit_cursor484&&out.response.ledger.credit464[7]==BattleKoObserverEvent{3,1},
          "exact zero with prior contact still appends KO");
    before.current1c6=41;before.counters.behaviour5e0=0x10000000u;
    cues={3,0,1,true};
    check(run()&&!out.knockout&&out.response.reaction.visited,"survival does not consume KO inputs");
    if(pair.sender.actor==pair.sender.credit){
        check(!out.block&&out.response.ledger.current1c6==1&&out.cues.sound_lane==0,"hand still uses ordinary cues");
        return;
    }
    check(out.block&&out.block->parent==pair.receiver.actor&&out.block->point==pair.point&&
          !out.block->variant&&out.block->definition==2&&out.block->sound_id==38&&out.cues.sound2ae==4&&
          out.cues.visual2af==3&&!out.cues.visual_request&&!out.cues.sound_lane&&out.response.ledger.current1c6==41,
          "blocked slash requests receiver effect and fixed sound despite held visual");
    cues={0,2,NAN,true};
    check(run()&&out.block&&!out.block->sound_id&&out.cues.sound2ae==2&&!out.cues.visual2af,"held block sound");
    cues.default_block_declared=false;
    check(!run()&&out.block,"unqualified block variant refuses");
    pair.sender.row.visual9=255;
    check(run()&&!out.block&&!out.cues.sound_lane,"FF bypasses block dispatch");
}
BattleReactionSelectionInput ordinary_selection(){
    BattleReactionSelectionInput s;
    s.ordinary_pass=true;s.class3=s.class4=0;s.selector=46;s.primary=0;s.secondary=62;
    s.hp1c6=100;s.flags1da=1;s.seat_bit3e5=2;s.scale_b4=1;
    s.counters={500,400,100,0,0,1,1};s.counters.timer68c=60;
    s.threshold7d6=s.remaining7dc=100;
    return s;
}
void selections(){
    using Request=BattleReactionRequest;
    check(battle_reaction_request({128,0,2},128,0)==Request::Advance&&
          battle_reaction_request({128,0,2.01f},128,0)==Request::Start&&
          battle_reaction_request({129,1,5},129,1)==Request::Advance&&
          battle_reaction_request({129,1,5.01f},129,1)==Request::Start&&
          battle_reaction_request({129,1,0},129,0)==Request::Start&&
          battle_reaction_request({128,0,NAN},128,0)==Request::Refused,"same lower reaction restart boundaries");
    u8 rank=4;f32 movement=0,pose=0;
    for(unsigned i=1;i<=5;++i)check(battle_reaction_rates(&rank,2,.75f,&movement,&pose)&&
        movement==(i<4?.03f:1.f)&&pose==(i<4?.03f:1.5f),"rank decrements before both rate overrides");
    rank=4;
    check(!battle_reaction_rates(&rank,2,NAN,&movement,&pose)&&rank==4,"invalid rate leaves rank intact");
    auto s=ordinary_selection();BattleReactionSelection p;
    auto run=[&](){return battle_reaction_select(s,&p);};
    check(run()&&p.interrupt&&p.dispatch_now&&p.reset_impact&&p.counters.impact6c6==100&&
          p.subtype6fe==1&&p.prior_flags6ff==1&&p.selector==46&&p.primary==0&&p.secondary==62&&
          p.counters.behaviour5e0==0x01000000u&&p.stop_channels&&p.request680d4==1&&
          p.timer6b4==30&&p.timer6b6==300,"height equality and ordinary interruption");
    s.reference_y=1;s.scene_mask_d2=2;
    check(run()&&p.interrupt&&!p.dispatch_now&&p.subtype6fe==2,"low contact and masked handler dispatch");
    s.counters.flags6fd=2;
    check(run()&&p.subtype6fe==6&&p.counters.behaviour5e0==0x03000000u,"low second hand launch");
    s.counters.impact6c6=1;
    check(run()&&!p.interrupt&&!p.reset_impact&&p.request680d4==0,"positive impact retains action");
    s.counters.flags6fd=0x82;s.suppression272=0x100;
    check(run()&&p.interrupt&&p.timer720==60&&p.suppression272==0x143&&p.subtype6fe==6,
          "paired flags bypass positive impact and install protection");
    battle_protection_visit(p.timer720,p.suppression272,59);
    check(p.timer720==1&&p.suppression272==0x143,"protection retains status before expiry");
    battle_protection_visit(p.timer720,p.suppression272,1);
    check(!p.timer720&&!p.suppression272,"protection expiry clears the status");
    s.counters.impact6c6=0;s.counters.flags6fd=0xa7;
    check(run()&&p.subtype6fe==7,"wear reset selects subtype seven");
    s.subtype6fe=1;s.prior_flags6ff=0x40;s.counters.flags6fd=0x41;
    check(run()&&p.subtype6fe==7&&p.prior_subtype700==1&&p.prior_flags6ff==1&&p.counters.flags6fd==1,
          "repeated high flag clears before history write");
    s.counters.timer68c=0;
    check(run()&&p.subtype6fe==1&&p.prior_flags6ff==0x41,"repeat gate needs positive timer");
    s.flags1da=3;s.remaining7dc=1;
    check(run()&&!p.interrupt&&!p.request680d4&&!p.reset_block&&!p.reset_impact,"positive block counter");
    s.remaining7dc=0;s.scale_b4=.93f;
    check(!run()&&!p.interrupt,"unknown block recovery refuses");
    s.default_block_reset=true;
    check(run()&&p.reset_block&&p.remaining7dc==97&&!p.reset_impact&&p.request680d4==0,"block reset truncation");
    s.class4=1;
    check(!run()&&p.remaining7dc==97,"other classes refuse without publication");
    s.class4=0;s.hp1c6=0;
    check(!run(),"zero HP goes to the separate exit handler");
}
void responses(){
    selections();
    BorgMeleeContact pair;
    auto& src=pair.sender;auto& dst=pair.receiver;
    src.actor=src.credit=1;src.token26c=1;
    src.row={2,4,1,2,1,0,0,4,0,24,40,100,100,100};
    dst.actor=2;dst.team=1;dst.impact704=2;dst.binding71a=10;dst.flags6fd=1;
    auto& row=src.row;
    BorgMeleeDirection direction;
    BorgMeleeAngles angles;
    direction.root_z={{0,4,2}};
    check(borg_melee_angles(row,direction,&angles)&&angles==BorgMeleeAngles{0,-14336},
          "mode four retains scaled root Y and uses squared XZ");
    direction.root_z={{1,0,0}};row.yaw14=-128;row.pitch15=-128;
    check(borg_melee_angles(row,direction,&angles)&&angles==BorgMeleeAngles{-16384,-32768},
          "signed offsets and wrap");
    row.yaw14=0;row.pitch15=24;row.direction_e=0;
    check(!borg_melee_angles(row,direction,&angles),"mode zero needs object travel");
    direction.root_z.reset();
    direction.travel=BorgMeleeDirection::Travel{{2,3,4},{2,3,4},{1,0,0}};
    check(borg_melee_angles(row,direction,&angles)&&angles==BorgMeleeAngles{16384,-6144},"stationary fallback");
    direction.travel->current20[2]=4.05f;
    check(borg_melee_angles(row,direction,&angles)&&angles==BorgMeleeAngles{32767,-6144},
          "tiny nonzero travel selects negative Z, not velocity");
    direction.travel->current20[2]=5;
    check(borg_melee_angles(row,direction,&angles)&&angles==BorgMeleeAngles{0,-6144},"travel precedes velocity");
    direction.travel->current20[2]=INFINITY;
    check(!borg_melee_angles(row,direction,&angles)&&angles==BorgMeleeAngles{0,-6144},"invalid travel refuses");

    std::array<f32,32> rates;rates.fill(1);
    std::array<f32,64> tiers;tiers.fill(1);tiers.back()=.01f;
    BorgMeleeResponseInput in;
    in.ordinary=true;in.credit_seat=0;in.receiver_seat=1;in.retained_actor_cc=2;
    in.carrier_c4=in.receiver_b4=1;in.tiers=tiers;in.matchup=1;
    in.credit=in.defense={1,1,rates,rates,150,150,300,300};
    row.direction_e=4;in.direction.root_z={{0,0,1}};
    BorgMeleeLedger ledger;
    ledger.current1c6=ledger.max1c4=150;ledger.receiver40c=1;ledger.credit_cursor484=7;
    ledger.counters={200,200,100,150};
    BorgMeleeResponse out;
    auto run=[&](){return borg_melee_response(pair,in,ledger,&out);};
    row.visual9=2;row.sound_a=128;
    continuations(pair,in,0);
    check(run()&&out.receiver290==1&&out.receiver298==1&&out.request_fade_1&&out.contact.receiver.flags1da==1&&
          out.ledger.first_contact_seen&&out.ledger.credit436&&out.ledger.sender_mask2ad==2&&
          out.ledger.credit408==1&&out.ledger.receiver410==1&&!out.ledger.receiver414&&
          out.ledger.credit464[7]==BattleKoObserverEvent{1,1}&&!out.ledger.credit_cursor484&&
          out.ledger.receiver7d0==0&&out.ledger.receiver7d1==15&&out.ledger.credit4f4==1&&out.ledger.credit4f8==60&&
          out.ledger.team_total==100&&out.ledger.credit418==40&&out.ledger.receiver41c==40&&
          out.ledger.previous1c8==150&&out.ledger.current1c6==110&&out.ledger.counters.impact6c6==50&&
          out.ledger.counters.remaining6c2==100&&out.ledger.counters.tier6ca==1,"ordinary counters and HP");
    BorgMeleeImpact cues;
    check(borg_melee_impact(out,1,0,1.5f,&cues)&&!cues.visual_request&&cues.sound_lane==0&&
          cues.sound2ae==4&&cues.visual2af==1,"independent visual latch at lower sound boundary");
    check(borg_melee_impact(out,0,1,NAN,&cues)&&cues.visual_request==2&&!cues.sound_lane&&
          cues.visual2af==4&&cues.sound2ae==1,"held sound does not read size");
    check(borg_melee_impact(out,0,0,3.5f,&cues)&&cues.sound_lane==2&&
          borg_melee_impact(out,0,0,3.501f,&cues)&&cues.sound_lane==3,"strict sound thresholds");
    ledger.sender_mask2ad=2;ledger.credit4f4=999;ledger.counters.remaining6c2=100;ledger.counters.tier6ca=63;
    check(run()&&out.ledger.credit_cursor484==7&&!out.ledger.credit408&&out.ledger.credit4f4==999&&
          out.ledger.team_total==1&&out.amount.requested_hp==1&&out.reaction.reset6c2&&
          out.ledger.counters.remaining6c2==200&&out.ledger.counters.tier6ca==1&&out.contact.receiver.flags6fd==0xa7,
          "seat mask skips only first credit; wear resets before charge");
    ledger.sender_mask2ad=0;ledger.counters.tier6ca=0;in.retained_actor_cc=0;
    in.receiver_mask5a0=1u<<10;in.matchup.reset();
    check(run()&&!out.request_fade_1&&out.ledger.receiver414==1&&!out.ledger.receiver410&&out.write_hp&&
          out.ledger.current1c6==150&&out.ledger.previous1c8==150&&!out.ledger.credit418&&
          out.reaction.visited,"binding mask excludes fade and amount; zero reaches writer");
    in.receiver_mask5a0=0;
    check(!run()&&out.ledger.current1c6==150,"missing matchup refuses transaction");
    in.matchup=1;in.scene_hold1f=true;
    check(run()&&out.amount.requested_hp==40&&!out.write_hp&&!out.ledger.credit418&&out.reaction.visited,
          "scene hold leaves amount and surviving tail");
    in.scene_hold1f=false;ledger.current1c6=3;
    check(run()&&out.reaches_zero&&!out.ledger.current1c6&&out.ledger.previous1c8==3&&
          out.ledger.credit418==40&&out.ledger.receiver41c==40&&!out.reaction.visited,"raw credit before lethal clamp");
    check(!borg_melee_impact(out,0,0,1,&cues),"KO requires separate continuation");
    ledger.current1c6=150;ledger.counters.behaviour5e0=0x10000000u;
    check(run()&&out.ledger.current1c6==110,"body hand bypasses type ten latch");
    src.actor=3;row.direction_e=0;in.direction.root_z.reset();
    in.direction.travel=BorgMeleeDirection::Travel{{0,0,28},{},{0,0,28}};
    continuations(pair,in,10);
    src.team=1;dst.team=0;
    continuations(pair,in,10);
    src.team=0;dst.team=1;
    in.credit={};in.defense={};
    check(run()&&out.contact.receiver.flags1da==3&&out.contact.sender.latch1d9==2&&
          !out.ledger.credit408&&out.ledger.credit4f4==999&&out.ledger.team_total==100&&
          out.ledger.current1c6==150&&out.reaction.visited&&out.angles.pitch282==-6144,
          "projected suppression still reaches team tally, angles and surviving counters");
    check(!borg_melee_impact(out,0,0,1,&cues),"blocked impact cannot take ordinary cue route");
    ledger.counters.behaviour5e0=0;
    check(!run()&&out.contact.receiver.flags1da==3,"unmasked hit refuses absent rate banks");
}
void impact_effects(){
    using Phase=BattleNeutralImpact::Phase;
    using Vec=BattleNeutralImpact::Vec;
    auto p=std::make_shared<BorgGameplayProfile>();
    auto& art=p->neutral_impact.emplace();
    art.records={2,3};art.delay=5;art.lifetime=16;art.gain=.125f;art.fade=.2f;art.extent=10;
    art.waves[0]={1.5f,2.5f,40,100,1500,3000,4,7};art.waves[1]={1,1.25f,30,50,300,800,3,6};
    for(unsigned i=0;i<3;++i){
        auto& e=art.layers[i];e.record=u16(144+i);e.duration=u16(7+3*i);
        e.scale={{0,{1,1,1}},{e.duration,{0,0,0}}};e.alpha={{0,{1}}};
    }
    check(art.valid(),"impact curves");
    const std::array profiles{p,p};
    struct Body {Vec position{};};
    std::array<Body,2> actors{};
    std::array<u32,2> generations{1,1};
    BattleNeutralImpacts pool;
    SourceByteRngState rng{195,1};
    const Vec point{10,20,30};
    auto visit=[&]{pool.visit(profiles,actors,generations,rng);};
    check(!pool.request(0,0,1,1,point)&&!pool.request(0,1,1,3,point)&&pool.request(0,1,1,1,point)&&
          pool.slots[0].phase==Phase::Pending&&rng==SourceByteRngState{195,1},"impact request defers all draws");
    visit();
    const auto& fx=pool.slots[0];
    check(fx.first==8&&fx.second==8&&fx.active_sparks()==8&&rng==SourceByteRngState{45,177},
          "one count and seven byte draws per initialized spark");
    const auto birth=fx.sparks[0];
    check(birth.position==point&&birth.left==16&&std::abs(birth.direction[0]-.64306925f)<1e-5f&&
          std::abs(birth.direction[1]-.638165f)<1e-5f&&std::abs(birth.direction[2]+.4233289f)<1e-5f&&
          std::abs(birth.speed-49.88235f)<1e-4f&&std::abs(birth.scale-2.04902f)<1e-4f,
          "Z Y X rotation and independent parameter draws");
    Mat4 a,b;
    check(birth.frame({500,10,-200},art,&a)&&birth.frame({-500,0,300},art,&b)&&a!=b&&
          source_basis_detail::column(a,3)==point&&source_basis_detail::column(b,3)==point&&
          std::abs(source_basis_detail::length(source_basis_detail::column(a,0))-birth.scale*birth.stretch)<1e-4f&&
          !birth.frame(point,art,&a),"camera-facing stretch around the shared travel axis");
    visit();
    const auto& moved=fx.sparks[0];
    check(moved.left==15&&moved.speed==birth.speed+birth.delta&&moved.distance==birth.speed&&
          moved.position[2]==point[2]+birth.direction[2]*birth.speed,"advance before gain");
    for(unsigned i=2;i<5;++i)visit();
    check(fx.sparks.size()==8&&rng==SourceByteRngState{45,177},"no early second wave");
    visit();
    check(fx.sparks.size()==16&&fx.sparks[8].left==15&&fx.sparks[8].distance>0&&
          rng==SourceByteRngState{70,41},"second wave travels on its birth visit");
    for(unsigned i=6;i<=20;++i){
        const auto before=fx.sparks;
        visit();
        if(fx.phase!=Phase::Active)break;
        for(unsigned k=before.size();k-->0;)if(before[k].left){
            check(fx.shared_alpha==fx.sparks[k].alpha,"last active child writes the parent alpha");
            break;
        }
    }
    check(!fx.active_sparks()&&fx.phase==Phase::Retire,"retirement after final particle");
    visit();check(fx.phase==Phase::Release,"hidden visit");visit();check(pool.slots.empty(),"slot released");
    check(pool.request(1,1,0,4,point),"second hand flash");
    actors[1].position={10,50,30};visit();
    const auto& flash=pool.slots[0];
    check(flash.phase==Phase::Active&&flash.layers[0].active&&flash.layers[2].active&&
          source_basis_detail::column(flash.layers[1].basis,2)==Vec{0,1,0},"vertical parent uses alternate basis");
    for(unsigned age=1;age<=13;++age){
        visit();
        for(unsigned i=0;i<3;++i)check(flash.layers[i].active==(age<7+3*i),"independent hand layer retirement");
    }
    check(flash.phase==Phase::Retire&&pool.request(1,1,0,2,point),"first hand flash");
    const auto before=rng;++generations[1];visit();
    check(pool.slots.front().phase==Phase::Retire&&rng==before,"a recycled hand cannot supply its position");
    pool={};
    for(unsigned i=0;i<pool.capacity;++i)check(pool.request(0,1,0,1,point),"fill effect pool");
    check(!pool.request(0,1,0,1,point)&&rng==before,"slot exhaustion before random draws");
    visit();
    unsigned reserved=0;
    for(const auto& e:pool.slots)reserved+=e.first+e.second;
    check(reserved==512,"both waves count toward the shared particle budget");
}
void duel_responses(){
    BattleNeutralDuel duel;
    for(unsigned i=0;i<2;++i){
        auto bank=std::make_shared<BattleNeutralBank>();
        bank->model=i;bank->peer=1-i;bank->wear=500;bank->impact=100;
        bank->selector=46;bank->secondary=62;bank->matchup={1,1};bank->tiers.fill(1);bank->tiers[1]=.8f;
        for(auto& rate:bank->rates){
            rate.hp.fill(1);rate.force.fill(1);rate.setting=rate.rank=1;
        }
        bank->rates[2*i].rank=i?.5f:1;
        duel.banks[i]=bank;duel.receiving[i].start(*bank,150);
    }
    BattleNeutralPair pair;
    pair.contact.sender.actor=pair.contact.sender.credit=1;pair.contact.sender.token26c=1;
    pair.contact.sender.row={2,4,1,2,1,0,0,4,0,24,40,100,100,100,2,128};
    pair.contact.receiver.actor=2;pair.contact.receiver.team=1;pair.contact.receiver.impact704=2;
    pair.contact.receiver.flags6fd=1;pair.contact.receiver.reaction702=2;
    pair.direction.root_z={{0,0,1}};
    BattleNeutralProposal result;
    auto hit=[&](unsigned receiver){
        return duel.resolve(receiver,{&pair,1},{150,150},{300,300},{300,300},150,0,{},nullptr,&result);
    };
    check(hit(1)&&result.next.ledger.current1c6==110&&result.entry.selection.interrupt&&
          result.next.ledger.counters.impact6c6==100&&result.next.ledger.counters.remaining6c2==400&&
          duel.receiving[1].ledger.current1c6==150,"duel selection after amount, pending publication");
    auto& side=duel.receiving[1];side=result.next;
    BattleReactionState active;active.motion.flags5e0=0x01000000;active.rate1dcc=2;
    side.advance(110,&active);
    check(side.ledger.counters.timer68c==60&&side.reset.retained.timer2af==3&&side.ledger.credit4f8==59&&
          hit(1)&&result.next.ledger.current1c6==78&&!result.results[0].resolved.cues.visual_request,
          "held impact cues independent from paused tier and wear");
    side=result.next;
    for(int tick=0;tick<15;++tick)side.advance(78,nullptr);
    check(!side.ledger.receiver7d1&&!side.ledger.receiver7d0,"last credit seat retained on expiry visit");
    for(int tick=15;tick<59;++tick)side.advance(78,nullptr);
    check(side.ledger.receiver7d0==255,"credit seat cleared on the next visit");
    check(side.ledger.counters.tier6ca==2&&side.ledger.counters.remaining6c2==300,"pre-expiry counters");
    side.ledger.counters.impact6c6=3;side.advance(78,nullptr);
    check(!side.ledger.counters.tier6ca&&side.ledger.counters.impact6c6==100&&
          side.ledger.counters.remaining6c2==500&&side.ledger.credit4f4==2,"three idle timer expiries");
    side.advance(40,nullptr);
    check(!side.ledger.credit4f4&&hit(1)&&result.lethal&&result.results[0].resolved.knockout&&
          result.results[0].resolved.knockout->cost.receiver_team_remaining118==150,"standalone lethal writer");
    pair.contact.sender.actor=pair.contact.sender.credit=2;pair.contact.sender.team=1;
    pair.contact.receiver.actor=1;pair.contact.receiver.team=0;
    check(hit(0)&&result.next.ledger.current1c6==130,"reverse side uses the other damage bank");
    pair.direction.root_z.reset();
    check(!hit(0)&&result.next.ledger.current1c6==130&&duel.receiving[0].ledger.current1c6==150,
          "missing direction refuses before any ledger change");
}
void synthetic(){
    impact_effects();
    duel_responses();
    responses();
    direct_pairs();
    parallel_axes();
    quad_pairs();
    admission();
    character_motion_directional_fixture::Fixture f;
    check(f.load(&error),"fixture");
    auto& asset=f.profile;asset.control_flow=true;
    asset.programs={{5,4,{1,5,0,1,1,0,0,0, 3,16,1,0,0,0,0,0, 0,2,0,1,
                         2,255,1,128,0,0,0,0, 0,1,255,255}},
                    {5,5,{1,5,1,2,2,0,0,0, 2,255,0,0,0,0,0,0, 3,32,0,0,0,0,0,0, 0,1,255,255}}};
    CharacterMotionDriver driver;
    check(driver.load_frozen_target_transitions(view(f.model),f.rig,asset,f.clips,f.initial,&error),"driver");
    BorgMeleeSequence spec{5,100,6,12,8,.5f,.75f,.5f,{{4,1,0,0,{{16,2,0}}},{5,2,127,-1,{}}}};
    BorgMeleeChain c;
    BorgMeleeInput in{true,true,false,250,100,1,90,100,12};
    BorgMeleeRequests out;
    auto visit=[&](){check(c.visit(in,&out,&error),"visit");};
    auto bind=[&](){check(c.bind(spec,asset,driver,0,{},&error),"bind");};
    bind();visit();
    check(c.phase()==Phase::Turn&&c.heading()==100&&out.contact_group==1&&!c.latched(),"entry clears edge");
    visit();check(c.heading()==200&&c.remaining()==59&&!out.move,"turn only");
    visit();check(c.phase()==Phase::Approach&&c.heading()==250&&c.speed()==8&&out.start_effect&&
        c.animation().actor.control1==std::array<u8,2>{0,1},"capped speed consumed once");
    visit();check(c.phase()==Phase::Swing&&!c.latched()&&out.move&&out.travel_speed==4&&out.travel_effect,
                  "inclusive post-travel proximity; approach press ignored");
    auto before=c;
    visit();check(c.phase()==Phase::Approach&&out.event&&out.event->selector==2&&out.contact_group==2&&
                  c.speed()==8&&!out.move&&!c.latched()&&c.secondary().state43d==-127&&
                  c.secondary().selector6f8==127&&c.secondary().parameter6f9==-1,"same-visit signed continuation");
    c=before;in.pressed=false;in.distance=12;
    visit();check(c.phase()==Phase::Swing&&out.event&&out.travel_speed==3&&!out.travel_effect,
                  "strict near damping and travel thresholds");
    in.distance=11;visit();check(out.travel_speed==1.125f&&!out.event,"double damping; no duplicate event");
    in.pressed=true;visit();check(out.contact_group==2,"late pulse consumes resident negative control");
    c.interrupt();check(!c.visit(in,&out,&error)&&!out.contact_group&&!out.move,"interruption discards requests");
    bind();in.planar=101;in.reach=30;visit();visit();
    check(c.heading()==0&&c.speed()==5,"detached target keeps facing and uses fallback");
    visit();check(c.phase()==Phase::Swing,"missing target ends approach");
    bind();in.planar=12;in.after_travel=13;in.target_heading=0;visit();visit();
    for(int i=0;i<6;++i){
        visit();
        check(c.phase()==(i==5?Phase::Swing:Phase::Approach)&&!c.latched(),"approach duration");
        if(i>=1)check(c.animation().lanes[0].clock==2,"nonzero upper control holds approach");
    }
    const auto clock=c.animation().lanes[0].clock;
    in.scale=0;check(!c.visit(in,&out,&error)&&!out.move&&c.animation().lanes[0].clock==clock,"bad input rollback");
    in.scale=1;spec.turn_step=1;in.target_heading=2000;bind();visit();
    for(int i=0;i<60;++i)visit();
    check(c.phase()==Phase::Approach&&c.heading()==60&&c.animation().lanes[0].clock==0,"timeout skips turn and holds pose");
    spec.steps[0].events[0].wait=15;
    check(!c.bind(spec,asset,driver,0,{},&error)&&!c.visit(in,&out,&error),"reject event off wait boundary");
    spec.steps[0].events[0].wait=16;
    auto changed=asset;changed.programs[0].bytes[4]++;
    check(!c.bind(spec,changed,driver,0,{},&error),"refuse foreign library");
    f.clips.erase(f.clips.begin()+1);
    check(driver.load_frozen_target_transitions(view(f.model),f.rig,asset,f.clips,f.initial,&error),"absent second clip");
    in.target_heading=0;in.after_travel=0;bind();visit();visit();visit();
    check(!c.visit(in,&out,&error)&&!out.contact_group&&!out.event&&!c.latched()&&
          c.animation().lanes[0].clock==1&&!c.secondary().selector6f8,"failed second request publishes nothing");
    in.pressed=false;visit();check(out.event&&c.animation().lanes[0].clock==2,"retry without input");
    BorgMeleeSecondary secondary{3,0,0};secondary.request(127,-1);
    check(secondary.state43d==3&&!secondary.selector6f8,"busy secondary");
    secondary={2,127,4};secondary.request(127,-1);
    check(secondary.state43d==2&&secondary.parameter6f9==4,"same selector ignores parameter");
}

// Opposing pose. Preserve registration order independently of
// the two individual geometry controls.
struct Receiver {
    std::vector<BorgMeleeBody> bodies;
    f32 reference_y=0;
    std::optional<CharacterMotionVector> preferred;
    const ColliderInitialFields& sphere()const{return bodies.at(4).plan.fields;}
    const ColliderInitialFields& capsule()const{return bodies.at(2).plan.fields;}
};
HsdBoneMotionClip idle_clip(const CharacterPoseRig& rig,const CharacterMotionBank& motion){
    CharacterMotionSelection selection;
    HsdBoneMotionClip clip;
    check(character_motion_select(motion,0,0,&selection,&error)&&!selection.fallback&&
          hsd_bone_motion_load(selection.archive,rig.binding,&clip,&error)&&clip.end_frame==120,"receiver idle");
    return clip;
}
Receiver posed_receiver(const CharacterCollisionBank& contacts,const CharacterWorldPose& world){
    ColliderPlaneLifecycleOwnerFields owner;
    owner.lifecycle_declared=owner.registration.declared=owner.registration.present=true;
    owner.registration.active00=1;owner.registration.active76c=0xfffff;
    const auto profile=collider_initial_fixture::profile();
    Receiver result;
    result.reference_y=world.matrices.at(1).at(1,3); // 8D4 + 48 + 1C
    // 8AB30 allocates forward; 89AEC visits the tail first through +8.
    const auto ids=contacts.body_ids();
    for(auto it=ids.rbegin();it!=ids.rend();++it){
        CharacterCollisionDescriptor d;ColliderInitialPlan plan;
        check(contacts.descriptor(CharacterCollisionTable::Body,*it,&d,&error),"body descriptor");
        if(!(d.flags2&2))continue;
        check(collider_initial_plan(profile,d,owner,{},world.matrices.at(d.binding1),1,&plan,&error)&&
              plan.fields.conditional_complete&&plan.membership.contains(CollisionRegistrationList::L417C),
               "posed body registration");
        result.bodies.push_back({*it,d.binding1,d.flags2,plan});
        if((d.flags2&0x600)==0x600){
            check(!result.preferred&&*it==7&&d.binding1==3&&
                  plan.membership.contains(CollisionRegistrationList::L1D7C)&&
                  battle_target_anchor_point(owner.registration,d.binding1,world.matrices.at(d.binding1),
                                             d.local_point,&result.preferred)&&
                  result.preferred==plan.fields.center64,"preferred target matches registered centre");
        }
    }
    check(result.preferred&&result.bodies.size()==9&&result.bodies[4].descriptor==9&&result.bodies[2].descriptor==11,
          "ordered receiving descriptors");
    return result;
}
Receiver receiver(const CharacterPoseRig& rig,const HsdBoneMotionClip& idle,
                  const CharacterCollisionBank& contacts,u32 time,CharacterMotionVector position){
    HsdBoneMotionSample sample;
    check(hsd_bone_motion_sample(idle,time,&sample,&error),"sample receiver");
    CharacterLocalPose local;CharacterPoseFrame frame;CharacterWorldPose world;
    auto base=mat4_rotation_y(3.14159265f);
    for(unsigned i=0;i<3;++i)base.at(i,3)=position[i];
    std::array<CharacterPoseLane,4> lanes{};
    lanes[0].current=lanes[1].current=&sample;
    check(character_pose_sample(rig,lanes,&local,&error)&&character_pose_initial_frame(rig,base,&frame,&error)&&
          character_pose_direct_world(rig,local,frame,&world,&error),"posed receiver");
    return posed_receiver(contacts,world);
}

struct ReactionFixture:BattleReactionBank {
    std::array<f32,5> dimensions{};
    std::optional<BorgGroundPulse> dust;
};
ReactionFixture load_reactions(ByteView model,const CharacterPoseRig& rig,const CharacterMotionBank& local){
    const auto data=block(1628),motions=block(512<<10);
    const auto b=view(data);
    check(b.size==1628,"reaction data extent");
    CharacterMotionBank common;
    check(character_motion_bank_load(view(motions),&common,&error),"common motion owner");
    ReactionFixture bank;bank.ordinary_reset=true;
    for(unsigned i=0;i<5;++i)bank.dimensions[i]=b.bef32(1296+4*i);
    for(unsigned i=0;i<16;++i){bank.ground[i]=b.bef32(4*i);bank.air[i]=b.bef32(64+4*i);}
    std::copy_n(b.data+148,8,bank.clear_joints.begin());
    const auto scale=f32(b.bef32(144)/b.bef32(128));
    auto& programs=bank.programs;
    programs.loaded=programs.control_flow=programs.request_prefix_only=true;
    programs.model_hash=character_program_model_hash(model);programs.lane_mask=3;programs.default_models={0,1};
    for(unsigned i=0;i<18;++i){
        const auto* c=b.data+156+48*i;
        programs.programs.push_back({u8(128+i/9),u8(i%9),{c,c+28}});
        auto& d=programs.descriptors.emplace_back();d.group=c[1];d.choice=c[2];
        std::copy_n(c+28,20,d.bytes.begin());
    }
    check(character_program_detail::valid_reaction_prefix(programs)&&
          !character_program_detail::valid_impl(programs,true,true,true),"common prefixes separate from local GFMP4");
    auto bad=programs;
    bad.programs[0].bytes[5]=0;
    check(!character_program_detail::valid_reaction_prefix(bad),"missing common rate");
    bad=programs;bad.descriptors[0].bytes[4]=0;
    check(!character_program_detail::valid_reaction_prefix(bad),"local clip alias refused");
    bad=programs;bad.programs[0].bytes[25]=1;
    check(!character_program_detail::valid_reaction_prefix(bad),"invented terminal refused");
    for(unsigned i=0;i<18;++i){
        auto& bytes=programs.programs[i].bytes;
        const auto* tail=b.data+1020+12*i;
        bytes.insert(bytes.end(),tail,tail+12);
    }
    for(unsigned i=0;i<2;++i){
        auto& d=programs.descriptors.emplace_back();d.group=129;d.choice=u8(17+i);
        std::copy_n(b.data+1236+20*i,20,d.bytes.begin());
    }
    auto& idle=programs.descriptors.emplace_back();
    std::copy_n(b.data+1276,20,idle.bytes.begin());
    unsigned at=1316;
    for(u8 i=0;i<6;++i){
        const auto length=i<4?28:40;
        programs.programs.push_back({130,i,{b.data+at,b.data+at+length}});
        at+=length;
        auto& d=programs.descriptors.emplace_back();d.group=130;d.choice=i;
        std::copy_n(b.data+at,20,d.bytes.begin());at+=20;
    }
    check(at==b.size&&character_program_detail::valid_reaction_prefix(programs),"full landing program set");
    bad=programs;bad.programs.pop_back();
    check(!character_program_detail::valid_reaction_prefix(bad),"incomplete recovery refuses");
    bad=programs;bad.programs.back().bytes[3]=0;
    check(!character_program_detail::valid_reaction_prefix(bad),"instant recovery substitution refuses");
    bad=programs;bad.programs[9].bytes[30]=19;
    check(!character_program_detail::valid_reaction_prefix(bad),"missing airborne loop descriptor refuses");
    bad=programs;bad.descriptors[18].bytes[6]=1;
    check(!character_program_detail::valid_reaction_prefix(bad),"loop flag and inherited mirror required");
    bad=programs;bad.programs[1].bytes[31]=2;
    check(!character_program_detail::valid_reaction_prefix(bad),"different return mode refuses");
    bad=programs;bad.programs[3].bytes.pop_back();
    check(!character_program_detail::valid_reaction_prefix(bad),"truncated return refuses");
    check(!bank.driver.load_common_reactions(model,rig,programs,common,scale,&error)&&
          !bank.driver.load_common_reactions(model,rig,programs,common,scale,&error,&common),
          "ground return cannot borrow common 0:0 as local idle");
    check(bank.driver.load_common_reactions(model,rig,programs,common,scale,&error,&local),"common lane and local idle binding");
    common.groups[1][0]=kCharacterNoMotion;
    CharacterMotionDriver missing;
    check(!missing.load_common_reactions(model,rig,programs,common,scale,&error,&local),"common null cannot become idle");
    return bank;
}

void reaction_sectors(const BattleReactionBank& bank){
    auto& rig=*bank.driver.rig();
    CharacterPoseFrame frame;
    check(character_pose_initial_frame(rig,{},&frame,&error),"direction controls frame");
    for(bool air:{false,true})for(unsigned choice=0;choice<9;++choice){
        const bool low=choice>=5;
        const unsigned sector=low?choice-5:choice;
        auto s=ordinary_selection();
        s.counters.flags6fd=u8((air?2:1)|(choice==4?0x40:0));
        s.reference_y=low?10:0;
        BattleReactionEntry entry;
        check(battle_reaction_select(s,&entry.selection)&&entry.selection.subtype6fe==(air?5:1)+low,
              "ground or airborne reaction sector control");
        entry.body72=200;
        entry.angles={source_heading_wrap(32768+int(sector)*16384+500),-10240};
        entry.previous=BattleReactionPrevious{};entry.reaction702=air?4:-2;
        entry.carrier298=.75f;entry.receiver_c4=entry.scale_b4=entry.pose_delta1dc8=1;
        BattleReactionPlayback playback;
        check(playback.begin(bank,entry,&frame,&error)&&playback.state().choice==choice,"common directional entry");
        const auto& lane=playback.animation().lanes[1];
        const auto* snap=bank.driver.snapshot(lane.motion);
        check(snap&&snap->group()==(air?129:128)&&snap->mirrored()==(air&&(choice==1||choice==6))&&
              lane.motion.end_frame==(air?(choice==4||choice==6||choice==8?23:39):
                                          (choice==1?61:choice==4?91:choice==6?62:60)),
              "exact common clip, mirror and lower duration");
        const auto& state=playback.state();
        if(air){
            const int rate=sector==1?-16384/lane.motion.end_frame:sector==3?16384/lane.motion.end_frame:0;
            check(state.motion.travel5ae==entry.angles.yaw&&state.turn.rate7e==rate&&
                  state.turn.body72==(sector==4?200:500)+rate,"entry body step independent from movement yaw");
        }else check(state.turn.body72==(sector==4?200:500)&&state.motion.travel5ae==state.turn.body72&&
                    state.motion.speed44==10.5f&&state.bias1d9c==-.25f,"relative ground impulse");
        CharacterLocalPose local;
        check(playback.pose(&local,&error)&&local.bones.size()==20,"common sector pose composition");
    }
    // Ground returns via mode 3; the second air clip rewinds independently.
    for(unsigned i=0;i<18;++i){
        const auto& program=bank.programs.programs[i];
        CharacterProgramVm vm;std::vector<CharacterProgramOperation> journal;
        check(vm.load_common_reactions(bank.programs,0,&error)&&vm.request(program.group,program.choice,3,-1,1,bank.driver,&journal,&error),
              "common prefix request");
        const auto initial=vm.state().lanes[1].motion;
        const auto index=bank.driver.snapshot(initial)->index();
        const unsigned steps=unsigned(initial.end_frame)-(program.group==128?20:0);
        for(unsigned j=0;j<steps;++j)check(vm.update(3,1,bank.driver,&journal,&error),"common first wait");
        if(program.group==129){
            check(vm.update(3,1,bank.driver,&journal,&error)&&vm.state().actor.rate1dcc==1.5f,
                  "airborne follow-up descriptor and rate");
            for(unsigned j=0;j<=40;++j){
                if(j)check(vm.update(3,1.5f,bank.driver,&journal,&error),"looping flight update");
                for(const auto& lane:vm.state().lanes){
                    const auto* player=bank.driver.snapshot(lane.motion);
                    check(player&&player->group()==129&&player->index()==(i==9||i==14?10:9)&&
                          player->looping()&&player->mirrored()==(i==10||i==15)&&!lane.done&&
                          lane.motion.frame==1.5f*(j%20)&&lane.motion.rewound==(j!=0&&j%20==0)&&
                          lane.clock==steps+1.5f*j,"inherited mirror, end-exclusive rewind and cumulative clock");
                }
            }
            const u8 side=vm.state().actor.control1[0];
            auto shortcut=vm;
            check(!shortcut.request_reaction_landing(side+4,1.5f,bank.driver,&journal,&error),
                  "cannot start get-up from air");
            for(const u8 choice:{u8(2+side),side,u8(4+side)}){
                check(vm.request_reaction_landing(choice,vm.state().actor.rate1dcc,bank.driver,&journal,&error),
                      "registered landing successor");
                const auto& lower=vm.state().lanes[1];
                check(lower.descriptor_group==130&&lower.descriptor_choice==choice&&
                      lower.motion.end_frame==(choice<2?1:choice<4?44:40),"matching common landing clip");
                unsigned ticks=0;
                while(!vm.state().lanes[1].done&&ticks<80){
                    check(vm.update(3,vm.state().actor.rate1dcc,bank.driver,&journal,&error),
                          "landing phase program wait");
                    ++ticks;
                }
                check(ticks<80&&vm.state().lanes[0].done&&vm.state().lanes[1].done,"both landing lanes completed");
            }
            check(vm.state().lanes[1].descriptor_group==0&&vm.state().actor.rate1dcc==1,"recovery returns local idle");
            continue;
        }
        auto unsupported=vm;
        check(!unsupported.update(3,.5f,bank.driver,&journal,&error)&&journal.empty(),
              "non-unit ground return keeps its refusal");
        for(unsigned age=1;age<=21;++age){
            check(vm.update(3,1,bank.driver,&journal,&error),"ground mode-three return");
            for(const auto& lane:vm.state().lanes){
                const auto* snap=bank.driver.snapshot(lane.motion);
                check(snap&&snap->group()==0&&!snap->index()&&snap->looping()&&lane.motion.frame==0&&
                      lane.motion.elapsed==age-1&&lane.clock==initial.end_frame&&!lane.done,
                      "local idle holds while elapsed advances");
                if(age<21){
                    const auto* old=snap->outgoing();
                    check(snap->transition_mode()==3&&snap->blend_duration()==21&&snap->blend_time()==age&&
                          snap->previous_weight()==1.f-f32(age)/21&&old&&old->group()==128&&old->index()==index&&
                          old->current_frame()==steps+age,"outgoing common motion advances during return");
                }else check(!snap->blending()&&!snap->outgoing(),"transition releases alternate buffer");
            }
            const auto& lanes=vm.state().lanes;
            CharacterLocalPose blended,expected;
            std::array<CharacterPoseLane,4> inputs{};
            for(unsigned j=0;j<2;++j){
                const auto* current=bank.driver.snapshot(lanes[j].motion);
                inputs[j].current=&current->sample();
                if(const auto* old=current->outgoing()){
                    inputs[j].previous=&old->sample();inputs[j].previous_weight=1.f-f32(age)/21;
                }
            }
            check(bank.driver.compose_local_pose({lanes[0].motion,lanes[1].motion},&blended,&error)&&
                  character_pose_sample(rig,inputs,&expected,&error),"compose return through shared lane sampler");
            for(unsigned j=0;j<20;++j){
                const auto& bone=blended.bones[j];
                const auto& reference=expected.bones[j];
                check(std::equal(bone.quaternion,bone.quaternion+4,reference.quaternion),"mode-three rotation blend");
                if(j!=1||age==21)check(std::equal(bone.translation,bone.translation+3,reference.translation),
                                       "unscaled return joint translation");
            }
        }
        check(vm.update(3,1,bank.driver,&journal,&error)&&vm.state().lanes[1].done&&vm.state().lanes[0].done,
              "elapsed terminal observes the old clock");
    }
}

void reaction_visits(const ReactionFixture& bank,const BattleReactionSelection& pick,
                     const BorgMeleeResponse& hit,bool trace){
    BattleReactionEntry in;
    in.selection=pick;in.angles={hit.angles.yaw284,hit.angles.pitch282};
    in.position={-400,0,-240};in.body72=-32768;
    in.reaction702=s8(hit.contact.receiver.reaction702);in.rank71c=hit.contact.receiver.rank71c;
    in.carrier298=hit.receiver298;in.receiver_c4=in.scale_b4=in.pose_delta1dc8=1;
    CharacterPoseFrame frame;
    const auto& rig=*bank.driver.rig();
    check(character_pose_initial_frame(rig,{},&frame,&error),"reaction body frame");
    frame.bone1_look_angles={1,2,3};
    for(auto& joint:frame.extra_angles)joint={1,2,3};
    frame.extra_angles[0]={};
    BattleReactionPlayback playback;
    check(!playback.begin(bank,in,&frame,&error)&&!playback.ready()&&frame.bone1_look_angles[0]==1,
          "unqualified re-hit leaves pose untouched");
    in.previous=BattleReactionPrevious{};
    check(playback.begin(bank,in,&frame,&error),"current common reaction request");
    const bool air=pick.subtype6fe>=5;
    const auto& s=playback.state();
    check(s.motion.position==in.position&&s.rank71c==4&&s.timer6b4==29&&s.timer6b6==(air?299:300)&&
          s.rate1dcc==(air?2:1)&&s.group==(air?129:128)&&s.choice==(pick.subtype6fe%2?0:5)&&
          !frame.bone1_look_angles[0],"entry timing, sector and angle clear");
    for(unsigned i=1;i<20;++i)check(frame.extra_angles[i][0]==(i==1||i==2||i==7||i==11||i==12?0:1),
                                    "only configured angle slots cleared");
    if(air)check(s.motion.travel5ae==hit.angles.yaw284&&s.motion.vertical48>0&&
                 std::abs(std::hypot(s.motion.vertical48,s.motion.speed44)-40.f)<.0001f,
                 "air launch bearing and strength");
    else check(s.motion.speed44==7*in.reaction702&&!s.motion.vertical48&&
               s.motion.planar_change4c==-s.motion.speed44/20,"ground strength and deceleration");
    CharacterMovementProfile profile;profile.loaded=true;profile.model_hash=bank.driver.model_hash();
    profile.epsilon=.0001f;profile.rank.fill(1);profile.dimensions=bank.dimensions;
    profile.angle_unit=bits_to_f32(0x38c90fdbu);profile.limits={100,100,-35};
    StihGrid floor,empty;
    auto near=stage_ground_fixture::triangle(0);
    near.vertices[1][2]=near.vertices[2][0]=3000;
    auto far=near;
    for(auto& vertex:far.vertices){vertex[0]=2000-vertex[0];vertex[2]=2000-vertex[2];}
    check(floor.load(view(stage_ground_fixture::bytes({near,far},8,8)),&error)&&
          empty.load(view(stage_ground_fixture::bytes({},8,8)),&error),"reaction test grids");
    CharacterMovementStaticGround ground;ground.grids={&floor,&empty,&empty};
    ground.parameters=stage_ground_fixture::parameters();ground.actor.fields_declared=true;
    ground.query_height668=profile.dimensions[2];ground.step674=profile.dimensions[4];
    CharacterWorldPose world;
    auto pose=[&](){
        CharacterLocalPose local;
        frame.actor_base=mat4_rotation_y(playback.state().turn.body72*profile.angle_unit);
        for(unsigned j=0;j<3;++j)frame.actor_base.at(j,3)=playback.state().motion.position[j];
        check(playback.pose(&local,&error)&&character_pose_direct_world(rig,local,frame,&world,&error)&&
              world.matrices.size()==20,"reaction program to current skeleton");
        return std::to_array(world.matrices[7].m);
    };
    const auto first=pose();
    const BattleReactionFlight flight{&world,12,{16,19},true};
    int moved=0;
    for(int i=1;i<=8;++i){
        const auto before=playback.state();
        const float clock=playback.animation().lanes[1].clock;
        ground.actor.current24=before.motion.position[1];
        const CharacterMovementCeiling ceiling{CharacterMovementCeilingMode::DeclaredStatic,2000,200,
                                                 before.motion.position[1],false};
        auto visit=[&](bool accept){return playback.visit(profile,ground,ceiling,[&](auto,auto){return accept;},&error,
                                                        air?&flight:nullptr);};
        check(!visit(false)&&playback.state().rank71c==before.rank71c&&
              playback.state().motion.position==before.motion.position&&playback.animation().lanes[1].clock==clock,
              "refused reaction visit leaves motion, pose and slowdown intact");
        check(visit(true),"accepted reaction visit");
        const auto& now=playback.state();
        check(now.rate5f4==(i<4?.03f:1.f)&&now.pose_delta1dc8==(i<4?.03f:air?2.f:1.f)&&
              now.rank71c==std::max(0,4-i)&&now.timer6b4==29-i,"shared rate countdown and first recovery clock");
        if(now.motion.position!=in.position&&!moved)moved=i;
        if(air)check(now.motion.position[1]>before.motion.position[1]&&now.motion.travel5ae==in.angles.yaw,
                     "rising flight preserves movement yaw");
        else check(now.motion.position[1]==0,"grounded slide");
        pose();
    }
    check(pose()!=first,"animated reaction updates joints");
    check(moved==1&&std::abs(playback.animation().lanes[1].clock-(air?10.09f:5.09f))<.0001f,
          "first movement follows dispatch and slowdown precedes program rate");
    if(air)check(std::abs(s.motion.position[1]-156.744f)<.001f,"second hand eight-visit height");
    if(trace)std::printf("reaction: row %u subtype %u group %u:%u, move %d, clock %.3f, XYZ %.3f %.3f %.3f\n",
        unsigned(hit.contact.sender.row.index),unsigned(pick.subtype6fe),unsigned(s.group),unsigned(s.choice),moved,
        playback.animation().lanes[1].clock,s.motion.position[0],s.motion.position[1],s.motion.position[2]);
    if(air&&trace){
        int loop_at=0,rewinds=0,landed=0;
        for(int i=9;i<90;++i){
            const auto before=playback.state();
            ground.actor.current24=before.motion.position[1];
            const CharacterMovementCeiling ceiling{CharacterMovementCeilingMode::DeclaredStatic,2000,
                                                   ground.query_height668,before.motion.position[1],false};
            const auto accept=[](auto,auto){return true;};
            if(i==9){
                auto invalid=flight;invalid.middle=255;
                check(!playback.visit(profile,ground,ceiling,accept,&error,&invalid)&&
                      s.motion.position==before.motion.position,"invalid pose probe is transactional");
            }
            if(i==9||i==60){
                auto a=near,b=far;
                for(auto* t:{&a,&b}){
                    for(auto& v:t->vertices)v[1]=f32(50-.01f*v[0]);
                    t->plane={.0099995f,.99995f,0,-49.9975f};
                }
                StihGrid slope;
                check(slope.load(view(stage_ground_fixture::bytes({a,b},8,8)),&error),"sloped support fixture");
                auto terrain=ground;terrain.grids[0]=&slope;
                auto fork=playback;
                check(fork.visit(profile,terrain,ceiling,accept,&error,&flight)==(i==9)&&fork.state().air,
                      "height gate precedes normal; actual inclined landing remains unsupported");
            }
            if(i==60){
                auto lifted=world;auto other=flight;other.world=&lifted;
                for(unsigned joint:{1,12,16,19})lifted.matrices[joint].at(1,3)+=160;
                auto fork=playback;
                check(fork.visit(profile,ground,ceiling,accept,&error,&other)&&fork.state().air&&
                      !fork.state().landing&&fork.state().motion.position[1]<0&&
                      fork.state().motion.position[1]+fork.state().offset6d0>0,
                      "raising only the pose keeps a root below the floor airborne");
                check(!playback.visit(profile,ground,ceiling,[](auto,auto){return false;},&error,&flight)&&
                      s.air&&!s.landing&&s.motion.position==before.motion.position,
                      "rejected landing retains flight owner");
            }
            check(playback.visit(profile,ground,ceiling,accept,&error,&flight),"airborne continuation through pose probe");
            const auto& lower=playback.animation().lanes[1];
            if(i==24)check(s.pose_delta1dc8==2&&s.rate1dcc==1.5f&&lower.motion.frame==0,
                           "air follow-up multiplier applies on following visit");
            if(i==25)check(s.pose_delta1dc8==1.5f&&lower.motion.frame==1.5f,"loop clock after descriptor change");
            if(!loop_at&&lower.descriptor_choice==18)loop_at=i;
            if(lower.motion.rewound)++rewinds;
            if(s.landing){landed=i;break;}
            pose();
        }
        std::printf("flight: loop %d, rewinds %d, landing %d, offset %.3f, XYZ %.3f %.3f %.3f\n",
                    loop_at,rewinds,landed,s.offset6d0,s.motion.position[0],s.motion.position[1],s.motion.position[2]);
        check(landed==60&&loop_at==24&&rewinds==1&&!s.air&&s.motion.position[1]==-s.offset6d0&&
              std::abs(s.offset6d0-.824f)<.001f&&
              s.landing->phase==BattleLandingPhase::LandingEntry&&!s.motion.vertical48&&!s.motion.vertical_change50,
              "pose-aware landing selects subtype ten");
        using P=BattleLandingPhase;
        int stopped=0,rise=0,idle=0,complete=0;
        BattleGroundPulses effects;
        CharacterMotionVector dust_anchor{};
        for(int age=1;age<=120;++age){
            const auto before=playback.state();
            ground.actor.current24=before.motion.position[1];
            BattleReactionLandingCues cues;cues.sound=123;
            auto step=[&](BattleReactionPlayback& player,u8 cpu,bool accept){
                return player.recover({true,cpu,16},profile,ground,[&](auto,auto){return accept;},&cues,&error);
            };
            check(!step(playback,0,false)&&cues.sound==123&&s.landing==before.landing,
                  "rejected landing movement cannot publish cues or phase");
            auto cpu=playback;
            check(step(playback,0,true),"accepted neutral landing and recovery");
            check(s.motion.position[1]==0&&!s.offset6d0&&s.motion.position==s.landing->root,"flat grounded travel");
            if(age==1)check(cues.sound==16&&cues.effect_kind==2&&cues.sound_position[2]==before.motion.position[2]&&
                s.motion.speed44==before.motion.speed44*.5f&&s.landing->phase==P::Drag,"landing before first travel");
            else check(!cues.sound&&!cues.effect_kind,"one landing effect per handoff");
            if(bank.dust){
                auto& pulse=effects.slots[0];
                if(cues.effect_kind){
                    f32 height=0;
                    dust_anchor=s.motion.position;
                    check(ground.height(dust_anchor,&height,&error)&&dust_anchor!=cues.sound_position&&
                          effects.request(1,*bank.dust,dust_anchor,height,in.scale_b4,{}),
                          "group 24 snapshot after travel, sound retains pre-travel position");
                }else if(pulse.state.allocated)check(pulse.advance(*bank.dust,1),"reaction dust playback");
                const auto& dust=pulse.state;
                check(dust.kind==2&&pulse.owner==1&&dust.position==dust_anchor&&dust.visible==(age<=26)&&
                      dust.allocated==(age<=27)&&dust.time==std::min(age-1,25),"one stationary dust instance through drag");
            }
            if(before.landing->phase==P::Drag)check(s.motion.speed44==before.motion.speed44*.95f,"drag before movement");
            if(s.landing->phase==P::LandingWait&&!stopped)stopped=age;
            if(cues.voice){check(*cues.voice==7&&!rise,"one get-up cue");rise=age;}
            if(s.landing->idle_lane_live&&!idle)idle=age;
            if(rise)check(s.timer720==60,"get-up refreshes protection");
            pose();
            if(!s.idle_requested)continue;
            complete=age;
            check(s.landing->phase==P::Complete&&step(cpu,1,true)&&cpu.state().idle_requested&&
                  !cpu.state().timer720&&!s.suppression272&&!s.motion.flags5e0,
                  "get-up clears status and conditional protection tail");
            break;
        }
        std::printf("recovery: stop %d, stand %d, idle pose %d, idle request %d, Z %.3f\n",
                    stopped,rise,idle,complete,s.motion.position[2]);
        check(stopped==33&&rise==39&&idle==61&&complete==66,"program-driven landing before idle request");
    }else if(!air&&trace){
        CharacterMotionVector held;
        for(int i=9;i<=65;++i){
            check(playback.visit(profile,ground,{},[](auto,auto){return true;},&error),"ground reaction through idle");
            if(i==43)held=s.motion.position;
            if(i>=44)check(s.motion.position==held&&playback.animation().lanes[1].motion.frame==0,
                           "alternate motion cannot drive primary root");
            check(s.idle_requested==(i==65),"idle only after terminal");
        }
        check(!s.motion.speed44&&!s.motion.planar_change4c&&!s.motion.flags5e0&&!s.suppression272&&
              !playback.visit(profile,ground,{},[](auto,auto){return true;},&error),"ground exit and owner boundary");
    }
}

struct ContactFixture {
    ReactionFixture recovery;
    BattleReactionEntry last_reaction;
    BorgMeleeResolution last_result;
    u16 receiver_model=0;
    bool moving=false;
    std::array<BorgMeleeReaction,5> rows{};
    std::array<f32,132> factors{};
    std::array<f32,64> tiers{};
    std::array<u16,64> requests{};
    std::array<u32,64> before_min{};
    f32 matchup=0;
    void load_damage(){
        const auto data=block(1172);const auto b=view(data);
        check(b.size==1172,"controlled damage inputs");
        unsigned at=0;
        auto scalar=[&](){const f32 value=b.bef32(at);at+=4;return value;};
        for(auto& f:factors)f=scalar();
        matchup=scalar();
        for(auto& f:tiers)f=scalar();
        for(unsigned i=0;i<64;++i){requests[i]=b.be16(at);before_min[i]=b.be32(at+2);at+=6;}
        check(requests[0]==40&&requests[1]==32&&requests[2]==20&&requests[63]==1,"authored mirror controls");
    }
    BorgMeleeResponseInput rates(const BorgMeleeDirection& direction)const{
        auto bank=[&](unsigned i){
            const auto f=std::span<const f32>(factors).subspan(i,66);
            return BattleAreaAmountBank{f[0],f[1],f.subspan(2,32),f.subspan(34,32),150,150,300,300};
        };
        BorgMeleeResponseInput in;
        in.ordinary=true;in.credit_seat=0;in.receiver_seat=1;in.retained_actor_cc=2;
        in.carrier_c4=in.receiver_b4=1;in.direction=direction;
        in.credit=bank(0);in.defense=bank(66);in.matchup=matchup;in.tiers=tiers;
        return in;
    }
    void response(const BorgMeleeContact& first,const BorgMeleeContact& fresh,
                  const BorgMeleeDirection& direction,f32 reference_y){
        const auto in=rates(direction);
        continuations(first,in,receiver_model);
        BorgMeleeLedger initial;
        initial.current1c6=initial.max1c4=150;initial.counters={500,500,100,100};
        BorgMeleeResolution resolved;
        check(borg_melee_resolve(fresh,in,initial,{0,0,1,true},nullptr,&resolved)&&
              !resolved.knockout&&!resolved.block&&resolved.response.ledger.current1c6==110&&
              !resolved.response.ledger.counters.impact6c6,"fresh unbuffed receiver reaches threshold");
        auto input=ordinary_selection();
        const auto& result=resolved.response;
        input.hp1c6=result.ledger.current1c6;input.flags1da=result.contact.receiver.flags1da;
        input.counters=result.ledger.counters;input.contact_y=result.contact.point[1];input.reference_y=reference_y;
        BattleReactionSelection reaction;
        check(battle_reaction_select(input,&reaction)&&reaction.interrupt&&reaction.dispatch_now&&
              reaction.subtype6fe==(fresh.sender.row.index==3?5:1)+(input.contact_y<input.reference_y),
              "class-zero reaction uses struck point and current joint height");
        subtypes.push_back(reaction.subtype6fe);
        last_result=resolved;
        last_reaction={};
        last_reaction.selection=reaction;
        last_reaction.angles={result.angles.yaw284,result.angles.pitch282};
        last_reaction.reaction702=s8(result.contact.receiver.reaction702);
        last_reaction.rank71c=result.contact.receiver.rank71c;
        last_reaction.carrier298=result.receiver298;
        last_reaction.receiver_c4=last_reaction.scale_b4=last_reaction.pose_delta1dc8=1;
        reaction_visits(recovery,reaction,result,moving);
        initial.counters={200,200,100,150};
        for(u8 i=0;i<64;++i){
            initial.counters.tier6ca=i;
            BorgMeleeResponse out;
            check(borg_melee_response(first,in,initial,&out)&&out.amount.requested_hp==requests[i]&&
                  f32_to_bits(out.amount.before_minimum)==before_min[i]&&out.ledger.current1c6==150-requests[i]&&
                  out.ledger.credit418==requests[i]&&out.ledger.receiver41c==requests[i]&&
                  out.ledger.counters.tier6ca==std::min(63,i+1)&&out.ledger.counters.impact6c6==50&&
                  out.ledger.counters.remaining6c2==100&&out.ledger.counters.timer688==60&&
                  out.angles.pitch282==(first.sender.row.index==3?-10240:-6144)&&(moving||!out.angles.yaw284),
                  "reaction words, amount cells and surviving counters");
            BorgMeleeImpact cues;
            check(borg_melee_impact(out,0,0,1,&cues)&&cues.sound_lane==0&&cues.visual2af==4&&cues.sound2ae==4&&
                  cues.visual_request==(first.sender.row.index==4?1:first.sender.row.index==2?2:4),
                  "independent hand and slash visual requests");
        }
    }
    BorgMeleeRecipient state{};
    std::vector<std::array<int,3>> admitted;
    std::vector<bool> projected;
    std::vector<u8> subtypes;
    void reset(bool animated=false){
        moving=animated;
        state={};state.actor=2;state.team=1;state.index26e=47;state.flags6fd=0x40;state.rank71c=5;
        state.row_flags10=rows[0].flags10;state.row_flags12=rows[0].flags12;
        admitted.clear();projected.clear();subtypes.clear();
    }
    template<class Attack>
    void scan(int tick,const Attack& attack,u16 token,const ColliderAttackVisit& visit,const Receiver& target,
              const BorgMeleeDirection& direction){
        constexpr bool slash=std::is_same_v<Attack,ColliderAttackQuad>;
        BorgMeleeSender source;
        source.actor=slash?100u+token:1u;source.credit=1;source.token26c=token;
        source.membership=visit.membership;source.row=rows.at(attack.reaction_index());
        source.latch1d9=1;source.credit_latch1d9=slash?4:1;
        std::optional<BorgMeleeContact> hit;
        auto query=[&](const BorgMeleeRecipient& in){
            return borg_melee_contact(attack,source,in,target.bodies,&hit,&error);
        };
        check(query(state),"ordered opposing contact");
        if(!hit)return;
        const auto first=*hit;
        // Independent fresh actor control. The history stress test uses a
        // deliberately pre-set +6FD bit, so do not feed it to this case.
        auto fresh=state;fresh.flags6fd=0;fresh.rank71c=0;
        check(query(fresh)&&hit,"fresh receiver repeats the geometry control");
        response(first,*hit,direction,target.reference_y);
        const auto body=std::find_if(target.bodies.begin(),target.bodies.end(),
            [&](const auto& b){return b.descriptor==first.descriptor;});
        check(body!=target.bodies.end()&&first.receiver.binding71a==body->binding&&
              (moving||first.receiver.binding71a==(slash?9:10)),"first admitted binding in receiver order");
        check(first.sender.latch1d9==0x11&&first.sender.credit_latch1d9==(slash?4:0x11)&&
              first.sender.rank71c==(slash?0:4)&&first.sender.last703==(slash?0:source.row.index)&&
              first.receiver.impact704==source.row.index&&first.receiver.reaction702==source.row.reaction_d&&
              first.receiver.flags6fd==(state.flags6fd|source.row.flags_b)&&first.receiver.rank71c==5&&
              first.receiver.tokens20c[state.index26e]==token&&first.receiver.index26e==(state.index26e+1)%48,
              "ordinary contact prefix and token wrap");
        check(query(first.receiver)&&!hit,"repeat token blocks all shapes");
        auto control=state;control.flags1da=2;
        check(query(control)&&!hit,"held receiver");
        control=state;control.suppressed272=2;
        check(query(control)&&!hit,"suppressed receiver");
        control=state;control.tokens20c.back()=token;
        check(query(control)&&!hit,"last token slot participates");
        control=state;control.index26e=48;
        check(!query(control)&&!hit,"invalid ring cursor refuses");
        control=state;control.team=source.team;
        check(!query(control)&&!hit,"same-team path unqualified");
        source.flags2ac=1;
        check(query(state)&&hit&&hit->sender.credit_latch1d9==(slash?0x15:0x11),"credit latch forwarding");
        source.row.flags10=0;
        check(!query(state)&&!hit,"other selection routes refuse");
        admitted.push_back({tick,token,first.descriptor});
        projected.push_back(slash);
        state=first.receiver;
    }
};

// Fixture scheduling assumption: visit new children after the class event,
// then visit contacts with the newly composed matrix. A second slash can
// coexist with the first one's fade and must not reset its transform or age.
struct SlashFixture {
    struct Child {
        BorgProjectedSlash effect;
        ColliderAttackQuad contact;
        ColliderAttackCounters counters;
        int start=-1;
        unsigned registered=0,visible=0;
        std::vector<int> sphere_ages,capsule_ages;
        void query(int age,const Receiver& receiver){
            using enum ColliderQuadContact::Route;
            const auto& s=receiver.sphere();
            const auto& c=receiver.capsule().capsule;
            const collider_segment_detail::Segment axis{c.endpoints[0],c.endpoints[1],c.directions[0],
                                                       c.directions[1],c.normals[0],c.normals[1]};
            ColliderQuadPair pair;ColliderQuadContact hit;
            check(pair.prepare(*contact.shape(),1,{})&&pair.sphere(s.center64,s.sphere.radius88,&hit),
                  "projected slash vs sphere");
            if(hit.route!=Miss)sphere_ages.push_back(age);
            check(pair.capsule(axis,c.radius88,{},&hit),"projected slash vs capsule");
            if(hit.route!=Miss)capsule_ages.push_back(age);
            auto far=s.center64;far[2]+=1000;
            check(pair.sphere(far,s.sphere.radius88,&hit)&&hit.route==Miss&&
                  pair.capsule(axis,c.radius88,{0,0,1000},&hit)&&hit.route==Miss,"distant slash controls");
        }
    };
    std::array<Child,2> children;
    std::array<BorgSlashSpec,2> rows;
    s16 model=0;
    ContactFixture pairs;
    StihGrid floor,wide_floor;
    headless::Render backend;
    RenderEngine render{backend};
    std::array<HsdRecordAnimationBank,2> banks;
    std::array<BorgProjectedSlashView,2> views;
    void load(){
        const auto data=block(242);const auto b=view(data);
        check(b.size==242,"child row extent");
        model=s16(b.be16(0));
        pairs.receiver_model=u16(model);
        for(u8 i=0;i<5;++i){
            const unsigned a=2+24*i;
            pairs.rows[i]={i,b.data[a+8],b.data[a+11],b.data[a+13],b.be16(a+16),b.be16(a+18),b.data[a+22],
                           b.data[a+14],s8(b.data[a+20]),s8(b.data[a+21]),b.be16(a),b.be16(a+2),b.data[a+4],b.data[a+5],
                           b.data[a+9],b.data[a+10]};
        }
        pairs.load_damage();
        for(unsigned i=0;i<2;++i){
            const unsigned a=122+60*i;
            rows[i]={b.data[a],b.data[a+1],s16(b.be16(a+2)),s16(b.be16(a+4)),s16(b.be16(a+6)),
                     {b.bef32(a+8),b.bef32(a+12),b.bef32(a+16)},b.bef32(a+20),b.bef32(a+24),
                     {b.bef32(a+28),b.bef32(a+32),b.bef32(a+36)},s16(b.be16(a+40)),b.be16(a+42),s16(b.be16(a+56))};
            check(rows[i].roll==-8192*int(i)&&rows[i].record==15&&rows[i].fade_record==16,"child turns and records");
        }
        check(floor.load(view(projectile_grid_fixture::grid(-200)),&error)&&
              wide_floor.load(view(stage_ground_fixture::bytes({stage_ground_fixture::triangle(-200)})),&error)&&
              render.initialize({},nullptr,&error),"fixture stage");
        for(unsigned i=0;i<2;++i){
            const auto bank=block(512<<10);
            check(banks[i].load(view(bank),&error,true)&&
                  views[i].load(banks[i],rows[0],render,1000+100*i,1100+100*i,&error),"common effect art");
        }
    }
    void draw(){
        ModelPassQueue queue;
        check(queue.load_global(kModelPassQueues)&&queue.begin(1),"queue");
        for(unsigned i=0;i<2;++i)if(children[i].effect.visible())
            check(queue.register_model(i+1,BorgProjectedSlashView::queue_mask,true),"register slash");
        std::vector<ModelPassVisit> plan;
        check(queue.plan(&plan)&&!plan.empty(),"slash plan");
        for(unsigned layout=0;layout<2;++layout)for(u8 team:{0,1}){
            Camera camera;
            camera.eye[1]=450;camera.eye[2]=-520;camera.target[1]=100;camera.target[2]=180;
            if(pairs.moving){
                camera.eye[0]=camera.target[0]=-400;
                camera.eye[2]-=400;camera.target[2]-=400;
            }
            camera.far_plane=3000;camera.viewport_height=layout?240:480;
            render.begin_frame({});
            check(render.begin_model_pass(plan.front().pass),"open slash pass");
            for(auto item:plan){
                check(item.queue==4&&item.pass==2,"mask 36 uses translucent group 2");
                auto& effect=children.at(item.model-1).effect;
                auto* scene=views[layout].prepare(effect,team,&error);
                check(scene&&scene->pose()&&scene->pose()->materials.size()==(effect.fading()?1u:2u),"slash pose");
                const auto& m=scene->pose()->materials[0];
                const auto rgb=std::array<int,3>{int(std::lround(m.diffuse[0]*255)),int(std::lround(m.diffuse[1]*255)),
                                                 int(std::lround(m.diffuse[2]*255))};
                check(rgb==(team?std::array<int,3>{255,0,101}:
                                 std::array<int,3>{0,effect.fading()?0:layout?75:127,255}),"layout and team colours");
                check(std::abs(m.alpha-effect.alpha())<=1.f/255&&scene->draw(render,camera)>0,"slash alpha and submission");
            }
            check(render.end_model_pass()&&render.end_frame(),"submit shared pass");
        }
    }
    void visit(int tick,const BorgMeleeRequests& action,s16 heading,const CharacterWorldPose& pose,
               const CharacterCollisionBank& contacts,const Receiver& target,u16& serial){
        if(action.event&&action.event->selector==1){
            const unsigned i=action.event->argument;
            check(i<2&&children[i].start==-1,"one child per event");
            auto& child=children[i];child.start=tick;
            check(child.effect.spawn(rows[i],{model,heading,0,1,1},pose.matrices),"spawn at current joint");
        }
        bool visible=false;
        for(auto& child:children){
            auto& effect=child.effect;
            if(effect.phase()==BorgSlashPhase::Free)continue;
            const int age=tick-child.start;
            BorgSlashVisit in;
            in.declared=in.slots.declared=true;in.owner_model=model;in.owner_phase=1;
            if(pairs.moving)in.bounds={{-999,999,-999,999,500,true},500,true};
            else in.bounds={{-249,249,-100,399,500,true},500,true};
            in.grids.fill(pairs.moving?&wide_floor:&floor);
            if(effect.needs_contact(in)){
                const auto ids=contacts.attack_ids(effect.contact_group());
                CharacterCollisionDescriptor d;
                check(age==0&&ids.size()==1&&ids[0]==6&&contacts.descriptor(CharacterCollisionTable::Attack,ids[0],&d,&error)
                      &&d.parameter4==4&&child.contact.bind(d,pairs.rows[4].flags10,pairs.rows[4].repeat16),
                      "independent projected shape");
                in.allocation=BorgSlashAllocation::Bound;
            }
            BorgSlashRequests out;
            const auto previous=effect.position();
            check(effect.visit(in,&out,&error)&&!out.stage_impact&&out.release==(age==26)&&
                  out.retire_contacts==(age==14||age==25)&&effect.visible()==(age<24),"projected lifecycle");
            check(out.select_record.has_value()==(age==0||age==14)&&
                  (!out.select_record||*out.select_record==(age?16:15))&&
                  out.replace_alpha.has_value()==(age>=15&&age<=24),"source record and alpha visits");
            if(age<=14){
                ColliderPlaneLifecycleOwnerFields owner;
                owner.lifecycle_declared=owner.registration.declared=owner.registration.present=true;
                owner.registration.active00=1;owner.registration.kind83=16;owner.retire1d8=out.retire_contacts;
                ColliderAttackVisit contact;
                child.counters.serial=serial;child.counters.initialized1ca=0;
                check(child.contact.visit(collider_plane_fixture::profile(),owner,{true,true,0,0},effect.frame(),
                      effect.collision_scale(),&child.counters,&contact,&error),"child registration");
                serial=child.counters.serial;
                if(age==14)check(!child.contact.shape()&&!contact.membership.lists,"collision retired before fade");
                else{
                    check(contact.membership.contains(CollisionRegistrationList::L477C)&&child.contact.shape()&&
                          child.contact.shape()->radius88==5&&child.contact.shape()->broad_radius7c>190,"transformed quad");
                    child.query(age,target);++child.registered;
                    const BorgMeleeDirection::Travel motion{effect.position(),previous,effect.velocity()};
                    pairs.scan(tick,child.contact,child.counters.token26c,contact,target,{{},motion});
                }
            }
            if(effect.visible()){visible=true;++child.visible;}
        }
        if(visible)draw();
    }
};

void equipment(ByteView model,const CharacterPoseRig& rig,const CharacterMotionBank& motion,
               const CharacterLocalPose& initial,const HsdModelBones& bones,const std::vector<u8>& data){
    check(data.size()>40,"grounded X program");
    CharacterProgramAsset asset;asset.loaded=asset.control_flow=true;asset.lane_mask=3;
    asset.model_hash=character_program_model_hash(model);
    asset.programs.push_back({4,0,{data.begin()+40,data.end()}});
    std::vector<CharacterMotionClipBinding> clips;
    for(u8 group:{4,0}){
        auto& descriptor=asset.descriptors.emplace_back();descriptor.group=group;
        std::copy_n(data.data()+(group?0:20),20,descriptor.bytes.begin());
        auto& clip=clips.emplace_back();clip.group=group;
        CharacterMotionSelection selection;
        check(character_motion_select(motion,group,0,&selection,&error)&&!selection.fallback&&
              hsd_bone_motion_load(selection.archive,bones,&clip.clip,&error),"grounded X clip");
    }
    CharacterMotionDriver driver;
    check(driver.load_frozen_target_transitions(model,rig,asset,clips,initial,&error),"grounded X motion driver");
    const CharacterPoseHeightProfile height{0,.5f,-.05f,.7f,5,true};
    CharacterPoseHeightFields fields;fields.scale_b4=1;
    for(u8 mask:{3,2}){
        CharacterProgramVm vm;CharacterProgramHeightControl controls;
        std::vector<CharacterProgramOperation> ops;
        check(vm.load_fresh_actor_height_controls(asset,{0,1,0},&error)&&
              controls.bind(vm,height,fields,{},CharacterProgramHeightControlMode::DeclaredFields,&error)&&
              vm.request_with_actor_controls(4,0,3,-1,1,driver,controls,&ops,&error),"grounded X setup");
        // Admission frame 0, phase setup 1, first phase-one update 2.
        for(int frame=2;frame<=22;++frame){
            check(vm.update_with_actor_controls(mask,1,driver,controls,&ops,&error),"grounded X program visit");
            const auto& actor=vm.state().actor;
            check(actor.control0[2]==(mask==3&&frame>=10&&frame<=21?2:0)&&
                  actor.control0[0]==(mask==3&&frame==22),"upper equipment window and release");
            check(actor.pose_height.mode71d==(frame>=19),"independent lower pose-height update");
        }
    }
}

struct HandFixture {
    BorgMeleeHand hand;
    ColliderAttackCounters counters;
    std::vector<int> registered,overlaps;
    HandFixture(){counters.source_ordinary=counters.target_ordinary_opponent=true;}
    void visit(int tick,const BorgMeleeChain& chain,const BorgMeleeRequests& out,const CharacterProgramAsset& asset,
               const CharacterCollisionBank& contacts,const CharacterWorldPose& world,const Receiver& target,
               SlashFixture& slashes){
        slashes.visit(tick,out,chain.heading(),world,contacts,target,counters.serial);
        ColliderPlaneLifecycleOwnerFields owner;
        owner.lifecycle_declared=owner.registration.declared=owner.registration.present=true;
        owner.registration.active00=1;owner.registration.active76c=0xfffff;
        counters.initialized1ca=0;
        ColliderAttackVisit contact;
        auto run=[&](BorgHandAllocation allocation,std::span<const Mat4> pose){
            return hand.visit(contacts,slashes.pairs.rows,out.contact_group,allocation,asset,chain.animation().lanes[0],
                              collider_plane_fixture::profile(),owner,pose,1,&counters,&contact,&error);
        };
        if(out.contact_group){
            const auto serial=counters.serial;
            check(!run(BorgHandAllocation::None,world.matrices)&&!run(BorgHandAllocation::Bound,{})&&
                  !hand.allocated()&&counters.serial==serial,"incomplete allocation and pose refuse before publication");
            check(run(BorgHandAllocation::Failed,{})&&!hand.allocated()&&!contact.membership.lists&&
                  counters.serial==serial,"failed hand allocation has no registration");
        }
        check(run(out.contact_group?BorgHandAllocation::Bound:BorgHandAllocation::None,world.matrices),
              "upper clock to hand registration");
        if(!contact.membership.contains(CollisionRegistrationList::L477C))return;
        const auto* sphere=hand.sphere();
        check(sphere&&sphere->shape(),"registered hand has geometry");
        registered.push_back(tick);
        const auto root=source_basis_detail::column(world.matrices[0],2);
        slashes.pairs.scan(tick,*sphere,counters.token26c,contact,target,{root,{}});
        if(sphere->segment()){
            const auto& body=target.sphere();
            collider_segment_detail::PairPoint pair;
            check(collider_segment_detail::sphere_pair(*sphere->segment(),sphere->shape()->radius88,
                  body.center64,body.sphere.radius88,&pair),"swept hand vs body");
            if(pair.hit)overlaps.push_back(tick);
            auto distant=body.center64;distant[2]+=1000;
            check(collider_segment_detail::sphere_pair(*sphere->segment(),sphere->shape()->radius88,
                  distant,body.sphere.radius88,&pair)&&!pair.hit,"distant body miss");
        }
    }
};

// Discarded two-visit branch. Keep the attacker's recorded trajectory and
// the amount-table mirrors fixed, but let the receiver's pose and HP advance.
void follow_up(const BattleReactionEntry& slash,const BorgMeleeResolution& first,const ContactFixture& pairs,
               const HandFixture& hand,const CharacterCollisionBank& contacts,const CharacterWorldPose& attacker,
               CharacterMovementProfile profile,const CharacterMovementStaticGround& ground){
    const auto& bank=pairs.recovery;
    profile.model_hash=bank.driver.model_hash();
    const auto& rig=*bank.driver.rig();
    CharacterPoseFrame frame;CharacterLocalPose local;CharacterWorldPose world;
    BattleReactionPlayback playback;
    auto entry=slash;
    entry.body72=-32768;entry.position={-400,0,-240};entry.previous=BattleReactionPrevious{};
    const auto accept=[](auto,auto){return true;};
    check(character_pose_initial_frame(rig,{},&frame,&error)&&playback.begin(bank,entry,&frame,&error)&&
          playback.visit(profile,ground,{},accept,&error),"advance the recipient after projected contact");
    const auto before=playback.state();
    frame.actor_base=mat4_rotation_y(before.turn.body72*profile.angle_unit);
    for(unsigned i=0;i<3;++i)frame.actor_base.at(i,3)=before.motion.position[i];
    check(playback.pose(&local,&error)&&character_pose_direct_world(rig,local,frame,&world,&error),
          "recompose reacting receiver before hand visit");
    const auto target=posed_receiver(contacts,world);
    auto recipient=first.response.contact.receiver;
    CollisionContactState reset;
    reset.field1da=recipient.flags1da;reset.retained.timer2ae=first.cues.sound2ae;
    reset.retained.timer2af=first.cues.visual2af;
    check(collision_contact_reset(reset,&reset,&error),"pair reset between independent senders");
    recipient.flags1da=reset.field1da;recipient.flags6fd=0;recipient.rank71c=before.rank71c;
    recipient.suppressed272=before.suppression272;
    const auto& sender=pairs.last_result.response.contact.sender;
    auto source=sender;source.latch1d9=source.credit_latch1d9=1;source.rank71c=source.last703=0;
    std::optional<BorgMeleeContact> pair;
    check(hand.hand.sphere()&&source.token26c==hand.counters.token26c&&
          borg_melee_contact(*hand.hand.sphere(),source,recipient,target.bodies,&pair,&error)&&pair,
          "independent hand reaches freshly posed receiver");
    auto ledger=first.response.ledger;
    ledger.sender_mask2ad=hand.counters.field2ad;ledger.receiver40c=hand.counters.target40c;
    ledger.counters=slash.selection.counters;ledger.counters.behaviour5e0=before.motion.flags5e0;
    ledger.counters.flags6fd=0;--ledger.credit4f8;
    const auto direction=source_basis_detail::column(attacker.matrices[0],2);
    BorgMeleeResolution second;
    check(borg_melee_resolve(*pair,pairs.rates({direction,{}}),ledger,
          {reset.retained.timer2af,reset.retained.timer2ae,1,true},nullptr,&second)&&
          second.response.ledger.current1c6==78&&second.response.ledger.counters.tier6ca==2&&
          second.response.ledger.credit418==72&&second.response.ledger.credit408==2&&
          !second.cues.visual_request&&!second.cues.sound_lane&&second.cues.visual2af==3&&second.cues.sound2ae==3,
          "tier-one follow-up with independently held impact cues");
    auto input=ordinary_selection();
    input.hp1c6=second.response.ledger.current1c6;input.flags1da=second.response.contact.receiver.flags1da;
    input.counters=second.response.ledger.counters;input.reference_y=target.reference_y;input.contact_y=pair->point[1];
    input.subtype6fe=slash.selection.subtype6fe;input.prior_flags6ff=slash.selection.prior_flags6ff;
    entry.angles={second.response.angles.yaw284,second.response.angles.pitch282};
    entry.rank71c=pair->receiver.rank71c;entry.reaction702=s8(pair->receiver.reaction702);
    check(battle_reaction_select(input,&entry.selection)&&entry.selection.interrupt,"follow-up selects again");
    const auto clock=playback.animation().lanes[1].clock;
    // Isolate 5F188's early same-program branch by moving only the
    // comparison plane to contact height. Keep the actual pose case below.
    auto repeat=playback;
    auto control=input;control.reference_y=control.contact_y;
    auto same=entry;auto scratch=frame;
    check(battle_reaction_select(control,&same.selection)&&same.selection.subtype6fe==1&&
          repeat.hit_again(bank,same,&scratch,profile,ground,accept,&error)&&
          repeat.animation().lanes[1].clock==.06f&&repeat.state().motion.position!=before.motion.position,
          "early repeat advances the retained reaction");
    check(!playback.hit_again(bank,entry,&frame,profile,ground,[](auto,auto){return false;},&error)&&
          playback.animation().lanes[1].clock==clock&&playback.state().motion.position==before.motion.position,
          "rejected follow-up cannot advance either lane or move");
    check(playback.hit_again(bank,entry,&frame,profile,ground,accept,&error),"accepted ground follow-up");
    const auto& after=playback.state();
    std::printf("follow-up: body %u, Y %.3f vs %.3f, group %u:%u, clock %.3f -> %.3f, Z %.3f -> %.3f\n",
                unsigned(pair->descriptor),input.contact_y,input.reference_y,unsigned(after.group),unsigned(after.choice),clock,
                playback.animation().lanes[1].clock,before.motion.position[2],after.motion.position[2]);
    check(pair->descriptor==13&&input.contact_y<input.reference_y&&after.group==128&&after.choice==5&&
          after.rank71c==4&&after.timer6b4==29&&clock==.03f&&playback.animation().lanes[1].clock==0&&
          after.motion.position==before.motion.position,"changed receiver pose selects a low hit and starts a new program");
    for(unsigned i=0;i<22;++i)check(playback.visit(profile,ground,{},accept,&error),"late ground hit setup");
    const auto late=playback.state();
    check(late.apply_root&&playback.animation().lanes[1].clock>2,"prior damage slide has yielded to root callbacks");
    auto fresh=playback;
    check(fresh.hit_again(bank,entry,&frame,profile,ground,accept,&error)&&
          fresh.animation().lanes[1].clock==0&&!fresh.state().apply_root&&
          fresh.state().motion.position==late.motion.position&&fresh.state().motion.speed44==14,
          "same choice above clock two requests a fresh descriptor and discards old root speed");
    check(playback.hit_again(bank,same,&frame,profile,ground,accept,&error)&&playback.state().choice==0&&
          playback.animation().lanes[1].clock==0&&playback.state().motion.position==late.motion.position,
          "changed choice also replaces a root-driven slide");
}

void moving(const BorgMeleeSequence& spec,const CharacterProgramAsset& asset,const CharacterMotionDriver& driver,
            std::array<f32,3> ranges,const CharacterPoseRig& rig,const HsdBoneMotionClip& idle,
            const CharacterCollisionBank& contacts,SlashFixture& slashes){
    // Unit movement rank and a synthetic level floor isolate the action.
    CharacterMovementProfile p;p.loaded=true;p.model_hash=1;p.epsilon=.0001f;
    p.rank.fill(1);p.dimensions.fill(1);p.angle_unit=bits_to_f32(0x38c90fdbu);
    StihGrid floor,empty;
    check(floor.load(view(stage_ground_fixture::bytes({stage_ground_fixture::triangle(0)})),&error)&&
          empty.load(view(stage_ground_fixture::bytes({})),&error),"static melee grids");
    CharacterMovementStaticGround ground;ground.grids={&floor,&empty,&empty};
    ground.parameters=stage_ground_fixture::parameters();ground.actor.fields_declared=true;
    ground.query_height668=200;ground.step674=60;
    BorgNeutralB b;b.attacker3e5=1;b.requests5d4=0x60;b.scale=1;b.ranges=ranges;b.reach=ranges[0];
    b.root={-400,0,-400};b.selected=BorgMeleeTarget{{3,9,4},{-400,0,-240}};
    BorgGroundMelee action;BorgGroundMeleeVisit in;BorgGroundMeleeResult result;
    auto begin=[&](s16 heading=0){
        in={};in.members.fill(3);in.root=b.root;in.scale=1;in.retained=b.selected;
        const auto& art=slashes.pairs.recovery.dust;
        check(action.begin(b,spec,asset,driver,heading,{},&in.members,&error,art?&*art:nullptr)&&
              in.members==BorgMeleeMembers{2,2,2,3,2,2},"exclusive target membership");
    };
    auto visit=[&](bool accept=true){
        const bool ok=action.visit(in,p,ground,[&](auto,auto){return accept;},&result,&error);
        if(ok){in.root=result.position;if(!action.target())in.retained.reset();}
        return ok;
    };
    for(int pulse:{-1,2,3}){
        begin();unsigned swings=0;
        BattleGroundPulses effects;
        SourceByteRngState cosmetic{195,1};
        std::vector<int> births;
        unsigned starts=0;
        for(int tick=0;tick<100;++tick){
            in.pressed=tick==pulse;
            if(tick==2){
                const auto clock=action.chain().animation().lanes[0].clock;
                ground.grids[1]=nullptr;
                check(!visit()&&!result.requests.move,"missing grid refuses movement");
                ground.grids[1]=&empty;
                check(!visit(false)&&!result.requests.move&&!result.trail_yaw&&!action.trail().elapsed80c&&
                      action.chain().remaining()==20&&
                      action.chain().animation().lanes[0].clock==clock&&action.chain().speed()==16,
                      "downstream refusal rolls back VM, travel, timer and requests");
            }
            check(visit(),"moving melee visit");
            swings+=result.requests.contact_group!=0;
            if(const auto& art=slashes.pairs.recovery.dust;art){
                for(auto& slot:effects.slots)if(slot.state.allocated)
                    check(slot.advance(*art,1),"approach pulse playback");
                // 800FEF6C and 800FF124 request kind 0. The independent
                // 800B22F4 travel trail requests kind 1 from the same pool.
                if(result.requests.start_effect){
                    f32 height=0;
                    check(tick==(starts?32:1)&&ground.height(in.root,&height,&error)&&
                          effects.request(0,*art,in.root,height,in.scale,action.chain().heading()),
                          "one directional pulse on each accepted approach");
                    ++starts;
                }
                if(result.trail_yaw){
                    check(result.requests.travel_effect&&*result.trail_yaw==action.chain().heading()&&
                          effects.request_trail(0,*art,in.root,in.scale,*result.trail_yaw,cosmetic,
                            [&](const auto& point)->std::optional<f32>{
                                f32 height=0;check(ground.height(point,&height,&error),"offset trail floor");
                                return height;
                            }),"admitted melee travel trail");
                    births.push_back(tick);
                }
                const auto& effect=effects.slots[0].state;
                if(tick==2)check(effect.visible&&effect.position==b.root&&effect.position!=in.root,
                                 "melee approach leaves its pulse behind");
                if(tick==2&&art->trail){
                    const auto& trail=effects.slots[1].state;
                    check(trail.visible&&trail.position[2]==in.root[2]+50&&u16(trail.yaw)==0xc800&&
                          action.trail().position800==in.root,"first trail uses accepted travel and independent random yaw");
                }
                if(result.requests.finish&&art->trail){
                    std::printf("trail: edge %d, births",pulse);
                    for(const auto birth:births)std::printf(" %d",birth);
                    std::puts("");
                    check(births==(pulse==3?std::vector<int>{2,35}:std::vector<int>{2}),
                          "continued approach retains previous mark until next interval");
                    check(std::none_of(effects.slots.begin(),effects.slots.end(),[](const auto& s){return s.state.allocated;}),
                          "trail pool drained by chain completion");
                }
                if(result.requests.finish)check(starts==swings&&!effect.allocated,"all approach pulses retired");
            }
            check(action.chain().animation().actor.control0[2]==0,"both swings retain the hand dagger");
            if(tick==2)check(result.saved_distance==160&&result.moved_distance&&
                std::abs(*result.moved_distance-144.8f)<.001f&&action.chain().phase()==Phase::Swing,
                "first travel crosses the approach threshold");
            if(tick==3)check(std::abs(result.requests.travel_speed-11.552f)<.001f,
                             "swing near damping observes refreshed distance");
            if(result.requests.finish){
                check(swings==(pulse==3?2u:1u)&&tick==(pulse==3?80:64)&&!action.target(),"moving chain timing");
                check(in.root[0]==-400&&in.root[1]==0&&std::abs(in.root[2]-(pulse==3?-298.413f:-336.667f))<.002f,
                      "flat native travel regression");
                std::printf("moving: edge %d, %u swings, complete %d, final XZ %.3f %.3f\n",
                            pulse,swings,tick,in.root[0],in.root[2]);
                break;
            }
        }
        check(action.chain().phase()==Phase::Finished,"bounded moving completion");
    }
    const auto saved=b.selected;
    // 6AE60 reads the last completed centre, before either fighter poses.
    // Keep the descriptor-9 collision controls below as a separate experiment.
    for(bool use_preferred:{false,true}){
        const CharacterMotionVector position{-400,0,-240};
        auto prior=receiver(rig,idle,contacts,0,position);
        auto point=[&](const Receiver& body){return use_preferred?*body.preferred:body.sphere().center64;};
        b.selected=BorgMeleeTarget{{3,9,use_preferred?8u:10u},point(prior)};
        BorgNeutralProbe probe;
        check(borg_neutral_b_probe(b,&probe)&&probe.route==BorgNeutralRoute::Close&&
              probe.retained==b.selected->id&&
              (probe.distance!=borg_melee_distance(b.root,prior.sphere().center64))==use_preferred,
              "actual targeting descriptor is independent of the swept collision control");
        HandFixture hand;slashes.children={};slashes.pairs.reset(true);
        begin();
        unsigned changed=0;
        for(int tick=0;tick<=80;++tick){
            check(in.retained&&in.retained->id==b.selected->id,"preferred target retained");
            in.retained->center64=point(prior);in.pressed=tick==12;
            const auto distance=borg_melee_distance(in.root,point(prior));
            check(visit()&&result.saved_distance==distance,"retained point uses prior completed pose");
            const auto next=receiver(rig,idle,contacts,u32(tick+1),position);
            const auto& chain=action.chain();
            CharacterLocalPose local;CharacterPoseFrame frame;CharacterWorldPose world;
            auto base=mat4_rotation_y(chain.heading()*p.angle_unit);
            for(unsigned i=0;i<3;++i)base.at(i,3)=in.root[i];
            check(chain.pose(&local,&error)&&character_pose_initial_frame(rig,base,&frame,&error)&&
                  character_pose_direct_world(rig,local,frame,&world,&error),"preferred target attack lanes");
            hand.visit(tick,chain,result.requests,asset,contacts,world,next,slashes);
            changed+=point(prior)!=point(next);
            prior=next;
            if(!result.requests.finish)continue;
            std::printf("prior: descriptor %d, entry %.3f, complete %d, XZ %.3f %.3f, changed %u\n",
                        use_preferred?7:9,probe.distance,tick,in.root[0],in.root[2],changed);
            std::printf("prior contacts:");
            for(auto [t,token,id]:slashes.pairs.admitted)std::printf(" %d/%d/%d",t,token,id);
            std::puts("");
            check(tick==80&&!action.target()&&changed,"two swings with a moving prior point");
            if(use_preferred)check(changed==81&&std::abs(probe.distance-187.175f)<.001f&&
                  slashes.pairs.admitted==std::vector<std::array<int,3>>{{22,1,12},{23,2,13},{46,4,12}}&&
                  slashes.pairs.projected==std::vector<bool>{true,false,false}&&
                  std::abs(in.root[0]+402.461f)<.001f&&std::abs(in.root[2]+254.842f)<.001f,
                  "two swings complete with animated preferred target");
            else check(std::abs(probe.distance-183.025f)<.001f&&
                       slashes.pairs.projected==std::vector<bool>{true,false,true,false}&&
                       slashes.pairs.admitted==std::vector<std::array<int,3>>{{22,1,12},{23,2,13},{45,3,7},{46,4,13}},
                       "descriptor nine prior-point control");
        }
        check(action.chain().phase()==Phase::Finished,"preferred target bounded completion");
    }
    // Controlled visit order: sample one idle pose per tick, refresh the
    // descriptor-9 control, accept floor travel, then compose the attack pose.
    for(int pulse:{-1,12}){
        HandFixture hand;slashes.children={};slashes.pairs.reset(true);
        BattleReactionEntry slash;
        BorgMeleeResolution first;
        const CharacterMotionVector position{-400,0,-240};
        b.selected=BorgMeleeTarget{{3,9,9},receiver(rig,idle,contacts,0,position).sphere().center64};
        begin();
        bool changed=false;
        for(int tick=0;tick<120;++tick){
            auto target=receiver(rig,idle,contacts,u32(tick),position);
            check(in.retained.has_value(),"animated target retained");
            in.retained->center64=target.sphere().center64;
            changed|=in.retained->center64!=b.selected->center64;
            in.pressed=tick==pulse;
            const auto distance=borg_melee_distance(in.root,in.retained->center64);
            check(visit()&&result.saved_distance==distance,"moving pose uses current shape and saved distance");
            const auto& chain=action.chain();
            CharacterLocalPose local;CharacterPoseFrame frame;CharacterWorldPose world;
            auto base=mat4_rotation_y(chain.heading()*p.angle_unit);
            for(unsigned i=0;i<3;++i)base.at(i,3)=in.root[i];
            check(chain.pose(&local,&error)&&character_pose_initial_frame(rig,base,&frame,&error)&&
                  character_pose_direct_world(rig,local,frame,&world,&error),"accepted travel to both pose lanes");
            hand.visit(tick,chain,result.requests,asset,contacts,world,target,slashes);
            if(tick==22){slash=slashes.pairs.last_reaction;first=slashes.pairs.last_result;}
            if(tick==23&&pulse==12){
                follow_up(slash,first,slashes.pairs,hand,contacts,world,p,ground);
                // A discarded fork supplies an incoming row with the same
                // strength as the hand control. No second attack is awarded.
                auto interrupted=action;
                auto finite=hand.hand;
                auto counters=hand.counters;
                auto child=slashes.children[0].effect;
                auto entry=slashes.pairs.last_reaction;
                auto interrupted_frame=frame;
                interrupted_frame.extra_angles[7]={1,2,3};
                entry.position=in.root;entry.selection.dispatch_now=false;
                BattleReactionPlayback playback;
                const auto& bank=slashes.pairs.recovery;
                check(interrupted.chain().latched()&&interrupted.target()&&finite.allocated()&&child.visible()&&
                      !interrupted.interrupt_into(bank,entry,&interrupted_frame,&playback,&error)&&
                      interrupted.chain().latched()&&interrupted.target()&&!playback.ready()&&
                      interrupted_frame.extra_angles[7][0]==1,"deferred dispatch preserves attack and look");
                entry.selection.dispatch_now=true;
                check(interrupted.interrupt_into(bank,entry,&interrupted_frame,&playback,&error)&&playback.ready()&&
                      interrupted.chain().phase()==Phase::Finished&&!interrupted.chain().latched()&&!interrupted.target()&&
                      finite.allocated()&&child.visible()&&!interrupted_frame.extra_angles[7][0],
                      "replace attack lanes, leaving independent collider and child ownership");
                CharacterLocalPose next;CharacterWorldPose changed_world;
                interrupted_frame.actor_base=mat4_rotation_y(playback.state().turn.body72*p.angle_unit);
                for(unsigned j=0;j<3;++j)interrupted_frame.actor_base.at(j,3)=in.root[j];
                check(playback.pose(&next,&error)&&character_pose_direct_world(rig,next,interrupted_frame,&changed_world,&error),
                      "interrupted actor publishes reaction pose");
                ColliderPlaneLifecycleOwnerFields owner;
                owner.lifecycle_declared=owner.registration.declared=owner.registration.present=true;
                owner.registration.active00=1;owner.registration.active76c=0xfffff;
                ColliderAttackVisit change;
                check(finite.visit(contacts,slashes.pairs.rows,0,BorgHandAllocation::None,bank.programs,
                      playback.animation().lanes[0],collider_plane_fixture::profile(),owner,changed_world.matrices,1,
                      &counters,&change,&error)&&!finite.allocated()&&!change.membership.lists&&
                      change.operation==ColliderPlaneLifecycleOperation::RetirementRequired&&
                      counters.serial==hand.counters.serial,"new common program retires the old hand on its next visit");
                BorgSlashVisit child_in;
                child_in.declared=child_in.slots.declared=true;child_in.owner_model=slashes.model;child_in.owner_phase=1;
                child_in.bounds={{-999,999,-999,999,500,true},500,true};child_in.grids.fill(&slashes.wide_floor);
                BorgSlashRequests requests;
                check(child.visit(child_in,&requests,&error)&&child.visible()&&!requests.retire_contacts&&
                      child.remaining()==slashes.children[0].effect.remaining()-1,"independent slash survives action interruption");
            }
            if(!result.requests.finish)continue;
            check(changed&&!hand.hand.allocated()&&!action.target()&&in.root[2]>b.root[2]&&
                  hand.counters.serial==(pulse<0?2:4),"animated chain completes and retires hand");
            std::vector<std::array<int,3>> expected{{22,1,12},{23,2,13}};
            if(pulse>=0){expected.push_back({45,3,7});expected.push_back({46,4,13});}
            check(slashes.pairs.admitted==expected&&tick==(pulse<0?64:80),"posed first receivers and completion");
            check(slashes.pairs.subtypes==(pulse<0?std::vector<u8>{1,1}:std::vector<u8>{1,1,1,5}),
                  "posed subtype regression with independent fresh receivers");
            std::printf("posed: edge %d complete %d XZ %.3f %.3f; visit/token/body:",pulse,tick,in.root[0],in.root[2]);
            for(auto [t,token,id]:slashes.pairs.admitted)std::printf(" %d/%d/%d",t,token,id);
            std::printf("; independent subtypes:");
            for(auto subtype:slashes.pairs.subtypes)std::printf(" %u",unsigned(subtype));
            std::puts("");
            break;
        }
        check(action.chain().phase()==Phase::Finished,"bounded posed completion");
    }
    b.selected=saved;
    begin(12000);check(visit()&&action.chain().heading()==9440,"first turn");
    ++in.retained->id.generation;
    check(!visit()&&action.chain().heading()==9440,"seat reuse cannot redirect a swing");
    in.retained=b.selected;in.members[3]=2;
    check(visit()&&!action.target()&&action.chain().heading()==9440&&action.chain().speed()==40,
          "invalid membership resets desired heading and uses reach");
    check(visit()&&action.chain().phase()==Phase::Swing&&result.saved_distance==20000,"lost target ends approach");
    action.interrupt();check(!visit()&&!result.requests.move,"interrupted action cannot move");
    b.scale=.5f;b.mode748=2;b.selected->center64[2]=1;
    begin();in.scale=b.scale;
    check(visit()&&!action.target()&&action.chain().detached(),"forced close beyond scaled planar reach detaches");
    action.interrupt();b.scale=1;b.mode748=0;b.selected->center64[2]=-240;
    b.selected->center64[1]=151;
    begin();check(visit()&&visit()&&visit()&&action.chain().phase()==Phase::Approach,
                  "post-travel height prevents planar-only early swing");
    in.retained->center64={in.root[0]+90,0,in.root[2]+20};
    check(visit()&&action.chain().heading()==2560&&action.chain().phase()==Phase::Swing,
          "refresh point of retained shape before turn");
    action.interrupt();
}

// Read only the qualified fixture piped by tests/host/retail_ninja_chain.py.
void bank(){
    const auto model=block(4<<20),prefix=block(256),pose=block(4096),motions=block(4<<20),
               hit=block(7840),sequence=block(4096),bomb=block(168);
    SlashFixture slashes;slashes.load();
    HsdModelBones bones;CharacterPoseRig rig;CharacterMotionBank motion;CharacterLocalPose initial;
    CharacterCollisionBank contacts;
    check(hsd_bones_load(view(prefix),view(model),&bones,&error)&&
          character_pose_rig_load(view(pose),bones,&rig,&error)&&character_pose_initial_local(rig,&initial,&error)&&
          character_motion_bank_load(view(motions),&motion,&error)&&contacts.load(view(hit),&error),"two-lane rig and banks");
    equipment(view(model),rig,motion,initial,bones,bomb);
    slashes.pairs.recovery=load_reactions(view(model),rig,motion);
    if(std::cin.peek()!=EOF){
        const auto rules=block(kBorgGameplayBytes);
        BorgGameplayProfile p;
        check(borg_read_gameplay_profile(std::string(rules.begin(),rules.end()),&p,&error)&&p.ground_pulse&&
              p.ground_pulse->height==slashes.pairs.recovery.dimensions[2],"qualified reaction dust dimensions");
        slashes.pairs.recovery.dust=p.ground_pulse;
        if(!p.neutral_response.empty()){
            auto data=block(1<<20);
            BattleNeutralBank loaded;
            auto load=[&](){return battle_neutral_bank_load(view(data),view(model),rig,motion,*p.neutral_chain,&loaded,&error);};
            check(load()&&loaded.model==u16(slashes.model)&&loaded.tiers==slashes.pairs.tiers&&
                  loaded.reaction.driver.matches_program(slashes.pairs.recovery.programs)&&
                  loaded.reaction.ground==slashes.pairs.recovery.ground&&loaded.reaction.air==slashes.pairs.recovery.air&&
                  loaded.movement.dimensions==slashes.pairs.recovery.dimensions,"GFNR1 matches independent host recovery");
            for(unsigned i=0;i<64;++i){
                BattleAreaAmountProposal amount;
                check(battle_area_amount_propose({40,BattleAreaAmountRoute::Fighter,BattleAreaAmountRelation::OpposingTeam,
                    1,1,loaded.against(loaded.model),loaded.tiers[i]},loaded.rates[0].select(150,150,300,300),
                    loaded.rates[3].select(150,150,300,300),&amount)&&amount.requested_hp==slashes.pairs.requests[i]&&
                    f32_to_bits(amount.before_minimum)==slashes.pairs.before_min[i],"GFNR1 all amount cells");
            }
            for(unsigned offset:{4u,8u,12u,2992u,2996u}){
                data[offset]^=1;
                check(!load(),"version, model, common and payload binding");
                data[offset]^=1;
            }
            for(unsigned offset:{26u,29u,1364u+156+3,1364u+1020+3,1364u+1316}){
                data[offset]^=255;
                store_be32(data.data()+2992,character_program_model_hash({data.data(),2992}));
                check(!load(),"rehashed invalid joint, selector or common command");
                data[offset]^=255;
            }
            store_be32(data.data()+2992,character_program_model_hash({data.data(),2992}));
            check(load(),"restored common bank");
            data.pop_back();check(!load(),"common bank truncation");
        }
    }
    reaction_sectors(slashes.pairs.recovery);
    check(std::cin.peek()==EOF,"no trailing inputs");
    auto b=view(sequence);check(b.contains(0,42)&&b.be32(0)==1&&b.be32(8)==20,"approach row");
    BorgMeleeSequence spec{3,s16(b.be16(24)),u16(b.be32(8)),b.bef32(4),b.bef32(26),
                           b.bef32(12),b.bef32(16),b.bef32(20),{}};
    unsigned at=42;
    CharacterProgramAsset asset;asset.loaded=asset.control_flow=true;asset.lane_mask=3;
    asset.model_hash=character_program_model_hash(view(model));
    std::vector<CharacterMotionClipBinding> clips;
    for(u8 i=0;i<2;++i){
        check(b.contains(at,26),"entry extent");
        auto& descriptor=asset.descriptors.emplace_back();descriptor.group=3;descriptor.choice=i;
        std::copy_n(b.data+at,20,descriptor.bytes.begin());at+=20;
        BorgMeleeStep step{u8(i+1),b.data[at],std::bit_cast<s8>(b.data[at+1]),std::bit_cast<s8>(b.data[at+2]),{}};
        unsigned count=b.data[at+3],length=b.be16(at+4);at+=6;
        check(b.contains(at,4*count+length),"command extent");
        for(unsigned j=0;j<count;++j,at+=4)step.events.push_back({b.be16(at),b.data[at+2],b.data[at+3]});
        spec.steps.push_back(step);
        asset.programs.push_back({3,step.choice,{b.data+at,b.data+at+length}});at+=length;
        auto& clip=clips.emplace_back();clip.group=1;clip.index=step.choice;
        CharacterMotionSelection selection;
        check(character_motion_select(motion,clip.group,clip.index,&selection,&error)&&!selection.fallback&&
              hsd_bone_motion_load(selection.archive,bones,&clip.clip,&error),"exact slash clip");
    }
    CharacterMotionDriver driver;
    check(at==b.size&&driver.load_frozen_target_transitions(view(model),rig,asset,clips,initial,&error),"motion driver");
    const auto idle=idle_clip(rig,motion);
    moving(spec,asset,driver,{b.bef32(30),b.bef32(34),b.bef32(38)},rig,idle,contacts,slashes);
    const auto target=receiver(rig,idle,contacts,0,{0,0,120});
    for(int pulse:{-1,2,3,31,32,33}){
        slashes.children={};slashes.pairs.reset();
        BorgMeleeChain c;
        check(c.bind(spec,asset,driver,0,{},&error),"chain binding");
        const bool second=pulse>=3;
        const int switch_at=std::max(32,pulse);
        std::vector<int> events;
        HandFixture hand;
        const auto& counters=hand.counters;
        const auto& registered=hand.registered;
        const auto& overlaps=hand.overlaps;
        unsigned requests=0;
        for(int tick=0;tick<120;++tick){
            // Fixed distance and rest-pose entry isolate the two lane clocks.
            BorgMeleeInput in{tick==pulse,true,false,0,800,1,120,120,120};
            BorgMeleeRequests out;
            check(c.visit(in,&out,&error),"bank visit");
            const auto& lanes=c.animation().lanes;
            check(lanes[0].clock==lanes[1].clock&&lanes[0].program==lanes[1].program,"lanes agree");
            CharacterLocalPose local;CharacterPoseFrame frame;CharacterWorldPose world;
            check(c.pose(&local,&error)&&character_pose_initial_frame(rig,{},&frame,&error)&&
                  character_pose_direct_world(rig,local,frame,&world,&error)&&world.matrices.size()==20,"composed skeleton");
            if(out.event)events.push_back(tick);
            if(out.contact_group){
                ++requests;
                check(out.contact_group==requests+1&&tick==(requests==1?0:switch_at)&&
                     (requests==1||c.secondary().selector6f8==127),"hand entry timing");
                const auto ids=contacts.attack_ids(out.contact_group);
                CharacterCollisionDescriptor d;
                check(!hand.hand.allocated()&&ids.size()==1&&contacts.descriptor(CharacterCollisionTable::Attack,ids.front(),&d,&error)&&
                      d.binding1==7&&d.parameter4==out.contact_group,
                      "independent hand allocation");
            }
            hand.visit(tick,c,out,asset,contacts,world,target,slashes);
            const bool chained=second&&tick>=switch_at;
            int age=chained?tick-switch_at:tick;
            const auto* sample=driver.snapshot(lanes[0].motion);
            check(sample&&sample->blending()==(age<4),"blend lifetime");
            if(age<5)check(lanes[0].clock==(chained?std::min(age,3):0),"frozen vs advancing blend");
            if(out.finish){
                check(requests==(second?2u:1u)&&events==(second?std::vector<int>{8,22,32,switch_at+4,switch_at+13,switch_at+22}:
                      std::vector<int>{8,22,32}),"event and continuation visits");
                check(!hand.hand.allocated()&&registered==(second?std::vector<int>{23,24,25,switch_at+14,switch_at+15,switch_at+16,switch_at+17}:
                       std::vector<int>{23,24,25})&&counters.serial==2*requests&&counters.target40c==requests,
                       "two independently retired hand windows");
                for(unsigned i=0;i<requests;++i){
                    const auto& child=slashes.children[i];
                    check(child.sphere_ages.empty()&&child.capsule_ages==
                          (i?std::vector<int>{0,1,2,3,4}:std::vector<int>{}),"frozen projected contact ages");
                    check(child.start==(i?switch_at+13:22)&&child.visible==24&&child.registered==14&&
                          child.effect.phase()==BorgSlashPhase::Free&&child.counters.token26c==2*i+1,
                          "each slash has its own token, contact and visual lifetime");
                }
                check(overlaps==(second?std::vector<int>{switch_at+15,switch_at+16}:std::vector<int>{}),
                      "fixed 120-unit body-9 sweep visits");
                std::vector<std::array<int,3>> expected{{22,1,12},{23,2,13}};
                if(second){
                    expected.push_back({switch_at+13,3,12});
                    expected.push_back({switch_at+14,4,13});
                }
                check(slashes.pairs.admitted==expected,"one ordered proposal per independent token");
                check(tick==(second?switch_at+48:64),"completion visit");
                std::printf("native: edge %d, %u swings, %zu class requests, complete %d, swept overlaps:",pulse,requests,events.size(),tick);
                for(int visit:overlaps)std::printf(" %d",visit);
                std::printf("; visit/token/body:");
                for(auto [t,token,id]:slashes.pairs.admitted)std::printf(" %d/%d/%d",t,token,id);
                std::puts("");
                break;
            }
        }
        check(c.phase()==Phase::Finished,"bounded completion");
    }
}
}
int main(int argc,char** argv){
    if(argc==1)synthetic();
    else if(argc==2&&std::string(argv[1])=="--bank")bank();
    else return 2;
}
