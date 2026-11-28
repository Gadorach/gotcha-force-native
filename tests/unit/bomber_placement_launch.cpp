#include <cstdio>
#include <cstdlib>
#include <fstream>
#include "engine/core/headless_backends.hpp"
#include "platform/pc/borg_gameplay_load.hpp"

namespace {
using namespace gf;
using Event=BorgBattleEventKind;

void check(bool ok,const char* reason){
    if(!ok){std::fprintf(stderr,"placement launch: %s\n",reason);std::abort();}
}
bool near(const BattleMvpVec& a,const BattleMvpVec& b){
    for(unsigned k=0;k<3;++k)if(!std::isfinite(a[k])||!std::isfinite(b[k])||std::abs(a[k]-b[k])>.0001f)return false;
    return true;
}
void math(){
    CharacterPoseRig rig;
    rig.loaded=rig.binding.loaded=true;
    rig.binding.bones.resize(9);
    CharacterWorldPose pose;
    pose.matrices.resize(9);
    for(unsigned i=0;i<9;++i){
        rig.binding.bones[i].joint_offset=4*(i+1);
        pose.joint_offsets.push_back(4*(i+1));
    }
    constexpr f32 quarter=1.5707963268f;
    const BattleMvpVec point_root{30,40,50},direction_root{600,700,800},scale{3,2,4},zero{};
    pose.matrices[8]=mat4_multiply(mat4_translation(point_root.data()),mat4_rotation_y(quarter));
    pose.matrices[1]=mat4_multiply(mat4_translation(direction_root.data()),mat4_multiply(mat4_rotation_z(quarter),mat4_scale(scale.data())));
    BorgBattlePlacementLaunch spec{8,1,{2,3,4},16384};
    BattleMvpPlacementLaunch sample;
    check(native_borg_placement_launch_from_pose(rig,pose,spec,&sample)&&near(sample.point,{34,43,48})&&
          near(sample.direction,{0,1,0}),"point uses its own translation and rotation while direction uses the other basis and normalizes");
    spec.yaw=-16384;
    check(native_borg_placement_launch_from_pose(rig,pose,spec,&sample)&&near(sample.point,{34,43,48})&&
          near(sample.direction,{0,-1,0}),"signed local yaw changes direction without moving the point");
    const auto saved=sample;
    std::swap(pose.joint_offsets[1],pose.joint_offsets[8]);
    check(!native_borg_placement_launch_from_pose(rig,pose,spec,&sample),"a pose with swapped identities is refused");
    std::swap(pose.joint_offsets[1],pose.joint_offsets[8]);
    pose.matrices[1]=mat4_scale(zero.data());
    check(!native_borg_placement_launch_from_pose(rig,pose,spec,&sample)&&sample.point==saved.point&&
          sample.direction==saved.direction,"degenerate direction does not publish even a valid point");
}

class Files final:public IFileSystem {
public:
    bool file_size(const std::string& name,u64* size)override{
        std::error_code e;
        if(!size||!std::filesystem::is_regular_file(std::filesystem::symlink_status(name,e))||e)return false;
        *size=std::filesystem::file_size(name,e);return !e;
    }
    bool read(const std::string& name,std::vector<u8>& bytes)override{
        u64 n=0;if(!file_size(name,&n)||!n||n>(32u<<20))return false;
        std::ifstream file(name,std::ios::binary);
        bytes.resize(std::size_t(n));return bool(file.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(n)));
    }
    bool exists(const std::string& name)override{u64 n=0;return file_size(name,&n);}
    bool write(const std::string&,const u8*,std::size_t)override{return false;}
    bool erase(const std::string&)override{return false;}
};

struct PoseProvider final:IBorgBattleOrigins {
    explicit PoseProvider(const NativeBattleMvpView& v):view(v){}
    const NativeBattleMvpView& view;
    mutable BattleMvpPlacementLaunch sample;
    mutable unsigned issued=0,accepted=0;
    bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{return false;}
    bool placement_launch(const BattleMvpPlacementQuery& q,BattleMvpPlacementLaunch* out)const override{
        ++issued;
        if(!view.package_placement_launch(q,&sample))return false;
        ++accepted;*out=sample;return true;
    }
};

