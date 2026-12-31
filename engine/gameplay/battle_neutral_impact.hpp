#pragma once
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/gameplay/source_byte_rng.hpp"
#include "engine/graphics/source_basis.hpp"

namespace gf {
// 1959C allocates in group 31 after that group's update. Keep the request
// until the next simulation visit; no particle clocks or RNG in draw calls.
struct BattleNeutralImpact {
    using Vec=std::array<f32,3>;
    enum class Phase:u8 {Pending,Active,Retire,Release};
    struct Spark {
        Vec position{},direction{};
        f32 scale=0,distance=0,speed=0,delta=0,limit=0,stretch=0,alpha=1;
        unsigned left=0;
        bool frame(const Vec& eye,const BorgNeutralImpact& art,Mat4* out)const{
            if(!left||!out)return false;
            Mat4 m;bool built=false;
            // 484E8: particle direction is X, camera minus point hints Z.
            if(!source_basis_detail::basis(1,direction,source_intersection_detail::sub(eye,position),
                bits_to_f32(0x2edbe6fe),&m,&built)||!built)return false;
            const f32 span=art.extent*limit;
            const f32 x=std::max(1.f,f32(f32(stretch*f32(span-distance))/span));
            const f32 size[]{scale*x,scale,scale};
            for(unsigned i=0;i<3;++i)m.at(i,3)=position[i];
            *out=mat4_multiply(m,mat4_scale(size));return true;
        }
    };
    struct Layer {
        u16 scale_key=0,alpha_key=0;
        Vec scale{};
        std::array<f32,1> alpha{};
        Mat4 basis;
        bool active=false;
        Mat4 frame()const{return mat4_multiply(basis,mat4_scale(scale.data()));}
    };
    Phase phase=Phase::Pending;
    u8 owner=0,selector=0,team=0;
    u32 generation=0;
    Vec point{};
    unsigned age=0,first=0,second=0;
    f32 shared_alpha=1;
    std::vector<Spark> sparks;
    std::array<Layer,3> layers{};

