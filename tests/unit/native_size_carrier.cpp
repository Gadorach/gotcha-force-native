#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/native_battle_mvp.hpp"

namespace {
using namespace gf;
using Event=BorgBattleEventKind;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"native size carrier: %s\n",why);std::abort();}
}
constexpr std::string_view body=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|5.00|13|15
rig-prefix=visual/body.prefix
pose-profile=visual/body.pose
body-record=0
idle=0:0
walk=0:1
air=0:24
dash=0:2
)";
constexpr std::string_view cast_rows=R"(health=150
stock=cast-stock|2|600
projectile=orb|orb|1|15|0|0|0|20|12|0|ignore-floor
origin=orb|7|-10|0|90|fixed
size-contact=orb|1
move=cast|x|10|grounded|6|3:14
release=cast|1|cast-stock|1|orb
)";
constexpr std::string_view carrier_row="size-carrier=orb|sphere-sweep-v1|45|5|3|2|50|3\n";
constexpr std::string_view effect_rows="impact-record-bank=visual/fx.hsd\n"
    "size-recipient-effect=orb|two-wave-v1|1|0|20|0|21|3|100|15|15|15|8\n";
constexpr std::string_view receive_rows=R"(health=180
move=unused|b|10|grounded|6|3:0
melee=unused|2|4|50|10|60|30|1
area-receiver-sphere=0|0|0|0|10|2
)";
auto profile(const std::string& rows){
    auto result=std::make_shared<BorgGameplayProfile>();
    std::string error;
    if(!borg_read_gameplay_profile(std::string(body)+rows,result.get(),&error))check(false,error.c_str());
    return result;
}
BattleMvpConfig duel(bool carrier=true,bool excluded=false,bool visual=false){
    BattleMvpConfig result;
    result.packages={profile(std::string(cast_rows)+(carrier?std::string(carrier_row):"")+(visual?std::string(effect_rows):"")),
                     profile(std::string(receive_rows)+"size-receiver=16|16|17|"+(excluded?"grow":"none")+"|1,1.4\n")};
    result.spawn={BattlePoint{0,-100},BattlePoint{0,200}};
    result.team_force={48,62};
    return result;
}

enum class Arm {Live, Excluded, StaleSocket, StaleBirth, StaleFlight, Miss, Legacy};
enum class Visual {Off, Ready, Stale};
struct Poses final:IBorgBattleOrigins {
    const NativeBattleMvp& world;
    Arm arm;
    Visual visual;
    mutable unsigned release=0,socket_reads=0,receiver_reads=0,anchor_reads=0;
    mutable BattleMvpVec centre{};
    Poses(const NativeBattleMvp& world,Arm arm,Visual visual=Visual::Off):world(world),arm(arm),visual(visual){}
    bool socket(unsigned owner,const BattleMvpActor&,u32 tick,u8,u16 frame,const BorgBattleSocket& spec,BattleMvpVec* out)const override{
        check(owner==0&&tick==world.tick()&&frame==1&&spec.bone==7&&spec.local==BattleMvpVec{-10,0,90}&&
              !world.bound_pose_publishable(),"paid marker owns the authored socket query");
        ++socket_reads;release=tick;
        if(arm==Arm::StaleSocket)return false;
        constexpr CarrierJointMatrix joint{1,0,0,10, 0,1,0,20, 0,0,1,-90};
        *out=character_carrier_socket_point(joint,spec.local);
        return true;
    }
    bool area_receivers(const BattleMvpAreaReceiverQuery& q,std::span<BattleMvpAreaReceiverPoints> out)const override{
        check(&q.world()==&world&&q.target()==1&&q.specs().size()==1&&out.size()==1&&
              world.area_receiver_query_current(q)&&!world.bound_pose_publishable(),"existing borrowed receiver query");
        ++receiver_reads;
        const auto age=world.tick()-release;
        if((arm==Arm::StaleBirth&&!age)||(arm==Arm::StaleFlight&&age==2))return false;
        centre={0,20,200};
        if(arm==Arm::Miss)centre[2]=2000;
        else if(age==2)centre={90,20,200};
        else if(age==3)centre={31,20,96};
        else if(age>=4)centre={12,20,110};
        out[0].first=centre;
        return true;
    }
    bool recipient_effect_anchor(const BattleMvpRecipientEffectQuery& q,BattleMvpVec* out)const override{
        check(&q.world()==&world&&q.recipient()==1&&q.spec().bone==1&&
              q.spec().local==BattleMvpVec{0,20,0}&&world.recipient_effect_query_current(q)&&
              !world.bound_pose_publishable()&&world.tick()==release+5&&world.recipient_size(1)->applied==1.05f,
              "borrowed anchor observes the struck body after first applied growth");
        ++anchor_reads;
        if(visual!=Visual::Ready)return false;
        *out={80,100,130};return true;
    }
};

