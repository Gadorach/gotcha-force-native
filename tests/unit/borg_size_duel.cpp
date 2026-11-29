#include <chrono>
#include <cstdio>
#include <cstdlib>
#include "platform/pc/borg_gameplay_load.hpp"

namespace {
using namespace gf;
namespace fs=std::filesystem;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"size duel: %s\n",why);std::abort();}
}
struct Temp {
    fs::path root=fs::canonical(fs::temp_directory_path())/
        ("gf-size-duel-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Temp(){check(fs::create_directory(root),"create owned scratch");}
    ~Temp(){std::error_code ignored;fs::remove_all(root,ignored);}
};
void write(const fs::path& path,std::string_view text){
    std::ofstream file(path,std::ios::binary);
    check(bool(file.write(text.data(),std::streamsize(text.size()))),"write only the owned fixture");
}
constexpr std::string_view base=R"(GFBORG-GAMEPLAY 1
variant=normal
health=180
movement=grounded-v1|3|13|15
rig-prefix=body.prefix
pose-profile=body.pose
body-record=0
idle=0:0
walk=0:1
air=0:24
dash=0:2
stock=ordinary|2|180
projectile=shot|bullet|1|30|0|0|0|10|20|1|ignore-floor
move=ordinary|b|10|grounded|12|3:14
release=ordinary|1|ordinary|1|shot
)";
void package(const fs::path& folder,const std::string& id){
    fs::create_directories(folder);
    write(folder/"borg.manifest","GFBORG 2\nid="+id+"\nname=Authored body\ncatalog=catalog.txt\nmodel=body.hsd\n"
                               "animations=body.motions\ngameplay=gameplay.txt\n");
    write(folder/"catalog.txt","GFBORG-CATALOG 1\ndescription=Authored normal body.\ntribe=none\n"
                              "default-variant=normal\nvariant=normal|Normal|100|placeholder\n");
    write(folder/"gameplay.txt",base);
    for(auto role:{"body.hsd","body.motions","body.pose","body.prefix"})write(folder/role,role);
}
constexpr std::string_view content=R"(GFSIZEDUEL 1
caster=test:caster|normal
receiver=test:receiver|normal
cast=stock=lab-stock|2|600
cast=projectile=orb|orb|1|15|0|0|0|50|30|0|ignore-floor
cast=origin=orb|7|-10|0|90|fixed
cast=size-contact=orb|-2
cast=size-carrier=orb|sphere-sweep-v1|45|5|3|2|50|3
cast=move=lab|x|11|grounded|24|4:1
cast=release=lab|18|lab-stock|1|orb
receive=size-receiver=14|16|18|none|0.70,0.81,1,1.40,1.80
receive=area-receiver-sphere=2|0|-14|0|22|0
)";
constexpr std::array<std::string_view,2> ids{"test:caster","test:receiver"},normal{"normal","normal"};
}

int main(){
    BorgSizeDuelPreset parsed;
    check(borg_read_size_duel(content,&parsed,nullptr)&&parsed.seats[0].id==ids[0]&&
          parsed.seats[1].id==ids[1]&&!parsed.seats[0].local_impact_bank,"bounded exact ordered preset");
    for(const auto* forbidden:{"cast=rig-prefix=borrowed\n","receive=health=1\n","cast=size-contact=orb|1\n",
                               "receiver=test:other|normal\n","stage=elsewhere\n"})
        check(!borg_read_size_duel(std::string(content)+forbidden,&parsed,nullptr)&&parsed.seats[1].id==ids[1],
              "forbidden extra leaves earlier parsed preset intact");
    auto form=std::string(content);
    form.replace(form.find("|normal"),7,"|altered");
    check(!borg_read_size_duel(form,&parsed,nullptr)&&!borg_read_size_duel(std::string(9000,'A'),&parsed,nullptr),
          "forms and oversized inputs refuse");

    Temp temp;const auto root=temp.root/"borgs";
    package(root/"caster","test:caster");
    package(root/"receiver","test:receiver");
    package(root/"other","test:other");
    const auto catalog=pc::scan_borg_packages(root);
    const auto preset=temp.root/"duel.gfsd";
    write(preset,content);
    std::array<pc::BorgBattlePackageFiles,2> pair;
    std::string error;
    if(!pc::load_borg_size_duel(root,catalog,preset,ids,normal,&pair,&error))check(false,error.c_str());
    check(pair[0].body[0]=="body.hsd"&&pair[0].definition->moves.front().id=="ordinary"&&
          pair[0].definition->projectiles.size()==2&&pair[0].definition->projectiles.back().size_contact_steps==-2&&
          pair[1].definition->size_receiver&&!pair[0].definition->size_receiver,"only the bound duel gains the appended rows");
    NativeBattleMvp world;
    BattleMvpConfig config;config.packages={pair[0].definition,pair[1].definition};
    check(world.start(config)&&world.has_size_contact(),"existing scheduler admits the exact joined pair");
    pc::BorgBattlePackageFiles base_receiver,other;
    check(pc::load_borg_battle_package(root,catalog,ids[1],normal[1],&base_receiver,&error)&&
          pc::load_borg_battle_package(root,catalog,"test:other","normal",&other,&error),"load the unchanged base matchup");
    config.packages={base_receiver.definition,other.definition};
    check(world.start(config)&&!world.has_size_contact(),"receiver remains usable without a preset against unrelated Borgs");
    const auto old_caster=pair[0].definition,old_receiver=pair[1].definition;
    for(const auto wrong:{std::array{ids[1],ids[0]},std::array{ids[0],std::string_view("test:other")}})
        check(!pc::load_borg_size_duel(root,catalog,preset,wrong,normal,&pair,&error)&&
              pair[0].definition==old_caster&&pair[1].definition==old_receiver,"exact pair mismatch is atomically refused");
    check(!pc::load_borg_size_duel(root,catalog,preset,ids,{"normal",""},&pair,&error),"no implicit variant for the preset");
    fs::create_symlink(preset,temp.root/"link.gfsd");
    check(!pc::load_borg_size_duel(root,catalog,temp.root/"link.gfsd",ids,normal,&pair,&error),"linked preset refused");
    auto bad_receiver=std::string(content);
    bad_receiver.replace(bad_receiver.find("0.70"),4,"12.0"); // syntactically sized, but invalid scaled support product
    bad_receiver+="receive=scaled-ground-drop-limit=entering-scale-v1|40\n";
    write(preset,bad_receiver);
    check(!pc::load_borg_size_duel(root,catalog,preset,ids,normal,&pair,&error)&&
          pair[0].definition==old_caster&&pair[1].definition==old_receiver,"second-seat failure cannot publish the first seat");

    write(preset,std::string(content)+"cast=impact-record-bank=fx.hsd\n"
          "cast=size-recipient-effect=orb|two-wave-v1|1|0|20|0|21|3|100|15|15|15|8\n");
    write(temp.root/"fx.hsd","preset-local effects");
    check(pc::load_borg_size_duel(root,catalog,preset,ids,normal,&pair,&error)&&pair[0].impact_archive=="preset-local effects",
          "declared visual archive is read relative to the selected preset, not the Borg");
    std::puts("Size duel: exact pair, append-only profile, local asset, atomic refusal and unchanged base matchup PASS");
}
