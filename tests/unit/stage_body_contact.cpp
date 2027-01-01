#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include "engine/assets/character_program.hpp"
#include "engine/gameplay/borg_stage_body.hpp"
#include "tests/unit/projectile_grid_fixture.hpp"

namespace {
using namespace gf;
using Point=std::array<f32,3>;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"stage body: %s\n",why);std::abort();}
}
void load(StihGrid& out,const std::vector<u8>& raw){
    check(out.load({raw.data(),raw.size()},nullptr),"fixture grid");
}
void original_grids(){
    const std::filesystem::path root="local/content/source-gred-ground-v9";
    if(!std::filesystem::exists(root/"secondary.stih"))return;
    constexpr std::array names{"floor.stih","secondary.stih","tertiary.stih"};
    constexpr std::array<u32,3> hashes{0x0d913901,0x01859c01,0xfe083e8f};
    std::array<StihGrid,3> stage;
    for(unsigned i=0;i<3;++i){
        const auto path=root/names[i];
        const auto length=std::filesystem::file_size(path);
        check(length&&length<=(16u<<20),"bounded source grid");
        std::ifstream stream(path,std::ios::binary);
        std::vector<u8> raw(length);
        check(stream.read(reinterpret_cast<char*>(raw.data()),std::streamsize(length))&&
              character_program_model_hash({raw.data(),raw.size()})==hashes[i],"matching st42 layer");
        load(stage[i],raw);
    }
    const StageRayParameters bounds{-10000,9999,-10000,9999,500,true};
    // Approach the centre of a real wall and overhead face along its
    // normal. The fast step ends behind the face, the slow one in front.
    for(const auto& [layer,index]:{std::pair{1u,4u},std::pair{2u,54u},std::pair{2u,80u}}){
        const auto& face=stage[layer].triangles()[index];
        auto at=[&](float distance){
            Point v{};
            for(unsigned k=0;k<3;++k)
                v[k]=(face.vertices[0][k]+face.vertices[1][k]+face.vertices[2][k])/3+distance*face.plane[k];
            return v;
        };
        for(float step:{20.f,100.f}){
            StageBodyContact result;
            const StageBodySphere moving{at(70),at(70-step),60};
            check(stage_body_contact({&stage[0],&stage[1],&stage[2]},bounds,7500,moving,&result),
                  "st42 body contact query");
            if(index==80){
                // This small ceiling adjoins a pillar. Its wall has
                // already displaced the sphere before the ceiling scan.
                check(result.wall&&!result.ceiling&&result.wall_pushes,"st42 pillar displaces first");
                break;
            }
            const auto delta=source_paired_dot(result.movement,stage_body_detail::normal(face));
            check(layer==1?result.wall:result.ceiling,"st42 wall or ceiling contact");
            check(delta>=step-10.01f,"st42 contact leaves the sphere in front of the face");
        }
    }
    std::puts("st42: 20- and 100-unit travel against wall and ceiling passed");
}
}
int main(){
    using namespace gf;
    using projectile_grid_fixture::grid;
    using challenge_battle_spawn_fixture::p32;
    // Adapted from Capsule bd0c600 arena/push tests, MIT, see
    // third_party/capsule/LICENSE. Use real STIH inputs on each layer.
    StihGrid floor,wall,ceiling;
    load(floor,grid(0));load(wall,grid(100,true));
    auto top=grid(150);
    // Reverse the winding and plane so the ceiling faces down.
    p32(top,56+3*4,f32_to_bits(500));p32(top,56+5*4,0);
    p32(top,56+6*4,0);p32(top,56+8*4,f32_to_bits(500));
    p32(top,56+10*4,f32_to_bits(-1));p32(top,56+12*4,f32_to_bits(150));
    load(ceiling,top);
    std::array<const StihGrid*,3> grids{&floor,&wall,&ceiling};
    const StageRayParameters bounds{0,499,0,499,500,true};
    const auto contact=[&](Point last,Point now){
        StageBodyContact result;
        check(stage_body_contact(grids,bounds,500,{last,now,10},&result),"bounded contact");
        return result;
    };
    auto hit=contact({120,50,40},{103,50,40});
    check(hit.wall&&hit.wall_pushes==1&&!hit.ceiling&&hit.movement==Point{7,0,0},"front face");
    hit=contact({80,50,40},{103,50,40});
    check(!hit.wall_pushes&&hit.movement==Point{7,0,0},"previous side skips local face, crossing can still correct");
    hit=contact({80,50,40},{120,50,40});
    check(!hit.wall&&hit.movement==Point{},"exiting beyond the radius is free");
    hit=contact({180,50,40},{80,50,40});
    check(hit.wall&&!hit.wall_pushes&&hit.movement==Point{30,0,0},"fast thrust crosses the plane");
    hit=contact({103,-4,40},{103,-4,40});
    check(hit.wall_pushes==1&&std::abs(hit.movement[0]-3)<.001f&&std::abs(hit.movement[1]+4)<.001f,
          "edge projection moves away along two axes");
    hit={};
    SolidDisplacementActor owner;
    stage_body_detail::PushedSphere corner{{{103,-1,-4},{103,-1,-4},10},hit,owner};
    check(corner.leave(wall.triangles()[0],false),"corner projection");
    check(std::abs(std::hypot(3+hit.movement[0],-1+hit.movement[1],-4+hit.movement[2])-10)<.001f,
          "outside edge uses the first corner");
    hit=contact({200,145,30},{200,145,30});
    check(hit.ceiling&&hit.press==5&&hit.movement==Point{0,-5,0},"ceiling press");
    hit=contact({200,100,30},{200,180,30});
    check(hit.ceiling&&hit.press==40&&hit.movement==Point{0,-40,0},"ceiling crossing");
    hit=contact({200,20,30},{200,-20,30});
    check(!hit.wall&&!hit.ceiling&&hit.movement==Point{},"floor stays with the support resolver");
    hit=contact({120,50,40},{-500,50,40});
    check(!hit.wall&&!hit.ceiling,"strict stage limit");
    hit=contact({115,10,30},{85,-20,30});
    check(!hit.wall,"nearer floor prevents a later wall crossing");
    StageBodyContact rejected;
    check(!stage_body_contact(grids,bounds,500,{{},{100,50,40},250},&rejected),"large sphere requires another scan");
    check(!stage_body_contact({&floor,nullptr,&ceiling},bounds,500,{{},{100,50,40},10},&rejected),
          "missing wall layer is not an empty result");
    check(!stage_body_contact(grids,bounds,7500,{{},{505,50,40},10},&rejected)&&
          !stage_body_contact(grids,bounds,7500,{{},{-600,50,40},10},&rejected),
          "centre outside the grid cannot borrow the nearest edge cell");

    BorgGameplayProfile profile;
    profile.stage_body=BorgStageBody{-5,500,175};
    BorgAreaReceiver root,joint;
    root.collider_root_y=0;root.first={0,10,0};root.radius=10;
    joint.bone=1;joint.radius=10;
    profile.wall_spheres={root,joint};
    CharacterWorldPose pose,prior;
    pose.matrices.resize(2);prior.matrices.resize(2);
    pose.matrices[1].at(0,3)=103;pose.matrices[1].at(2,3)=40;
    pose.matrices[1].at(1,3)=4;
    prior.matrices[1]=pose.matrices[1];prior.matrices[1].at(0,3)=120;
    const Point feet{105,0,40},last{130,0,40};
    BorgStageSpheres parts;
    check(parts.sample(profile,feet,last,pose,&prior)&&parts.count==1&&parts.spheres[0].centre[1]==10,
          "below-sole joint skipped independently of the root sphere");
    owner={{107,0,40},{2,0,0},1};
    check(parts.keep(grids,bounds,500,owner,&hit)&&hit.movement[0]==3&&owner.accumulated1cc[0]==5&&
          owner.position[0]==110&&owner.moved1dd,"earlier peer pushes shift the query");
    parts={};pose.matrices[1].at(1,3)=5;
    check(parts.sample(profile,feet,last,pose,&prior)&&parts.count==2&&parts.spheres[0].last[0]==120&&
          parts.spheres[0].centre[0]==103&&parts.spheres[1].centre[0]==105,"equality admits the joint, last descriptor first");
    owner={feet,{},1};
    check(parts.keep(grids,bounds,500,owner,&hit)&&hit.movement[0]==7&&hit.wall_pushes==1,
          "later root sphere sees the earlier joint correction");
    owner.links1dc=1;
    check(!parts.keep(grids,bounds,500,owner,&hit),"linked supports require their own owner");
    parts={};check(!parts.sample(profile,feet,last,pose,nullptr),"missing joint history refuses");
    original_grids();
}
