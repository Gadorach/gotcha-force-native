#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/borg_size_lease.hpp"
#include "engine/gameplay/character_carrier_sweep.hpp"
#include "engine/gameplay/character_recipient_effect.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"authored carrier join: %s\n",why);std::abort();}
}
constexpr AuthoredCarrierFlight flight{15,45,5,50,3,12,2};
constexpr RecipientEffectTiming effect_timing{15,{15,15,15}};
constexpr CarrierJointMatrix socket{1,0,0,10, 0,1,0,20, 0,0,1,-90};
constexpr CarrierVec local{-10,0,90},forward{0,0,1};
constexpr CarrierShapeHandle aim_shape{1,7},victim_shape{2,9},capsule_shape{3,4};
constexpr CarrierLaunchLock launch_lock{aim_shape,{0,20,200}};
constexpr BattlePairProfile pair_profile{true};
constexpr CarrierJointMatrix at_joint(const CarrierVec& p){
    return {1,0,0,p[0], 0,1,0,p[1], 0,0,1,p[2]};
}

BorgSizeLease lease(bool excluded=false){
    BorgSizeProfile p;
    p.scales[16]=1.f;p.scales[17]=1.4f;
    p.minimum=p.base=16;p.maximum=17;p.exclude_growth=excluded;
    return *BorgSizeLease::start(p);
}
bool relation(CarrierShapeHandle peer){
    BattlePairFields attack,receiver;
    attack.declared=receiver.declared=true;
    attack.actor_key=attack.owner_key=0;
    receiver.actor_key=receiver.owner_key=peer.recipient;
    receiver.target_mask=peer==aim_shape?2:0;
    bool admitted=false;
    check(battle_pair_relation_ok(attack,receiver,2,&admitted,nullptr),"declared relation inputs");
    return admitted;
}
auto publication(f32 applied){
    return std::array{
        CarrierReceiverPublication{aim_shape,relation(aim_shape),{}},
        CarrierReceiverPublication{victim_shape,relation(victim_shape),native_placement_sphere({12,20,110},10*applied)},
        CarrierReceiverPublication{capsule_shape,relation(capsule_shape),native_placement_geometry({3,20,103},{3,20,157},6,0)},
        CarrierReceiverPublication{{3,8},true,native_placement_sphere({30,20,111},2)},
    };
}