// Local authored witness over the installed model/rig. No authored
// close-B action, source pose cue, stock table or area is copied into it.
std::shared_ptr<BorgGameplayProfile> authored(const pc::BorgBattlePackageFiles& body,BorgBattlePlacementLaunch spec){
    auto p=std::make_shared<BorgGameplayProfile>(*body.definition);
    p->moves.clear();p->projectiles.clear();p->stocks={{"test-stock",2,0}};
    BorgBattleProjectileDefinition projectile;
    projectile.id="parent";projectile.visual=BorgAttackVisual::Orb;projectile.count=1;
    projectile.speed=5;projectile.radius=18;projectile.lifetime=120;projectile.damage=9;
    projectile.placement_hp=1;projectile.placement_launch=spec;
    p->projectiles.push_back(projectile);
    BorgBattleMove move;
    move.id="authored-placement";move.button=BorgBattleButton::B;move.duration=4;
    move.context=BorgBattleContext::Grounded;move.static_pose=true;
    move.releases.push_back({1,0,1,0});
    p->moves.push_back(move);
    check(borg_gameplay_profile_valid(*p),"authored placement witness profile");
    return p;
}

BattleMvpPlacementLaunch live(const pc::BorgBattlePackageFiles& body,const pc::BorgBattlePackageFiles& opponent,
                              const BorgBattlePlacementLaunch& launch,const char* art,bool controls){
    auto p=authored(body,launch);
    const auto source=body.visuals();
    std::string error;
    if(controls)for(bool bad_point:{true,false}){
        NativeBattleMvpBorg refused;
        auto bad=launch;
        (bad_point?bad.point_bone:bad.direction_bone)=31; // valid row, not an identity in this rig
        check(!refused.load_package(authored(body,bad),source.model,source.prefix,source.pose,source.motions,&error)&&
              error.find("unbound placement point or direction bone")!=std::string::npos,
              "admission refuses an unavailable bone in either role");
    }
    Files files;
    headless::Render back;RenderEngine render(back);
    NativeBattleMvpView view;
    BattleMvpConfig c;
    c.spawn={BattlePoint{0,0},BattlePoint{0,400}};
    c.packages={p,opponent.definition};
    const std::array visuals{source,opponent.visuals()};
    if(!render.initialize({},nullptr,&error)||!view.load_packages(files,art,render,std::span(c.packages).first(2),visuals,&error))
        check(false,error.c_str());
    PoseProvider provider(view);
    NativeBattleMvp world,foreign;
    const auto press=BorgBattleInputs{BorgBattleInputs::b,BorgBattleInputs::b,0};
    const auto begin=[&]{
        return world.start(c,&view)&&view.update(world,&error)&&
            world.step({},false,&view,nullptr,nullptr,nullptr,{press,{}},&provider);
    };
    if(controls){
        for(bool wrong_round:{false,true}){
            check(begin(),"start fresh authored placement before the paid marker");
            if(wrong_round)
                check(foreign.start(c,&view)&&foreign.step({},false,&view)&&view.update(foreign,&error),
                      "a foreign view observation has the same tick and exact profile");
            const auto prior=provider.issued;
            check(world.step({},false,&view,nullptr,nullptr,nullptr,{},&provider)&&provider.issued==prior+1&&
                  !provider.accepted&&!world.shots_spawned()&&world.package_action(0).stocks[0].current==2&&
                  std::any_of(world.package_events().begin(),world.package_events().end(),[](const auto& e){
                      return e.kind==Event::PlacementPoseRefused;}),
                  "stale and same-tick foreign pose both refuse and return stock");
        }
    }
    check(begin()&&view.update(world,&error)&&world.step({},false,&view,nullptr,nullptr,nullptr,{},&provider),
          "current view participates in the actual paid action and carrier admission");
    const auto& shot=world.projectiles()[0];const auto published=world.placement_shape(shot.id);
    const auto& accepted=provider.sample;
    check(provider.accepted==1&&world.shots_spawned()==1&&published&&shot.previous==accepted.point&&
          near(shot.velocity,{5*accepted.direction[0],5*accepted.direction[1],5*accepted.direction[2]})&&
          world.package_action(0).stocks[0].current==1,"engine uses the whole accepted point and direction, not aim or a planar proxy");
    render.shutdown();
    return accepted;
}

