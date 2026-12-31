#include <cstdio>
#include <cstdlib>
#include <limits>
#include "engine/gameplay/battle_camera_follow.hpp"
#include "engine/gameplay/battle_duel_camera.hpp"
#include "tests/unit/stage_ground_fixture.hpp"
namespace {
unsigned checks=0;
void check(bool b,const char* why){++checks;if(!b){std::fprintf(stderr,"camera follow: %s\n",why);std::abort();}}
void compare_source_height(){
    using namespace gf;
    for(unsigned i=0;i<1440;++i){
        std::array<unsigned,8> word{};
        for(auto& v:word)check(std::scanf("%8x",&v)==1,"bounded camera height source input");
        BattleCameraTargetHeight out;
        check(battle_camera_target_height(bits_to_f32(word[0]),bits_to_f32(word[1]),bits_to_f32(word[2]),
              bits_to_f32(word[3]),bits_to_f32(word[4]),bits_to_f32(word[5]),&out),"finite source target height inputs");
        if(std::bit_cast<u32>(out.height)!=word[6]||std::bit_cast<u32>(out.target_y)!=word[7]){
            std::fprintf(stderr,"camera height sample %u: %08X/%08X vs %08X/%08X\n",i,
                         std::bit_cast<u32>(out.height),std::bit_cast<u32>(out.target_y),word[6],word[7]);
            check(false,"source target height bit match");
        }
    }
    char tail=0;
    check(std::scanf(" %c",&tail)==EOF&&!std::ferror(stdin),"exact camera height source extent");
    std::puts("live camera: 1440 original target heights PASS");
}
void compare_source_orbit(){
    using namespace gf;
    f32 maximum=0;
    for(unsigned i=0;i<1440;++i){
        std::array<unsigned,17> words{};
        for(auto& word:words)check(std::scanf("%8x",&word)==1,"bounded camera orbit source input");
        BattleCameraMode4OrbitInput in;
        in.actor_flags=words[0];in.target_bound=true;
        for(unsigned k=0;k<3;++k){
            in.anchor[k]=bits_to_f32(words[1+k]);
            in.projected_target[k]=bits_to_f32(words[4+k]);
            in.previous_orbit[k]=bits_to_f32(words[7+k]);
        }
        in.radius=bits_to_f32(words[10]);
        BattleCameraMode4Orbit out;
        if(!battle_camera_mode4_orbit(in,&out)){
            std::fprintf(stderr,"orbit sample %u flags=%08X radius=%f\n",i,in.actor_flags,double(in.radius));
            check(false,"declared low-radius source orbit refused");
        }
        for(unsigned k=0;k<3;++k){
            const f32 delta=std::max(std::abs(out.orbit[k]-bits_to_f32(words[11+k])),
                                     std::abs(out.eye[k]-bits_to_f32(words[14+k])));
            if(!std::isfinite(delta)||delta>.003f){
                std::fprintf(stderr,"orbit sample %u axis %u error=%f\n",i,k,double(delta));
                check(false,"original pre-angle orbit component disagreed");
            }
            maximum=std::max(maximum,delta);
        }
    }
    char tail=0;
    check(std::scanf(" %c",&tail)==EOF&&!std::ferror(stdin),"exact camera orbit source extent");
    std::printf("live camera: 1440 original pre-angle orbits PASS max-error=%08X\n",std::bit_cast<u32>(maximum));
}
void compare_source_pivot(){
    using namespace gf;
    std::array<f32,3> maximum{};
    for(unsigned i=0;i<1440;++i){
        std::array<unsigned,39> words{};
        for(auto& word:words)check(std::scanf("%8x",&word)==1,"bounded camera pivot source input");
        const auto value=[&](unsigned k){return bits_to_f32(words[k]);};
        BattleCameraMode4PivotInput in;
        in.previous_view=mat4_identity();in.target_bound=true;
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)in.previous_view.at(r,c)=value(4*r+c);
        for(unsigned k=0;k<3;++k)in.opponent_point[k]=value(12+k);
        in.upper=value(15);in.lower=value(16);in.radius=value(23);
        BattleCameraMode4Pivot result;
        check(words[18]==0xBE4CCCCD&&battle_camera_mode4_pivot(in,&result)&&std::bit_cast<u32>(result.depth)==words[17],
              "source projection plane, depth, and ordinary FE60 domain");
        BattleCameraMode4OrbitInput chain;
        chain.radius=in.radius;chain.target_bound=true;chain.actor_flags=words[22];chain.projected_target=result.world_point;
        for(unsigned k=0;k<3;++k){
            chain.anchor[k]=value(24+k);
            chain.previous_orbit[k]=value(27+k);
        }
        BattleCameraMode4Orbit orbit;
        check(battle_camera_mode4_orbit(chain,&orbit),"verified pivot feeds the low-radius pre-angle orbit");
        for(unsigned k=0;k<3;++k){
            const std::array errors{
                std::abs(result.correction[k]-value(19+k)),std::abs(result.world_point[k]-value(30+k)),
                std::max(std::abs(orbit.orbit[k]-value(33+k)),std::abs(orbit.eye[k]-value(36+k)))};
            constexpr std::array limits{.00002f,.008f,.006f};
            for(unsigned lane=0;lane<limits.size();++lane){
                if(!std::isfinite(errors[lane])||errors[lane]>limits[lane]){
                    std::fprintf(stderr,"camera pivot sample %u axis %u lane %u error=%f\n",i,k,lane,double(errors[lane]));
                    check(false,"source correction, pivot or joined orbit disagreed");
                }
                maximum[lane]=std::max(maximum[lane],errors[lane]);
            }
        }
    }
    char tail=0;
    check(std::scanf(" %c",&tail)==EOF&&!std::ferror(stdin),"exact camera pivot source extent");
    std::printf("live camera: 1440 original pivots and joined orbits PASS max-errors=%08X/%08X/%08X\n",
                std::bit_cast<u32>(maximum[0]),std::bit_cast<u32>(maximum[1]),std::bit_cast<u32>(maximum[2]));
}
void duel_shots(){
    using namespace gf;
    const BorgDuelCamera shot{600,10,-2048,{12288,12288,-12288,-12288}};
    check(shot.valid()&&shot.yaw(0,0)==12288&&shot.yaw(5,16)==-12288&&
          shot.yaw(2,16)==12288&&shot.yaw(255,0)==-12288,"weighted group and independent mirror draw");
    const BattleDuelFrame base{{0,10,0},{0,5,200},{0,80,100},{175,67},{210,54.2f},1,1,0,{1,3,8},10};
    BattleDuelCamera view;
    SourceByteRngState rng{195,1};
    view.visit(shot,base,false,rng);
    check(!view.selected()&&!view.remaining()&&rng==SourceByteRngState{195,1},"no request, no camera draws");
    view.visit(shot,base,true,rng);
    check(!view.selected()&&view.remaining()==599&&rng==SourceByteRngState{217,17},
          "camera prepared after slot selection; two random bytes consumed");
    view.visit(shot,base,false,rng);
    check(view.selected()&&view.remaining()==598,"prepared secondary view selected next visit");
    const auto first=*view.selected();
    check(first.target[0]==0&&first.target[1]==132.5f&&first.target[2]==50&&
          first.viewport_height==448&&first.fov_y_degrees==41&&first.projection_aspect==4.f/3.f,
          "focus uses retained point XZ and owner height with single-player lens");
    const auto distance=525.f/.8693f;
    check(std::abs(first.eye[0]+distance*source_angle_cos(2048)*source_angle_sin(12288))<.002f&&
          std::abs(first.eye[1]-(132.5f-distance*source_angle_sin(2048)))<.002f&&
          std::abs(first.eye[2]-(50+distance*source_angle_cos(2048)*source_angle_cos(12288)))<.002f,
          "height fit, negative pitch and mirrored yaw");
    auto moved=base;moved.aim[0]=100;moved.root[1]+=50;moved.aim[1]=5000;
    view.visit(shot,moved,false,rng);
    check(view.selected()&&view.selected()->target[0]==50&&view.selected()->target[1]==182.5f&&
          std::abs(view.selected()->eye[0]-first.eye[0]-10)<.002f&&
          std::abs(view.selected()->eye[1]-first.eye[1]-10)<.002f&&rng==SourceByteRngState{217,17},
          "fixed direction after entry, live focus and 4:1 smoothing; no range retest");
    const auto previous=view.selected()->cache_key();
    moved.aim[2]=5000;
    view.visit(shot,moved,false,rng);
    check(!view.remaining()&&view.selected()&&view.selected()->cache_key()==previous,
          "target outside the previous view leaves its last published matrix for one draw");
    view.visit(shot,base,false,rng);
    check(!view.selected(),"return to ordinary view without reacquiring the same request");
    auto waiting=base;waiting.aim={0,11,670};
    view.visit(shot,waiting,true,rng);view.visit(shot,waiting,false,rng);
    check(!view.selected()&&view.remaining()==598,"distance gate includes vertical gap and charges waiting visits");
    waiting.aim={0,10,670};waiting.other={0,5,700};
    view.visit(shot,waiting,false,rng);
    check(!view.selected(),"range equality activates only the next slot selection");
    view.visit(shot,waiting,false,rng);
    check(view.selected()&&std::abs(std::hypot(view.selected()->eye[0],view.selected()->eye[1]-132.5f,
          view.selected()->eye[2]-335.f)-(700.f+1.5f*(67.f+54.2f)*.5f)/.8693f)<.002f,
          "horizontal fit uses both widths and root gap, independently of focus");
    view.release();check(view.selected()&&!view.remaining(),"end of attack releases the camera");
    view.release();check(!view.selected(),"no stale view on next ordinary visit");
    auto short_shot=shot;short_shot.ticks=2;
    view.visit(short_shot,base,true,rng);view.visit(short_shot,base,false,rng);
    check(!view.remaining()&&view.selected(),"timer expiry uses the already selected slot");
    view.visit(short_shot,base,false,rng);check(!view.selected(),"expired view cannot repeat");
    for(int change=0;change<4;++change){
        view.visit(shot,base,true,rng);view.visit(shot,base,false,rng);
        auto invalid=base;
        if(!change)++invalid.target.generation;
        if(change==1)++invalid.target.shape;
        if(change==2)++invalid.action_born;
        if(change==3)invalid.aim[0]=std::numeric_limits<f32>::quiet_NaN();
        view.visit(shot,invalid,false,rng);
        check(!view.remaining()&&!view.selected(),"lost ownership or invalid pose cannot publish a stale camera");
    }
    auto coincident=base;coincident.aim=base.root;coincident.heading=16384;
    auto front=shot;front.starts={};front.pitch=0;
    view.visit(front,coincident,true,rng);view.visit(front,coincident,false,rng);
    check(view.selected()&&std::abs(view.selected()->eye[0]-distance)<.002f,
          "coincident horizontal target uses the actor heading");
    coincident.root[2]=5000;
    view.visit(front,coincident,false,rng);
    check(!view.remaining(),"owner leaving the frame ends the shot independently of the target");
}
}
int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--source-height"){compare_source_height();return 0;}
    if(argc==2&&std::string_view(argv[1])=="--source-orbit"){compare_source_orbit();return 0;}
    if(argc==2&&std::string_view(argv[1])=="--source-pivot"){compare_source_pivot();return 0;}
    check(argc==1,"expected default or source-camera-height comparison");
    duel_shots();
    using namespace gf;std::string error;std::array<u8,160> bytes{};
    const std::array<u32,40> words{0x47465646,1,160,0,0x8000bda4,0x8000c918,0x8000cb8c,0x8000cdc0,0x8000fc2c,0x800101c8,0x8001063c,0x80010664,0x8003dd34,0x8000fffc,0x8000c314,0x800452e4,0x800452a0,0x8004526c,0,0x3f800000,0x3f000000,0x3a83126f,0x38c90fdb,0x4622f983,0x40800000,0x40a00000,0x41100000,0x41200000,0x3fa66666,0x3f4ccccd,0x3fc00000,0x3e99999a,0x40400000,0x3e800000,1536,12288,0,1,2,0};
    for(unsigned i=0;i<words.size();++i)store_be32(bytes.data()+4*i,words[i]);
    BattleCameraFollowProfile profile;check(profile.load({bytes.data(),bytes.size()},&error),"source profile");
    BattleCameraFollowInput input;input.actor.actor_position={100,20,300};input.actor.values88c[0]=180;input.actor.values88c[2]=500;input.actor.values88c[3]=600;input.actor.scale_b4=1;input.width668=40;
    BattleCameraFollowState before;before.target={100,200,300};before.horizontal318={100,200,-2100};before.eye={100,552,-2074};before.distance348=2400;before.height350=180;before.scale354=1;before.angles70={1536,0,0};
    BattleCameraFollowPlan plan;check(battle_camera_first_follow(profile,input,before,&plan,&error),error.c_str());
    check(plan.state.distance348==600&&plan.minimum==500&&plan.maximum==600&&plan.radius_clamped&&!plan.pitch_clamped&&plan.previous_eye==before.eye&&plan.previous_target==before.target,"history and radius clamp follow source order");
    check(std::abs(plan.state.horizontal318[2]+1380)<.002f&&plan.state.angles70[0]>0&&plan.state.angles70[0]<100,"source4/5 then3/4 horizontal smoothing, quantized pitch");
    check(plan.height_probe_eye!=plan.state.eye&&plan.pre_clamp_distance>plan.maximum,"floor query uses pre-FFFC eye");
    const auto parameters=stage_ground_fixture::parameters();const auto middle=f32(f32(plan.height_probe_eye[1]+plan.state.eye[1])*.5f);
    auto data=stage_ground_fixture::bytes({stage_ground_fixture::triangle(middle)});StihGrid floor;check(floor.load({data.data(),data.size()},&error),"owned floor grid");
    StageLowestFloorResult a,b;check(stage_lowest_floor(floor,parameters,plan.height_probe_eye,&a,&error)&&stage_lowest_floor(floor,parameters,plan.state.eye,&b,&error)&&a.found&&b.found,"source floor queries");
    check((a.height>plan.height_probe_eye[1])!=(b.height>plan.state.eye[1]),"substituting final eye would change the actual source branch");
    data=stage_ground_fixture::bytes({stage_ground_fixture::triangle(70),stage_ground_fixture::triangle(-20),stage_ground_fixture::triangle(10)});check(floor.load({data.data(),data.size()},&error)&&stage_lowest_floor(floor,parameters,{-100,50,-100},&a,&error)&&a.height==-20&&a.triangle==1&&a.visited==3,"3DD34 selects minimum floor, not nearest or highest");
    data=stage_ground_fixture::bytes({stage_ground_fixture::triangle(5000)});check(floor.load({data.data(),data.size()},&error)&&stage_lowest_floor(floor,parameters,{-100,50,-100},&a,&error)&&a.found&&a.height==parameters.low68,"source high34 equality uses low68 sentinel fallback");
    StihGrid empty;check(stage_lowest_floor(empty,parameters,{7500,123,0},&a,&error)&&!a.inside&&!a.visited&&a.height==123,"strict source global-bound early return needs no grid read");
    input.actor.actor_position[1]=10000;input.width668=1e6f;check(battle_camera_first_follow(profile,input,before,&plan,&error)&&plan.pitch_clamped&&std::abs(int(plan.state.angles70[0]))<=3686,"source pitch clamp branch uses target distance and width");
    input.target508_bound=true;check(!battle_camera_first_follow(profile,input,before,&plan,&error),"targeted camera mode remains unsupported");input.target508_bound=false;
    input.lock7c9=1;check(!battle_camera_first_follow(profile,input,before,&plan,&error),"special lock mode remains unsupported");input.lock7c9=0;
    before.extended35e=1;check(!battle_camera_first_follow(profile,input,before,&plan,&error),"later extended-distance state cannot masquerade as first follow");
    BattleCameraTargetHeight height;
    check(battle_camera_target_height(200,1.5f,160,260,50,-20,&height)&&height.height==230&&height.target_y==260,
          "ordinary height lane uses the entering scale and prior target with pose offset");
    check(!battle_camera_target_height(200,1.f,160,260,50,std::numeric_limits<f32>::infinity(),&height),
          "invalid pose offset is not a camera height");
    BattleCameraMode4OrbitInput orbit{{0,100,0},{0,100,300},{0,100,-100},400,0,true};
    BattleCameraMode4Orbit mode4;
    check(battle_camera_mode4_orbit(orbit,&mode4)&&mode4.orbit==std::array<f32,3>{0,100,-175}&&
          mode4.eye==std::array<f32,3>{0,100,-400},"opponent ray shapes the orbit before angle handling");
    orbit.actor_flags=0x20;check(!battle_camera_mode4_orbit(orbit,&mode4),"special actor steering flag remains outside the orbit comparison");
    orbit.actor_flags=0;orbit.radius=1001;check(!battle_camera_mode4_orbit(orbit,&mode4),"high-radius branch remains outside the orbit comparison");
    orbit.radius=450;orbit.target_bound=false;check(!battle_camera_mode4_orbit(orbit,&mode4),"no synthetic projected target for an unbound actor");
    BattleCameraMode4PivotInput pivot{mat4_identity(),{4,6,-2},.1f,-.1f,10,0,true};
    BattleCameraMode4Pivot projected;
    check(battle_camera_mode4_pivot(pivot,&projected)&&std::abs(projected.correction[0]-.4f)<.0001f&&
          std::abs(projected.correction[1]-.5f)<.0001f&&std::abs(projected.world_point[0]-40.4f)<.0001f&&
          std::abs(projected.world_point[1]-50.5f)<.0001f&&projected.world_point[2]==-20,
          "source plane, vertical-band correction and affine inverse");
    pivot.roll=1;check(!battle_camera_mode4_pivot(pivot,&projected),"unproved rolled camera band refuses");
    pivot.roll=0;pivot.opponent_point[2]=2;check(!battle_camera_mode4_pivot(pivot,&projected),"behind-camera projection refuses");
    std::printf("battle camera first follow: %u checks PASS\n",checks);
}