struct Result {
    unsigned hit=0,returned=0;
    CarrierVec terminal{};
    std::array<f32,37> applied{};
    std::array<u16,37> remaining{};
    bool grown_reaches_probe=false;
};
Result join(bool funded,bool excluded){
    std::array leases{lease(),lease(),lease(excluded),lease()};
    auto& struck=leases[victim_shape.recipient];
    auto birth=character_authored_carrier_birth(flight,socket,local,forward,launch_lock);
    check(birth&&birth->root==CarrierVec{0,20,0}&&birth->velocity==CarrierVec{0,0,15}&&
          birth->speed==15&&birth->remaining==12&&birth->countdown==2&&birth->shape_lock==aim_shape,
          "joint transform and cached aim birth, no motion or life spent");
    auto carrier=*birth;
    CarrierAimPublication aim{aim_shape,{{90,20,200},10,true,true,true,false}};
    auto wrong=aim;wrong.shape.shape=8;
    check(!character_authored_carrier_step(flight,carrier,{})&&!character_authored_carrier_step(flight,carrier,wrong),
          "held shape requires its own publication");
    Result out;
    struct EffectRequest {unsigned born;u8 recipient;};
    std::optional<EffectRequest> effect;
    CarrierVec fx_root{};
    f32 fx_scale=0;
    for(unsigned n=1;n<=out.applied.size();++n){
        // The world supplies a fresh frozen collider snapshot AFTER the
        // independent applied-scale clock, then consumes one zero-HP batch.
        for(auto& recipient:leases)recipient.visit_size_clock();
        auto peers=publication(struck.applied_scale());
        if(!out.hit){
            aim.sphere.owner_active=n!=3;
            const auto step=character_authored_carrier_step(flight,carrier,aim);
            check(step&&step->next.speed==15+5*n&&step->next.remaining==12-n,"pre-motion ramp and one powered visit");
            const auto& moved=step->next;
            if(n==1)check(step->aim.route==CarrierAimRoute::LockedStraight&&moved.root==CarrierVec{0,20,20}&&
                          moved.countdown==1&&!step->turn_radians,"locked wait does not turn");
            if(n==2)check(step->aim.route==CarrierAimRoute::Refresh&&step->aim.ordinary_owner_callback&&
                          step->turn_radians&&f32_to_bits(*step->turn_radians)==0x3D567750&&
                          moved.countdown==2&&moved.root[0]>1,
                          "live shape refresh turns toward the new centre, at the cap");
            if(n>=3)check(step->aim.gate==(n==3?CarrierLockGate::OwnerRejected:CarrierLockGate::NoLock)&&
                          !moved.shape_lock&&moved.countdown==2&&!step->turn_radians,
                          "clear the shape before motion and never reacquire on owner restoration");
            const auto selection=character_authored_carrier_sweep(carrier.root,moved.root,20,peers,pair_profile);
            check(bool(selection),"frozen authored sweep operands");
            const auto start=carrier.root;
            carrier=moved;
            if(n<4)check(!selection->hit,"earlier motion does not contact a receiver");
            else{
                check(n==4&&selection->hit&&selection->hit->shape==victim_shape&&
                      selection->broad_mask==0xE&&selection->narrow_mask==0x6,
                      "relation refusal, broad-only miss, and sphere/capsule ranking stay separate");
                const auto cap=character_authored_carrier_sweep(start,moved.root,20,std::span(peers).subspan(2,1),pair_profile);
                check(cap&&cap->hit&&cap->hit->shape==capsule_shape&&
                      battle_pair_swept_score(cap->hit->point,start)<battle_pair_swept_score(selection->hit->point,start),
                      "ranking selected contact points instead would choose the other recipient");
                const auto& hit=*selection->hit;
                check(hit.correction.root==hit.correction.sweep_end&&hit.correction.root!=moved.root&&
                      hit.correction.centre!=selection->swept.centre,"apply the selected root and midpoint shift after the full step");
                carrier.root=hit.correction.root;
                out.hit=n;out.terminal=carrier.root;
                auto& recipient=leases[hit.shape.recipient];
                const auto queued=recipient.queue_contact(BorgSizeContactAdmission::Fresh,0,1);
                check(queued==(excluded?BorgSizeContactResult::Excluded:BorgSizeContactResult::Queued)&&
                      recipient.applied_scale()==1&&recipient.target_scale()==1,"fresh contact cannot change the frozen collider");
                if(funded)effect=EffectRequest{n,hit.shape.recipient}; // independent presentation capacity
            }
        }
        const auto consumed=struck.consume_contacts();
        if(n==4)check(consumed==(excluded?std::nullopt:std::optional<s16>{1})&&
                      struck.applied_scale()==1&&struck.target_scale()==(excluded?1.f:1.4f),
                      "batch chooses target on the accepted visit, not applied growth");
        else check(!consumed,"closed zero-HP contact does not refresh");
        if(n==5){
            check(struck.queue_contact(BorgSizeContactAdmission::Retained,0,1)==BorgSizeContactResult::NotFresh&&
                  peers[1].geometry->radius==(excluded?10.f:10.5f),"next collider uses grown scale, retained token cannot enqueue");
        }
        if(effect){
            const auto elapsed=u16(n-effect->born);
            const auto fx=character_recipient_effect_sample(effect_timing,elapsed);
            const std::array joints{
                socket,at_joint({90,20,200}),at_joint({14,20+f32(n),116}),at_joint({3,20,130})};
            check(bool(fx),"authored effect timing");
            if(elapsed==1){
                fx_root=character_carrier_socket_point(joints[effect->recipient],{0,20,0});
                fx_scale=leases[effect->recipient].applied_scale();
                check(effect->recipient==victim_shape.recipient&&fx_root==CarrierVec{14,45,116}&&fx_scale==1.05f&&fx->playing==1,
                      "effect snapshots struck actor at first presentation, not the aim lock or contact root");
            }
            if(elapsed==16)check(fx->playing==6&&fx->bound==7&&fx_scale==1.05f&&fx_root==CarrierVec{14,45,116}&&
                                 fx_root!=character_carrier_socket_point(joints[effect->recipient],{0,20,0}),
                                 "second wave retains the earlier anchor and scale");
            if(elapsed==31)check(!fx->draw_enabled&&fx->bound==7,"hidden is not returned");
            if(fx->phase==RecipientEffectPhase::Returned&&!out.returned){
                out.returned=n;
                check(elapsed==32&&struck.remaining_visits()==868&&struck.applied_scale()==1.4f,
                      "presentation retirement does not terminate recipient growth");
            }
        }
        out.applied[n-1]=struck.applied_scale();out.remaining[n-1]=struck.remaining_visits();
        for(unsigned i=0;i<leases.size();++i)if(i!=victim_shape.recipient)
            check(!leases[i].pending_steps()&&!leases[i].remaining_visits(),
                  "neither caster, former aim owner nor losing capsule recipient gets the lease");
    }
    auto peers=publication(struck.applied_scale());
    const auto grown=character_authored_carrier_sweep({24,20,90},{24,20,130},1,std::span(peers).subspan(1,1),pair_profile);
    check(carrier.root==out.terminal&&grown&&bool(grown->hit)==!excluded,
          "later sweep uses applied dimensions without re-opening the closed carrier");
    out.grown_reaches_probe=bool(grown->hit);
    return out;
}

