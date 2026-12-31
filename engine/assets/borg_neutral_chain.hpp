#pragma once
#include "engine/assets/character_program.hpp"
#include "engine/assets/character_movement.hpp"
#include "engine/assets/character_collision_bank.hpp"
#include <string_view>

namespace gf {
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
struct BorgSlashSpec {
    u8 record=0,fade_record=0;
    s16 joint=0,contact_group=0,lifetime=0;
    std::array<f32,3> offset{};
    f32 speed=0,delta=0;
    std::array<f32,3> scale{};
    s16 roll=0;
    u16 flags=0;
    s16 sound=-1;
};

// GFNC1. Two direct local programs. Allocation and class requests have
// separate bounded fields and cannot extend the motion VM's instruction set.
struct BorgNeutralChain {
    BorgMeleeSequence sequence;
    CharacterProgramAsset motion;
    std::array<f32,3> ranges{};
    CharacterMovementProfile movement;
    std::array<BorgSlashSpec,2> slashes{};
    bool valid()const{
        if(!character_program_detail::valid_control_flow(motion)||motion.lane_mask!=3||
           motion.programs.size()!=2||motion.descriptors.size()!=2||sequence.steps.size()!=2||
           !character_movement_profile_valid(movement)||movement.model_hash!=motion.model_hash||
           !sequence.group||sequence.group>=128||sequence.turn_step<=0||
           !sequence.approach_time||sequence.approach_time>120||
           !(sequence.speed_cap>0&&sequence.speed_cap<=100&&sequence.proximity>0&&sequence.proximity<=4000))return false;
        for(auto v:{sequence.approach_factor,sequence.swing_factor,sequence.near_factor})
            if(!(v>=0&&v<=1))return false;
        for(auto v:ranges)if(!(v>0&&v<=40000))return false;
        for(unsigned i=0;i<2;++i){
            const auto& step=sequence.steps[i];
            const auto& p=motion.programs[i];
            const auto& d=motion.descriptors[i];
            const auto& b=d.bytes;
            if(!step.contact_group||step.contact_group>=32||step.events.size()!=3||
               step.choice!=sequence.steps.front().choice+i||step.choice!=p.choice||
               d.group!=sequence.group||p.group!=sequence.group||d.choice!=i||
               b[4]>=16||b[5]>=128||b[4]!=b[12]||b[5]!=b[13]||b[6]!=1||b[14]!=1||
               b[7]||b[15]||p.bytes.size()<12||p.bytes.size()>128||
               p.bytes[0]!=1||p.bytes[1]!=d.group||p.bytes[2]!=i||p.bytes[3]!=i+1||
               !p.bytes[4]||p.bytes[4]>60||p.bytes[6]||p.bytes[7])return false;
            unsigned event=0,last=0;
            bool terminal=false,exit=false;
            for(unsigned pc=8;pc<p.bytes.size();){
                const auto* c=p.bytes.data()+pc;
                const unsigned n=character_program_detail::command_size(*c);
                if(!n||pc+n>p.bytes.size())return false;
                if(*c==0){
                    const unsigned wait=load_be16(c+2);
                    if(pc+n==p.bytes.size()){
                        if(c[1]!=1||wait!=65535||event!=3||!exit)return false;
                        terminal=true;
                    }else{
                        if(c[1]!=2||wait<=last||wait>240)return false;
                        last=wait;
                        if(event<3&&step.events[event].wait==pc){
                            const auto& e=step.events[event];
                            if(e.selector!=(event==0?2:event==1?1:3)||e.argument!=(event==1?i:0))return false;
                            ++event;
                        }
                    }
                }else if(*c==2){
                    if(c[1]!=255||(c[2]>1&&c[2]!=255)||c[3]!=(c[2]==255&&!i?255:0)||c[4]||c[6]||c[7])return false;
                    if(c[2]==255){
                        if(pc+12!=p.bytes.size())return false;
                        exit=true;
                    }
                }else if(*c!=3||c[2]>1||c[3]||c[4]||c[5])return false;
                pc+=n;
            }
            if(!terminal)return false;
            const auto& s=slashes[i];
            if(s.record==s.fade_record||s.record!=slashes[0].record||s.fade_record!=slashes[0].fade_record||
               s.joint<0||s.joint>=32||s.contact_group<=0||s.contact_group>=32||s.lifetime<=0||s.lifetime>120||
               !(s.speed>0&&s.speed<=100&&s.delta<=0&&s.delta>=-100)||s.flags!=1||s.sound!=-1)return false;
            for(auto x:s.offset)if(!(x>=-2000&&x<=2000))return false;
            for(auto x:s.scale)if(!(x>0&&x<=100))return false;
        }
        return true;
    }
};
template<std::size_t N>
inline bool borg_neutral_bytes(std::string_view text,std::array<u8,N>& bytes){
    if(text.size()%2||text.size()>2*N)return false;
    for(unsigned i=0;i<text.size();++i){
        const auto c=text[i];
        const int digit=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;
        if(digit<0)return false;
        bytes[i/2]=u8(bytes[i/2]*16+digit);
    }
    return true;
}
inline bool borg_neutral_chain_read(std::string_view text,BorgNeutralChain* out){
    std::array<u8,512> bytes{};
    if(!out||!borg_neutral_bytes(text,bytes))return false;
    ByteView b{bytes.data(),text.size()/2};
    if(!b.contains(0,72)||b.be32(0)!=0x47464e43||b.data[4]!=1)return false;
    BorgNeutralChain value;
    auto& m=value.motion;
    m.loaded=m.control_flow=true;m.model_hash=b.be32(8);m.lane_mask=3;
    value.sequence={b.data[5],s16(b.be16(6)),b.be16(12),b.bef32(16),b.bef32(20),
                    b.bef32(24),b.bef32(28),b.bef32(32),{}};
    auto& move=value.movement;
    move.loaded=true;move.model_hash=m.model_hash;move.rank.fill(1); // preview: ordinary unit rank only
    move.angle_unit=bits_to_f32(0x38c90fdbu);move.epsilon=b.bef32(36);
    for(unsigned i=0;i<5;++i)move.dimensions[i]=b.bef32(40+4*i);
    for(unsigned i=0;i<3;++i)value.ranges[i]=b.bef32(60+4*i);
    unsigned at=72;
    for(u8 i=0;i<2;++i){
        if(!b.contains(at,80))return false;
        auto& d=m.descriptors.emplace_back();d.group=value.sequence.group;d.choice=i;
        std::copy_n(b.data+at,20,d.bytes.begin());at+=20;
        auto& step=value.sequence.steps.emplace_back();step.choice=b.data[14+i];
        step.contact_group=b.data[at];step.secondary=std::bit_cast<s8>(b.data[at+1]);
        step.parameter=std::bit_cast<s8>(b.data[at+2]);const unsigned n=b.data[at+3];at+=4;
        for(unsigned j=0;j<3;++j,at+=4)step.events.push_back({b.be16(at),b.data[at+2],b.data[at+3]});
        auto& s=value.slashes[i];
        s.record=b.data[at];s.fade_record=b.data[at+1];s.joint=s16(b.be16(at+2));
        s.contact_group=s16(b.be16(at+4));s.lifetime=s16(b.be16(at+6));
        for(unsigned k=0;k<3;++k){s.offset[k]=b.bef32(at+8+4*k);s.scale[k]=b.bef32(at+28+4*k);}
        s.speed=b.bef32(at+20);s.delta=b.bef32(at+24);s.roll=std::bit_cast<s16>(b.be16(at+40));
        s.flags=b.be16(at+42);at+=44;
        if(!b.contains(at,n))return false;
        m.programs.push_back({d.group,step.choice,{b.data+at,b.data+at+n}});at+=n;
    }
    if(at!=b.size||!value.valid())return false;
    *out=std::move(value);return true;
}
// Direct, non-repeating attack rows. Receiver rows are consumed separately.
struct BorgMeleeReaction {
    u8 index=0,rank8=0,flags_b=0,reaction_d=0;
    u16 flags10=0,flags12=0;
    u8 repeat16=0;
    u8 direction_e=0;
    s8 yaw14=0,pitch15=0;
    u16 power=0,impact2=0;
    u8 wear4=0,charge5=0;
    u8 visual9=255,sound_a=255;
};
struct BorgNeutralContacts {
    CharacterCollisionBank bank;
    std::array<BorgMeleeReaction,5> rows{};
    u32 model_hash=0;
    bool attack(unsigned group,CharacterCollisionDescriptor* out)const{
        const auto ids=bank.attack_ids(group);
        if(ids.size()!=1||!bank.descriptor(CharacterCollisionTable::Attack,ids.front(),out,nullptr)||
           out->parameter4>=rows.size()||out->flags2!=1||out->binding1>=32)return false;
        const auto& row=rows[out->parameter4];
        return row.index==out->parameter4&&row.flags10==1&&!row.flags12&&!row.repeat16;
    }
    bool valid(const BorgNeutralChain& c,unsigned joints=32)const{
        if(!model_hash||model_hash!=c.motion.model_hash||!bank.ready()||c.sequence.steps.size()!=2||
           rows[0].flags10||rows[0].flags12)return false;
        for(unsigned i=0;i<2;++i){
            CharacterCollisionDescriptor d;
            if(!attack(c.sequence.steps[i].contact_group,&d)||d.shape||d.binding1>=joints||
               d.start6<=0||d.end8<d.start6||d.end8>240||!(d.scalar(24)>0&&d.scalar(24)<=2000))return false;
            if(!attack(c.slashes[i].contact_group,&d)||d.shape!=3||d.binding1||d.start6||d.end8!=-1||
               !(d.scalar(24)>0&&d.scalar(24)<=2000))return false;
            for(unsigned at=28;at<=72;at+=4)if(!(std::abs(d.scalar(at))<=1e4f))return false;
        }
        u32 used=0;
        for(auto id:bank.body_ids()){
            CharacterCollisionDescriptor d;
            if(!bank.descriptor(CharacterCollisionTable::Body,id,&d,nullptr))return false;
            if(!(d.flags2&2))continue;
            if((used&(1u<<id))||d.binding1>=joints||d.parameter4||d.start6||d.end8!=-1||
               (d.flags2&~0x606u)||(d.shape!=0&&d.shape!=2))return false;
            if(d.shape==2)for(unsigned at=24;at<36;at+=4)if(!(std::abs(d.scalar(at))<=2000))return false;
            const auto r=d.scalar(d.shape==2?36:24);
            if(!(r>0&&r<=2000))return false;
            used|=1u<<id;
        }
        return used!=0;
    }
};
inline bool borg_neutral_contacts_read(std::string_view text,BorgNeutralContacts* out){
    // GFHC1: fixed normal bank represented by strictly increasing nonzero
    // byte locations. Reconstruct all 7840 bytes before the shared reader.
    std::array<u8,4096> bytes{};
    if(!out||!borg_neutral_bytes(text,bytes))return false;
    ByteView b{bytes.data(),text.size()/2};
    if(!b.contains(0,136)||b.be32(0)!=0x47464843||b.be32(4)!=1||(b.size-136)%3)return false;
    std::array<u8,7840> source{};
    int previous=-1;
    for(unsigned at=136;at<b.size;at+=3){
        const auto index=b.be16(at);
        if(index<=previous||index>=source.size()||!b.data[at+2])return false;
        source[index]=b.data[at+2];previous=index;
    }
    BorgNeutralContacts value;value.model_hash=b.be32(8);
    ByteView bank{source.data(),source.size()};
    if(character_program_model_hash(bank)!=b.be32(12)||!value.bank.load(bank,nullptr))return false;
    for(u8 i=0;i<value.rows.size();++i){
        const unsigned a=16+24*i;
        value.rows[i]={i,b.data[a+8],b.data[a+11],b.data[a+13],b.be16(a+16),b.be16(a+18),b.data[a+22],
                       b.data[a+14],std::bit_cast<s8>(b.data[a+20]),std::bit_cast<s8>(b.data[a+21]),
                       b.be16(a),b.be16(a+2),b.data[a+4],b.data[a+5],b.data[a+9],b.data[a+10]};
    }
    *out=std::move(value);return true;
}
} // namespace gf
