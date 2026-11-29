#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include "engine/gameplay/battle_airborne_reaction.hpp"

namespace {
using namespace gf;
using Step=BattleAirborneStep;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"airborne reaction: %s\n",why);std::abort();}
}
u32 read_hex(){
    std::string token;
    u32 word=0;
    check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"bounded comparison word");
    const auto parse=std::from_chars(token.data(),token.data()+token.size(),word,16);
    check(parse.ec==std::errc{}&&parse.ptr==token.data()+token.size(),"hex comparison word");
    return word;
}
f32 read_word(){return bits_to_f32(read_hex());}
std::array<f32,3> read_vector(){return {read_word(),read_word(),read_word()};}
bool exact(f32 a,f32 b){return f32_to_bits(a)==f32_to_bits(b);}
bool exact(const std::array<f32,3>& a,const std::array<f32,3>& b){
    return exact(a[0],b[0])&&exact(a[1],b[1])&&exact(a[2],b[2]);
}
void owned(){
    constexpr BattleAirborneImpulse impulse{{1,0},10,.6f,.8f};
    constexpr std::array<f32,3> root{1,3,0};
    constexpr BattleAirborneRates rates{-1,-2};
    constexpr BattleAirborneLimits limits{0,-12};
    BattleAirborneReaction seed{},pose{};
    check(battle_airborne_reaction_seed(root,impulse,&seed)&&seed.root==root&&
          seed.movement_axis==BattlePoint{1,0}&&seed.planar_speed==6&&seed.vertical_speed==8,
          "impulse splits the speed without stepping or inferring a heading");
    check(battle_airborne_reaction_above_floor(seed,rates,limits,&pose)==Step::AboveFloorProposal&&
          pose.root==std::array<f32,3>{7,11,0}&&pose.planar_speed==5&&pose.vertical_speed==6&&
          pose.movement_axis==seed.movement_axis&&seed.root==root,
          "travel uses the old velocities, then applies unit-rate deltas");
    const auto prior_pose=pose;
    check(battle_airborne_reaction_above_floor(seed,rates,limits,&pose)==Step::AboveFloorProposal&&pose==prior_pose,
          "queries are independent and cannot advance a clock");
    check(battle_airborne_reaction_above_floor(seed,rates,{11,-12},&pose)==Step::FloorHandoff&&pose==prior_pose,
          "endpoint touching the floor belongs to a separate consumer");
    check(battle_airborne_reaction_above_floor(seed,rates,{4,-12},&pose)==Step::FloorHandoff&&pose==prior_pose,
          "a position already below the floor cannot skip the handoff by rising");
    auto falling=seed;
    falling.root[1]=20;
    falling.vertical_speed=-11;
    check(battle_airborne_reaction_above_floor(falling,rates,limits,&pose)==Step::SpeedLimitHandoff&&pose==prior_pose,
          "a step requiring a vertical clamp is not the unclipped branch");
    check(battle_airborne_reaction_above_floor(falling,{-10,-1},limits,&pose)==Step::AboveFloorProposal&&
          pose.planar_speed==0&&pose.vertical_speed==-12&&pose.root[0]==root[0]+6,
          "the vertical limit's equality is admissible; planar deceleration stops after travel");
    const auto committed=pose;
    auto invalid=seed;
    invalid.root[0]=1e5f;
    check(battle_airborne_reaction_above_floor(invalid,rates,limits,&pose)==Step::Invalid&&pose==committed,
          "an out-of-domain root cannot publish");
    invalid=seed;invalid.movement_axis={0,0};
    check(battle_airborne_reaction_above_floor(invalid,rates,limits,&pose)==Step::Invalid&&pose==committed&&
          battle_airborne_reaction_above_floor(seed,{1,0},limits,&pose)==Step::Invalid&&pose==committed&&
          battle_airborne_reaction_above_floor(seed,rates,{0,std::numeric_limits<f32>::infinity()},&pose)==Step::Invalid&&
          pose==committed,"bounded axes, deltas and limits are required");
    check(!battle_airborne_reaction_seed(root,{{1,0},10,1,0},&pose)&&pose==committed&&
          !battle_airborne_reaction_seed(root,{{1,0},0,.6f,.8f},&pose)&&pose==committed,
          "an invalid lift or magnitude does not seed motion");
    BattleAirborneReaction cancel{{-f32(23.1f*.6f),8,0},{.6f,.8f},23.1f,0};
    check(battle_airborne_reaction_above_floor(cancel,rates,limits,&cancel)==Step::AboveFloorProposal&&
          cancel.root[0]==0,"one rounded planar product precedes the root addition even at cancellation");
    BattleContactOriginAngles angles;
    check(battle_contact_origin_angles(root,root,0,32,&angles)&&angles==BattleContactOriginAngles{32767,-8192},
          "coincident contact origins use the facing-independent fallback");
    auto bad_root=root;bad_root[0]=std::numeric_limits<f32>::quiet_NaN();
    check(!battle_contact_origin_angles(bad_root,root,0,32,&angles)&&angles==BattleContactOriginAngles{32767,-8192}&&
          !battle_contact_origin_angles(root,root,0,32,nullptr),"missing or invalid origins leave the angle output untouched");
    check(!battle_airborne_reaction_seed_from_angles(root,{1,0},40,&pose)&&pose==committed&&
          !battle_airborne_reaction_seed_from_angles(root,{1,-16384},40,&pose)&&pose==committed&&
          !battle_airborne_reaction_seed_from_angles(root,{1,8192},40,&pose)&&pose==committed,
          "horizontal, vertical and downward angles cannot queue an upward seed");
}
void source_contact_angles(){
    for(const unsigned arms:{7,8,8}){
        for(unsigned arm=0;arm<arms;++arm){
            const auto source=read_vector(),receiver=read_vector();
            const auto yaw_offset=read_hex(),pitch_offset=read_hex();
            const auto yaw=read_hex(),pitch=read_hex();
            check(yaw_offset<=255&&pitch_offset<=255&&yaw<=65535&&pitch<=65535,"angle packet field domain");
            BattleContactOriginAngles angles;
            check(battle_contact_origin_angles(source,receiver,std::bit_cast<s8>(u8(yaw_offset)),
                                                std::bit_cast<s8>(u8(pitch_offset)),&angles)&&
                  u16(angles.yaw)==yaw&&u16(angles.pitch)==pitch,"detached contact-angle word comparison");
            if(!arm){
                const auto first_root=read_vector();
                BattleAirborneReaction flight;
                check(battle_airborne_reaction_seed_from_angles(receiver,angles,40,&flight)&&exact(flight.root,receiver)&&
                      battle_airborne_reaction_above_floor(flight,{-.1f,-1.2f},{0,-80},&flight)==Step::AboveFloorProposal&&
                      exact(flight.root,first_root),"same contact origins reproduce the first source airborne root");
            }
        }
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact end of source angle comparisons");
    std::puts("Airborne reaction: 23 exact contact angles and 3 exact first roots PASS");
}
void sample_original(){
    unsigned matched=0;
    for(const auto count:{46u,47u,48u}){
        const auto initial=read_vector();
        const BattleAirborneImpulse impulse{{read_word(),read_word()},read_word(),read_word(),read_word()};
        const BattleAirborneRates rates{read_word(),read_word()};
        const BattleAirborneLimits limits{read_word(),read_word()};
        const f32 launch_planar=read_word(),launch_vertical=read_word();
        BattleAirborneReaction seeded;
        check(battle_airborne_reaction_seed(initial,impulse,&seeded)&&exact(seeded.root,initial)&&
              exact(seeded.planar_speed,launch_planar)&&exact(seeded.vertical_speed,launch_vertical),
              "source launch seed comparison");
        auto live=seeded;
        // Supply every observed endpoint/speed, not merely a final checksum
        // or a second analytical integration. Never reseed between visits.
        for(unsigned n=0;n<count;++n){
            const auto root=read_vector();
            const f32 planar=read_word(),vertical=read_word();
            check(battle_airborne_reaction_above_floor(live,rates,limits,&live)==Step::AboveFloorProposal&&
                  exact(live.root,root)&&exact(live.planar_speed,planar)&&exact(live.vertical_speed,vertical)&&
                  live.movement_axis==seeded.movement_axis,"continuous source airborne step comparison");
            ++matched;
        }
        const auto before=live;
        check(battle_airborne_reaction_above_floor(live,rates,limits,&live)==Step::FloorHandoff&&live==before,
              "first unresolved source floor visit produces no landing or other state mutation");
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact end of source comparisons");
    std::printf("Airborne reaction: %u exact updates, 3 seeds and 3 untouched floor handoffs PASS\n",matched);
}
} // namespace

int main(int argc,char** argv){
    owned();
    if(argc==2&&std::string_view(argv[1])=="--source-airborne")sample_original();
    else if(argc==2&&std::string_view(argv[1])=="--source-contact-angles")source_contact_angles();
    else check(argc==1,"expected no arguments or a qualified source comparison");
}