    bool spray()const{return selector==1;}
    unsigned active_sparks()const{
        return unsigned(std::count_if(sparks.begin(),sparks.end(),[](const auto& s){return s.left!=0;}));
    }
    static f32 angle(SourceByteRngState& rng){
        const auto word=std::bit_cast<s16>(u16(u16(source_byte_rng_step(rng))<<8));
        return f32(word)*bits_to_f32(0x38c90fdb);
    }
    void emit(const BorgNeutralImpact& art,SourceByteRngState& rng,unsigned wave){
        const auto& ranges=art.waves[wave];
        const auto sample=[&](unsigned index){
            const auto v=ranges[index];
            return f32(v+f32(f32(f32(ranges[index+1]-v)*source_byte_rng_step(rng))/255.f));
        };
        for(unsigned i=0;i<(wave?second:first);++i){
            auto& s=sparks.emplace_back();
            s.left=art.lifetime;s.position=point;
            // 19F08..19F74 draws Z, Y, X in order and keeps column 2.
            auto m=mat4_rotation_z(angle(rng));
            m=mat4_multiply(m,mat4_rotation_y(angle(rng)));
            m=mat4_multiply(m,mat4_rotation_x(angle(rng)));
            s.direction=source_basis_detail::column(m,2);
            s.scale=sample(0);s.speed=sample(2);s.limit=sample(4);s.stretch=sample(6);
            s.delta=s.speed*art.gain;
        }
    }
    void begin_spray(const BorgNeutralImpact& art,SourceByteRngState& rng,unsigned available){
        const unsigned byte=source_byte_rng_step(rng);
        first=8+(byte&3);second=8+((byte>>4)&3);
        if(first+second>available){second=available/2;first=available-second;}
        sparks.reserve(first+second);emit(art,rng,0);phase=Phase::Active;
    }
    void begin_flash(const BorgNeutralImpact& art,SourceByteRngState& rng,const Vec& parent){
        // A hand keeps the actual fighter as +8C until the initialization
        // callback. 1A288 tries Y then X as the mode-3 primary direction.
        const auto hint=source_intersection_detail::sub(parent,point);
        Mat4 m;bool built=false;
        for(const Vec axis:{Vec{0,1,0},Vec{1,0,0}}){
            if(!source_basis_detail::basis(3,axis,hint,bits_to_f32(0x2edbe6fe),&m,&built))break;
            if(built)break;
        }
        // No fabricated basis for coincident points.
        if(!built){phase=Phase::Retire;return;}
        for(unsigned i=0;i<3;++i)m.at(i,3)=point[i];
        for(unsigned i=0;i<layers.size();++i){
            auto& layer=layers[i];const auto& row=art.layers[i];
            layer.basis=mat4_multiply(m,mat4_rotation_z(angle(rng)));
            layer.scale=row.scale.front().value;layer.alpha=row.alpha.front().value;
            layer.active=true;
        }
        phase=Phase::Active;
    }
    void advance(const BorgNeutralImpact& art,SourceByteRngState& rng){
        ++age;
        bool active=false;
        if(spray()){
            if(age==art.delay)emit(art,rng,1);
            for(auto& s:sparks)if(s.left){
                for(unsigned k=0;k<3;++k)s.position[k]+=f32(s.direction[k]*s.speed);
                --s.left;s.distance+=s.speed;
                if(s.distance>=s.limit){
                    s.alpha-=art.fade;
                    if(s.alpha<=0)s.left=0;
                }
                s.speed+=s.delta;
                if(!s.left)s.alpha=0;
                // 1A23C passes the child JObj itself. 07CAC follows +0C
                // to its parent, then 091E4 visits every child. The final
                // active writer, including a retiring one, owns the alpha.
                shared_alpha=s.alpha;
                active|=s.left!=0;
            }
        }else{
            for(unsigned i=0;i<layers.size();++i){
                auto& l=layers[i];const auto& e=art.layers[i];
                l.active=age<e.duration;
                if(!linear_key_sample<3>(e.scale,f32(age),&l.scale_key,&l.scale)||
                   !linear_key_sample<1>(e.alpha,f32(age),&l.alpha_key,&l.alpha))l.active=false;
                active|=l.active;
            }
        }
        if(!active)phase=Phase::Retire;
    }
};

struct BattleNeutralImpacts {
    using Effect=BattleNeutralImpact;
    using Phase=Effect::Phase;
    static constexpr u8 queue_mask=68;
    static constexpr unsigned capacity=48; // bounded native group-31 slots
    std::vector<Effect> slots;
    bool request(u8 seat,u32 generation,u8 team,u8 selector,const Effect::Vec& point){
        if(slots.size()>=capacity||seat>=2||team>=2||!generation||(selector!=1&&selector!=2&&selector!=4)||
           !source_intersection_detail::valid(point))return false;
        auto& slot=*slots.emplace(slots.begin());
        slot.owner=seat;slot.generation=generation;slot.team=team;slot.selector=selector;slot.point=point;
        return true;
    }
    template<class Profiles,class Actors,class Generations>
    void visit(const Profiles& profiles,const Actors& actors,const Generations& generations,SourceByteRngState& rng){
        std::erase_if(slots,[](const auto& e){return e.phase==Phase::Release;});
        unsigned groups=0,particles=0;
        for(const auto& e:slots)if(e.spray()&&e.phase==Phase::Active){
            ++groups;particles+=e.first+e.second;
        }
        // 8893C inserts at the head. Retirements reduce both scene counters
        // at their actual visit, not when the first particle disappears.
        for(auto& e:slots){
            if(e.phase==Phase::Retire){e.phase=Phase::Release;continue;}
            const auto& art=*profiles[e.owner]->neutral_impact;
            if(e.phase==Phase::Pending){
                if(e.spray()){
                    if(groups>=32||particles>=512){e.phase=Phase::Retire;continue;}
                    e.begin_spray(art,rng,512-particles);++groups;particles+=e.first+e.second;
                }else if(e.generation==generations[e.owner])e.begin_flash(art,rng,actors[e.owner].position);
                else e.phase=Phase::Retire;
            }else{
                e.advance(art,rng);
                if(e.spray()&&e.phase==Phase::Retire){--groups;particles-=e.first+e.second;}
            }
        }
    }
};
} // namespace gf
