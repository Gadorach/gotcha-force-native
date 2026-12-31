#pragma once
#include <optional>
#include "engine/core/source_heading.hpp"
#include "engine/gameplay/character_motion_driver.hpp"

namespace gf {
// Unit-step, two-lane close attacks (FED6C through FF2B8). The caller owns
// action admission, retained targets, floor motion, allocation and cleanup.
// The VM owns motion and waits. Contact and class requests are separate data
// so neither opcode is silently accepted by a motion-only GFMP reader.
struct BorgMeleeStep {
    u8 choice=0,contact_group=0;
    s8 secondary=0,parameter=0;
    struct Event {u32 wait=0;u8 selector=0,argument=0;}; // preceding upper wait offset
    std::vector<Event> events;
};
struct BorgMeleeSequence {
    u8 group=0;
    s16 turn_step=0;
    u16 approach_time=0;
    f32 proximity=0,speed_cap=0,approach_factor=0,swing_factor=0,near_factor=0;
    std::vector<BorgMeleeStep> steps;
};
struct BorgMeleeSecondary {
    s8 state43d=0,selector6f8=0,parameter6f9=0;
    // 4C6B4: the contact allocator's return value does not gate these writes.
    void request(s8 selector,s8 parameter){
        if(selector>0&&state43d<=2&&selector6f8!=selector){
            state43d=-127;selector6f8=selector;parameter6f9=parameter;
        }
    }
};
struct BorgMeleeInput {
    bool pressed=false,has_target=false,force_near=false;
    s16 target_heading=0;
    // 868+12*(state%3), B4, 760 and the two separate distance tests.
    // 668CC observes the position AFTER 670DC; 760 is still the saved value.
    f32 reach=0,scale=0,distance=0,planar=0,after_travel=0;
    bool invalid_owner=false; // 6660C checks membership only when turning
};
struct BorgMeleeRequests {
    std::optional<BorgMeleeStep::Event> event;
    u8 contact_group=0;
    bool move=false,start_effect=false,travel_effect=false,finish=false;
    f32 travel_speed=0;
};
enum class BorgMeleePhase:u8 {Entry,Turn,Approach,Swing,Finished};

class BorgMeleeChain {
public:
    bool bind(const BorgMeleeSequence& spec,const CharacterProgramAsset& asset,
              const CharacterMotionDriver& driver,s16 heading,BorgMeleeSecondary secondary,std::string* error){
        *this={};
        auto fail=[&](){if(error)*error="melee: expected bounded two-lane sequence and matching motion library";return false;};
        if(!spec.group||spec.group>=128||spec.steps.empty()||spec.steps.size()>32||
           spec.turn_step<=0||!spec.approach_time||!positive(spec.proximity)||!positive(spec.speed_cap)||
           !driver.matches_program(asset)||!asset.control_flow||asset.programs.size()!=spec.steps.size())return fail();
        for(auto factor:{spec.approach_factor,spec.swing_factor,spec.near_factor})
            if(!(factor>=0&&factor<=1))return fail();
        if(!vm_.load_fresh_actor_control_flow(asset,error))return false;
        for(unsigned i=0;i<spec.steps.size();++i){
            const auto& step=spec.steps[i];const auto& p=asset.programs[i];
            if(p.group!=spec.group||p.choice!=step.choice||step.choice!=unsigned(spec.steps[0].choice)+i||
               !step.contact_group||step.contact_group>=32||step.events.size()>32)return fail();
            // One direct selection, signed controls and ordered frame waits.
            // The final wait must observe completion. No branch or timer replay.
            unsigned event=0;
            for(unsigned pc=0;pc<p.bytes.size();){
                const auto* c=p.bytes.data()+pc;
                const auto n=character_program_detail::command_size(*c);
                if(!n||pc+n>p.bytes.size()||(!pc&&*c!=1)||(pc&&*c!=0&&*c!=2&&*c!=3))return fail();
                if(!*c){
                    if(c[1]==1){
                        if(pc+n!=p.bytes.size()||character_program_detail::signed_word(c+2)!=-1)return fail();
                    }else{
                        if(c[1]!=2||character_program_detail::signed_word(c+2)<0)return fail();
                        if(event<step.events.size()&&step.events[event].wait==pc)++event;
                    }
                }
                pc+=n;
            }
            if(event!=step.events.size())return fail();
        }
        spec_=std::make_shared<const BorgMeleeSequence>(spec);driver_=driver;
        heading_=heading;secondary_=secondary;phase_=BorgMeleePhase::Entry;
        return true;
    }
    // Only publish requests after both lanes (including a possible second
    // request on the same visit) succeeded. A failed visit can be retried.
    bool visit(const BorgMeleeInput& in,BorgMeleeRequests* out,std::string* error){
        return visit_with_motion(in,out,error,[](s16,f32,f32&,f32&){return true;},[](){return true;});
    }
private:
    friend class BorgGroundMelee;
    // Travel operates on a candidate. The caller must discard its changes
    // along with the requests if a later VM operation refuses.
    template<class Travel,class Accept>
    bool visit_with_motion(const BorgMeleeInput& in,BorgMeleeRequests* out,std::string* error,Travel travel,Accept accept){
        if(out)*out={};
        if(!out||!spec_||phase_==BorgMeleePhase::Finished||!positive(in.scale)||
           !bounded(in.reach)||!bounded(in.distance)||!bounded(in.planar)||!bounded(in.after_travel))return false;
        auto next=*this;BorgMeleeRequests requests;
        if(!next.step(in,requests,error,travel)||(requests.move&&!accept()))return false;
        *this=std::move(next);*out=requests;return true;
    }
public:
    void interrupt(){*this={};}
    BorgMeleePhase phase()const{return phase_;}
    bool latched()const{return latch_;}
    bool detached()const{return detached_;}
    s16 heading()const{return heading_;}
    f32 speed()const{return speed_;}
    u16 remaining()const{return timer_;}
    const BorgMeleeSecondary& secondary()const{return secondary_;}
    const CharacterProgramState& animation()const{return vm_.state();}
    bool pose(CharacterLocalPose* out,std::string* error)const{
        const auto& lanes=animation().lanes;
        return spec_&&driver_.compose_local_pose({lanes[0].motion,lanes[1].motion},out,error);
    }
private:
    static bool bounded(f32 v){return v>=0&&v<=1e7f;}
    static bool positive(f32 v){return bounded(v)&&v>0;}
    template<class Travel>
    bool step(const BorgMeleeInput& in,BorgMeleeRequests& out,std::string* error,Travel& travel){
        const auto& spec=*spec_;
        std::vector<CharacterProgramOperation> ops;
        auto request=[&](){
            if(index_>=spec.steps.size())return false;
            const auto& entry=spec.steps[index_];
            out.contact_group=entry.contact_group;
            secondary_.request(entry.secondary,entry.parameter);
            return vm_.request(spec.group,entry.choice,3,-1,1,driver_,&ops,error);
        };
        auto advance=[&](){
            const auto wait=animation().lanes[0].wait;
            if(!vm_.update(3,1,driver_,&ops,error))return false;
            if(wait!=animation().lanes[0].wait)
                for(const auto& e:spec.steps[index_].events)if(e.wait==wait)out.event=e;
            return true;
        };
        auto turn=[&](){
            // 6D144(0xc0) retains the desired angle for a null owner. A
            // present owner failing 6660C resets it to the current heading.
            if(in.has_target&&!detached_){
                if(in.invalid_owner){desired_=heading_;detached_=true;}
                else desired_=in.target_heading;
            }
            const int delta=source_heading_wrap(s32(desired_)-heading_);
            const int limit=spec.turn_step;
            heading_=source_heading_wrap(s32(heading_)+std::clamp(delta,-limit,limit));
            return std::abs(delta)<=limit;
        };
        auto velocity=[&](){
            const auto drive=vm_.consume_melee_drive();
            const f32 distance=in.has_target&&!detached_?f32(f32(in.distance*drive)*.0625f):in.reach;
            speed_=std::min(f32(distance/spec.approach_time),spec.speed_cap);
        };
        auto approach=[&](){
            phase_=BorgMeleePhase::Approach;timer_=spec.approach_time;
            velocity();out.start_effect=true;
        };
        f32 after=in.after_travel;
        auto move=[&](){
            out.move=true;out.travel_speed=speed_;
            return travel(heading_,out.travel_speed,speed_,after)&&bounded(after)&&
                   std::isfinite(speed_)&&std::abs(speed_)<=1e5f;
        };
        if(phase_==BorgMeleePhase::Entry){
            detached_=!in.has_target||(!in.force_near&&in.planar>f32(in.reach*in.scale));
            desired_=heading_;turn();timer_=60;phase_=BorgMeleePhase::Turn;
            return request();
        }
        const auto* snapshot=driver_.snapshot(animation().lanes[0].motion);
        if(!snapshot)return false;
        if(phase_==BorgMeleePhase::Turn){
            if(snapshot->blending()&&!advance())return false;
            if(!--timer_||turn())approach();
            return true;
        }
        if(phase_==BorgMeleePhase::Approach){
            turn();speed_*=spec.approach_factor;if(!move())return false;
            if((!animation().actor.control0[0]||snapshot->blending())&&!advance())return false;
            if(!--timer_||detached_||!in.has_target||in.force_near||after<=f32(spec.proximity*in.scale))
                phase_=BorgMeleePhase::Swing;
        }else{
            latch_|=in.pressed;
            if(!advance())return false;
            const auto& actor=animation().actor;
            if(std::bit_cast<s8>(actor.control0[1])<0&&latch_){
                latch_=false;++index_;
                if(!request())return false;
                approach();return true;
            }
            if(actor.control1[1])turn();
            if(actor.control1[0])velocity();
            speed_*=spec.swing_factor;
            if(in.distance<spec.proximity)speed_*=spec.near_factor;
            if(!move())return false;
            if(animation().lanes[0].done){
                phase_=BorgMeleePhase::Finished;out.finish=true;speed_=0;return true;
            }
        }
        out.travel_effect=speed_>3;
        return true;
    }
    CharacterProgramVm vm_;
    CharacterMotionDriver driver_;
    std::shared_ptr<const BorgMeleeSequence> spec_;
    BorgMeleeSecondary secondary_;
    BorgMeleePhase phase_=BorgMeleePhase::Finished;
    bool latch_=false,detached_=false;
    s16 heading_=0,desired_=0;
    u16 timer_=0;
    unsigned index_=0;
    f32 speed_=0;
};
} // namespace gf
