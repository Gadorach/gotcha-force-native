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
BattleMvpConfig duel(bool carrier=true,bool excluded=false){
    BattleMvpConfig result;
    result.packages={profile(std::string(cast_rows)+(carrier?std::string(carrier_row):"")),
                     profile(std::string(receive_rows)+"size-receiver=16|16|17|"+(excluded?"grow":"none")+"|1,1.4\n")};
    result.spawn={BattlePoint{0,-100},BattlePoint{0,200}};
    result.team_force={48,62};
    return result;
}

enum class Arm {Live, Excluded, StaleSocket, StaleBirth, StaleFlight, Miss, Legacy};
struct Poses final:IBorgBattleOrigins {
    const NativeBattleMvp& world;
    Arm arm;
    mutable unsigned release=0,socket_reads=0,receiver_reads=0;
    mutable BattleMvpVec centre{};
    Poses(const NativeBattleMvp& world,Arm arm):world(world),arm(arm){}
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
};

struct Outcome {unsigned release=0,contact=0,returned=0;BattleMvpVec point{};};
Outcome exercise(Arm arm){
    const bool legacy=arm==Arm::Legacy,excluded=arm==Arm::Excluded;
    const bool stale_release=arm==Arm::StaleSocket||arm==Arm::StaleBirth;
    const bool closes=arm==Arm::Live||excluded;
    const auto config=duel(!legacy,excluded);
    NativeBattleMvp world;
    check(world.start(config)&&world.has_size_contact(),"round accepts only declared normal size profiles");
    Poses poses(world,arm);
    Outcome result;
    unsigned debits=0,emits=0,refused=0,contacts=0,closed=0,retired=0;
    u32 object=0;
    for(unsigned n=1;n<=21;++n){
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
    }
    check(debits==1&&poses.socket_reads==1&&world.package_action(0).stocks[0].current==1,"never refund paid stock in the test horizon");
    if(legacy)return result;
    check(emits==unsigned(!stale_release)&&contacts==unsigned(closes)&&closed==unsigned(closes)&&
          refused==unsigned(stale_release||excluded||arm==Arm::StaleFlight)&&retired==unsigned(!stale_release),
          "all controls report only the expected transitions");
    if(closes)check(result.returned==result.contact+3,"shared slot hold and return visits");
    if(arm==Arm::Miss)check(result.returned==result.release+12,"last paid flight visit expires a miss without contact");
    check(world.start(config)&&world.recipient_size(1)==BattleMvpSizeSample{}&&
          std::all_of(world.projectiles().begin(),world.projectiles().end(),[](const auto& p){return p.slot_free();}),
          "round reset drops the carrier and any recipient state");
    return result;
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
    std::printf("Native size carrier: paid birth %u, contact %u, slot return %u; seven authored arms PASS\n",
                live.release,live.contact,live.returned);
}
