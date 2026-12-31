#include "engine/gameplay/borg_melee_chain.hpp"
#include "engine/gameplay/collider_attack_sphere.hpp"
#include "tests/unit/character_motion_directional_fixture.hpp"
#include "tests/unit/collider_plane_fixture.hpp"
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
void synthetic(){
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

// One frozen idle body sphere in an opposing pose. The shared sweep query
// checks actual transformed geometry, without awarding damage or choosing
// between several contacts.
ColliderSphereSeed receiver(const CharacterPoseRig& rig,const CharacterMotionBank& motion,
                            const CharacterCollisionBank& contacts){
    CharacterMotionSelection selection;
    HsdBoneMotionClip clip;HsdBoneMotionSample sample;
    check(character_motion_select(motion,0,0,&selection,&error)&&!selection.fallback&&
          hsd_bone_motion_load(selection.archive,rig.binding,&clip,&error)&&
          hsd_bone_motion_sample(clip,0,&sample,&error),"receiver idle");
    CharacterLocalPose local;CharacterPoseFrame frame;CharacterWorldPose world;
    auto base=mat4_rotation_y(3.14159265f);base.at(2,3)=120;
    std::array<CharacterPoseLane,4> lanes{};
    lanes[0].current=lanes[1].current=&sample;
    CharacterCollisionDescriptor d;ColliderSphereSeed body;
    check(character_pose_sample(rig,lanes,&local,&error)&&character_pose_initial_frame(rig,base,&frame,&error)&&
          character_pose_direct_world(rig,local,frame,&world,&error)&&
          contacts.descriptor(CharacterCollisionTable::Body,9,&d,&error)&&d.flags2==2&&d.binding1==2&&
          collider_sphere_seed(d,world.matrices.at(d.binding1),1,&body),"posed receiver");
    return body;
}

// Read only the qualified fixture piped by tests/host/retail_ninja_chain.py.
void bank(){
    const auto model=block(4<<20),prefix=block(256),pose=block(4096),motions=block(4<<20),
               hit=block(7840),sequence=block(4096);
    check(std::cin.peek()==EOF,"no trailing inputs");
    HsdModelBones bones;CharacterPoseRig rig;CharacterMotionBank motion;CharacterLocalPose initial;
    CharacterCollisionBank contacts;
    check(hsd_bones_load(view(prefix),view(model),&bones,&error)&&
          character_pose_rig_load(view(pose),bones,&rig,&error)&&character_pose_initial_local(rig,&initial,&error)&&
          character_motion_bank_load(view(motions),&motion,&error)&&contacts.load(view(hit),&error),"two-lane rig and banks");
    auto b=view(sequence);check(b.contains(0,30)&&b.be32(0)==1&&b.be32(8)==20,"approach row");
    BorgMeleeSequence spec{3,s16(b.be16(24)),u16(b.be32(8)),b.bef32(4),b.bef32(26),
                           b.bef32(12),b.bef32(16),b.bef32(20),{}};
    unsigned at=30;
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
    const auto body=receiver(rig,motion,contacts);
    for(int pulse:{-1,2,3,31,32,33}){
        BorgMeleeChain c;
        check(c.bind(spec,asset,driver,0,{},&error),"chain binding");
        const bool second=pulse>=3;
        const int switch_at=std::max(32,pulse);
        std::vector<int> events;
        std::vector<int> registered,overlaps;
        std::optional<ColliderAttackSphere> hand;
        ColliderAttackCounters counters;
        counters.source_ordinary=counters.target_ordinary_opponent=true;
        ColliderPlaneLifecycleOwnerFields owner;
        owner.lifecycle_declared=owner.generation_declared=owner.clock_declared=true;
        owner.registration.declared=owner.registration.present=true;
        owner.registration.active00=1;owner.registration.active76c=0xfffff;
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
                check(!hand&&ids.size()==1&&contacts.descriptor(CharacterCollisionTable::Attack,ids.front(),&d,&error)&&
                      d.binding1==7&&hand.emplace().bind(d,3,u8(requests),1,0),"independent hand allocation");
            }
            if(hand){
                const auto& program=asset.programs.at(lanes[0].program);
                owner.clock1cdc=lanes[0].clock;
                owner.generation1cec=program.group;owner.generation1ced=program.choice;
                counters.initialized1ca=0;
                ColliderAttackVisit contact;
                check(hand->visit(collider_plane_fixture::profile(),owner,world.matrices[7],1,&counters,&contact,&error),
                      "upper clock to hand registration");
                if(contact.operation==ColliderPlaneLifecycleOperation::RetirementRequired)hand.reset();
                else if(contact.membership.contains(CollisionRegistrationList::L477C)){
                    registered.push_back(tick);
                    if(hand->segment()){
                        collider_segment_detail::PairPoint pair;
                        check(collider_segment_detail::sphere_pair(*hand->segment(),hand->shape()->radius88,
                              body.center64,body.radius88,&pair),"swept hand vs body");
                        if(pair.hit)overlaps.push_back(tick);
                        auto distant=body.center64;distant[2]+=1000;
                        check(collider_segment_detail::sphere_pair(*hand->segment(),hand->shape()->radius88,
                              distant,body.radius88,&pair)&&!pair.hit,"distant body miss");
                    }
                }
            }
            const bool chained=second&&tick>=switch_at;
            int age=chained?tick-switch_at:tick;
            const auto* sample=driver.snapshot(lanes[0].motion);
            check(sample&&sample->blending()==(age<4),"blend lifetime");
            if(age<5)check(lanes[0].clock==(chained?std::min(age,3):0),"frozen vs advancing blend");
            if(out.finish){
                check(requests==(second?2u:1u)&&events==(second?std::vector<int>{8,22,32,switch_at+4,switch_at+13,switch_at+22}:
                      std::vector<int>{8,22,32}),"event and continuation visits");
                check(!hand&&registered==(second?std::vector<int>{23,24,25,switch_at+14,switch_at+15,switch_at+16,switch_at+17}:
                      std::vector<int>{23,24,25})&&counters.serial==requests&&counters.target40c==requests,
                      "two independently retired hand windows");
                check(overlaps==(second?std::vector<int>{switch_at+15,switch_at+16}:std::vector<int>{}),
                      "fixed 120-unit body-9 sweep visits");
                check(tick==(second?switch_at+48:64),"completion visit");
                std::printf("native: edge %d, %u swings, %zu class requests, complete %d, swept overlaps:",pulse,requests,events.size(),tick);
                for(int visit:overlaps)std::printf(" %d",visit);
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