void remote_sequence(const pc::BorgBattlePackageFiles& body,const pc::BorgBattlePackageFiles& opponent,
                     std::shared_ptr<const BorgGameplayProfile> p,const char* art,bool extracted){
    check(borg_gameplay_profile_valid(*p),"installed Remote rig with parity and input rows");
    const auto source=body.visuals();
    std::string error;
    for(bool bad_point:{true,false}){
        NativeBattleMvpBorg refused;
        auto edited=std::make_shared<BorgGameplayProfile>(*p);
        auto& spec=*edited->projectiles[0].placement_launch_even;
        (bad_point?spec.point_bone:spec.direction_bone)=31;
        check(!refused.load_package(edited,source.model,source.prefix,source.pose,source.motions,&error)&&
              error.find("unbound placement point or direction bone")!=std::string::npos,
              "admission validates both alternate bone identities even before paying");
    }
    Files files;headless::Render back;RenderEngine render(back);
    NativeBattleMvpView view;
    NativeBattleMvp world;
    BattleMvpConfig c;
    c.spawn={BattlePoint{0,0},BattlePoint{0,800}};
    c.packages={p,opponent.definition};
    const std::array visuals{source,opponent.visuals()};
    if(!render.initialize({},nullptr,&error)||!view.load_packages(files,art,render,std::span(c.packages).first(2),visuals,&error))
        check(false,error.c_str());
    const auto open=[&]{return world.start(c,&view)&&view.update(world,&error);};
    check(open(),"open the installed Remote control");
    PoseProvider provider(view);
    const auto tick=[&](BorgBattleInputs in={}){
        if(!world.step({},false,&view,nullptr,nullptr,nullptr,{in,{}},&provider)||!view.update(world,&error))
            check(false,error.c_str());
    };
    constexpr auto b=BorgBattleInputs::b,x=BorgBattleInputs::x;
    const auto launch_seen=[&](u16 bones){
        return std::any_of(world.package_events().begin(),world.package_events().end(),[&](const auto& event){
            return event.kind==Event::PlacementPoseLaunch&&event.value==bones;
        });
    };
    const auto event=[&](Event kind){
        return std::any_of(world.package_events().begin(),world.package_events().end(),[&](const auto& e){return e.kind==kind;});
    };
    if(extracted){
        tick({x,x,0});
        check(!event(Event::Started)&&!event(Event::PlacementCommand)&&!event(Event::PlacementCommandRefused)&&
              !world.shots_spawned()&&world.package_action(0).stocks[0].current==8,
              "the extracted retail X remains unbound");
    }
    tick({b,b,0});tick();
    const auto first=provider.sample;
    check(provider.accepted==1&&launch_seen(1025)&&world.package_action(0).stocks[0].current==7,
          "odd post-debit stock uses point bone 4 on the installed rig");
    if(extracted)check(world.projectiles()[0].life==600,"native parent starts with the declared 600-visit expiry budget");
    tick();tick();tick();tick({b,b,0});tick();
    const auto second=provider.sample;
    check(provider.accepted==2&&launch_seen(2049)&&world.package_action(0).stocks[0].current==6&&
          !near(first.point,second.point)&&near(first.direction,{-second.direction[0],-second.direction[1],-second.direction[2]})&&
          world.shots_spawned()==2&&world.projectiles()[0].placement_published()&&world.projectiles()[1].placement_published(),
          "fresh press at reopening uses the other rig bone and direction, retaining two independent shapes");
    if(extracted){
        const auto next=[&]{tick();tick();tick();tick({b,b,0});tick();};
        for(unsigned n=2;n<8;++n){
            next();
            check(world.shots_spawned()==n+1&&world.package_action(0).stocks[0].current==7-int(n)&&
                  launch_seen(n%2?2049:1025),"each remaining paid release uses the stock parity");
        }
        tick();tick();tick();tick({b,b,0});
        check(event(Event::PlacementCooldownArmed)&&event(Event::EntryStockRefused)&&!event(Event::Started)&&
              provider.accepted==8&&world.shots_spawned()==8,"empty stock arms without requesting a pose or falling back to close B");
        for(unsigned i=0;i<605&&std::any_of(world.projectiles().begin(),world.projectiles().end(),[](const auto& shot){
            return !shot.slot_free();
        });++i){
            tick();
            check(!event(Event::BlastTriggered)&&world.shots_spawned()==8&&!world.hits(),
                  "ending the native parent lifecycle does not request an area or child");
        }
        check(std::all_of(world.projectiles().begin(),world.projectiles().end(),[](const auto& shot){return shot.slot_free();})&&
              world.package_action(0).stocks[0].current==8,"all eight ending carriers returned their original stock and cells");

        c.impact_shape_slots=1;
        check(open(),"open the exact extracted profile with one shape");
        tick({b,b,0});tick();
        next();
        const auto first_id=world.projectiles()[0].id;
        const auto refused_id=world.projectiles()[1].id;
        check(first_id!=refused_id&&world.placement_shape(first_id)&&!world.placement_shape(refused_id)&&
              launch_seen(2049)&&event(Event::ProjectileShapeRefused)&&world.package_action(0).stocks[0].current==6,
              "the even branch pays but cannot publish into an occupied shape pool");
        tick();
        check(event(Event::StockReturned)&&!world.projectiles()[1].slot_free()&&world.package_action(0).stocks[0].current==7,
              "returning the refused even payment does not free its cell on the same visit");
        tick();tick();tick({b,b,0});tick();
        check(launch_seen(2049)&&event(Event::ProjectileShapeRefused)&&world.placement_shape(first_id)&&
              world.package_action(0).stocks[0].current==6,"the next payment repeats even while the first parent remains active");
    }
    render.shutdown();
}