struct Outcome {unsigned release=0,contact=0,returned=0;BattleMvpVec point{};};
Outcome exercise(Arm arm,Visual visual=Visual::Off){
    const bool legacy=arm==Arm::Legacy,excluded=arm==Arm::Excluded;
    const bool stale_release=arm==Arm::StaleSocket||arm==Arm::StaleBirth;
    const bool closes=arm==Arm::Live||excluded;
    const auto config=duel(!legacy,excluded,visual!=Visual::Off);
    NativeBattleMvp world;
    check(world.start(config)&&world.has_size_contact(),"round accepts only declared normal size profiles");
    Poses poses(world,arm,visual);
    Outcome result;
    unsigned debits=0,emits=0,refused=0,contacts=0,closed=0,retired=0;
    unsigned reserved=0,anchored=0,visual_refused=0,visual_returned=0;
    u32 object=0;
    for(unsigned n=1;n<=(visual==Visual::Off?21u:42u);++n){
        std::array<GamePadState,2> pads{};
        std::array<BorgBattleInputs,2> inputs{};
        if(n==1)inputs[0]={BorgBattleInputs::x,BorgBattleInputs::x,0};
        const auto before=*world.recipient_size(1);
        const auto reads=poses.receiver_reads;
        check(world.step(pads,false,nullptr,nullptr,nullptr,nullptr,inputs,&poses)&&world.tick()==n,"world returns each visit");
        const auto after=*world.recipient_size(1);
        const auto& actors=world.actors();
        check(actors[0].health==150&&actors[1].health==180&&!world.hits()&&
              !actors[0].damage_credited&&!actors[1].damage_taken&&world.team_force()==config.team_force,
              "carrier never reaches HP, credit or Force writers");
        std::vector<Event> events;
        for(const auto& e:world.package_events()){
            if(e.kind==Event::StockSpent){++debits;result.release=n;}
            if(e.kind==Event::Emitted){++emits;object=e.object;}
            if(e.kind==Event::ProjectileContact){
                ++contacts;result.contact=n;
                check(e.recipient==1&&!e.value&&e.object==object,"same paid carrier finds ordinary zero-HP recipient");
            }
            if(e.kind==Event::ProjectileContactClosed){++closed;check(e.object==object&&e.value==3,"declared closed custody");}
            if(e.kind==Event::Retired){++retired;result.returned=n;}
            if(e.kind==Event::SocketRefused||e.kind==Event::SizeContactRefused)++refused;
            if(e.kind==Event::SizeRecipientEffectReserved){
                ++reserved;
                check(n==result.contact&&e.object==object&&e.recipient==1&&e.value==3,"contact reserves all three records");
            }
            if(e.kind==Event::SizeRecipientEffectAnchored){++anchored;check(n==result.contact+1,"anchor happens on first next visit");}
            if(e.kind==Event::SizeRecipientEffectRefused){
                ++visual_refused;
                check(n==result.contact+1&&e.value==u16(BorgSizeRecipientEffectRefusal::PoseUnavailable),"missing anchor refusal");
            }
            if(e.kind==Event::SizeRecipientEffectReturned){
                ++visual_returned;check(n==result.contact+32&&after.remaining==868,"presentation return is not lease expiry");
            }
            switch(e.kind){
            case Event::StockSpent:case Event::SocketLaunch:case Event::Emitted:case Event::SocketRefused:
            case Event::SizeContactRefused:case Event::EmitRefused:case Event::Retired:
            case Event::ProjectileContact:case Event::ProjectileContactClosed:
                events.push_back(e.kind);break;
            default:break;
            }
        }
        if(!result.release)continue;
        const auto age=n-result.release;
        const auto it=std::find_if(world.projectiles().begin(),world.projectiles().end(),
                                   [&](const auto& p){return object&&p.id==object;});
        if(!age){
            check(poses.socket_reads==1&&debits==1&&world.package_action(0).stocks[0].current==1,"paid once before any refusal or birth");
            if(stale_release){
                check(!object&&!world.shots_spawned()&&events==std::vector{Event::StockSpent,
                      arm==Arm::StaleSocket?Event::SocketRefused:Event::SizeContactRefused,Event::EmitRefused},
                      "unavailable launch pose refuses without a projectile or refund");
                continue;
            }
            check(it!=world.projectiles().end()&&it->active&&it->previous==BattleMvpVec{0,20,0}&&
                  poses.receiver_reads==reads+1&&events==std::vector{Event::StockSpent,Event::SocketLaunch,Event::Emitted},
                  "one launch publishes an existing projectile and queries its target once");
            if(legacy){
                check(!it->size_carrier&&it->position!=it->previous&&it->life==11,
                      "no authored row: old path still moves on the birth visit");
                break;
            }
            check(it->position==it->previous&&it->life==12&&it->size_carrier&&it->size_carrier->countdown==2&&
                  it->size_carrier->shape_lock==CarrierShapeHandle{1,0},"authored birth spends no motion visit");
        }
        if(stale_release)continue;
        check(it!=world.projectiles().end()&&it->size_carrier,"projectile state remains observable until reuse");
        if(it->active&&age){
            check(it->size_carrier->remaining==12-age&&it->size_carrier->speed==std::min(15.f+5.f*age,45.f)&&
                  poses.receiver_reads==reads+1,"one frozen receiver publication for each powered step");
            if(arm!=Arm::Miss&&age==2)check(it->position[0]>1&&it->size_carrier->countdown==2,
                                            "refresh turns toward this visit's moved receiver");
            if(arm!=Arm::Miss&&age==3)check(!it->size_carrier->shape_lock&&it->size_carrier->countdown==2&&
                                            !result.contact,"inner clearance drops the lock before a later hit");
        }
        if(arm==Arm::StaleFlight&&age==2)
            check(!it->active&&it->life==11&&it->position==it->previous&&events==std::vector{Event::SizeContactRefused,Event::Retired},
                  "missing flown pose refuses before moving or spending the visit");
        if(result.contact==n){
            check(closes&&age==4&&closed==1&&retired==0&&!it->active&&!it->slot_free()&&
                  it->size_carrier->root==it->position&&before.applied==1.f&&after.applied==1.f&&
                  after.target==(excluded?1.f:1.4f)&&after.remaining==(excluded?0:900),
                  "corrected closure enqueues size target only, while retaining the slot");
            const auto p=it->position,delta=source_intersection_detail::sub(p,poses.centre);
            check(std::abs(std::hypot(delta[0],delta[1],delta[2])-10.f)<.001f&&it->position!=it->previous,
                  "terminal root uses the sphere surface point, not the legacy entry fraction");
            result.point=p;
        }
        if(result.contact&&n>result.contact){
            check(!it->active&&it->position==result.point&&it->slot_free()==(n>=result.contact+3)&&poses.receiver_reads==reads,
                  "closed slot takes no further pose, contact, or flight visits");
            if(n==result.contact+1){
                check(after.applied==(excluded?1.f:1.05f)&&after.remaining==(excluded?0:899),"growth first applies next visit");
                const auto custody=it->package_contact_return_left;
                check(world.set_paused(true)&&world.step(pads,false,nullptr,nullptr,nullptr,nullptr,inputs,&poses)&&
                      world.tick()==n&&world.recipient_size(1)==after&&it->package_contact_return_left==custody&&world.set_paused(false),
                      "pause spends neither closed custody nor applied lease");
            }
        }
        unsigned holds=0,draws=0;
        const unsigned elapsed=result.contact?n-result.contact:0;
        for(const auto& fx:world.impact_records())if(fx.ticks){
            ++holds;draws+=fx.draw_enabled;
            check(fx.recipient_effect&&fx.recipient_effect->source==object&&fx.recipient_effect->recipient==1,
                  "recipient records hold stable identity after projectile return");
            if(elapsed){
                const auto part=fx.recipient_effect->part;
                check(fx.position==BattleMvpVec{part==0?80.f:part==1?72.f:88.f,100,130}&&fx.recipient_scale==1.05f&&
                      fx.binding==borg_size_recipient_effect_binding(0,part!=0),"every wave retains the first anchor and scale");
            }
        }
        const bool requested=visual!=Visual::Off&&result.contact&&!excluded;
        const bool held=requested&&(elapsed==0||(visual==Visual::Ready&&elapsed<32));
        check(holds==(held?3u:0u)&&draws==(held&&elapsed&&elapsed<30?(elapsed<16?1u:2u):0u),
              "only playing wave parts draw, including invisible custody before and after");
    }
    check(debits==1&&poses.socket_reads==1&&world.package_action(0).stocks[0].current==1,"never refund paid stock in the test horizon");
    if(legacy)return result;
    check(emits==unsigned(!stale_release)&&contacts==unsigned(closes)&&closed==unsigned(closes)&&
          refused==unsigned(stale_release||excluded||arm==Arm::StaleFlight)&&retired==unsigned(!stale_release),
          "all controls report only the expected transitions");
    if(closes)check(result.returned==result.contact+3,"shared slot hold and return visits");
    if(arm==Arm::Miss)check(result.returned==result.release+12,"last paid flight visit expires a miss without contact");
    const bool requested=visual!=Visual::Off&&closes&&!excluded;
    check(reserved==unsigned(requested)&&poses.anchor_reads==reserved&&
          anchored==unsigned(requested&&visual==Visual::Ready)&&visual_returned==anchored&&
          visual_refused==unsigned(requested&&visual==Visual::Stale),"effect does not retry or bind on a size-refused hit");
    check(world.start(config)&&world.recipient_size(1)==BattleMvpSizeSample{}&&
          std::all_of(world.projectiles().begin(),world.projectiles().end(),[](const auto& p){return p.slot_free();}),
          "round reset drops the carrier and any recipient state");
    return result;
}

