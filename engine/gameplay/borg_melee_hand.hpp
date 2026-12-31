#pragma once
#include "engine/gameplay/borg_melee_chain.hpp"
#include "engine/gameplay/borg_melee_contact.hpp"

namespace gf {
// One finite, non-repeating hand sphere. Supply the allocation result only
// on a contact request. The group owner supplies the shared serial and
// +1CA reset; an individual shape never resets either field.
enum class BorgHandAllocation:u8 {None,Failed,Bound};
class BorgMeleeHand {
public:
    bool allocated()const{return sphere_.has_value();}
    const ColliderAttackSphere* sphere()const{return sphere_?&*sphere_:nullptr;}
    bool visit(const CharacterCollisionBank& bank,std::span<const BorgMeleeReaction> rows,
               u8 group,BorgHandAllocation allocation,const CharacterProgramAsset& asset,
               const CharacterProgramLane& lane,const ColliderGeometryProfile& profile,
               ColliderPlaneLifecycleOwnerFields owner,std::span<const Mat4> pose,f32 scale,
               ColliderAttackCounters* counters,ColliderAttackVisit* out,std::string* error){
        if(!out||!counters||(group?(allocation!=BorgHandAllocation::Bound&&allocation!=BorgHandAllocation::Failed):
                                   allocation!=BorgHandAllocation::None))return false;
        auto next=*this;
        auto effects=*counters;
        ColliderAttackVisit result;
        if(group&&allocated())return false; // overlapping hand allocations outside this path
        if(allocation==BorgHandAllocation::Bound||allocated()){
            if(!asset.loaded||lane.program>=asset.programs.size())return false;
            const auto& program=asset.programs[lane.program];
            if(group){
                const auto ids=bank.attack_ids(group);
                CharacterCollisionDescriptor d;
                if(ids.size()!=1||!bank.descriptor(CharacterCollisionTable::Attack,ids.front(),&d,error)||
                   d.parameter4>=rows.size())return false;
                const auto& row=rows[d.parameter4];
                if(row.index!=d.parameter4||row.flags10!=1||row.flags12||
                   !next.sphere_.emplace().bind(d,program.group,program.choice,row.flags10,row.repeat16))return false;
                next.binding_=d.binding1;
            }
            if(next.binding_>=pose.size())return false;
            owner.clock_declared=owner.generation_declared=true;
            owner.clock1cdc=lane.clock;
            owner.generation1cec=program.group;owner.generation1ced=program.choice;
            if(!next.sphere_->visit(profile,owner,pose[next.binding_],scale,&effects,&result,error))return false;
            if(result.operation==ColliderPlaneLifecycleOperation::RetirementRequired)next={};
        }
        *this=next;*counters=effects;*out=result;return true;
    }
private:
    std::optional<ColliderAttackSphere> sphere_;
    u8 binding_=0;
};
} // namespace gf