void installed(const char* root,const char* art){
    const auto c=pc::scan_borg_packages(root);
    pc::BorgBattlePackageFiles time,remote;
    std::string error;
    if(!pc::load_borg_battle_package(root,c,"gg4e08:0106","normal",&time,&error)||
       !pc::load_borg_battle_package(root,c,"gg4e08:0107","normal",&remote,&error))check(false,error.c_str());
    const BorgBattlePlacementLaunch right{8,1,{32.116f,25.874f,0},16384};
    const BorgBattlePlacementLaunch left{4,1,{-32.116f,25.874f,0},-16384};
    (void)live(time,remote,right,art,true);
    const auto a=live(remote,time,left,art,true);
    const auto b=live(remote,time,right,art,false);
    check(!near(a.point,b.point)&&near(a.direction,{-b.direction[0],-b.direction[1],-b.direction[2]}),
          "authored Remote probes use opposite signed directions with different point bones");
    auto p=authored(remote,left);
    p->stocks[0].capacity=8;
    p->moves[0].entry_stock=BorgBattleEntryStock{0,1};
    p->moves[0].placement_cooldown=5;
    p->projectiles[0].placement_launch_even=right;
    remote_sequence(remote,time,p,art,false);
    std::puts("Bomber launch: three authored poses, pose authority, both alternate bones, and installed Remote parity PASS");
}

