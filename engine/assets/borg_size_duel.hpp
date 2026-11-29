#pragma once
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/assets/borg_package.hpp"

namespace gf {
inline constexpr std::size_t kBorgSizeDuelBytes=8192;

struct BorgSizeDuelSeat {
    std::string id,rows;
    bool local_impact_bank=false;
};
struct BorgSizeDuelPreset {
    std::array<BorgSizeDuelSeat,2> seats;
};

// Standalone authored normal duet only. These rows cannot redirect the
// package's rig, models, variant, audio or any progression/save resource.
inline bool borg_read_size_duel(std::string_view text,BorgSizeDuelPreset* out,std::string* error){
    auto fail=[&](const char* why){if(error)*error=why;return false;};
    if(!out||text.empty()||text.size()>kBorgSizeDuelBytes||
       std::ranges::any_of(text,[](unsigned char c){return c!='\r'&&c!='\n'&&c!='\t'&&(c<32||c>126);}))
        return fail("size duel requires bounded ASCII");
    const auto trim=[](std::string_view s){
        const auto start=s.find_first_not_of(" \t\r");
        return start==s.npos?std::string_view{}:s.substr(start,s.find_last_not_of(" \t\r")-start+1);
    };
    constexpr std::array<std::string_view,9> caster_keys{
        "stock","projectile","origin","move","release","size-contact","size-carrier","size-recipient-effect","impact-record-bank"};
    constexpr std::array<std::string_view,4> receiver_keys{
        "size-receiver","area-receiver-sphere","ground-drop-limit","scaled-ground-drop-limit"};
    std::array<unsigned,caster_keys.size()> cast_count{};
    std::array<unsigned,receiver_keys.size()> receive_count{};
    BorgSizeDuelPreset next;
    bool header=false;
    while(!text.empty()){
        const auto end=text.find('\n');
        const auto line=trim(text.substr(0,end));
        text=end==text.npos?std::string_view{}:text.substr(end+1);
        if(line.size()>1024)return fail("size duel row is too long");
        if(line.empty()||line.front()=='#')continue;
        if(!header){
            if(line!="GFSIZEDUEL 1")return fail("unsupported size duel header");
            header=true;continue;
        }
        const auto equals=line.find('=');
        if(equals==line.npos)return fail("size duel row requires a key");
        const auto key=trim(line.substr(0,equals)),value=trim(line.substr(equals+1));
        if(key=="caster"||key=="receiver"){
            auto& seat=next.seats[key=="caster"?0:1];
            const auto pipe=value.find('|');
            if(!seat.id.empty()||pipe==value.npos||value.substr(pipe+1)!="normal"||
               !borg_package_id_valid(value.substr(0,pipe)))return fail("size duel requires an explicit unique normal seat");
            seat.id=value.substr(0,pipe);
        }else if(key=="cast"||key=="receive"){
            const auto at=value.find('=');
            if(at==value.npos||trim(value.substr(at+1)).empty())return fail("size duel requires a gameplay row");
            const auto field=trim(value.substr(0,at));
            auto& seat=next.seats[key=="cast"?0:1];
            const auto permitted=[&](const auto& keys,auto& counts){
                const auto it=std::find(keys.begin(),keys.end(),field);
                return it!=keys.end()&&++counts[unsigned(it-keys.begin())]==1;
            };
            if(!(key=="cast"?permitted(caster_keys,cast_count):permitted(receiver_keys,receive_count)))
                return fail("duplicate or unsupported size duel gameplay row");
            seat.local_impact_bank|=field=="impact-record-bank";
            seat.rows.append(value);seat.rows+='\n';
        }else return fail("unknown size duel field");
    }
    if(!header||next.seats[0].id.empty()||next.seats[1].id.empty()||next.seats[0].id==next.seats[1].id||
       !std::all_of(cast_count.begin(),cast_count.begin()+7,[](unsigned n){return n==1;})||
       !receive_count[0]||!receive_count[1]||receive_count[2]+receive_count[3]>1)
        return fail("size duel needs its two exact seats, one powered cast and one sphere receiver");
    *out=std::move(next);if(error)error->clear();return true;
}

inline bool borg_size_duel_addition_valid(const BorgGameplayProfile& base,const BorgGameplayProfile& after,bool caster){
    if(base.variant!="normal"||base.movement!=BorgBattleMovement::Grounded||base.static_body()||
       base.size_receiver||borg_package_casts_size(base))return false;
    if(!caster)
        return base.area_receivers.empty()&&after.size_receiver&&after.area_receivers.size()==1&&!borg_package_casts_size(after)&&
               after.projectiles.size()==base.projectiles.size()&&after.moves.size()==base.moves.size();
    if(after.size_receiver||after.projectiles.size()!=base.projectiles.size()+1||
       after.moves.size()!=base.moves.size()+1||after.stocks.size()!=base.stocks.size()+1||
       !after.projectiles.back().size_carrier||
       std::count_if(after.moves.begin(),after.moves.end(),[](const auto& m){return m.button==BorgBattleButton::X;})!=1)
        return false;
    const auto& move=after.moves.back();
    return move.button==BorgBattleButton::X&&move.releases.size()==1&&
           move.releases.front().projectile==base.projectiles.size()&&
           move.releases.front().stock==base.stocks.size()&&move.releases.front().cost;
}
}