void refusals(){
    const auto birth=character_authored_carrier_birth(flight,socket,local,forward,{});
    check(birth&&!birth->shape_lock&&!character_authored_carrier_birth(flight,socket,local,{},{}),
          "bounded unlocked basis, zero vector refuses");
    auto state=*birth;
    const CarrierAimPublication offered{aim_shape,{{90,20,200},10,true,true,true,false}};
    for(unsigned i=0;i<flight.life;++i){
        const auto step=character_authored_carrier_step(flight,state,offered);
        check(step&&step->aim.gate==CarrierLockGate::NoLock&&step->next.speed==std::min(20.f+5*i,45.f),
              "unlocked clamp and no speculative acquisition");
        state=step->next;
    }
    check(!state.remaining&&!character_authored_carrier_step(flight,state,offered),"expired inlet cannot move again");
    const auto peers=publication(1.f);
    auto stale=peers;
    stale[1].geometry.reset();
    auto duplicate=peers;duplicate[2].shape=duplicate[1].shape;
    const std::array parallel{CarrierReceiverPublication{
        capsule_shape,true,native_placement_geometry({2,20,85},{2,20,100},8,0)}};
    for(const auto shapes:{std::span<const CarrierReceiverPublication>(stale),
                           std::span<const CarrierReceiverPublication>(duplicate),std::span<const CarrierReceiverPublication>(parallel)})
        check(!character_authored_carrier_sweep({0,20,75},{0,20,110},20,shapes,pair_profile),
              "missing, duplicate or parallel narrow geometry is an explicit refusal");
}
}

int main(){
    const auto funded=join(true,false),dry=join(false,false),excluded=join(false,true);
    check(funded.hit==4&&funded.returned==36&&dry.returned==0&&funded.terminal==dry.terminal&&
          funded.remaining==dry.remaining&&funded.applied==dry.applied&&excluded.hit==funded.hit&&
          excluded.terminal==funded.terminal&&excluded.applied.back()==1&&excluded.remaining.back()==0,
          "funding changes presentation only, while size exclusion changes the lease only");
    refusals();
    std::puts("Authored carrier: refresh 2, lock clear 3, contact 4 (recipient 2/shape 9), effect return 36");
    std::puts("3 arms: funded and dry size match, excluded size stays neutral; stale/duplicate/parallel refused");
}