void installed_remote_package(const char* root,const char* art){
    const auto catalog=pc::scan_borg_packages(root);
    pc::BorgBattlePackageFiles remote,tau;
    std::string error;
    if(!pc::load_borg_battle_package(root,catalog,"gg4e08:0107","normal",&remote,&error)||
       !pc::load_borg_battle_package(root,catalog,"gg4e08:0807","normal",&tau,&error))check(false,error.c_str());
    const auto& p=*remote.definition;
    check(p.moves.size()==1&&p.moves[0].id=="set-bomb"&&p.moves[0].static_pose&&!p.moves[0].melee&&
          p.moves[0].button==BorgBattleButton::B&&p.moves[0].context==BorgBattleContext::Grounded&&p.moves[0].placement_cooldown==5&&
          p.health==220&&p.body_immutable_highlight&&p.stocks.size()==1&&p.stocks[0].capacity==8&&
          !p.stocks[0].refill_ticks&&!p.placement_command&&!p.ko_force_cost&&p.projectiles.size()==1,
          "exact extracted Remote B only; normal presentation, no reserve or command");
    const auto& shot=p.projectiles[0];
    check(shot.placement_hp==1&&shot.count==1&&shot.radius==20&&shot.lifetime==600&&shot.record_look&&shot.record_look->record==5&&
          !shot.blast&&!shot.impact_area&&shot.placement_launch&&shot.placement_launch_even,
          "one parent/projectile and record 5, without terminal branches");
    const auto& odd=*shot.placement_launch;const auto& even=*shot.placement_launch_even;
    check(odd.point_bone==4&&odd.direction_bone==1&&odd.yaw==-16384&&near(odd.local_point,{-32.116f,25.874f,0})&&
          even.point_bone==8&&even.direction_bone==1&&even.yaw==16384&&near(even.local_point,{32.116f,25.874f,0}),
          "independent extracted launch rows are the qualified Remote poses");
    remote_sequence(remote,tau,remote.definition,art,true);
    std::puts("Installed Remote Bomber B: both paid poses, empty stock, unbound X, refusal retry and no terminal area PASS");
}

