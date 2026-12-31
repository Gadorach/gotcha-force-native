#pragma once
#include "engine/gameplay/battle_reaction_playback.hpp"
#include "engine/gameplay/battle_ground_pulse.hpp"
#include "engine/gameplay/borg_melee_chain.hpp"
#include "engine/gameplay/character_movement_motion.hpp"
#include "engine/graphics/source_intersection.hpp"

namespace gf {
// Ordinary, kind-zero shape ownership. The scene supplies stable identities
// for both the actor and shape; no borrowed pointers survive a visit.
struct BorgMeleeTargetId {
    u8 seat=255;
    u32 generation=0,shape=0;
    bool operator==(const BorgMeleeTargetId&)const=default;
};
struct BorgMeleeTarget {
    BorgMeleeTargetId id;
    CharacterMotionVector center64{};
    bool valid()const{
        return id.seat<6&&id.generation&&id.shape&&source_intersection_detail::valid(center64);
    }
};
using BorgMeleeMembers=std::array<u8,6>; // ordinary owners' +5E6
struct BorgNeutralB {
    u32 requests5d4=0,flags5e0=0;
    u8 mode748=0,disabled58e=0,attacker3e5=0;
    s16 counter6b8=0;
    f32 cooldown694=0,scale=0;
    std::array<f32,3> ranges{}; // +838/+83C/+840
    f32 reach=0; // +874 for group 1
    CharacterMotionVector root{};
    std::optional<BorgMeleeTarget> selected;
};
enum class BorgNeutralRoute:u8 {Refused,ProbeRanged,Close};
struct BorgNeutralProbe {
    BorgNeutralRoute route=BorgNeutralRoute::Refused;
    bool close_bit=false;
    f32 distance=20000;
    std::optional<BorgMeleeTargetId> retained;
};
inline f32 borg_melee_distance(const CharacterMotionVector& a,const CharacterMotionVector& b){
    // BC88 paired sum followed by a host square root for the refined distance.
    return f32(std::sqrt(f64(source_paired_squared_distance(a,b))));
}
// 6AE60, independent of whether the subsequent flat selector is supported.
inline bool borg_melee_close_bit(const BorgNeutralB& in,f32* distance,bool* close){
    if(!distance||!close||!(in.scale>0&&in.scale<=1e4f)||
       !source_intersection_detail::valid(in.root))return false;
    *distance=20000;*close=false;
    if(!in.selected)return true;
    if(!in.selected->valid())return false;
    const auto range=in.ranges[in.flags5e0&0x80?2:in.flags5e0&0x40?1:0];
    if(!(range>=0&&range<=40000))return false;
    const f32 factor=in.scale>1?std::fma(.25f,in.scale-1,1.f):in.scale;
    *distance=borg_melee_distance(in.root,in.selected->center64);
    *close=*distance<=f32(range*factor);
    return true;
}
// After 699D8's higher priority probes have declined. Only idle flat
// choice zero with an enabled first handler is admitted here. ProbeRanged
// leaves the separate mode-1 table and its admission to the ranged owner.
inline bool borg_neutral_b_probe(const BorgNeutralB& in,BorgNeutralProbe* out){
    if(out)*out={};
    if(!out||(in.requests5d4&~0x60u)||in.flags5e0||!std::isfinite(in.cooldown694)||
       !(in.reach>0&&in.reach<=40000)||!std::has_single_bit(in.attacker3e5)||in.attacker3e5>32)return false;
    BorgNeutralProbe next;
    if(!borg_melee_close_bit(in,&next.distance,&next.close_bit))return false;
    const bool allowed=!(in.disabled58e&2)&&in.cooldown694<=0;
    const bool close=(in.requests5d4&0x40)&&in.mode748!=1&&((in.disabled58e&1)||next.close_bit);
    // 69A88 may try group 1 again, even when 69B10 declined.
    const bool fallback_close=in.mode748==2||(in.disabled58e&1);
    if(allowed&&(close||((in.requests5d4&0x20)&&fallback_close))){
        next.route=BorgNeutralRoute::Close;
        if(!in.counter6b8&&in.selected)next.retained=in.selected->id;
    }else if((in.requests5d4&0x20)&&!fallback_close)next.route=BorgNeutralRoute::ProbeRanged;
    *out=next;return true;
}

struct BorgGroundMeleeVisit {
    CharacterMotionVector root{};
    std::optional<BorgMeleeTarget> retained;
    BorgMeleeMembers members{};
    f32 scale=0;
    bool pressed=false,force_near=false;
};
struct BorgGroundMeleeResult {
    BorgMeleeRequests requests;
    CharacterMotionVector position{};
    f32 saved_distance=20000;
    std::optional<f32> moved_distance;
    std::optional<s16> trail_yaw; // accepted kind-1 allocation request, before the group-24 random draw
};
class BorgGroundMelee {
public:
    // 6A104 updates the six membership bytes on admission. The HUD can use
    // the same probe without binding a VM or writing any membership.
    bool begin(const BorgNeutralB& input,const BorgMeleeSequence& spec,const CharacterProgramAsset& asset,
               const CharacterMotionDriver& driver,s16 heading,BorgMeleeSecondary secondary,
               BorgMeleeMembers* members,std::string* error,const BorgGroundPulse* effects=nullptr){
        BorgNeutralProbe probe;
        if(!members||chain_.phase()!=BorgMeleePhase::Finished||!borg_neutral_b_probe(input,&probe)||
           probe.route!=BorgNeutralRoute::Close||(effects&&!effects->valid()))return false;
        BorgMeleeChain next;
        if(!next.bind(spec,asset,driver,heading,secondary,error))return false;
        chain_=std::move(next);target_=probe.retained;bit_=input.attacker3e5;reach_=input.reach;
        trail_rule_.reset();
        if(effects&&effects->trail&&!effects->trail->dash){
            trail_rule_=effects->trail;
            trail_scale_=effects->factor;
        }
        for(auto& mask:*members)mask&=u8(~bit_);
        if(target_)(*members)[target_->seat]|=bit_;
        return true;
    }
    // The body owner checks the static candidate after the action. Its
    // predicate must be read-only: only a successful visit publishes work.
    template<class Accept>
    bool visit(const BorgGroundMeleeVisit& in,const CharacterMovementProfile& profile,
               const CharacterMovementStaticGround& ground,Accept accept,
               BorgGroundMeleeResult* out,std::string* error){
        if(out)*out={};
        if(!out||!source_intersection_detail::valid(in.root)||!(in.scale>0&&in.scale<=1e4f)||
           !character_movement_profile_valid(profile))return false;
        BorgGroundMeleeResult result;result.position=in.root;
        BorgMeleeInput input;input.pressed=in.pressed;input.force_near=in.force_near;
        input.scale=in.scale;input.reach=reach_;input.planar=input.distance=20000;
        if(target_){
            // Missing or recycled shape data cannot be read as an update
            // from a new rival. Membership loss on a valid shape is 6660C.
            if(!in.retained||!in.retained->valid()||in.retained->id!=*target_)return false;
            const auto& point=in.retained->center64;
            input.has_target=true;input.invalid_owner=!(in.members[target_->seat]&bit_);
            input.distance=result.saved_distance=borg_melee_distance(in.root,point);
            auto delta=source_intersection_detail::sub(point,in.root);delta[1]=0;
            input.planar=f32(std::sqrt(f64(source_intersection_detail::dot(delta,delta))));
            if(!input.invalid_owner&&!source_heading_s16(delta[0],delta[2],&input.target_heading))return false;
        }else if(in.retained)return false;
        const auto travel=[&](s16 heading,f32 speed,f32& remaining,f32& after){
            // FEDBC clears vertical speed and both changes. The admitted
            // neutral path has no nonzero movement change or airborne flag.
            CharacterMovementMotionState before,moved;
            before.position=in.root;before.speed44=speed;before.travel5ae=heading;
            if(!character_movement_ground_step(profile,before,1,ground,&moved,error))return false;
            remaining=moved.speed44;result.position=moved.position;
            if(in.retained&&!input.invalid_owner){
                after=borg_melee_distance(moved.position,in.retained->center64);
                result.moved_distance=after;
            }
            return true;
        };
        const bool entry=chain_.phase()==BorgMeleePhase::Entry;
        if(!chain_.visit_with_motion(input,&result.requests,error,travel,
                                    [&](){return accept(in.root,result.position);}))return false;
        // 800FEEAC clears the timer on entry. The continuation at 800FF124
        // only requests the directional burst; it retains the travel mark.
        if(entry)trail_.reset_timer();
        if(result.requests.travel_effect&&trail_rule_&&trail_.visit(*trail_rule_,result.position,in.scale*trail_scale_,1))
            result.trail_yaw=chain_.heading();
        if(chain_.detached()||result.requests.finish)target_.reset();
        *out=result;return true;
    }
    // Accepted ordinary strike against this acting fighter. A local close-B
    // program cannot match the requested common reaction at 5F188. Only
    // discard the chain after both replacement lanes have bound. Finite
    // colliders observe the new generation on their next scheduled visit;
    // the separately allocated children remain with their own pool.
    bool interrupt_into(const BattleReactionBank& bank,BattleReactionEntry entry,CharacterPoseFrame* frame,
                        BattleReactionPlayback* playback,std::string* error){
        const auto& lower=chain_.animation().lanes[1];
        if(!playback||chain_.phase()==BorgMeleePhase::Entry||chain_.phase()==BorgMeleePhase::Finished||
           !chain_.spec_||chain_.spec_->group>=128||chain_.driver_.model_hash()!=bank.driver.model_hash()||
           lower.program>=chain_.spec_->steps.size())return false;
        entry.body72=chain_.heading();
        entry.previous=BattleReactionPrevious{chain_.spec_->group,chain_.spec_->steps[lower.program].choice,lower.clock};
        if(!playback->begin(bank,entry,frame,error))return false;
        interrupt();return true;
    }
    void interrupt(){*this={};}
    const BorgMeleeChain& chain()const{return chain_;}
    const BattleGroundTrail& trail()const{return trail_;}
    const std::optional<BorgMeleeTargetId>& target()const{return target_;}
private:
    BorgMeleeChain chain_;
    BattleGroundTrail trail_;
    std::optional<BorgGroundTrail> trail_rule_;
    f32 trail_scale_=1;
    std::optional<BorgMeleeTargetId> target_;
    u8 bit_=0;
    f32 reach_=0;
};
} // namespace gf