void pool_pressure(){
    const std::string fill=R"(stock=fill-stock|2|600
projectile=fill|orb|7|1|-100|0|0|3|10|1|stop-on-floor
impact-record=fill|floor|21|100|120
move=fill|b|9|grounded|6|3:0
release=fill|1|fill-stock|1|fill
)";
    auto config=duel();
    config.packages[0]=profile(std::string(cast_rows)+std::string(carrier_row)+std::string(effect_rows)+fill);
    NativeBattleMvp world;
    check(world.start(config),"shared pool pressure roster");
    Poses poses(world,Arm::Live,Visual::Ready);
    unsigned contacts=0,refused=0;
    for(unsigned n=1;n<=27;++n){
        std::array<BorgBattleInputs,2> inputs{};
        if(n==1||n==8)inputs[0]={1,1,0};
        if(n==16)inputs[0]={2,2,0};
        check(world.step({},false,nullptr,nullptr,nullptr,nullptr,inputs,&poses),"pool pressure world returns");
        if(n>=15)check(std::count_if(world.impact_records().begin(),world.impact_records().end(),[](const auto& p){
                            return p.ticks&&!p.recipient_effect&&p.draw_enabled;
                        })==14&&std::none_of(world.impact_records().begin(),world.impact_records().end(),
                                           [](const auto& p){return bool(p.recipient_effect);}),
                        "fourteen legacy impact records leave only two free; never partially reserve");
        for(const auto& e:world.package_events()){
            if(e.kind==Event::ProjectileContact){++contacts;check(world.recipient_size(1)->remaining==900,"size commits under pool pressure");}
            if(e.kind==Event::SizeRecipientEffectRefused){
                ++refused;check(e.value==u16(BorgSizeRecipientEffectRefusal::PoolFull),"presentation pool refusal only");
            }
        }
    }
    check(contacts==1&&refused==1&&!poses.anchor_reads&&world.recipient_size(1)->applied>1&&
          world.actors()[1].health==180&&!world.hits(),"no visual slot, still size and no HP");
}