void installed_time_package(const char* root,const char* art){
    const auto catalog=pc::scan_borg_packages(root);
    pc::BorgBattlePackageFiles time,tau;
    std::string error;
    if(!pc::load_borg_battle_package(root,catalog,"gg4e08:0106","normal",&time,&error)||
       !pc::load_borg_battle_package(root,catalog,"gg4e08:0807","normal",&tau,&error))check(false,error.c_str());
    const auto& p=*time.definition;
    check(p.moves.size()==1&&p.moves[0].id=="set-bomb"&&p.moves[0].static_pose&&!p.moves[0].melee&&
          p.moves[0].button==BorgBattleButton::B&&p.moves[0].context==BorgBattleContext::Grounded&&p.moves[0].placement_cooldown==5&&
          p.stocks.size()==1&&p.stocks[0].capacity==10&&!p.stocks[0].refill_ticks&&!p.ko_force_cost&&
          p.projectiles.size()==1&&!p.projectiles[0].blast&&!p.projectiles[0].impact_area&&
          p.projectiles[0].placement_hp==1&&p.projectiles[0].record_look&&p.projectiles[0].record_look->record==3&&
          p.projectiles[0].placement_launch&&p.projectiles[0].placement_launch->point_bone==8&&
          p.projectiles[0].placement_launch->direction_bone==1&&p.projectiles[0].placement_launch->yaw==16384,
          "exact extracted placement, not an edited close-B or reserve profile");
    Files files;headless::Render back;RenderEngine render(back);
    NativeBattleMvpView view;
    BattleMvpConfig c;
    c.spawn={BattlePoint{0,0},BattlePoint{0,1250}};
    c.packages={time.definition,tau.definition};
    const std::array visuals{time.visuals(),tau.visuals()};
    if(!render.initialize({},nullptr,&error)||!view.load_packages(files,art,render,std::span(c.packages).first(2),visuals,&error))
        check(false,error.c_str());
    PoseProvider provider(view);
    NativeBattleMvp world;
    const auto open=[&]{return world.start(c,&view)&&view.update(world,&error);};
    const auto tick=[&](BorgBattleInputs buttons={}){
        if(!world.step({},false,&view,nullptr,nullptr,nullptr,{buttons,{}},&provider)||!view.update(world,&error))
            check(false,error.c_str());
    };
    const auto event=[&](Event kind){
        return std::any_of(world.package_events().begin(),world.package_events().end(),[&](const auto& e){return e.kind==kind;});
    };
    constexpr auto b=BorgBattleInputs::b,x=BorgBattleInputs::x;
    check(open(),"open exact installed B test");
    tick({x,x,0});
    check(!event(Event::Started)&&world.package_action(0).stocks[0].current==10,"X remains unbound");
    tick({b,b,0});tick({0,b,0});
    const auto born=world.tick();
    const auto& shot=world.projectiles()[0];
    check(provider.accepted==1&&world.shots_spawned()==1&&shot.placement_published()&&shot.previous==provider.sample.point&&
          shot.life==180&&world.package_action(0).stocks[0].current==9&&event(Event::PlacementPoseLaunch),
          "paid installed B queries bone pose then publishes the carrier in the authored visit");
    for(unsigned n=0;n<8;++n)tick({0,b,0});
    check(world.shots_spawned()==1,"holding B does not create another placement");
    while(world.tick()<born+180){
        tick();
        check(!event(Event::BlastTriggered)&&world.shots_spawned()==1&&world.hits()==0,"no terminal child or stray body hit");
    }
    check(!world.placement_shape(shot.id)&&!shot.slot_free()&&event(Event::PlacementClosed)&&!event(Event::BlastTriggered)&&
          world.shots_spawned()==1&&world.package_action(0).stocks[0].current==9,"expiry only closes the authored shape");
    tick();
    check(event(Event::StockReturned)&&world.package_action(0).stocks[0].current==10&&!shot.slot_free(),"return the unit next");
    tick();check(shot.slot_free()&&event(Event::Retired),"return carrier separately");

    check(open(),"ten-stock restarted control");
    for(unsigned n=0;n<10;++n){
        tick({b,b,0});tick();tick();tick();tick();
        check(world.package_action(0).stocks[0].current==9-int(n)&&world.shots_spawned()==n+1,
              "each fresh B pays once and creates one carrier while capacity remains");
    }
    tick({b,b,0});
    check(event(Event::PlacementCooldownArmed)&&event(Event::EntryStockRefused)&&!event(Event::Started)&&world.shots_spawned()==10&&
          world.package_action(0).stocks[0].current==0,"empty stock doesn't start melee or create another object");

    c.impact_shape_slots=1;
    check(open(),"one-slot shape pool for two installed B releases");
    tick({b,b,0});tick();tick();tick();tick();
    check(shot.placement_published()&&world.package_action(0).stocks[0].current==9,"the first carrier owns the only shape");
    tick({b,b,0});tick();
    const auto& refused=world.projectiles()[1];
    check(world.shots_spawned()==2&&shot.placement_published()&&!world.placement_shape(refused.id)&&
          refused.placement==BattlePlacementPhase::StockDue&&event(Event::ProjectileShapeRefused)&&
          world.package_action(0).stocks[0].current==8,"second paid carrier stays unpublished when the shape is occupied");
    tick();check(event(Event::StockReturned)&&!refused.slot_free()&&world.package_action(0).stocks[0].current==9,
                 "next visit restores stock but not the carrier slot");
    tick();check(refused.slot_free()&&shot.placement_published()&&event(Event::Retired),"third visit frees only the refused carrier");
    render.shutdown();
    std::puts("Installed Time Bomber B: held and empty-stock controls, authored expiry without area, and no-shape return PASS");
}
}

int main(int argc,char** argv){
    math();
    if(argc==4&&std::string_view(argv[1])=="--installed"){installed(argv[2],argv[3]);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-time-package"){installed_time_package(argv[2],argv[3]);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-remote-package"){installed_remote_package(argv[2],argv[3]);return 0;}
    check(argc==1,"expected --installed, --installed-time-package, or --installed-remote-package with BORGS_ROOT ART_ROOT");
}
