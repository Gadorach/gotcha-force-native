#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include "engine/core/types.hpp"

namespace gf {
struct BorgSizeProfile {
    std::array<f32,32> scales{};
    u8 minimum=0,maximum=0,base=0;
    bool exclude_growth=false,exclude_shrink=false;
};

// Contact lifetime, duplicate detection and recipient selection belong to the
// caller. This lane is only for an already resolved zero-HP contact.
enum class BorgSizeContactAdmission:u8 {Rejected,Retained,Fresh};
enum class BorgSizeContactResult:u8 {NotFresh,Invalid,Excluded,QueueFull,Queued};

// One recipient's lease. No HP, damage credit, effect allocation, pose or
// collision publication is owned here. Read applied_scale independently at
// each consumer's own cut; a speculative query must not visit the size clock.
class BorgSizeLease {
public:
    static std::optional<BorgSizeLease> start(const BorgSizeProfile& profile){
        if(profile.minimum>profile.base||profile.base>profile.maximum||profile.maximum>=profile.scales.size())
            return {};
        for(unsigned i=profile.minimum;i<=profile.maximum;++i)
            if(!std::isfinite(profile.scales[i])||profile.scales[i]<.05f||profile.scales[i]>16.f)return {};
        return BorgSizeLease(profile);
    }

    BorgSizeContactResult queue_contact(BorgSizeContactAdmission admission,u16 requested_hp,s16 steps){
        if(admission!=BorgSizeContactAdmission::Fresh)return BorgSizeContactResult::NotFresh;
        if(requested_hp||!steps||steps< -2||steps>2)return BorgSizeContactResult::Invalid;
        if(steps>0?profile_.exclude_growth:profile_.exclude_shrink)return BorgSizeContactResult::Excluded;
        const s32 sum=s32(pending_.value_or(0))+steps;
        if(sum< -127||sum>127)return BorgSizeContactResult::QueueFull;
        pending_=s16(sum);
        return BorgSizeContactResult::Queued;
    }

    // A zero-sum batch is still a consumed batch, but must not restart an
    // existing timer. Exact cancellation of the offset also retains the clock.
    std::optional<s16> consume_contacts(){
        const auto batch=pending_;
        pending_.reset();
        if(batch){
            const auto next=std::clamp<s32>(s32(raw_index())+*batch,-63,63);
            if(next!=raw_index()){
                offset_=s16(next-profile_.base);
                if(offset_)remaining_=900;
            }
        }
        return batch;
    }

    void visit_size_clock(){
        if(remaining_&&!--remaining_)offset_=0;
        const auto target=target_scale();
        if(applied_<target)applied_=std::min(target,f32(applied_+.05f));
        else if(applied_>target)applied_=std::max(target,f32(applied_-.05f));
    }

    std::optional<s16> pending_steps()const{return pending_;}
    s16 temporary_offset()const{return offset_;}
    s16 raw_index()const{return s16(profile_.base+offset_);}
    u8 lookup_index()const{return u8(std::clamp<s16>(raw_index(),profile_.minimum,profile_.maximum));}
    u16 remaining_visits()const{return remaining_;}
    f32 target_scale()const{return profile_.scales[lookup_index()];}
    f32 applied_scale()const{return applied_;}

private:
    explicit BorgSizeLease(const BorgSizeProfile& profile):profile_(profile),applied_(profile.scales[profile.base]){}
    BorgSizeProfile profile_;
    f32 applied_;
    std::optional<s16> pending_;
    s16 offset_=0;
    u16 remaining_=0;
};
} // namespace gf
