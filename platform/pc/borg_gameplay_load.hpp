#pragma once
#include "engine/assets/borg_size_duel.hpp"
#include "engine/gameplay/native_battle_mvp_view.hpp"
#include "engine/gameplay/borg_movement_audio.hpp"
#include "platform/pc/borg_practice_load.hpp"

namespace gf::pc {
struct BorgBattlePackageFiles {
    BorgIdentity identity;
    std::shared_ptr<const BorgGameplayProfile> definition;
    BorgPracticeFiles gred;
    std::array<std::string,4> body;
    std::string impact_archive,split_area_archive,neutral_response;
    std::string trail_atlas,trail_pictures;
    std::array<std::string,kBorgBattleMoves> field_textures;
    BorgMovementSoundBank movement_sounds;
    BorgLaunchSoundBank launch_sounds;
    BorgActionSoundBank action_sounds;
    BorgMotionSoundBank motion_sounds;
    BorgGroundSoundBank ground_sounds;
    std::vector<s16> air_dash_sound;
    BorgContactSoundBank contact_sounds;
    BorgImpactSoundBank impact_sounds;
    BorgReleaseSoundBank release_sounds;
    BorgAudioSlot audio()const{
        return {&movement_sounds,&launch_sounds,&release_sounds,&impact_sounds,&action_sounds,&contact_sounds,
                &motion_sounds,&ground_sounds,&air_dash_sound};
    }
    BorgBattleVisualAssets visuals()const{
        BorgBattleVisualAssets result;
        const auto view=[](const std::string& s){return ByteView{reinterpret_cast<const u8*>(s.data()),s.size()};};
        if(definition&&definition->movement==BorgBattleMovement::NormalGRed){
            using A=NativeGRedPracticeAssets;const auto p=gred.views();
            result={p[A::Body],p[A::RigPrefix],p[A::PoseProfile],p[A::Bank]};
        }else result={view(body[0]),view(body[1]),view(body[2]),view(body[3])};
        for(unsigned i=0;i<field_textures.size();++i)result.field_texture[i]=view(field_textures[i]);
        result.impact_record_bank=view(impact_archive);
        result.area_visual_split_bank=view(split_area_archive);
        result.neutral_response=view(neutral_response);
        result.trail_atlas=view(trail_atlas);result.trail_pictures=view(trail_pictures);
        return result;
    }
};
namespace borg_battle_load_detail {
struct SizeDuelLayer {
    const BorgSizeDuelSeat& seat;
    const std::filesystem::path& directory;
    bool caster;
};
inline bool load(const std::filesystem::path& root,const BorgPackageCatalog& scanned,
                 std::string_view id,std::string_view variant,BorgBattlePackageFiles* out,std::string* error,
                 const SizeDuelLayer* layer=nullptr){
    auto fail=[&](const char* why){if(error)*error=why;return false;};
    const auto* package=scanned.status==BorgPackageScanStatus::Complete?scanned.find(id):nullptr;
    if(!out||!package)return fail("a uniquely discovered Borg ID is required");
    if(package->manifest.gameplay.empty())return fail("no executable gameplay profile declared");
    std::filesystem::path folder;BorgCatalogProfile catalogue;
    if(!borg_catalog_detail::read_profile(root,*package,&folder,&catalogue,error))return false;
    if(variant.empty())variant=catalogue.default_variant;
    if(!catalogue.find(variant)||variant!=catalogue.default_variant)return fail("this version requires the exact base variant; no variant fallback");
    if(catalogue.details)for(const auto facet:{BorgDefinitionFacet::Forms,BorgDefinitionFacet::VariantOverrides})
        if(catalogue.details->references[unsigned(facet)].kind!=BorgDefinitionReferenceKind::None)
            return fail("forms and variant overrides must explicitly be absent in this API version");
    using borg_package_scan_detail::read_local;
    std::string encoded;BorgGameplayProfile definition;
    if(!read_local(folder,package->manifest.gameplay,kBorgGameplayBytes,&encoded))return fail("gameplay profile missing, linked or oversized");
    if(!borg_read_gameplay_profile(encoded,&definition,error))return false;
    if(definition.variant!=variant)return fail("gameplay profile does not match the selected variant");
    if(layer){
        if(encoded.size()+1+layer->seat.rows.size()>kBorgGameplayBytes)return fail("size duel joined gameplay exceeds its byte budget");
        encoded+='\n';encoded+=layer->seat.rows;
        BorgGameplayProfile joined;
        if(!borg_read_gameplay_profile(encoded,&joined,error))return false;
        if(!borg_size_duel_addition_valid(definition,joined,layer->caster))
            return fail("size duel needs one new paid X cast against one normal sphere receiver");
        definition=std::move(joined);
    }
    BorgBattlePackageFiles next;next.identity=package->manifest.identity;
    if(definition.movement==BorgBattleMovement::NormalGRed){
        if(!load_borg_practice_files(root,scanned,id,variant,&next.gred,error))return false;
    }else{
        if(definition.static_body()&&!package->manifest.animations.empty())
            return fail("static body must not declare a motion bank");
        const std::array<std::string_view,4> paths{package->manifest.model,definition.rig_prefix,definition.pose_profile,package->manifest.animations};
        constexpr std::array<std::size_t,4> limits{16u<<20,1u<<16,1u<<16,32u<<20};
        for(unsigned i=0;i<(definition.static_body()?3u:4u);++i)if(!read_local(folder,paths[i],limits[i],&next.body[i]))
            return fail("required battle model, rig or motion bank missing, linked or oversized");
    }
    const auto& impact_folder=layer&&layer->seat.local_impact_bank?layer->directory:folder;
    if(!definition.trail_atlas.empty()&&
       (!read_local(folder,definition.trail_atlas,kTrailAtlasBytes,&next.trail_atlas)||
        !read_local(folder,definition.trail_pictures,kTrailPictureLimit*kTrailPictureBytes,&next.trail_pictures)))
        return fail("required trail image or picture tables missing, linked or oversized");
    if(!definition.neutral_response.empty()&&!read_local(folder,definition.neutral_response,1u<<20,&next.neutral_response))
        return fail("required neutral response bank missing, linked or oversized");
    if(!definition.impact_record_bank.empty()&&!read_local(impact_folder,definition.impact_record_bank,4u<<20,&next.impact_archive))
        return fail("required impact record archive missing, linked or oversized");
    if(!definition.area_visual_split_bank.empty()&&
       !read_local(folder,definition.area_visual_split_bank,4u<<20,&next.split_area_archive))
        return fail("required split area archive missing, linked or oversized");
    for(unsigned i=0;i<definition.movement_sound.size();++i)if(!definition.movement_sound[i].empty()){
        std::string bytes;
        if(!read_local(folder,definition.movement_sound[i],kBorgMovementSoundBytes,&bytes)||
           !borg_movement_sound_decode(bytes,&next.movement_sounds[i]))
            return fail("missing or unqualified movement sound: expected bounded stereo 48 kHz s16le PCM");
    }
    for(unsigned i=0;i<definition.ground_entry_sound.size();++i)if(const auto& path=definition.ground_entry_sound[i];!path.empty()){
        std::string bytes;
        if(!read_local(folder,path,kBorgMovementSoundBytes,&bytes)||!borg_movement_sound_decode(bytes,&next.ground_sounds[i]))
            return fail("missing or unqualified ground entry sound: expected bounded stereo 48 kHz s16le PCM");
    }
    if(!definition.air_dash_sound.empty()){
        std::string bytes;
        if(!read_local(folder,definition.air_dash_sound,kBorgMovementSoundBytes,&bytes)||
           !borg_movement_sound_decode(bytes,&next.air_dash_sound))
            return fail("missing or unqualified air dash sound: expected bounded stereo 48 kHz s16le PCM");
    }
    for(unsigned i=0;i<definition.projectiles.size();++i)if(const auto& path=definition.projectiles[i].launch_sound;!path.empty()){
        std::string bytes;
        if(!read_local(folder,path,kBorgMovementSoundBytes,&bytes)||!borg_movement_sound_decode(bytes,&next.launch_sounds[i]))
            return fail("missing or unqualified launch sound: expected bounded stereo 48 kHz s16le PCM");
    }
    for(unsigned i=0;i<definition.moves.size();++i)if(const auto& path=definition.moves[i].action_sound;!path.empty()){
        std::string bytes;
        if(!read_local(folder,path,kBorgMovementSoundBytes,&bytes)||!borg_movement_sound_decode(bytes,&next.action_sounds[i]))
            return fail("missing or unqualified action sound: expected bounded stereo 48 kHz s16le PCM");
    }
    const auto load_pair=[&](const BorgContactSound& cue,unsigned first){
        for(unsigned sample=0;sample<cue.paths.size();++sample){
            std::string bytes;
            auto& clip=next.contact_sounds[first+sample];
            if(!read_local(folder,cue.paths[sample],kBorgMovementSoundBytes,&bytes)||!borg_movement_sound_decode(bytes,&clip))
                return fail("missing or unqualified contact sound: expected bounded stereo 48 kHz s16le PCM");
        }
        return true;
    };
    if(definition.neutral_sound&&!load_pair(*definition.neutral_sound,kBorgNeutralSoundOffset))return false;
    for(unsigned i=0;i<definition.moves.size();++i)
        if(const auto& child=definition.moves[i].attached_swing;child&&!child->hit_sound.empty()){
            std::string bytes;
            if(!read_local(folder,child->hit_sound,kBorgMovementSoundBytes,&bytes)||
               !borg_movement_sound_decode(bytes,&next.contact_sounds[kBorgSwingSoundOffset+i]))
                return fail("missing or unqualified attached swing contact sound");
        }
    if(const auto& sounds=definition.neutral_motion_sounds;sounds){
        for(unsigned i=0;i<sounds->samples.size();++i){
            std::string bytes;
            if(!read_local(folder,sounds->samples[i].path,kBorgMovementSoundBytes,&bytes)||
               !borg_movement_sound_decode(bytes,&next.motion_sounds[i]))
                return fail("missing or unqualified motion sound: expected bounded stereo 48 kHz s16le PCM");
        }
    }
    for(unsigned i=0;i<definition.moves.size();++i)for(unsigned band=0;band<kBorgContactSoundBands;++band)
        if(const auto& cue=definition.moves[i].contact_sounds[band];
           cue&&!load_pair(*cue,i*kBorgContactSoundClips+2*band))return false;
    for(unsigned i=0;i<definition.projectiles.size();++i){
        const auto& shot=definition.projectiles[i];
        const auto& area=shot.placement_terminal_area;
        std::string_view path;
        if(shot.impact_sound)path=shot.impact_sound->path;
        else if(area&&area->sounds)path=area->sounds->bound;
        else if(shot.impact_area)path=shot.impact_area->bound_sound;
        if(path.empty())continue;
        std::string bytes;
        if(!read_local(folder,path,kBorgImpactSoundBytes,&bytes)||
           !borg_movement_sound_decode(bytes,&next.impact_sounds[i],kBorgImpactSoundBytes))
            return fail("missing or unqualified impact sound: expected bounded stereo 48 kHz s16le PCM");
    }
    unsigned sound_slot=0;
    for(unsigned i=0;i<definition.moves.size();++i)for(const auto& release:definition.moves[i].releases){
        const auto& area=definition.projectiles[release.projectile].placement_terminal_area;
        const auto& path=area&&area->sounds?area->sounds->paid:release.debit_sound;
        if(path.empty())continue;
        std::string bytes;
        if(sound_slot>=next.release_sounds.size()||!read_local(folder,path,kBorgMovementSoundBytes,&bytes)||
           !borg_movement_sound_decode(bytes,&next.release_sounds[sound_slot].pcm))
            return fail("missing or unqualified release sound: expected bounded stereo 48 kHz s16le PCM");
        next.release_sounds[sound_slot].move=u8(i);
        next.release_sounds[sound_slot++].frame=release.frame;
    }
    for(unsigned i=0;i<definition.moves.size();++i){
        const auto& f=definition.moves[i].field;
        if(f&&!f->texture.empty()&&
           (!read_local(folder,f->texture,kBorgFieldTextureBytes,&next.field_textures[i])||
            next.field_textures[i].size()!=kBorgFieldTextureBytes))
            return fail("missing or invalid field texture: expected local 32x32 RGBA8 pixels");
    }
    next.definition=std::make_shared<const BorgGameplayProfile>(std::move(definition));
    *out=std::move(next);if(error)error->clear();return true;
}
}

inline bool load_borg_battle_package(const std::filesystem::path& root,const BorgPackageCatalog& scanned,
                                     std::string_view id,std::string_view variant,BorgBattlePackageFiles* out,std::string* error){
    return borg_battle_load_detail::load(root,scanned,id,variant,out,error);
}

inline bool load_borg_size_duel(const std::filesystem::path& root,const BorgPackageCatalog& scanned,
                               const std::filesystem::path& manifest,std::array<std::string_view,2> ids,
                               std::array<std::string_view,2> variants,std::array<BorgBattlePackageFiles,2>* out,
                               std::string* error){
    auto fail=[&](const char* why){if(error)*error=why;return false;};
    if(!out||variants!=std::array<std::string_view,2>{"normal","normal"})
        return fail("size duel requires two explicitly selected normal variants");
    std::error_code ec;
    auto directory=std::filesystem::absolute(manifest.has_parent_path()?manifest.parent_path():std::filesystem::path("."),ec);
    if(ec)return fail("size duel directory is unavailable");
    directory=directory.lexically_normal();
    if(directory.filename().empty())directory=directory.parent_path();
    const auto canonical=std::filesystem::canonical(directory,ec);
    if(ec||canonical!=directory)return fail("size duel directory must not use a symlink");
    std::string text;
    if(!borg_package_scan_detail::read_local(directory,manifest.filename().generic_string(),kBorgSizeDuelBytes,&text))
        return fail("size duel file missing, linked or oversized");
    BorgSizeDuelPreset preset;
    if(!borg_read_size_duel(text,&preset,error))return false;
    if(preset.seats[0].id!=ids[0]||preset.seats[1].id!=ids[1])
        return fail("size duel does not match the exact ordered caster and receiver");
    std::array<BorgBattlePackageFiles,2> next;
    for(unsigned i=0;i<next.size();++i){
        const borg_battle_load_detail::SizeDuelLayer layer{preset.seats[i],directory,i==0};
        if(!borg_battle_load_detail::load(root,scanned,ids[i],variants[i],&next[i],error,&layer))return false;
    }
    *out=std::move(next);if(error)error->clear();return true;
}
}
