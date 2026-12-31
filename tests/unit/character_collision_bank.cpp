#include <cstdio>
#include <cstdlib>
#include "tests/unit/collider_plane_fixture.hpp"
namespace {unsigned checks=0;void check(bool value,const char* why){++checks;if(!value){std::fprintf(stderr,"collision bank: %s\n",why);std::abort();}}}
int main(){
    using namespace gf;using namespace collider_plane_fixture;auto bytes=bank();CharacterCollisionBank parsed;std::string error;check(parsed.load({bytes.data(),bytes.size()},&error)&&parsed.ready(),"owned exact bank layout");check(parsed.body_ids().size()==2&&parsed.body_ids()[0]==0&&parsed.body_ids()[1]==0&&parsed.attack_ids(0).size()==1,"duplicates kept;80 andFE stop signed lists, no unexamined suffix");check(parsed.attack_ids(32).empty()&&!parsed.source_record(CharacterCollisionTable::Body,32).data&&!parsed.source_record(CharacterCollisionTable::Attack,64).data,"declared table bounds");CharacterCollisionDescriptor d;check(parsed.descriptor(CharacterCollisionTable::Body,0,&d,&error)&&d.shape==4&&d.binding1==0x80&&d.flags2==0x20&&d.parameter4==0&&d.start6==0&&d.end8==-1&&d.local_point[1]==5&&d.scalar(0x18)==1&&d.scalar(0x1c)==10,"common fields explicit endian/signed handling");bytes[32]=99;check(d.shape==4&&parsed.descriptor(CharacterCollisionTable::Body,0,&d,&error)&&d.shape==4,"input lifetime cannot mutate owned records");
    auto bad=bank();bad[0]=32;check(!parsed.load({bad.data(),bad.size()},&error)&&!parsed.ready()&&parsed.body_ids().empty(),"bad body reference clears prior bank");bad=bank();bad[0xa20]=64;check(!parsed.load({bad.data(),bad.size()},&error),"bad attack reference not masked/clamped");bad=bank();bad[32+31*80]=0xff;check(parsed.load({bad.data(),bad.size()},&error)&&!parsed.descriptor(CharacterCollisionTable::Body,31,&d,&error)&&!d.declared,"unused type remains raw, explicit invalid request refuses");
    bad=bank();put(bad,32+12,0x7fc00000);check(parsed.load({bad.data(),bad.size()},&error)&&!parsed.descriptor(CharacterCollisionTable::Body,0,&d,&error)&&!d.declared,"referenced numeric point rejects NaN at use, no NaN int cast");check(!parsed.load({nullptr,7840},&error)&&!parsed.load({bad.data(),7839},&error)&&!parsed.ready(),"exact extent/null invalidation");
    // Typed source geometry and semantic flags/spans decoded beside the raw record.
    {
        std::vector<u8> r(80);r[0]=0;r[1]=0x07;
        auto u16be=[&](std::vector<u8>& bytes,unsigned at,unsigned value){bytes[at]=gf::u8(value>>8);bytes[at+1]=gf::u8(value);};
        u16be(r,2,0x0001|0x0002|0x0080|0x4000);u16be(r,4,19);
        u16be(r,6,0xf800);u16be(r,8,0xffff);put(r,12,0);put(r,16,gf::f32_to_bits(5));put(r,20,0);
        put(r,24,gf::f32_to_bits(100));
        CharacterCollisionDescriptor shape;
        check(character_collision_descriptor({r.data(),r.size()},&shape,&error)&&
              shape.geometry==CharacterColliderShape::Sphere&&shape.radius==100&&shape.local_point[1]==5&&
              shape.strikes()&&shape.can_be_struck()&&shape.strikes_units()&&shape.strikes_marked()&&
              !shape.strikes_only_units()&&!shape.free_joint()&&shape.joint()==7&&shape.start6==-2048&&
              shape.stays_until_swing_stops()&&!shape.leaves_with_sequence(),"sphere geometry/joint/flags/span decode");
        u16be(r,2,0x0080);check(character_collision_descriptor({r.data(),r.size()},&shape,&error)&&
              shape.strikes_units()&&shape.strikes_only_units(),"strike-units-only predicate");
        r[1]=0x80;check(character_collision_descriptor({r.data(),r.size()},&shape,&error)&&shape.free_joint()&&shape.joint()==0,
              "free joint bit is distinct from joint index");
        u16be(r,8,0xfffe);check(character_collision_descriptor({r.data(),r.size()},&shape,&error)&&shape.leaves_with_sequence(),
              "end -2 leaves with sequence");
        r[0]=3;r[1]=7;u16be(r,2,1);r[6]=r[7]=r[8]=r[9]=0;
        put(r,24,gf::f32_to_bits(10));for(unsigned j=0;j<4;++j){put(r,28+12*j,gf::f32_to_bits(gf::f32(1+j)));put(r,32+12*j,0);put(r,36+12*j,gf::f32_to_bits(gf::f32(2+j)));}
        check(character_collision_descriptor({r.data(),r.size()},&shape,&error)&&
              shape.geometry==CharacterColliderShape::Quad&&shape.radius==10&&shape.quad_corners[3][0]==4&&shape.quad_corners[3][2]==5,
              "quad corners and radius decode");
        r[0]=2;put(r,24,gf::f32_to_bits(1));put(r,28,gf::f32_to_bits(2));put(r,32,gf::f32_to_bits(3));put(r,36,gf::f32_to_bits(4));
        check(character_collision_descriptor({r.data(),r.size()},&shape,&error)&&
              shape.geometry==CharacterColliderShape::Capsule&&shape.capsule_half_length==std::array<gf::f32,3>{1,2,3}&&shape.radius==4,
              "capsule half-length and radius decode");
        r[0]=5;put(r,28,gf::f32_to_bits(6));put(r,36,gf::f32_to_bits(8));
        check(character_collision_descriptor({r.data(),r.size()},&shape,&error)&&
              shape.geometry==CharacterColliderShape::FlatCapsule&&shape.half_height==6&&shape.radius==8,
              "flat capsule source offsets decode");
        r[0]=0;put(r,24,gf::f32_to_bits(1));bad=r;/* copied below via NaN */
        put(bad,24,0x7fc00000);check(!character_collision_descriptor({bad.data(),bad.size()},&shape,&error)&&!shape.declared,
              "shape numeric domain refuses NaN");
    }
    std::vector<u8> pb(48);put(pb,0,0x47464359);put(pb,4,1);put(pb,8,48);const auto p=profile();for(unsigned i=0;i<8;++i)put(pb,16+4*i,p.words[i]);ColliderGeometryProfile loaded;check(collider_geometry_profile_load({pb.data(),pb.size()},&loaded,&error)&&collider_geometry_profile_valid(loaded),"owned source operands");for(unsigned at:{0u,4u,8u,12u,16u,20u,24u,28u,32u,36u,40u,44u}){auto x=pb;x[at]^=1;check(!collider_geometry_profile_load({x.data(),x.size()},&loaded,&error)&&!loaded.loaded,"operand/reserved identity guard");}
    std::printf("character collision bank: %u owned checks PASS\n",checks);
}
