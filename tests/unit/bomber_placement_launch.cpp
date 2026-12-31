#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include "engine/core/headless_backends.hpp"
#include "engine/gameplay/battle_actor_grounded_world.hpp"
#include "platform/pc/borg_gameplay_load.hpp"
#include "tests/unit/battle_ground_pose_operands.hpp"
#include "tests/unit/stage_ground_fixture.hpp"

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
    std::vector<u8> test_floor;
    bool file_size(const std::string& name,u64* size)override{
        if(size&&!test_floor.empty()&&name.ends_with("/floor.stih")){*size=test_floor.size();return true;}
        std::error_code e;
        if(!size||!std::filesystem::is_regular_file(std::filesystem::symlink_status(name,e))||e)return false;
        *size=std::filesystem::file_size(name,e);return !e;
    }
    bool read(const std::string& name,std::vector<u8>& bytes)override{
        if(!test_floor.empty()&&name.ends_with("/floor.stih")){bytes=test_floor;return true;}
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

void installed_remote_battle(const char* root,const char* art,const char* grids){
    const auto catalog=pc::scan_borg_packages(root);
    pc::BorgBattlePackageFiles remote,tau;
    std::string error;
    if(!pc::load_borg_battle_package(root,catalog,"gg4e08:0107","normal",&remote,&error)||
       !pc::load_borg_battle_package(root,catalog,"gg4e08:0807","normal",&tau,&error))check(false,error.c_str());
    const auto& p=*remote.definition;
    check(p.part_slots.size()==4&&p.placement_command&&p.part_slots[2].placement&&p.part_slots[3].placement&&
          p.projectiles.size()==1&&p.projectiles[0].placement_terminal_area&&
          p.projectiles[0].placement_terminal_area->layers.size()==3,"mounted and deployed records plus layered terminal area");
    Files files;headless::Render back;RenderEngine render(back);
    NativeBattleMvpView view;
    NativeBattleMvp world;
    BattleMvpConfig c;
    c.spawn={BattlePoint{0,0},BattlePoint{0,800}};
    c.packages={remote.definition,tau.definition};
    const std::array visuals{remote.visuals(),tau.visuals()};
    HsdRecordAnimationBank bank;
    HsdRecordAnimationBinding light;
    check(bank.load(visuals[0].model,&error,true,HsdStaticMaterialPolicy::ImmutableHighlight)&&
          !bank.select_compact_textures(5,2,0,0,&light,&error)&&
          !bank.select_compact_textures(5,2,0,0,&light,&error,9)&&
          bank.select_compact_textures(5,2,0,0,&light,&error,10),
          "looping shoulder material requires the matching external period");
    if(!render.initialize({},nullptr,&error)||!view.load_packages(files,art,render,std::span(c.packages).first(2),visuals,&error,grids))
        check(false,error.c_str());
    view.set_split_battle(true);
    PoseProvider provider(view);
    const auto stock=[&]{return world.package_action(0).stocks[0].current;};
    const auto scales=[&]{return world.actors()[0].placement_part_scale;};
    const auto open=[&]{
        check(world.start(c,&view)&&view.update(world,&error)&&stock()==8&&scales()==std::array{.05f,.05f},"reset stock mounts");
    };
    const auto tick=[&](BorgBattleInputs input={}){
        if(!world.step({},false,&view,nullptr,nullptr,nullptr,{input,{}},&provider)||!view.update(world,&error))
            check(false,error.c_str());
    };
    const auto draw=[&]{
        const auto before=scales();
        render.begin_frame({world.tick(),0,0,0});render.reset_arena();
        if(!view.draw_battle(render,world,960,672,&error,false,nullptr)||!render.end_frame())check(false,error.c_str());
        check(before==scales(),"viewport submission does not grow either shoulder");
        return view.package_part_draws(0);
    };
    const auto count=[&](Event kind){
        return std::count_if(world.package_events().begin(),world.package_events().end(),[&](const auto& e){return e.kind==kind;});
    };
    constexpr auto b=BorgBattleInputs::b,x=BorgBattleInputs::x;
    open();
    for(unsigned i=0;i<19;++i)tick();
    check(scales()==std::array{1.f,1.f},"initialization plus 19 visits saturates both shoulders");
    const auto full=draw();
    for(unsigned i=0;i<8;++i){
        tick({b,b,0});tick();
        check(stock()==7-int(i)&&scales()[(7-i)&1]==0&&count(Event::PlacementPublished)==1&&
              std::any_of(world.package_events().begin(),world.package_events().end(),[&](const auto& e){
                  return e.kind==Event::PlacementPoseLaunch&&e.value==(i%2?2049:1025);
              }),"post-debit parity drives both the mount and the actual pose request");
        if(!i)check(scales()[0]==1&&draw()<full&&view.projectile_record_draws(),"first release draws one shoulder and one bomb");
        if(i<7){
            tick();
            check(scales()[(7-i)&1]==(i==6?0.f:.05f),"regrowth respects the one-credit threshold");
            tick();tick();
        }
    }
    check(scales()==std::array{0.f,0.f}&&draw()<full&&provider.accepted==8,"eight paid mounts exhausted");
    tick();tick();tick();tick({b,b,0});
    check(count(Event::EntryStockRefused)&&!stock(),"no ninth launch");
    for(unsigned i=0;i<60;++i)tick();
    const auto anchor=world.projectiles()[0].position;
    for(unsigned i=0;i<8;++i)tick();
    const auto& first=world.projectiles()[0];
    check(first.placement_published()&&first.placement_motion->bobbing&&first.position[0]==anchor[0]&&
          first.position[2]==anchor[2]&&first.position[1]!=anchor[1]&&!stock(),"floating parent holds X/Z and retains debit");
    tick({x,x,0});
    check(!stock()&&count(Event::PlacementCommand)==1&&count(Event::PlacementAreaBound)==1&&
          first.placement==BattlePlacementPhase::StockDue,"oldest parent closes before credit return");
    draw();check(view.impact_record_draws()>0&&!view.placement_area_draws(),"admitted explosion artwork");
    unsigned children=1;
    for(unsigned i=1;i<=80;++i){
        tick({0,x,0});children+=count(Event::PlacementAreaBound);
        check(!count(Event::PlacementCommand),"held X cannot transfer");
        if(i==1)check(stock()==1&&count(Event::StockReturned)==1,"first credit returned on next visit");
        if(i==2)check(first.slot_free()&&scales()[0]==.05f&&scales()[1]==0,"cell return and first restored mount");
    }
    check(children==8&&stock()==8&&scales()==std::array{1.f,1.f}&&draw()==full,"cascade returns all eight and restores both shoulders");
    open();
    tick({b,b,0});tick();
    for(unsigned i=0;i<599;++i)tick();
    check(stock()==7&&world.projectiles()[0].life==1,"no passive refill");
    const auto last_root=first.position;
    tick();check(count(Event::PlacementAreaBound)==1&&stock()==7&&world.projectiles()[1].position==last_root,
                 "expiry requests the same child before movement");
    for(unsigned age=0;age<=50;++age){
        if(age)tick();
        if(age==1)check(stock()==8,"expiry return is also delayed");
        draw();
        check(bool(view.impact_record_draws())==(age<48)&&!view.placement_area_draws(),
              "layered records cover ages 0 through 47 without a procedural ring");
        check(world.projectiles()[1].placement_area_published()==(age>=1&&age<=16)&&
              world.projectiles()[1].slot_free()==(age==50),"independent shape and carrier lifetimes");
    }
    render.shutdown();
    std::puts("Remote: split mounts, eight parity launches, bob, X, cascade, restart and expiry PASS");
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

// Re-evaluate only this qualified neutral/static-pose release. The
// gameplay provider still uses the actual view query; these controls
// cannot emit or modify an actor, its animation clock, or its heading.
struct InstalledLaunchBasis {
    CharacterModelScene scene;
    HsdBoneMotionClip idle;
    u16 translation_percent=100;
    std::array<unsigned,2> source_cursors{};
    void load(const pc::BorgBattlePackageFiles& files,bool read_cursors=true,unsigned role=0){
        std::string error;
        const auto art=files.visuals();
        const auto& p=*files.definition;
        const auto material=p.body_immutable_highlight?HsdStaticMaterialPolicy::ImmutableHighlight:
                                                       HsdStaticMaterialPolicy::Legacy;
        CharacterMotionBank bank;
        CharacterMotionSelection selected;
        check(role<p.locomotion.size()&&(!read_cursors||!role),"scoped observed locomotion clip");
        const auto clip=p.locomotion[role];
        if(!scene.load_record_zero(art.model,art.prefix,art.pose,&error,material)||
           !character_motion_bank_load(art.motions,&bank,&error)||
           !character_motion_select(bank,clip.group,clip.choice,&selected,&error)||selected.fallback||
           !hsd_bone_motion_load(selected.archive,scene.rig().binding,&idle,&error,
                !role&&p.idle_authored_loop?HsdBoneMotionLoadMode::NativeLocomotionLoop:HsdBoneMotionLoadMode::Strict))
            check(false,error.c_str());
        translation_percent=p.animated_translation_percent;
        if(!read_cursors)return;
        unsigned first=0,second=0;
        check(bool(std::cin>>first>>second)&&first<=599&&second<=599,
              "two bounded observed source cursor samples");
        std::cin>>std::ws;
        check(std::cin.eof()&&!std::cin.bad(),"exact end of cursor input");
        source_cursors={first,second};
    }
    unsigned sample_frame(unsigned clock)const{return clock%(u32(idle.end_frame)+1);}
    CharacterLocalPose local_pose(unsigned sample)const{
        HsdBoneMotionSample motion;
        CharacterLocalPose local;
        std::string error;
        if(!hsd_bone_motion_sample(idle,sample,&motion,&error)||
           !character_pose_scale_translations(motion,translation_percent))check(false,error.c_str());
        std::array<CharacterPoseLane,4> lanes;
        for(auto& lane:lanes)lane.current=&motion;
        if(!character_pose_sample(scene.rig(),lanes,&local,&error))check(false,error.c_str());
        return local;
    }
    void idle_curve()const{
        check(u32(idle.end_frame)==116,"the exact neutral idle clip end sample");
        for(unsigned frame=0;frame<=u32(idle.end_frame);++frame){
            const auto local=local_pose(frame);
            std::printf("native-idle-local: %u %08X\n",frame,std::bit_cast<u32>(local.bones[1].translation[1]));
        }
    }
    CharacterWorldPose world_pose(const BattleMvpActor& actor,BattlePoint facing,const CharacterLocalPose& local,
                                  f32 adjust_y=0)const{
        CharacterPoseFrame frame;
        CharacterWorldPose world;
        const auto& rig=scene.rig();
        const auto root=mat4_multiply(mat4_translation(actor.position.data()),mat4_rotation_y(std::atan2(facing.x,facing.z)));
        std::string error;
        if(!character_pose_initial_frame(rig,root,&frame,&error))check(false,error.c_str());
        frame.bone1_translation_adjust[1]=adjust_y;
        if(!character_pose_direct_world(rig,local,frame,&world,&error))check(false,error.c_str());
        return world;
    }
    BattleMvpPlacementLaunch sample(const BattleMvpActor& actor,const BorgBattlePlacementLaunch& spec,
                                     BattlePoint facing,unsigned sample)const{
        BattleMvpPlacementLaunch out;
        check(native_borg_placement_launch_from_pose(scene.rig(),world_pose(actor,facing,local_pose(sample)),spec,&out),
              "evaluate the exact selected launch query operands");
        return out;
    }
    void legs_probe(unsigned visit,const CharacterLocalPose& local,const CharacterWorldPose& first,
                    const CharacterWorldPose& second,f32 clearance)const{
        const auto p=battle_ground_pose_operands::world_profile();
        const auto ik=battle_ground_pose_operands::ik_profile();
        const auto& bones=scene.rig().binding.bones;
        for(auto hip:{14u,17u}){
            check(bones[hip].parent==13&&bones[hip].child==hip+1&&bones[hip+1].child==hip+2,
                  "exact installed leg topology");
            BattleTwoBoneInput in;
            in.declared=true;in.parent=second.matrices[13];in.hip=first.matrices[hip];
            in.knee=first.matrices[hip+1];in.foot=first.matrices[hip+2];
            const auto translate=[&](unsigned bone){
                const auto* v=local.bones[bone].translation;
                return BattleMvpVec{v[0],v[1],v[2]};
            };
            in.root_local=translate(hip);in.knee_local=translate(hip+1);
            in.target={in.foot.at(0,3),clearance,in.foot.at(2,3)};
            in.primary_axis=-2;in.hint_axis=3;in.bend_axis=1;
            BattleTwoBoneOutput chain;
            std::string error;
            if(!battle_ground_two_bone(p,ik,in,&chain,&error))check(false,error.c_str());
            Mat4 foot;
            check(battle_ground_ik_detail::align_foot(battle_ground_ik_detail::leg_math(p,ik),in.foot,
                                                     battle_ground_ik_detail::point(chain.knee,translate(hip+2)),
                                                     {0,1,0},2,3,&foot),"installed constrained foot on supplied flat normal");
            unsigned bone=hip;
            for(const auto& m:{chain.hip,chain.knee,foot}){
                std::printf("installed-leg-matrix: %u %u",visit,bone++);
                for(unsigned j=0;j<12;++j)std::printf(" %08X",std::bit_cast<u32>(m.m[j]));
                std::putchar('\n');
            }
        }
    }
    void ground_probe(const BattleMvpActor& actor,const BorgBattleProjectileDefinition& projectile,bool inspect_legs)const{
        // Diagnostic only: the installed package has no pose spring. Supply
        // the measured static floor/operands, not any original prior velocity.
        constexpr unsigned period=116;
        check(idle.end_frame==period&&actor.position[1]==0&&actor.grounded,"qualified flat neutral pose");
        constexpr f32 clearance=std::bit_cast<f32>(0x417DC28Fu),scale=1,limit=40,threshold=10;
        const auto emit=[](f32 word){std::printf(" %08X",std::bit_cast<u32>(word));};
        for(auto frame:{11u,16u}){
            const auto pose=world_pose(actor,{0,1},local_pose(frame));
            std::printf("native-spring-feet: %u",frame);
            for(unsigned bone:{0u,1u,16u,19u})for(unsigned k=0;k<3;++k)emit(pose.matrices[bone].at(k,3));
            std::putchar('\n');
        }
        for(unsigned warm:{0u,1u}){
            f32 velocity=0;
            // Phase 9 at the native opening; source cursor 126/phase 10
            // is placed on our visit 1. A whole prior loop gives the warm arm.
            for(int n=-int(warm*period);n<=int(warm?124:7);++n){
                const auto frame=unsigned(n+int(period)+9)%period;
                const auto local=local_pose(frame);
                const auto first=world_pose(actor,{0,1},local);
                BattleGroundSpringContacts contacts;
                for(auto bone:{16u,19u}){
                    const f32 y=first.matrices[bone].at(1,3);
                    const f32 lift=f32(clearance-y); // supplied flat height is 0
                    check(f32(f32(y-clearance)-first.matrices[0].at(1,3))<=threshold&&lift>=-limit,
                          "the first-world foot stays inside the qualified query/admission bands");
                    contacts.accept(lift);
                }
                BattleGroundSpringStep step;
                check(battle_ground_spring_step(contacts,velocity,local.bones[1].translation[1],
                                                scale,limit,.125f,3,.25f,&step),"native pose spring");
                velocity=step.velocity;
                if(n<1)continue;
                const auto adjusted=world_pose(actor,{0,1},local,velocity);
                check(adjusted.matrices[0].at(1,3)==first.matrices[0].at(1,3)&&
                      adjusted.matrices[1].at(1,3)==step.adjusted_y,"adjust the shared bone-one pose, not the actor root");
                std::printf("native-spring-visit: %u %d %u",warm,n,frame);
                for(auto v:{step.lift,step.velocity,first.matrices[1].at(1,3),adjusted.matrices[1].at(1,3)})emit(v);
                std::putchar('\n');
                if(n==2||n==7){
                    if(warm&&inspect_legs)legs_probe(unsigned(n-1),local,first,adjusted,clearance);
                    const auto& spec=n==2?*projectile.placement_launch:*projectile.placement_launch_even;
                    BattleMvpPlacementLaunch launch;
                    check(native_borg_placement_launch_from_pose(scene.rig(),adjusted,spec,&launch),
                          "split sample from the diagnostically adjusted shared pose");
                    std::printf("native-spring-projection: %u %d",warm,n);
                    for(const auto& triple:{launch.point,launch.direction})for(auto v:triple)emit(v);
                    std::putchar('\n');
                }
            }
        }
    }
    void observe(const BattleMvpActor& actor,const BorgBattlePlacementLaunch& spec,
                 unsigned tick,const BattleMvpPlacementLaunch& actual)const{
        check(actor.grounded&&actor.facing==BattlePoint{-1,0}&&actor.aim_facing==actor.facing&&
              actor.movement_speed==0&&!actor.reaction_yaw&&!actor.reaction_pitch,
              "the fixed neutral probe must have no independent aim or movement/pose override");
        std::printf("native-launch-owner: %u %u %08X %08X",tick,u32(idle.end_frame)+1,
                    std::bit_cast<u32>(actor.facing.x),std::bit_cast<u32>(actor.facing.z));
        for(f32 value:actor.position)std::printf(" %08X",std::bit_cast<u32>(value));
        std::putchar('\n');
        check(u32(idle.end_frame)>0,"end-excluding control needs a nontrivial clip");
        for(unsigned arm=0;arm<8;++arm){
            // These cursor substitutions do not change the installed clip.
            // The last pair is a separate test of excluding the end sample.
            const unsigned clock=arm<2?tick:arm<4?tick-1:source_cursors[tick==2?0:1];
            const unsigned frame=arm<6?sample_frame(clock):clock%u32(idle.end_frame);
            const auto facing=arm&1?BattlePoint{0,1}:actor.facing;
            const auto value=sample(actor,spec,facing,frame);
            if(!arm)check(value.point==actual.point&&value.direction==actual.direction,
                          "shared idle sample at the marker reproduces the actual authorized point and direction");
            std::printf("native-launch-sample: %u %u %u %u",tick,arm,clock,frame);
            for(const auto& triple:{value.point,value.direction})
                for(f32 f:triple)std::printf(" %08X",std::bit_cast<u32>(f));
            std::putchar('\n');
        }
    }
};

void opening_pose_controls(NativeBattleMvp& world,NativeBattleMvpView& view,const BattleMvpConfig& config,
                           const pc::BorgBattlePackageFiles& body){
    std::string error;
    const std::array<GamePadState,3> pads{};
    constexpr auto b=BorgBattleInputs::b;
    auto opt=config;
    const auto step=[&](bool press=false,const IBorgBattleOrigins* origins=nullptr){
        const std::array<BorgBattleInputs,3> input{{{},press?BorgBattleInputs{b,b,0}:BorgBattleInputs{}, {}}};
        return world.step_roster(pads,input,false,nullptr,{},nullptr,nullptr,origins);
    };
    const auto restart=[&](const BattleMvpConfig& c){
        view.reset_control_test_pose();return world.start(c);
    };
    check(restart(opt)&&step()&&!view.update(world,&error)&&error.find("tick zero")!=std::string::npos,
          "new view cannot enter a seeded round after tick zero");
    check(restart(opt)&&view.update(world,&error)&&step()&&step()&&!view.update(world,&error)&&
          error.find("consecutive")!=std::string::npos,"a missed pose cannot infer an opening idle clock");
    opt.opening_pose[1].idle_frame=116;
    check(restart(opt)&&!view.update(world,&error)&&error.find("bound idle period")!=std::string::npos,
          "the excluded end sample cannot seed an idle phase");

    opt.opening_pose[1].idle_frame=115;
    check(restart(opt)&&view.update(world,&error)&&view.update(world,&error),"last valid seed and same-tick publication");
    PoseProvider provider(view);
    check(step(true,&provider)&&view.update(world,&error)&&step(false,&provider)&&provider.accepted==1,
          "actual paid point crosses the idle loop seam");
    InstalledLaunchBasis basis;basis.load(body,false);
    const auto& spec=*opt.packages[1]->projectiles[0].placement_launch;
    const auto& actor=world.actors()[1];
    const auto expected=basis.sample(actor,spec,{0,1},1);
    const auto inclusive=basis.sample(actor,spec,{0,1},0);
    check(provider.sample.point==expected.point&&provider.sample.direction==expected.direction&&
          !near(provider.sample.point,inclusive.point),"seed 115 plus two visits wraps to frame 1, not the inclusive period's 0");

    check(restart(config),"restart restores the original scenario seed");
    auto moving=world.actors()[1];
    const auto art=body.visuals();
    NativeBattleMvpBorg sampled;
    check(sampled.load_package(config.packages[1],art.model,art.prefix,art.pose,art.motions,&error)&&sampled.update(moving,0,&error),
          "sample the seeded idle role before a later exit");
    BattleMvpVec initial{};
    check(sampled.bone_point(4,{},&initial),"opening bone point");
    moving.movement_speed=1;
    check(sampled.update(moving,1,&error),"leave idle on a walk sample");
    moving.movement_speed=0;
    check(sampled.update(moving,2,&error),"reenter idle after walk");
    BorgBattlePlacementLaunch point;
    point.point_bone=4;point.direction_bone=1;
    BattleMvpVec reentered{};
    check(sampled.bone_point(4,{},&reentered)&&reentered==basis.sample(moving,point,{0,1},0).point&&initial!=reentered,
          "ordinary idle reentry uses zero, not the opening phase");
    check(sampled.update(moving,0,&error)&&sampled.bone_point(4,{},&reentered)&&reentered==initial,
          "tick-zero restart returns the seeded sample");
    std::puts("package-opening-controls: seam restart reentry invalid-frame stale-view");
}

void installed_flat_pose(const char* root,const char* art,bool retarget_tau=false){
    const auto catalog=pc::scan_borg_packages(root);
    std::array<pc::BorgBattlePackageFiles,3> files;
    std::array<BorgBattleVisualAssets,3> visual;
    constexpr std::array ids{"gg4e08:000a","gg4e08:0107","gg4e08:0807"};
    std::string error;
    BattleMvpConfig c;
    c.declared_actors=3;c.teams_declared=true;c.teams={0,1,1};
    c.spawn={BattlePoint{150,300},BattlePoint{450,300},BattlePoint{360,190}};
    for(unsigned i=0;i<ids.size();++i){
        if(!pc::load_borg_battle_package(root,catalog,ids[i],"normal",&files[i],&error))check(false,error.c_str());
        visual[i]=files[i].visuals();c.packages[i]=files[i].definition;
    }
    auto opt=std::make_shared<BorgGameplayProfile>(*c.packages[1]);
    opt->ground_pose=BorgGroundPose{15.86f,40,10};
    opt->ground_legs={{14,15,16,-2,3,1,2,3},{17,18,19,-2,3,1,2,3}};
    opt->idle_wrap_end_exclusive=true;
    opt->area_receivers={{BorgAreaReceiverKind::Capsule,15,{0,-43,2},{0,5,-4},14,2},
                         {BorgAreaReceiverKind::Capsule,18,{0,-43,2},{0,5,-4},14,2}};
    auto& projectile=opt->projectiles[0];
    projectile.lifetime=9;
    projectile.placement_terminal_area=BorgPlacementTerminalArea{BorgPlacementAreaTrigger::Expiry,{0,3,32,0},4,1,0,0,{},true};
    if(retarget_tau)projectile.placement_terminal_area->queries=60; // bounded query witness, not the original terminal area
    c.packages[1]=opt;c.opening_pose[1]={0,9};
    check(borg_gameplay_profile_valid(*opt),"authored flat pose with unchanged paid launch descriptors");
    auto tau=std::make_shared<BorgGameplayProfile>(*c.packages[2]);
    // Same local centre and two different frame routes, on an actor that can jump.
    if(retarget_tau){
        tau->idle_joint_translation_scale=BorgIdleJointTranslationScale{{0,0},1,bits_to_f32(0x3F6C4A56u)};
        tau->idle_wrap_end_exclusive=true;
        tau->ground_pose=BorgGroundPose{8.53f,50,10};
        tau->ground_legs=opt->ground_legs;
        tau->area_receivers={{BorgAreaReceiverKind::Sphere,3,{0,10,0},{},60,2},
                             {BorgAreaReceiverKind::Sphere,0,{0,60,0},{},60,2,0.f}};
        // With this explicit seed, the live query visits 128/129 cross
        // the idle seam and then select the source receiver samples 25/26.
        c.opening_pose[2]={0,17};
    }else{
        tau->area_receivers={{BorgAreaReceiverKind::Sphere,0,{10,60,20},{},60,2},
                             {BorgAreaReceiverKind::Sphere,0,{10,60,20},{},60,2,16.f}};
        c.opening_pose[2].heading=16384;
    }
    c.packages[2]=tau;
    check(borg_gameplay_profile_valid(*tau),"authored collider root and logical bone zero in one package");

    NativeBattleMvpBorg unbound;
    const auto body=visual[1];
    auto bad=std::make_shared<BorgGameplayProfile>(*opt);
    std::swap(bad->ground_legs[1].knee,bad->ground_legs[1].foot);
    check(!unbound.load_package(bad,body.model,body.prefix,body.pose,body.motions,&error)&&
          error.find("exact terminal")!=std::string::npos,"foreign leg topology refused at rig binding");
    check(unbound.load_package(opt,body.model,body.prefix,body.pose,body.motions,&error)&&
          !unbound.update({},0,&error)&&error.find("round-bound")!=std::string::npos,
          "unscoped body update cannot seed pose velocity");
    if(retarget_tau){
        auto refused=std::make_shared<BorgGameplayProfile>(*tau);
        const auto& assets=visual[2];
        refused->idle_joint_translation_scale->joint=31;
        check(!unbound.load_package(refused,assets.model,assets.prefix,assets.pose,assets.motions,&error)&&
              error.find("outside the exact rig")!=std::string::npos,"retarget needs a bound logical joint");
        refused->idle_joint_translation_scale->joint=2;
        check(!unbound.load_package(refused,assets.model,assets.prefix,assets.pose,assets.motions,&error)&&
              error.find("active keyed XYZ")!=std::string::npos,"retarget cannot invent unkeyed translations");
    }

    auto low=stage_ground_fixture::triangle(0),high=low;
    for(auto& vertex:high.vertices){vertex[0]=-vertex[0];vertex[2]=-vertex[2];}
    Files terrain;
    terrain.test_floor=stage_ground_fixture::bytes({low,high});
    headless::Render backend;RenderEngine render(backend);
    NativeBattleMvpView view;
    if(!render.initialize({},nullptr,&error)||!view.load_packages(terrain,art,render,std::span(c.packages).first(3),visual,&error))
        check(false,error.c_str());

    struct Provider final:IBorgBattleOrigins {
        NativeBattleMvpView& view;
        explicit Provider(NativeBattleMvpView& v):view(v){}
        mutable u32 launch_tick=0;
        mutable unsigned launches=0;
        mutable std::array<u32,3> receive_tick{},receives{};
        mutable std::array<unsigned,3> denied{};
        bool stale=false;
        mutable BattleMvpPlacementLaunch launch{};
        mutable std::array<std::array<BattleMvpAreaReceiverPoints,2>,3> shapes{};
        bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{return false;}
        bool placement_launch(const BattleMvpPlacementQuery& q,BattleMvpPlacementLaunch* out)const override{
            check(!view.update(q.world(),nullptr),"a paid query cannot commit a pose mid-step");
            BattleMvpPlacementLaunch repeat{};
            check(q.owner()==1&&view.package_placement_launch(q,&launch)&&view.package_placement_launch(q,&repeat)&&
                  repeat.point==launch.point&&repeat.direction==launch.direction,"paid queries reuse one prior velocity");
            ++launches;launch_tick=q.world().tick();*out=launch;return true;
        }
        bool area_receivers(const BattleMvpAreaReceiverQuery& q,std::span<BattleMvpAreaReceiverPoints> out)const override{
            check(!view.update(q.world(),nullptr),"a receiving query cannot commit a pose mid-step");
            const auto seat=q.target();
            check(seat==1||seat==2,"authored pose receiver seat");
            if(stale){
                check(!view.package_area_receivers(q,out),"a collider root cannot stand in for an unavailable pose");
                ++denied[seat];
                return false;
            }
            auto& points=shapes[seat];
            auto repeat=points;
            check(out.size()==points.size()&&view.package_area_receivers(q,points)&&view.package_area_receivers(q,repeat),
                  "current authorized knee and collider-root queries");
            for(unsigned i=0;i<points.size();++i)
                check(points[i].first==repeat[i].first&&points[i].last==repeat[i].last,"receiving cannot advance the spring");
            std::copy(points.begin(),points.end(),out.begin());++receives[seat];receive_tick[seat]=q.world().tick();return true;
        }
    } provider(view);
    NativeBattleMvp world,foreign;
    std::array<GamePadState,3> pads{};
    std::array<BorgBattleInputs,3> inputs{};
    check(!world.start(c),"flat pose round requires an explicit stage provider");
    check(world.start(c,&view)&&world.step_roster(pads,inputs,false,&view)&&!view.update(world,&error),
          "view must observe the opted round's tick zero");
    check(world.start(c,&view)&&view.update(world,&error)&&foreign.start(c,&view)&&
          foreign.step_roster(pads,inputs,false,&view)&&!view.update(foreign,&error),"foreign round can't inherit the pose clock");
    check(!world.step_roster(pads,inputs,false)&&world.tick()==0,"a different floor provider cannot advance the round");
    check(!view.update_sources(world,{},&error),"ground pose isn't a borrowed source publication");
    BattleMvpVec low0{},high0{};
    check(view.package_body_bounds(world,1,&low0,&high0),"cold pose published");

    InstalledLaunchBasis reference;
    reference.load(files[1],false);
    InstalledLaunchBasis tau_air;
    if(retarget_tau)tau_air.load(files[2],false,2);
    f32 velocity=0;
    bool sampled_moving_root=false;
    unsigned tau_joined=0;
    for(unsigned n=0;n<=133;++n){
        if(n){
            pads[2].b=n==(retarget_tau?131u:125u);
            inputs[1]=(n==117||n==122)?BorgBattleInputs{BorgBattleInputs::b,BorgBattleInputs::b,0}:BorgBattleInputs{};
            check(world.step_roster(pads,inputs,false,&view,{},nullptr,nullptr,&provider),"run the live flat pose round");
        }
        const auto& actor=world.actors()[1];
        check(actor.grounded&&actor.position==BattleMvpVec{450,0,300},"pose never writes the actor root or support");
        const auto& rig=reference.scene.rig();
        const auto local=reference.local_pose((n+9)%116);
        CharacterPoseFrame frame;CharacterWorldPose expected;
        check(character_pose_initial_frame(rig,mat4_translation(actor.position.data()),&frame,&error)&&
              borg_flat_ground_pose(*opt->ground_pose,opt->ground_legs,rig,local,frame,true,view,velocity,&expected,&velocity,&error),
              "separate uncommitted numeric pose");
        if(n&&provider.receive_tick[1]==n){
            for(unsigned i=0;i<opt->area_receivers.size();++i){
                const auto& r=opt->area_receivers[i];const auto& knee=expected.matrices[r.bone];
                check(provider.shapes[1][i].first==battle_ground_ik_detail::point(knee,r.first)&&
                      provider.shapes[1][i].last==battle_ground_ik_detail::point(knee,r.last),"actual published receivers take solved knees");
            }
        }
        if(n&&provider.receive_tick[2]==n){
            const auto& tau_actor=world.actors()[2];
            const auto& logical=provider.shapes[2][0].first;
            const auto& special=provider.shapes[2][1].first;
            const auto& p=tau_actor.position;
            if(retarget_tau){
                check(tau_actor.facing==BattlePoint{0,1}&&special==BattleMvpVec{p[0],p[1]+60,p[2]},
                      "the idle scale cannot move the separate collider root");
                if(n==128||n==129){
                    const auto source=n==128?std::array{0x43B4441Eu,0x42D57998u,0x433BDF35u}:
                                             std::array{0x43B4441Fu,0x42D5880Au,0x433BD75Fu};
                    const auto target=std::bit_cast<BattleMvpVec>(source);
                    const auto delta=std::hypot(logical[0]-target[0],logical[1]-target[1],logical[2]-target[2]);
                    std::printf("native-tau-current: %u %u",n,(n+17)%120);
                    for(const auto& point:{logical,special})for(auto v:point)std::printf(" %08X",f32_to_bits(v));
                    std::printf(" %.9f\n",delta);
                    check(tau_actor.grounded&&p==BattleMvpVec{360,0,190}&&delta<.00005f,
                          "live Tau receiver at resolved frame 25/26 matches the source centre without moving its root");
                    ++tau_joined;
                }
                if(n==131){
                    const auto air=tau_air.world_pose(tau_actor,tau_actor.facing,tau_air.local_pose(0));
                    check(!tau_actor.grounded&&p[1]>0&&logical==battle_ground_ik_detail::point(air.matrices[3],{0,10,0}),
                          "an airborne query uses the unscaled air clip immediately");
                    sampled_moving_root=true;
                }
            }else{
                check(tau_actor.facing==BattlePoint{1,0}&&near(logical,{p[0]+20,p[1]+60,p[2]-10})&&
                       near(special,{logical[0],logical[1]+16,logical[2]}),"separate root follows current heading and shifts only world Y");
                sampled_moving_root|=!tau_actor.grounded&&p[1]>0;
            }
        }
        if(n==118||n==123){
            const auto& spec=n==118?*projectile.placement_launch:*projectile.placement_launch_even;
            BattleMvpPlacementLaunch launch;
            check(provider.launch_tick==n&&native_borg_placement_launch_from_pose(rig,expected,spec,&launch)&&
                  provider.launch.point==launch.point&&provider.launch.direction==launch.direction,
                  "live paid marker takes the same opt-in shared pose");
            // Warm installed projections in the prior source-ground-spring receipt.
            const auto projected=n==118?std::array{0x43CCD71Eu,0x43140C8Fu,0x4395926Eu}:
                                        std::array{0x43F7AAFBu,0x43110960u,0x439B0DF6u};
            check(std::bit_cast<std::array<u32,3>>(launch.point)==projected,
                  "the actual paid point matches the qualified warmed projection");
            std::printf("native-flat-pose-paid: %u",n-116);
            for(const auto& triple:{launch.point,launch.direction})
                for(f32 f:triple)std::printf(" %08X",std::bit_cast<u32>(f));
            std::putchar('\n');
        }
        BattleMvpVec low1{},high1{},low2{},high2{};
        check(view.update(world,&error)&&view.package_body_bounds(world,1,&low1,&high1)&&
              view.update(world,&error)&&view.package_body_bounds(world,1,&low2,&high2)&&low1==low2&&high1==high2,
              "same-tick republish is numerically stable");
    }
    check(provider.launches==2&&provider.receives[1]>=4&&provider.receives[2]==provider.receives[1]&&
          sampled_moving_root&&!world.hits()&&tau_joined==(retarget_tau?2u:0u),"bounded knee and moving root publication without a hit claim");
    check(world.step_roster(pads,inputs,false,&view,{},nullptr,nullptr,&provider),"skip a publication during a live area");
    provider.stale=true;
    check(world.step_roster(pads,inputs,false,&view,{},nullptr,nullptr,&provider)&&provider.denied[1]&&provider.denied[2],
          "live area cannot query either route from a stale view");
    BattleMvpVec low1{},high1{};
    check(world.start(c,&view)&&view.update(world,&error)&&view.package_body_bounds(world,1,&low1,&high1)&&
          low0==low1&&high0==high1,"restart resets pose velocity and phase in the same view");
    check(world.step_roster(pads,inputs,false,&view)&&world.step_roster(pads,inputs,false,&view)&&
          !view.update(world,&error)&&!view.package_body_bounds(world,1,&low1,&high1),
          "a missed publication cannot be skipped or exposed as current bounds");
    render.shutdown();
    std::puts("Native flat pose: scope repeat restart paid markers and live receivers PASS");
    if(retarget_tau)std::puts("Native idle scale: live Tau frame 25/26 receivers and unscaled air PASS");
}

void installed_retained_pose(const char* root,const char* art){
    const auto catalog=pc::scan_borg_packages(root);
    std::array<pc::BorgBattlePackageFiles,2> pkg;
    std::string error;
    check(pc::load_borg_battle_package(root,catalog,"gg4e08:0107","normal",&pkg[0],&error)&&
          pc::load_borg_battle_package(root,catalog,"gg4e08:0807","normal",&pkg[1],&error),
          "installed normal bodies for authored retention witness");
    const std::array visual{pkg[0].visuals(),pkg[1].visuals()};
    static constexpr std::array ground_bones{1u,16u,19u};
    constexpr BorgGroundPose spring{15.86f,40,10};
    using GroundMatrices=std::array<Mat4,ground_bones.size()>;
    struct Frame {
        BattleMvpVec position{},low{},high{};
        BattlePoint facing{};
        std::array<BattleMvpAreaReceiverPoints,2> points{};
        GroundMatrices published{};
        std::optional<GroundMatrices> queried_pose;
        std::optional<BattleLandingProgramSample> sample;
        std::optional<BorgGroundPosePublication> spring;
        std::optional<BattleMvpAreaLandingHeights> landing_pose;
        BattleMvpVec landing_root{};
        BattlePoint landing_facing{},landing_prior_facing{},receiving_facing{},aim{};
        bool received=false,grounded=false;
    };
    struct Trace {
        std::vector<Frame> frames;
        unsigned hit=0,handoff=0,first_query=0,landing_queries=0,landing_samples=0;
        unsigned recovery_samples=0,recovery_denied=0;
        unsigned complete=0,released_input=0,marked_poses=0;
        bool preceding_cache_applied=false;
        u16 handoff_why=0;
        BattleMvpVec attempted{},area_centre{};
        BattleMvpPlacementLaunch paid{};
    };
    struct RecoveryTrial {
        u16 last=30;
        unsigned deny_sample=0;
        bool look=true,flat=false,damped=false;
        std::optional<f32> turn_rate{};
        bool deny_landing=false;
    };
    const auto run=[&](u8 ticks,bool skip_capture=false,bool landing=false,unsigned skip_view_at=0,
                       bool recovery=false,bool scaled_idle=false,std::optional<RecoveryTrial> trial={}){
        Trace out;
        out.frames.resize(trial?72:41);
        const bool look=trial&&trial->look;
        auto profile=std::make_shared<BorgGameplayProfile>(*pkg[0].definition);
        if(scaled_idle)profile->idle_joint_translation_scale=BorgIdleJointTranslationScale{{0,0},1,.5f};
        if(landing)profile->area_reaction_landing=BorgAreaReactionLanding{12,{16,19},0,0,1};
        if(recovery)
            profile->area_reaction_recovery=BorgAreaReactionRecovery{{{{{0,0},5,9},{{0,0},10,15},{{0,0},20,30}}},23,25};
        auto opponent=pkg[1].definition;
        if(trial){
            check(landing&&recovery,"installed trial owns an exact landing and recovery program");
            profile->area_reaction_recovery->windows[2].last=trial->last;
            if(trial->flat){
                profile->ground_pose=spring;
                profile->ground_legs={{14,15,16,-2,3,1,2,3},{17,18,19,-2,3,1,2,3}};
                profile->ground_pose_recovery_clip_exclusive=true;
            }
            if(trial->damped)profile->ground_pose_reaction_damping=.8f;
            if(trial->turn_rate)profile->area_reaction_heading=BorgAreaReactionHeading{116,*trial->turn_rate};
        }
        if(look){
            profile->pose_look=BattlePoseLookSpec{12,3,{20480,-20480,-8192,8192,14336,-14336,-8192,2048}};
            profile->pose_look_recovery_tail_reset=true;
            auto target=std::make_shared<BorgGameplayProfile>(*opponent);
            target->area_receivers={{BorgAreaReceiverKind::Sphere,3,{0,70,0},{},10,0}};
            target->pose_look_anchor=0;
            opponent=target;
        }
        profile->area_receivers={{BorgAreaReceiverKind::Capsule,4,{3,0,-2},{1,24,2},14,2},
                                 {BorgAreaReceiverKind::Sphere,0,{0,80,0},{},14,2,3.f}};
        auto& p=profile->projectiles[0];
        p.lifetime=9;
        p.placement_terminal_area=BorgPlacementTerminalArea{BorgPlacementAreaTrigger::Expiry,{100,1,150,0},
              30,11,0,0,{4,0},true,BorgPlacementAreaReaction{20,45,landing?.25f:1.f,2,landing?40.f:30.f,ticks}};
        if(trial)p.placement_terminal_area->queries=60; // witness the still-live pre-pair terminal pose query
        Files files;
        auto low=stage_ground_fixture::triangle(0),high=low;
        for(auto& vertex:high.vertices){vertex[0]=-vertex[0];vertex[2]=-vertex[2];}
        files.test_floor=stage_ground_fixture::bytes({low,high});
        headless::Render backend;RenderEngine render(backend);
        NativeBattleMvpView view;NativeBattleMvp world;
        BattleMvpConfig c;
        c.packages={profile,opponent};c.spawn={BattlePoint{0,300},BattlePoint{0,620}};
        if(!render.initialize({},nullptr,&error)||!view.load_packages(files,art,render,std::span(c.packages).first(2),visual,&error)||
           !world.start(c,&view)||!view.update(world,&error))check(false,error.c_str());
        check(world.has_area_pose_retention()==bool(ticks),"author retains only by explicit duration");
        check(view.package_body_bounds(world,0,&out.frames[0].low,&out.frames[0].high),"tick zero hit-visit baseline");
        out.frames[0].facing=world.actors()[0].facing;
        const auto capture_ground=[&](Frame& row){
            row.sample=world.actors()[0].package_recovery_sample;
            row.spring=view.package_ground_pose_publication(world,0);
            check(bool(row.spring)==bool(profile->ground_pose),"only a bound pose publishes spring terms");
            for(unsigned i=0;i<ground_bones.size();++i)
                check(view.package_pose_matrix(world,0,ground_bones[i],&row.published[i]),"copy current bound ground joints");
        };
        if(trial)capture_ground(out.frames[0]);
        struct Origins final:IBorgBattleOrigins {
            NativeBattleMvpView& view;
            Trace& trace;
            unsigned deny_sample=0;
            bool capture_poses=false,deny_landing=false;
            Origins(NativeBattleMvpView& v,Trace& t,unsigned deny,bool capture,bool deny_floor):
                view(v),trace(t),deny_sample(deny),capture_poses(capture),deny_landing(deny_floor){}
            bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{return false;}
            bool placement_launch(const BattleMvpPlacementQuery& q,BattleMvpPlacementLaunch* out)const override{
                if(!view.package_placement_launch(q,out))return false;
                trace.paid=*out;
                return true;
            }
            bool area_receivers(const BattleMvpAreaReceiverQuery& q,std::span<BattleMvpAreaReceiverPoints> out)const override{
                if(q.target()==1&&q.world().config().packages[1]->pose_look_anchor)
                    return view.package_area_receivers(q,out);
                check(q.target()==0&&out.size()==2,"one authored self receiver");
                auto& row=trace.frames.at(q.world().tick());
                row.receiving_facing=q.world().actors()[0].facing;
                CharacterWorldPose pose;
                if(!view.package_area_receivers(q,out,capture_poses?&pose:nullptr))return false;
                if(capture_poses){
                    check(pose.matrices.size()>ground_bones.back(),"query has the bound pose matrices");
                    auto& selected=row.queried_pose.emplace();
                    for(unsigned i=0;i<ground_bones.size();++i)selected[i]=pose.matrices[ground_bones[i]];
                }
                std::copy(out.begin(),out.end(),row.points.begin());
                std::array<BattleMvpAreaReceiverPoints,2> repeat{};
                check(view.package_area_receivers(q,repeat)&&repeat[0].first==row.points[0].first&&
                      repeat[0].last==row.points[0].last&&repeat[1].first==row.points[1].first,
                      "repeated receiving queries cannot advance the retained pose");
                row.received=true;
                return true;
            }
            bool area_landing_heights(const BattleMvpAreaLandingQuery& q,BattleMvpAreaLandingHeights* out)const override{
                if(!trace.first_query)trace.first_query=q.world().tick();
                ++trace.landing_queries;trace.attempted=q.attempted();
                if(!view.package_area_landing_heights(q,out))return false;
                ++trace.landing_samples;
                auto& row=trace.frames.at(q.world().tick());
                row.landing_pose=*out;row.landing_root=q.attempted();
                row.landing_facing=q.facing();row.landing_prior_facing=q.world().actors()[0].facing;
                BattleMvpAreaLandingHeights repeat;
                std::string error;
                check(q.seat()==0&&view.package_area_landing_heights(q,&repeat)&&
                      repeat.bone_one_y==out->bone_one_y&&repeat.body_probe_y==out->body_probe_y&&repeat.feet_y==out->feet_y&&
                       q.world().actors()[0].facing==row.landing_prior_facing&&
                       !view.update(q.world(),&error),"exact current landing pose cannot advance heading or republish the view");
                return !deny_landing;
            }
            bool area_recovery_pose_ready(const BattleMvpAreaRecoveryQuery& q)const override{
                if(!view.package_area_recovery_pose_ready(q))return false;
                std::string error;
                ++trace.recovery_samples;
                check(q.seat()==0&&view.package_area_recovery_pose_ready(q)&&!view.update(q.world(),&error),
                      "the bound recovery sample is repeatable but cannot advance or republish its view");
                return trace.recovery_samples!=deny_sample;
            }
        } origins(view,out,trial?trial->deny_sample:0,bool(trial),trial&&trial->deny_landing);
        for(unsigned n=1;n<out.frames.size();++n){
            const bool try_recovery=trial&&!trial->deny_sample&&world.actors()[0].package_recovery_sample&&!out.complete;
            const bool try_fresh=trial&&out.complete&&n==out.complete+1;
            const std::array<BorgBattleInputs,2> input{{n==1||try_recovery||try_fresh?BorgBattleInputs{BorgBattleInputs::b,BorgBattleInputs::b,0}:
                                                             BorgBattleInputs{}, {}}};
             NativeBorgMovementFrame camera;
             check(native_borg_movement_frame(n&1?BattlePoint{1,0}:BattlePoint{0,1},&camera),"alternating camera");
             check(world.step({},false,&view,nullptr,trial&&trial->turn_rate?&camera:nullptr,nullptr,input,&origins),
                   "run authored reaction with live views");
            const auto& actor=world.actors()[0];
            auto& row=out.frames[n];
             row.position=actor.position;row.facing=actor.facing;row.grounded=actor.grounded;row.aim=actor.aim_facing;
            for(const auto& e:world.package_events()){
                 if(e.kind==Event::PlacementAreaReactionQueued&&e.recipient==0){
                     out.hit=n;
                     const auto& shots=world.projectiles();
                     const auto area=std::find_if(shots.begin(),shots.end(),[&](const auto& s){return s.id==e.object;});
                     check(area!=shots.end(),"the accepted area supplies the bearing origin");
                     out.area_centre=area->position;
                 }
                if(e.kind==Event::PlacementAreaReactionHandoff&&e.recipient==0){out.handoff=n;out.handoff_why=e.value;}
                 if(e.kind==Event::PlacementAreaRecoveryHandoff&&e.recipient==0&&e.value==u16(BattleAreaRecoveryHandoff::Pose))
                     out.recovery_denied=n;
                 if(e.kind==Event::PlacementAreaRecoveryPhase&&e.recipient==0&&e.value==u16(BattleLandingPhase::Complete))
                     out.complete=n;
                 if(e.kind==Event::PlacementAreaRecoveryPose&&e.recipient==0)out.marked_poses|=e.value;
                 if(e.kind==Event::Started&&e.actor==0){
                     check(!try_recovery,"the terminal sample still owns input after releasing the look tail");
                     if(try_fresh)out.released_input=n;
                 }
             }
            check(bool(world.area_retained_pose(0))==(ticks&&out.hit&&!out.handoff&&n-out.hit<=ticks),
                  "logical-pose lease owns its own length and ends on flight handoff");
             if(skip_capture&&n==out.hit)continue;
            if(n==skip_view_at)continue;
              if(out.handoff==n&&landing&&!skip_view_at&&out.recovery_denied!=n&&!(trial&&trial->deny_landing))
                 check(actor.position==BattleMvpVec{out.attempted[0],0,out.attempted[2]}&&actor.action==BattleMvpAction::Land&&
                       actor.landing_ticks==(recovery?0u:BattleMvpActor::landing_duration)&&
                       bool(actor.package_recovery_sample)==recovery,"installed rig admits X/Z and snaps to native standing height");
            if(skip_capture&&out.hit&&n==out.hit+1){
                check(!actor.grounded&&actor.position!=out.frames[out.hit].position&&
                      !row.received&&!view.update(world,&error)&&error.find("consecutive")!=std::string::npos&&
                      !view.package_body_bounds(world,0,&row.low,&row.high),
                      "missing the hit publication does not stop admitted movement but refuses held rendering and receiving");
                render.shutdown();
                return out;
            }
            if(!view.update(world,&error))check(false,error.c_str());
            if(trial){
                capture_ground(row);
                if(row.sample)check(row.queried_pose&&*row.queried_pose==row.published,
                      "ordinary receiver query and completed view use the same exclusive clip geometry");
                if(out.complete==n)
                    check(row.sample&&row.sample->frame()==trial->last&&out.marked_poses==3,
                          "the exact terminal sample stays published after both pose markers");
            }
            check(view.package_body_bounds(world,0,&row.low,&row.high),"current retained or animated render bounds");
            BattleMvpVec twice_low{},twice_high{};
            check(view.update(world,&error)&&view.package_body_bounds(world,0,&twice_low,&twice_high)&&
                  twice_low==row.low&&twice_high==row.high,"same-tick publication does not consume retention");
             if(trial)check(view.package_ground_pose_publication(world,0)==row.spring,
                            "same-tick repeat does not advance the published spring");
             check(world.actors()[0].facing==row.facing,"same-tick publication cannot update the body turn");
            if(look){
                const auto cache=view.package_look_publication(world,0);
                const bool active=out.hit&&!out.complete&&!out.recovery_denied&&
                    (!out.handoff||out.handoff_why==u16(BattleAreaReactionHandoff::PoseFloor));
                check(cache&&cache->tail_reset==active&&world.area_look_tail_reset_active(0)==active&&
                      cache->reset==(out.hit==n)&&cache->applied==(out.hit==n?std::array<s16,2>{}:cache->inlet),
                      "the tail lifetime reaches actual publication without re-clearing the composed pose");
                out.preceding_cache_applied|=active&&n>out.hit&&cache->applied!=std::array<s16,2>{};
                if(try_fresh)check(!cache->tail_reset,"a first standing pose cannot inherit a completed look-tail reset");
            }
            if(row.received)check(near(row.points[1].first,{row.position[0],row.position[1]+83,row.position[2]}),
                                  "separate receiver root follows the current actor independently of retention");
            if(try_fresh)break;
        }
        check(out.hit&&out.handoff>out.hit+5&&world.hits()==1&&world.actors()[0].health==unsigned(profile->health)-4u&&
              world.actors()[1].health==pkg[1].definition->health,"same accepted HP and ordinary motor handoff");
        if(ticks){
            NativeBattleMvp foreign;
            check(foreign.start(c,&view),"declare a matching body in a separate round");
            if(look)
                check(!foreign.step({},false,&view)&&!view.package_look_publication(foreign,0),
                      "a foreign look round refuses the step before it can borrow any publication");
            else
                check(foreign.step({},false,&view)&&!view.update(foreign,&error),
                      "a matching body in a foreign round cannot borrow publication");
            BattleMvpVec begin_low{},begin_high{};
            check(world.start(c,&view)&&view.update(world,&error)&&view.package_body_bounds(world,0,&begin_low,&begin_high)&&
                  begin_low==out.frames[0].low&&begin_high==out.frames[0].high,"restart invalidates retained state and clocks");
        }
        render.shutdown();
        return out;
    };
    const auto baseline=run(0);
    for(const auto ticks:{u8(4),kBorgAreaRetainedPoseMax}){
        const auto held=run(ticks);
        check(held.hit==baseline.hit&&held.handoff==baseline.handoff,"retained pose is not a movement clock");
        const auto& hit=held.frames[held.hit];
        check(hit.received,"capture-bound hit got an actual current receiving sample");
        bool differs=false;
        for(unsigned n=held.hit;n<held.frames.size();++n){
            const auto& a=held.frames[n];const auto& b=baseline.frames[n];
            check(a.position==b.position&&a.grounded==b.grounded&&a.facing==b.facing&&a.received==b.received,
                  "retention cannot change root, grounding, heading or admission schedule");
            if(n>held.hit&&n-held.hit<=ticks&&n<held.handoff){
                auto carry=[&](BattleMvpVec point){
                    for(unsigned k=0;k<3;++k)point[k]+=a.position[k]-hit.position[k];
                    return point;
                };
                check(a.received&&near(a.points[0].first,carry(hit.points[0].first))&&
                      near(a.points[0].last,carry(hit.points[0].last))&&near(a.low,carry(hit.low))&&near(a.high,carry(hit.high)),
                      "receivers and rendered body use the retained local sample at the current root");
                differs|=!near(a.points[0].first,b.points[0].first);
            }else{
                check(a.low==b.low&&a.high==b.high&&(!a.received||
                      (a.points[0].first==b.points[0].first&&a.points[0].last==b.points[0].last)),
                      "handoff or timer expiry resumes the current animation clock, not its opening sample");
            }
        }
        check(differs,"retained sample differs from the live control");
    }
    (void)run(4,true);
    const auto scaled_idle=run(4,false,false,0,false,true);
    const auto& captured=scaled_idle.frames[scaled_idle.hit];
    check(scaled_idle.hit==baseline.hit&&captured.received&&
          std::abs(captured.points[0].first[1]-baseline.frames[baseline.hit].points[0].first[1])>30,
          "hit visit captures the actually scaled local sample");
    for(unsigned n=scaled_idle.hit+1;n<=scaled_idle.hit+4;++n){
        const auto& row=scaled_idle.frames[n];
        auto point=captured.points[0].first,high=captured.high;
        for(unsigned k=0;k<3;++k){
            const auto delta=row.position[k]-captured.position[k];
            point[k]+=delta;high[k]+=delta;
        }
        check(row.received&&near(point,row.points[0].first)&&near(high,row.high),
              "retained pose drives receivers and rendering without applying the idle scale twice");
    }
    std::puts("Native retained local pose: moving root, receivers/render, clock, expiry, handoff, stale view and restart PASS");
    const auto landed=run(0,false,true);
    check(landed.handoff_why==u16(BattleAreaReactionHandoff::PoseFloor)&&
          landed.landing_queries&&landed.landing_samples==landed.landing_queries,
          "explicit landing uses exact current joints from the installed rig");
    const auto held_landing=run(kBorgAreaRetainedPoseMax,false,true);
    check(held_landing.handoff_why==u16(BattleAreaReactionHandoff::PoseFloor)&&held_landing.landing_samples&&
          held_landing.landing_samples==held_landing.landing_queries,
          "landing can sample the held local pose before handing ownership back");
    const auto stale=run(0,false,true,landed.first_query-1);
    check(stale.handoff_why==u16(BattleAreaReactionHandoff::Pose)&&stale.landing_queries==1&&!stale.landing_samples&&
          stale.frames[stale.handoff].position!=stale.attempted,
          "a stale installed view cannot supply speculative landing geometry");
    std::puts("Native pose-floor landing: live/retained rig, stable sample, native snap and stale refusal PASS");
    const auto program=run(0,false,true,0,true);
    check(program.handoff==landed.handoff&&program.recovery_samples>5&&!program.recovery_denied,
          "installed rig accepts the exact authored recovery samples after landing");
    const auto stale_program=run(0,false,true,landed.handoff,true);
    check(stale_program.handoff==landed.handoff&&stale_program.recovery_samples==1&&
          stale_program.recovery_denied==landed.handoff+1,"a stale installed view cannot consume a recovery sample");
    std::puts("Native recovery sample: exact bound rig, repeatable and stale refusal PASS");
    const auto look=run(4,false,true,0,true,false,RecoveryTrial{});
    const auto longer=run(4,false,true,0,true,false,RecoveryTrial{36,0});
    check(look.hit==program.hit&&look.handoff==program.handoff&&look.complete&&
          longer.handoff==look.handoff&&longer.complete==look.complete+6&&
          look.released_input==look.complete+1&&longer.released_input==longer.complete+1&&
          look.preceding_cache_applied&&longer.preceding_cache_applied,
          "live look follows two authored program lengths while the composed pose still carries its inlet");
    for(unsigned i=0;i<program.frames.size()&&i<=look.complete;++i)
        check(look.frames[i].position==program.frames[i].position&&look.frames[i].facing==program.frames[i].facing&&
              look.frames[i].grounded==program.frames[i].grounded,"recurring look does not own contact, heading or travel");
    for(unsigned denial:{1u,2u}){
        const auto refused=run(0,false,true,0,true,false,RecoveryTrial{30,denial});
        check(refused.handoff==program.handoff&&refused.recovery_denied==refused.handoff+denial-1&&
              refused.recovery_samples==denial&&!refused.complete,"refused entry or later sample cannot leak a recurring tail");
    }
    std::printf("Native recurring look: landing %u, release %u/%u, terminal input closed, refusals PASS\n",
                look.handoff,look.complete,longer.complete);
    const auto zero_inlet_standing=[&](const Frame& direct,const Frame& projected){
        check(direct.grounded&&projected.grounded&&direct.position==projected.position&&
              direct.position[1]==0&&!direct.sample&&!projected.sample,"standing reference owns the same flat root");
        BattleGroundSpringContacts contacts;
        for(unsigned i=1;i<ground_bones.size();++i){
            const auto foot=direct.published[i].at(1,3),lift=f32(spring.clearance-foot);
            if(f32(foot-spring.clearance)<=spring.query_band&&lift>=-spring.max_drop)contacts.accept(lift);
        }
        BattleGroundSpringStep expected;
        check(battle_ground_spring_step(contacts,0,direct.published[0].at(1,3),1,spring.max_drop,.125f,3,.25f,&expected)&&
              projected.published[0].at(1,3)==expected.adjusted_y,"standing resumes from a zero spring inlet");
        return expected.velocity!=0;
    };
    bool resumed_nonzero=false;
    for(unsigned denial:{0u,1u,2u}){
        const auto direct=run(0,false,true,0,true,false,RecoveryTrial{30,denial,false,false});
        const auto flat=run(0,false,true,0,true,false,RecoveryTrial{30,denial,false,true});
        check(flat.frames[0].published!=direct.frames[0].published&&flat.hit==direct.hit&&flat.handoff==direct.handoff&&
              flat.recovery_denied==direct.recovery_denied&&flat.complete==direct.complete,
              "the opt-in uses a real standing spring but does not own the recovery schedule");
        if(denial){
            check(flat.recovery_denied==flat.handoff+denial-1&&!flat.complete,"the refused sample is not published");
            resumed_nonzero|=zero_inlet_standing(direct.frames[direct.recovery_denied],flat.frames[flat.recovery_denied]);
            continue;
        }
        check(flat.complete&&flat.released_input==flat.complete+1,"terminal clip stays input-exclusive");
        for(unsigned n=flat.handoff;n<=flat.complete;++n){
            const auto& a=flat.frames[n];const auto& b=direct.frames[n];
            check(a.sample&&a.sample==b.sample&&a.published==b.published&&a.queried_pose==b.queried_pose&&
                  a.position==b.position&&a.facing==b.facing,
                  "spring and leg solve do not alter any accepted clip pose or its receiver sample");
        }
        resumed_nonzero|=zero_inlet_standing(direct.frames[flat.complete+1],flat.frames[flat.complete+1]);
    }
    const auto joined_look=run(4,false,true,0,true,false,RecoveryTrial{30,0,true,true});
    check(resumed_nonzero&&joined_look.handoff==look.handoff&&joined_look.complete==look.complete&&
          joined_look.released_input==look.released_input&&joined_look.preceding_cache_applied,
          "live standing, clip and look-tail ownership coexist without taking over movement or input");
    std::printf("Native clip-exclusive ground pose: entry %u, terminal %u, standing %u, refusals and look PASS\n",
                joined_look.handoff,joined_look.complete,joined_look.released_input);
    const auto plain=run(4,false,true,0,true,false,RecoveryTrial{30,0,false,true,false});
    const auto damped=run(4,false,true,0,true,false,RecoveryTrial{30,0,false,true,true});
    const auto hit=damped.hit,land=damped.handoff;
    check(plain.hit==hit&&plain.handoff==land&&plain.complete==damped.complete&&
          plain.paid.point==damped.paid.point&&plain.paid.direction==damped.paid.direction&&
          damped.frames[hit].queried_pose&&plain.frames[hit].queried_pose==damped.frames[hit].queried_pose&&
          damped.frames[hit-1].spring->velocity!=0,
          "nonzero standing velocity is present on the actual hit, without changing the paid or pre-pair pose");
    const auto y=[](const GroundMatrices& m){return m.front().at(1,3);};
    check(y(damped.frames[hit].published)!=y(*damped.frames[hit].queried_pose),
          "accepted hit can publish a distinct damped pose after the ordinary query");
    for(unsigned n=hit;n<land;++n){
        const auto& a=damped.frames[n];const auto& b=plain.frames[n];
        const auto prior=damped.frames[n-1].spring->velocity;
        check(a.spring&&a.spring->inlet==prior&&f32_to_bits(a.spring->velocity)==f32_to_bits(f32(prior*.8f))&&
              a.position==b.position&&a.facing==b.facing&&a.grounded==b.grounded,
              "one binary32 decay per actual publication, independent of body motion");
        if(n>hit){
            check(a.queried_pose&&*a.queried_pose==a.published&&
                  std::abs(y(a.published)-y(b.published)-a.spring->velocity)<.00008f,
                  "read-only current receiving pose adds the damped velocity to current local Y");
        }
    }
    const auto landing_shift=f32(damped.frames[land-1].spring->velocity*.8f);
    unsigned observed_landings=0;
    for(unsigned n=hit+1;n<=land;++n){
        const auto& a=damped.frames[n];const auto& b=plain.frames[n];
        check(a.landing_pose.has_value()==b.landing_pose.has_value(),"same candidate clearance query schedule");
        if(!a.landing_pose)continue;
        ++observed_landings;
        const auto shift=f32(damped.frames[n-1].spring->velocity*.8f);
        check(a.landing_root==b.landing_root&&shift!=0,"same speculative root carries an independent nonzero term");
        for(unsigned k=0;k<2;++k){
            const auto y0=k?b.landing_pose->body_probe_y:b.landing_pose->bone_one_y;
            const auto y1=k?a.landing_pose->body_probe_y:a.landing_pose->bone_one_y;
            check(std::abs((y1-y0)-shift)<.00008f,"landing heights see the same damped pose");
            check(std::abs(a.landing_pose->feet_y[k]-b.landing_pose->feet_y[k]-shift)<.00008f,
                  "landing foot probe uses the candidate pose, not the standing solve");
        }
    }
    check(observed_landings&&observed_landings==plain.landing_queries&&observed_landings==damped.landing_queries,
          "every attempted landing, not just the accepted one, used the read-only spring");
    for(unsigned n=land;n<=damped.complete;++n)
        check(damped.frames[n].spring->velocity==0&&damped.frames[n].published==plain.frames[n].published,
              "a nonzero incoming damping term does not leak through the exclusive recovery clip");
    check(damped.frames[damped.complete+1].spring->inlet==0&&damped.released_input==damped.complete+1,
          "ordinary standing gets the clip's zero velocity, independent of fresh action admission");
    const auto with_look=run(4,false,true,0,true,false,RecoveryTrial{30,0,true,true,true});
    check(with_look.handoff==land&&with_look.complete==damped.complete&&with_look.preceding_cache_applied,
          "reacting spring, exclusive clip and recurring look remain separate");
    std::printf("Native damped pose: ticks %u–%u, %u landing queries, final shift %.6f Y, clip clears velocity PASS\n",
                hit,land-1,observed_landings,landing_shift);

    const auto slow=run(4,false,true,0,true,false,RecoveryTrial{30,0,false,true,false,.75f});
    const auto fast=run(4,false,true,0,true,false,RecoveryTrial{30,0,false,true,false,2.f});
    const auto refused=run(4,false,true,0,true,false,RecoveryTrial{30,0,false,true,false,2.f,true});
    for(const auto& [turning,pose_rate]:{std::pair{&slow,.75f},std::pair{&fast,2.f}}){
        const auto& t=*turning;
        check(t.hit==hit&&t.handoff==land&&t.complete==plain.complete&&t.area_centre==plain.area_centre&&
              t.paid.point==plain.paid.point&&t.paid.direction==plain.paid.direction,
              "body turn cannot choose or re-aim the paid launch, hit, landing or recovery");
        const auto& a=t.frames[hit];
        const auto& b=plain.frames[hit];
        check(a.queried_pose==b.queried_pose&&a.receiving_facing==b.receiving_facing&&a.published!=b.published,
              "the turn starts only in the late hit pose after frozen receiving");
        const BattlePoint radial{a.position[0]-t.area_centre[0],a.position[2]-t.area_centre[2]};
        const auto axis=native_borg_direction({0,0},radial);
        s16 yaw=0,initial=0;
        CharacterMovementTurn expected;
        check(source_heading_s16(axis.x,axis.z,&yaw)&&
              source_heading_s16(a.receiving_facing.x,a.receiving_facing.z,&initial)&&
              battle_reaction_heading_begin(initial,yaw,116,&expected)&&expected.delta5aa,
              "witness requires a nonzero signed span from actual contact bearing");
        unsigned probes=0;
        for(unsigned n=hit;n<=t.complete;++n){
            if(n<=land){
                bool completed=false;
                check(character_movement_turn_step(expected,pose_rate,&expected,&completed),"portable turn progress");
            }
            BattlePoint facing;
            source_heading_xz(expected.body72,&facing.x,&facing.z);
            const auto& row=t.frames[n];
            check(std::hypot(row.facing.x-facing.x,row.facing.z-facing.z)<.000001f&&
                  row.position==plain.frames[n].position&&row.grounded==plain.frames[n].grounded&&
                  row.aim==plain.frames[n].aim,
                  "authored body turn matches one step per visit and never steers flight, slide or aim");
            if(n>hit)check(row.receiving_facing==row.facing&&row.queried_pose==row.published,
                           "held and live receiving/render poses use the same committed heading");
            if(row.landing_pose){
                ++probes;
                check(row.landing_prior_facing==t.frames[n-1].facing&&row.landing_facing==row.facing&&
                      row.landing_facing!=row.landing_prior_facing&&row.landing_root==plain.frames[n].landing_root,
                      "landing sees the candidate body heading before any commit");
            }
        }
        check(probes&&probes==t.landing_queries,"each actual landing probe was checked");
    }
    const auto& rejected=refused.frames[refused.handoff];
    check(slow.frames[land].facing!=fast.frames[land].facing&&refused.handoff==fast.first_query&&
          refused.handoff_why==u16(BattleAreaReactionHandoff::Pose)&&!refused.complete&&
          rejected.landing_facing==fast.frames[refused.handoff].facing&&
          rejected.facing==refused.frames[refused.handoff-1].facing&&rejected.facing!=rejected.landing_facing,
          "different authored rates turn differently, and a refused candidate leaves heading untouched");
    std::printf("Native area heading: hit %u, landing %u, %u read-only probes, refusal %u PASS\n",
                hit,land,fast.landing_queries,refused.handoff);
}

// Independent observation over an authored installed roster. The input
// tool supplies a disposable package directory; no actors or phases are
// injected after start, and the provider delegates to the regular view.
constexpr std::array look_cut_bones{0u,1u,3u,12u};
bool terminal_look_cut(unsigned visit){return visit==2||visit==3||visit==8||visit==19;}
void print_look_cut(const NativeBattleMvp& world,unsigned seat,unsigned late,std::span<const Mat4> matrices){
    const auto facing=world.actors()[seat].facing;
    s16 yaw=0;
    check(source_heading_s16(facing.x,facing.z,&yaw),"terminal look cut has a finite body heading");
    std::printf("native-sequence-look-cut: %u %u %u %04X",world.tick()-123,seat,late,unsigned(u16(yaw)));
    for(const auto& matrix:matrices)for(unsigned i=0;i<12;++i)std::printf(" %08X",f32_to_bits(matrix.m[i]));
    std::putchar('\n');
}
void installed_terminal_sequence(const char* root,const char* art,bool trace_look=false){
    const auto catalog=pc::scan_borg_packages(root);
    std::array<pc::BorgBattlePackageFiles,3> packages;
    std::array<BorgBattleVisualAssets,3> visual;
    std::string error;
    BattleMvpConfig config;
    config.declared_actors=3;config.teams_declared=true;config.teams={0,1,1};
    config.spawn={BattlePoint{150,300},BattlePoint{450,300},BattlePoint{360,190}};
    config.team_force={300,300};
    config.damage_indices=BattleMvpDamageIndices{{0,0},{0,0,0},3,{0,0,0},3};
    constexpr std::array ids{"gg4e08:000a","gg4e08:0107","gg4e08:0807"};
    constexpr std::array expected_receivers{9u,9u,2u};
    for(unsigned i=0;i<ids.size();++i){
        if(!pc::load_borg_battle_package(root,catalog,ids[i],"normal",&packages[i],&error))check(false,error.c_str());
        visual[i]=packages[i].visuals();config.packages[i]=packages[i].definition;
        check(config.packages[i]->ground_pose&&config.packages[i]->idle_wrap_end_exclusive&&
              config.packages[i]->area_receivers.size()==expected_receivers[i],"explicit sequence pose and receiver roles");
    }
    check(config.packages[1]->placement_command&&
          config.packages[1]->projectiles[0].placement_terminal_area&&config.packages[2]->idle_joint_translation_scale,
          "explicit owner placement, terminal and Tau idle policy");
    InstalledLaunchBasis sasuke;
    sasuke.load(packages[0],false);
    const auto period=u32(sasuke.idle.end_frame);
    check(period>19&&period<=600,"bounded Sasuke idle window");
    // Absolute tick 125 is relative X visit 2. Remote gets one 116-frame
    // warmup before the actual paid markers at ticks 118 and 123.
    config.opening_pose={BattleOpeningPose{0,u16((18+period-125%period)%period)},
                         BattleOpeningPose{0,9},BattleOpeningPose{0,20}};

    auto low=stage_ground_fixture::triangle(0);
    for(auto& vertex:low.vertices){vertex[0]*=2;vertex[2]*=2;}
    auto high=low;
    for(auto& vertex:high.vertices){vertex[0]=-vertex[0];vertex[2]=-vertex[2];}
    Files terrain;terrain.test_floor=stage_ground_fixture::bytes({low,high},8,8);
    store_be32(terrain.test_floor.data()+24,u32(-2000));
    store_be32(terrain.test_floor.data()+28,u32(-2000));
    headless::Render backend;RenderEngine render(backend);
    NativeBattleMvpView view;
    NativeBattleMvp world;
    if(!render.initialize({},nullptr,&error)||
       !view.load_packages(terrain,art,render,std::span(config.packages).first(3),visual,&error)||
       !world.start(config,&view))check(false,error.c_str());
    const bool look=world.has_pose_look();
    const auto empty_step=[&](NativeBattleMvp& w){
        return w.step_roster(std::array<GamePadState,3>{},std::array<BorgBattleInputs,3>{},false,&view);
    };
    if(look)check(!empty_step(world)&&world.tick()==0,"look round refuses steps before its first view");
    if(!view.update(world,&error))check(false,error.c_str());
    if(look){
        NativeBattleMvp foreign;
        check(foreign.start(config,&view)&&!empty_step(foreign)&&
              !view.package_look_publication(foreign,1),"foreign round cannot borrow a completed look view");
        const auto zero=view.package_look_publication(world,1);
        check(zero&&!zero->target&&!zero->reset&&!zero->aimed&&zero->completed==std::array<s16,2>{},
              "tick zero starts without a preceding target or cache");
    }

    auto print_vec=[](const BattleMvpVec& p){for(auto v:p)std::printf(" %08X",f32_to_bits(v));};
    struct Provider final:IBorgBattleOrigins {
        const NativeBattleMvpView& view;
        std::array<const BorgGameplayProfile*,3> profiles;
        mutable std::array<std::array<BattleMvpAreaReceiverShape,kBorgAreaReceivers>,3> shapes{};
        mutable std::array<unsigned,3> counts{};
        mutable unsigned launches=0;
        bool trace_look=false;
        explicit Provider(const NativeBattleMvpView& v,const BattleMvpConfig& c,bool trace):
            view(v),profiles{c.packages[0].get(),c.packages[1].get(),c.packages[2].get()},trace_look(trace){}
        bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{return false;}
        bool placement_launch(const BattleMvpPlacementQuery& q,BattleMvpPlacementLaunch* out)const override{
            if(!view.package_placement_launch(q,out))return false;
            if(q.world().has_pose_look()){
                BattleMvpPlacementLaunch repeat;
                check(!q.world().bound_pose_publishable()&&view.package_placement_launch(q,&repeat)&&
                      repeat.point==out->point&&repeat.direction==out->direction,"paid pose borrows a read-only look inlet");
            }
            check(q.owner()==1&&++launches<=2,"two exact paid marker calls only");
            std::printf("native-sequence-paid: %u %u",q.world().tick(),q.spec().point_bone);
            for(const auto& a:{out->point,out->direction})for(const auto v:a)std::printf(" %08X",f32_to_bits(v));
            std::putchar('\n');
            return true;
        }
        bool area_receivers(const BattleMvpAreaReceiverQuery& q,std::span<BattleMvpAreaReceiverPoints> out)const override{
            const auto seat=q.target();
            const bool observe=trace_look&&terminal_look_cut(q.world().tick()-123);
            CharacterWorldPose pose;
            if(!view.package_area_receivers(q,out,observe?&pose:nullptr))return false;
            if(observe){
                check(pose.matrices.size()>look_cut_bones.back(),"bound terminal look-cut joints");
                std::array<Mat4,look_cut_bones.size()> selected;
                for(unsigned i=0;i<selected.size();++i)selected[i]=pose.matrices[look_cut_bones[i]];
                print_look_cut(q.world(),seat,0,selected);
            }
            if(q.world().has_pose_look()){
                std::array<BattleMvpAreaReceiverPoints,kBorgAreaReceivers> repeat;
                check(!view.package_look_publication(q.world(),seat)&&
                      view.package_area_receivers(q,std::span(repeat).first(out.size())),
                      "receiving uses the ordinary prepared inlet, not a published late cache");
                for(unsigned i=0;i<out.size();++i)check(out[i].first==repeat[i].first&&
                    (profiles[seat]->area_receivers[i].kind!=BorgAreaReceiverKind::Capsule||out[i].last==repeat[i].last),
                    "repeated queries do not write the look cache");
            }
            check(seat<counts.size()&&!counts[seat]&&profiles[seat]->area_receivers.size()==out.size(),
                  "one prospectively frozen receiver set per active visit");
            counts[seat]=unsigned(out.size());
            for(unsigned i=0;i<out.size();++i){
                const auto shape=battle_mvp_area_receiver_shape(profiles[seat]->area_receivers[i],out[i]);
                check(bool(shape),"authored receiving geometry from the shared view");
                shapes[seat][i]=*shape;
                std::printf("native-sequence-receiver: %u %u %u",q.world().tick()-123,seat,i);
                for(auto v:out[i].first)std::printf(" %08X",f32_to_bits(v));
                if(profiles[seat]->area_receivers[i].kind==BorgAreaReceiverKind::Capsule)
                    for(auto v:out[i].last)std::printf(" %08X",f32_to_bits(v));
                std::putchar('\n');
            }
            return true;
        }
    } origin(view,config,trace_look);
    const auto event_name=[](Event kind)->const char*{
        switch(kind){
        case Event::StockSpent:return "spend";
        case Event::StockReturned:return "return";
        case Event::PlacementCommand:return "command";
        case Event::PlacementClosed:return "parent-close";
        case Event::Retired:return "parent-retire";
        case Event::PlacementAreaRequested:return "request";
        case Event::PlacementAreaAllocated:return "allocate";
        case Event::PlacementAreaBound:return "bind";
        case Event::PlacementAreaRefused:return "area-refused";
        case Event::PlacementAreaPublished:return "publish";
        case Event::PlacementAreaClosed:return "close";
        case Event::PlacementAreaRetired:return "retire";
        case Event::PlacementAreaHit:return "placement-hit";
        case Event::PlacementAreaAmountRequested:return "amount";
        case Event::PlacementAreaAmountRefused:return "amount-refused";
        case Event::PlacementAreaReceiverRefused:return "receiver-refused";
        case Event::Hit:return "hit";
        case Event::PlacementAreaReactionQueued:return "flight-queue";
        case Event::PlacementAreaReactionStarted:return "flight-start";
        case Event::PlacementAreaReactionHandoff:return "flight-end";
        case Event::PlacementAreaReactionRefused:return "flight-refused";
        default:return nullptr;
        }
    };
    constexpr u8 b=BorgBattleInputs::b,x=BorgBattleInputs::x;
    std::array<GamePadState,3> pads{};
    std::array<BorgBattleInputs,3> moves{};
    unsigned late_looks=0,aimed_looks=0;
    bool driven_changed_at_hit=false,saw_candidate_only=false;
    for(unsigned tick=1;tick<=179;++tick){
        std::array<BorgPoseLookPublication,3> expected{};
        std::array<unsigned,3> health_before{};
        std::array<std::array<s16,2>,3> previous_cache{};
        std::array<bool,3> damped{};
        for(unsigned i=0;i<3;++i)health_before[i]=world.actors()[i].health;
        if(look)for(unsigned i=0;i<3;++i){
            const auto old=view.package_look_publication(world,i);
            check(bool(old),"all three authored look bodies have a completed cache");
            const auto& actor=world.actors()[i];
            auto& next=expected[i];
            next.inlet=previous_cache[i]=old->completed;
            damped[i]=actor.grounded&&!actor.hit_flash;
            if(damped[i])for(auto& a:next.inlet)a=s16(f32(f32(a)*.9f));
            const auto target=world.aim_target_of(i);
            next.target=view.package_look_anchor(world,target);
            next.target_seat=next.target?target:u8(255);
        }
        origin.counts.fill(0);
        moves[1]=(tick==117||tick==122)?BorgBattleInputs{b,b,0}:tick==124?BorgBattleInputs{x,x,0}:BorgBattleInputs{};
        if(!world.step_roster(pads,moves,false,&view,{},nullptr,nullptr,&origin)||world.tick()!=tick){
            std::fprintf(stderr,"terminal sequence lost visit %u\n",tick);
            check(false,"run the actual terminal sequence");
        }
        for(const auto& e:world.package_events())if(const auto* name=event_name(e.kind);name)
            std::printf("native-sequence-event: %u %s %u %u %u %u\n",tick,name,e.object,e.recipient,e.value,e.source_object);
        if(tick>=118&&tick<=131){
            for(const auto& shot:world.projectiles())if(shot.placement!=BattlePlacementPhase::None){
                check(shot.placement_motion.has_value(),"parent owns its authored flight");
                std::printf("native-sequence-parent: %u %u %u %08X",tick,shot.id,shot.life,f32_to_bits(shot.placement_motion->speed));
                print_vec(shot.position);std::putchar('\n');
            }
        }
        if(tick>=124){
            const auto age=tick-123;
            std::printf("native-sequence-visit: %u %u",age,world.package_action(1).stocks[0].current);
            for(unsigned seat=0;seat<3;++seat)std::printf(" %u",world.actors()[seat].health);
            for(unsigned seat=0;seat<3;++seat)print_vec(world.actors()[seat].position);
            const auto& owner=world.actors()[1];
            std::printf(" %u %u\n",owner.damage_credited,owner.ally_damage_credited);
            for(const auto& area:world.projectiles())if(area.placement_area_published()){
                std::printf("native-sequence-area: %u %u %u %08X",age,area.id,area.placement_area_parent,f32_to_bits(area.package_radius));
                print_vec(area.position);
                unsigned broad=0,narrow=0,offset=0;
                for(unsigned seat=0;seat<3;++seat){
                    for(unsigned j=0;j<origin.counts[seat];++j){
                        const auto& shape=origin.shapes[seat][j];
                        const auto bit=1u<<(offset+j);
                        if(shape.broad_overlap(area.position,area.package_radius))broad|=bit;
                        if(shape.overlaps(area.position,area.package_radius))narrow|=bit;
                    }
                    offset+=expected_receivers[seat];
                }
                std::printf(" %05X %05X\n",broad,narrow);
            }
        }
        if(look&&tick==125)
            check(!world.step_roster(pads,moves,false,&view,{},nullptr,nullptr,&origin)&&world.tick()==tick,
                  "a missing post-hit view cannot advance the simulation");
        if(!view.update(world,&error))check(false,error.c_str());
        if(trace_look&&terminal_look_cut(tick-123))for(unsigned i=0;i<3;++i)if(world.actors()[i].health<health_before[i]){
            std::array<Mat4,look_cut_bones.size()> selected;
            for(unsigned j=0;j<selected.size();++j)
                check(view.package_pose_matrix(world,i,look_cut_bones[j],&selected[j]),"actual late look-cut matrix");
            print_look_cut(world,i,1,selected);
        }
        if(look)for(unsigned i=0;i<3;++i){
            const auto now=view.package_look_publication(world,i);
            const bool hit=world.actors()[i].health<health_before[i];
            check(now&&now->tick==tick&&now->inlet==expected[i].inlet&&now->target==expected[i].target&&
                  now->target_seat==expected[i].target_seat&&now->reset==hit&&
                  now->applied==(hit?std::array<s16,2>{}:now->inlet),
                  "same frozen target, ordinary carried inlet, positive-HP-only late reset");
            check(view.update(world,&error)&&view.package_look_publication(world,i)==now,
                  "same-tick pose publication never consumes another cache or target");
            if(trace_look&&tick>=124&&tick<=142){
                std::printf("native-sequence-look-state: %u %u %u %u %u %u",tick-123,i,
                            now->target_seat,unsigned(damped[i]),unsigned(now->reset),unsigned(now->aimed));
                for(const auto& pair:{previous_cache[i],now->inlet,now->applied,now->completed})
                    for(auto a:pair)std::printf(" %04X",unsigned(u16(a)));
                if(now->target)print_vec(*now->target);
                std::putchar('\n');
            }
            late_looks+=hit;
            aimed_looks+=now->aimed;
            saw_candidate_only|=!hit&&now->applied!=now->completed;
            if(hit&&i==1&&origin.counts[i]){
                const auto point=view.package_look_anchor(world,i);
                const auto& before=origin.shapes[i][6].first; // Remote's authored joint-12 sphere
                driven_changed_at_hit=point&&
                    (*point!=BattleMvpVec{f32(before[0]),f32(before[1]),f32(before[2])})&&
                    now->inlet!=now->applied&&now->completed!=now->applied;
            }
        }
    }
    check(origin.launches==2,"both paid placements crossed the actual installed view");
    if(look){
        check(late_looks==3&&aimed_looks&&saw_candidate_only&&driven_changed_at_hit,
              "positive hit republishes with cleared angles, while ordinary writes stay in the completed cache");
        check(world.start(config,&view)&&view.update(world,&error),"restart authored look round");
        const auto reset=view.package_look_publication(world,1);
        check(reset&&reset->tick==0&&!reset->target&&reset->completed==std::array<s16,2>{},"restart discards the prior cache and anchors");
        std::printf("native-sequence-look: %u %u\n",late_looks,aimed_looks);
    }
    render.shutdown();
}

void installed_area_receivers(const char* root,const char* art,bool inspect_basis=false,bool inspect_idle=false,
                              bool opening_pose=false,bool inspect_feet=false,bool inspect_legs=false){
    constexpr std::array<std::string_view,3> ids{"gg4e08:000a","gg4e08:0107","gg4e08:0807"};
    constexpr std::array<unsigned,3> models{0x000A,0x0107,0x0807};
    const auto catalog=pc::scan_borg_packages(root);
    std::array<pc::BorgBattlePackageFiles,3> packages;
    std::array<BorgBattleVisualAssets,3> visuals;
    std::string error;
    for(unsigned i=0;i<ids.size();++i){
        const auto* item=catalog.find(ids[i]);
        check(item&&item->manifest.model=="visual/body.hsd","normal record-zero model asset");
        if(!pc::load_borg_battle_package(root,catalog,ids[i],"normal",&packages[i],&error))check(false,error.c_str());
        visuals[i]=packages[i].visuals();
        const auto& p=*packages[i].definition;
        check(p.record_zero_body&&p.body_mounts.empty()&&p.area_receivers.empty()&&
              p.movement==BorgBattleMovement::Grounded&&p.rig_prefix=="visual/body.prefix"&&p.pose_profile=="visual/body.pose",
              "no root, receiver layout or mixed assembly was installed by the observation");
    }
    for(unsigned i=0;i<ids.size();++i){
        const auto material=packages[i].definition->body_immutable_highlight?HsdStaticMaterialPolicy::ImmutableHighlight:
                                                                               HsdStaticMaterialPolicy::Legacy;
        CharacterModelScene scene;
        if(!scene.load_record_zero(visuals[i].model,visuals[i].prefix,visuals[i].pose,&error,material))check(false,error.c_str());
        const auto& rig=scene.rig();
        check(rig.binding.bones.size()==20&&rig.binding.preorder_slots.size()==20,"normal logical binding extent");
        CharacterPoseRig rejected;
        check(!character_pose_rig_load(visuals[(i+1)%3].pose,rig.binding,&rejected,&error),
              "an unrelated 20-slot pose is not an equivalent receiver basis");
        std::printf("package-receiver-rig: %04X %08X %zu\n",models[i],rig.binding.root_offset,rig.binding.bones.size());
        for(unsigned j=0;j<rig.binding.bones.size();++j){
            const auto& order=rig.binding.preorder_slots;
            const auto ordinal=std::find(order.begin(),order.end(),j)-order.begin();
            const auto& bone=rig.binding.bones[j];
            std::printf("package-receiver-joint: %04X %u %u %08X %u %u %u\n",models[i],j,unsigned(ordinal),
                        bone.joint_offset,unsigned(bone.child),unsigned(bone.next),unsigned(bone.parent));
        }
    }
    // Separate sampling comparison: same declared roots and pad edges,
    // but the installed native locomotion/move clocks remain untouched.
    const auto& remote=*packages[1].definition;
    check(remote.stocks.size()==1&&remote.stocks[0].capacity==8&&remote.moves.size()==1&&
          remote.moves[0].id=="set-bomb"&&remote.moves[0].static_pose&&remote.projectiles.size()==1&&
          remote.projectiles[0].placement_launch&&remote.projectiles[0].placement_launch_even&&
          !remote.projectiles[0].placement_terminal_area,"ordinary installed B without any area binding");
    std::optional<InstalledLaunchBasis> basis;
    if(inspect_basis)basis.emplace().load(packages[1]);
    if(inspect_idle)basis->idle_curve();
    Files files;headless::Render back;RenderEngine render(back);
    NativeBattleMvpView view;NativeBattleMvp world;
    BattleMvpConfig c;
    c.declared_actors=3;c.teams_declared=true;c.teams={0,1,1};
    c.spawn={BattlePoint{150,300},BattlePoint{450,300},BattlePoint{360,190}};
    for(unsigned i=0;i<3;++i)c.packages[i]=packages[i].definition;
    if(opening_pose){
        auto opt=std::make_shared<BorgGameplayProfile>(remote);
        opt->idle_wrap_end_exclusive=true;
        c.packages[1]=opt;
        c.opening_pose[1]={0,9}; // test timing: markers on 2/7 reach frames 11/16
    }
    if(!render.initialize({},nullptr,&error)||!view.load_packages(files,art,render,std::span(c.packages).first(3),visuals,&error))
        check(false,error.c_str());
    if(opening_pose)opening_pose_controls(world,view,c,packages[1]);
    if(!world.start(c)||!view.update(world,&error))check(false,error.c_str());
    if(inspect_feet){
        InstalledLaunchBasis feet;
        feet.load(packages[1],false);
        feet.ground_probe(world.actors()[1],remote.projectiles[0],inspect_legs);
    }
    PoseProvider provider(view);
    constexpr auto b=BorgBattleInputs::b;
    const std::array<GamePadState,3> pads{};
    for(unsigned n=1;n<=7;++n){
        std::array<BorgBattleInputs,3> input{};
        if(n==1||n==6)input[1]={b,b,0};
        const auto old=provider.accepted;
        if(!world.step_roster(pads,input,false,nullptr,{},nullptr,nullptr,&provider)||!view.update(world,&error))
            check(false,error.c_str());
        if(n==2||n==7){
            const unsigned expecting=n==2?7:6,slot=n==2?4:8;
            check(provider.accepted==old+1&&world.package_action(1).stocks[0].current==s16(expecting)&&
                  world.shots_spawned()==(n==2?1u:2u)&&world.hits()==0,"two actual installed marker queries, no contact");
            const auto event=std::find_if(world.package_events().begin(),world.package_events().end(),[](const auto& e){
                return e.kind==Event::PlacementPoseLaunch&&e.actor==1;
            });
            check(event!=world.package_events().end()&&event->value==((slot<<8)|1),"correct signed-parity marker");
            if(opening_pose)check(world.actors()[1].facing==BattlePoint{0,1}&&
                                  world.actors()[1].aim_facing==BattlePoint{-1,0},
                                  "opening heading changes neither target aim nor the paid marker");
            std::printf("package-receiver-launch: %u %u %u %u",n,expecting,slot,1u);
            for(const auto& triple:{provider.sample.point,provider.sample.direction})
                for(f32 value:triple)std::printf(" %08X",std::bit_cast<u32>(value));
            std::putchar('\n');
            if(basis)
                basis->observe(world.actors()[1],*(n==2?remote.projectiles[0].placement_launch:
                                                       remote.projectiles[0].placement_launch_even),n,provider.sample);
        }else check(provider.accepted==old,"no off-marker B release");
    }
    render.shutdown();
}
}

int main(int argc,char** argv){
    math();
    if(argc==5&&std::string_view(argv[1])=="--installed-remote-battle"){installed_remote_battle(argv[2],argv[3],argv[4]);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed"){installed(argv[2],argv[3]);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-time-package"){installed_time_package(argv[2],argv[3]);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-remote-package"){installed_remote_package(argv[2],argv[3]);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-area-receivers"){installed_area_receivers(argv[2],argv[3]);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-launch-basis"){installed_area_receivers(argv[2],argv[3],true);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-idle-wrap"){installed_area_receivers(argv[2],argv[3],true,true);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-opening-pose"){installed_area_receivers(argv[2],argv[3],false,false,true);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-ground-spring"){installed_area_receivers(argv[2],argv[3],false,false,true,true);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-leg-pose"){installed_area_receivers(argv[2],argv[3],false,false,true,true,true);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-flat-pose"){installed_flat_pose(argv[2],argv[3]);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-idle-joint-scale"){installed_flat_pose(argv[2],argv[3],true);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-terminal-sequence"){installed_terminal_sequence(argv[2],argv[3]);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-terminal-look-cuts"){installed_terminal_sequence(argv[2],argv[3],true);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--installed-retained-pose"){installed_retained_pose(argv[2],argv[3]);return 0;}
    check(argc==1,"expected an installed placement or receiver mode with BORGS_ROOT ART_ROOT");
}
