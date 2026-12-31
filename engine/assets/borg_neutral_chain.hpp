#pragma once
#include "engine/assets/character_program.hpp"
#include "engine/assets/character_movement.hpp"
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
inline bool borg_neutral_chain_read(std::string_view text,BorgNeutralChain* out){
    if(!out||text.size()%2||text.size()>1024)return false;
    std::array<u8,512> bytes{};
    for(unsigned i=0;i<text.size();++i){
        const auto c=text[i];
        const int digit=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;
        if(digit<0)return false;
        bytes[i/2]=u8(bytes[i/2]*16+digit);
    }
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
} // namespace gf