void validation(){
    const auto rejects=[](std::string rows){
        BorgGameplayProfile p;
        check(!borg_read_gameplay_profile(std::string(body)+rows,&p,nullptr),"unsupported authored row combination refused");
    };
    const std::string good=std::string(cast_rows)+std::string(carrier_row);
    const auto remove=[&](std::string_view row){
        auto rows=good;rows.erase(rows.find(row),row.size());return rows;
    };
    rejects(remove("origin=orb|7|-10|0|90|fixed\n"));
    rejects(remove("size-contact=orb|1\n"));
    rejects(good+"projectile-speed-ramp=orb|5|45\n");
    rejects(good+std::string(carrier_row));
    rejects(std::string(cast_rows)+"size-carrier=orb|sphere-sweep-v1|45|5|3|2|50|0\n");
    rejects(std::string(cast_rows)+"size-carrier=orb|source-type60|45|5|3|2|50|3\n");
    rejects(std::string(cast_rows)+std::string(effect_rows));
    rejects(good+"size-recipient-effect=orb|two-wave-v1|1|0|20|0|21|3|100|15|15|15|8\n");
    rejects(good+std::string(effect_rows)+"size-recipient-effect=orb|two-wave-v1|1|0|20|0|21|3|100|15|15|15|8\n");
    auto config=duel();
    NativeBattleMvp world;
    config.teams_declared=true;config.teams[0]=config.teams[1]=0;
    check(!world.start(config),"same-team size round not admitted");
    config=duel();config.allow_multi_source=true;
    check(!world.start(config),"multi-source size round not admitted");
    const std::string receiver="area-receiver-sphere=0|0|0|0|10|2\nsize-receiver=16|16|17|none|1,1.4\n";
    const auto both=profile(std::string(cast_rows)+receiver);
    config=duel();config.packages={both,both};
    check(world.start(config),"legacy size contact still admits both directions");
    config.packages[0]=profile(good+receiver);
    check(!world.start(config),"opt-in powered lane refuses competing size directions");
}
}

int main(){
    validation();
    const auto live=exercise(Arm::Live),excluded=exercise(Arm::Excluded);
    check(live.contact==excluded.contact&&live.point==excluded.point,"exclusion changes size only");
    for(auto arm:{Arm::StaleSocket,Arm::StaleBirth,Arm::StaleFlight,Arm::Miss,Arm::Legacy})exercise(arm);
    for(auto visual:{Visual::Ready,Visual::Stale}){
        const auto described=exercise(Arm::Live,visual);
        check(described.point==live.point&&described.contact==live.contact&&described.returned==live.returned,
              "presentation does not change combat");
    }
    exercise(Arm::Excluded,Visual::Ready);
    pool_pressure();
    std::printf("Native size carrier: paid birth %u, contact %u, slot return %u; seven authored arms PASS\n",
                live.release,live.contact,live.returned);
    std::puts("Recipient presentation: two waves, separate custody, stale anchor and shared-pool pressure PASS");
}
