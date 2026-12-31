#pragma once
#include <span>
#include "engine/assets/borg_movement_pcm.hpp"
#include "engine/audio/pcm_mixer.hpp"
#include "engine/gameplay/native_battle_mvp.hpp"

namespace gf {
static_assert(kBorgMovementSampleRate%NativeBattleMvp::tick_rate==0);
inline constexpr unsigned kBorgMovementAudioFrames=kBorgMovementSampleRate/NativeBattleMvp::tick_rate;
using BorgMovementSoundBank=std::array<std::vector<s16>,4>;
using BorgLaunchSoundBank=std::array<std::vector<s16>,kBorgBattleAttacks>;
using BorgImpactSoundBank=std::array<std::vector<s16>,kBorgBattleAttacks>;
struct BorgReleaseSound {u8 move=255;u16 frame=0;std::vector<s16> pcm;};
using BorgReleaseSoundBank=std::array<BorgReleaseSound,kBorgReleaseSounds>;
using BorgActionSoundBank=std::array<std::vector<s16>,kBorgBattleMoves>;
using BorgMotionSoundBank=std::array<std::vector<s16>,kBorgMotionSamples>;
using BorgGroundSoundBank=std::array<std::vector<s16>,kBorgGroundEntries.size()>;
inline constexpr unsigned kBorgContactSoundClips=kBorgContactSoundBands*2;
inline constexpr unsigned kBorgNeutralSoundOffset=kBorgBattleMoves*kBorgContactSoundClips;
inline constexpr unsigned kBorgSwingSoundOffset=kBorgNeutralSoundOffset+2;
using BorgContactSoundBank=std::array<std::vector<s16>,kBorgSwingSoundOffset+kBorgBattleMoves>;
static_assert(kBorgSwingSoundOffset+kBorgBattleMoves<=256); // ShotVoice::clip is a byte

// One borrowed, immutable set per physical actor for the life of the
// round. Two actors can share sample data without sharing voice cursors.
struct BorgAudioSlot {
    const BorgMovementSoundBank* movement=nullptr;
    const BorgLaunchSoundBank* launch=nullptr;
    const BorgReleaseSoundBank* release=nullptr;
    const BorgImpactSoundBank* impact=nullptr;
    const BorgActionSoundBank* action=nullptr;
    const BorgContactSoundBank* contact=nullptr;
    const BorgMotionSoundBank* motion=nullptr;
    const BorgGroundSoundBank* ground=nullptr;
    const std::vector<s16>* air_dash=nullptr;
    bool operator==(const BorgAudioSlot&)const=default;
};

// Samples accepted cues exactly once at runtime. The common mixer owns
// summing/clipping; this owns only the per-actor cue and looping cursors.
class BorgMovementAudio {
    enum class ShotCue:u8 {Launch,Release,Impact,Action,Contact,Motion,Ground,AirDash,Count};
public:
    struct CueStats {
        unsigned starts=0,blocks=0;
        bool nonzero=false;
        void add(const CueStats& visit){
            starts+=visit.starts;blocks+=visit.blocks;nonzero|=visit.nonzero;
        }
    };
    const CueStats& launch()const{return stats_[unsigned(ShotCue::Launch)];}
    const CueStats& release()const{return stats_[unsigned(ShotCue::Release)];}
    const CueStats& impact()const{return stats_[unsigned(ShotCue::Impact)];}
    const CueStats& action()const{return stats_[unsigned(ShotCue::Action)];}
    const CueStats& contact()const{return stats_[unsigned(ShotCue::Contact)];}
    const CueStats& motion()const{return stats_[unsigned(ShotCue::Motion)];}
    const CueStats& ground()const{return stats_[unsigned(ShotCue::Ground)];}
    const CueStats& air_dash()const{return stats_[unsigned(ShotCue::AirDash)];}
    void reset(){voices_={};shot_voices_={};bindings_={};scope_.reset();tick_=movement_slots_=0;clear_visit();}
    unsigned launch_started()const{return launch().starts;}
    unsigned release_started()const{return release().starts;}
    unsigned impact_started()const{return impact().starts;}
    unsigned contact_started()const{return contact().starts;}
    unsigned motion_started()const{return motion().starts;}
    bool contact_nonzero()const{return contact().nonzero;}
    unsigned mixed_actors()const{return mixed_actors_;}
    unsigned dropped()const{return dropped_;}
    bool visit(const NativeBattleMvp& world,std::span<const BorgAudioSlot> slots,std::vector<s16>* out){
        if(!out||!world.ready()||world.paused()||!world.tick()||slots.size()!=world.actor_count())return false;
        static_assert(kBattleMvpMaxActors*4u<=PcmMixer::kMaxSources);
        const bool same_round=world.owns_motion_scope(scope_);
        if(same_round&&!std::equal(slots.begin(),slots.end(),bindings_.begin()))return false;
        unsigned movement_slots=0;
        for(const auto& slot:slots)if(slot.movement)
            for(const auto& clip:*slot.movement)movement_slots+=!clip.empty();
        if(!same_round){
            reset();scope_=world.presentation_scope();
            std::copy(slots.begin(),slots.end(),bindings_.begin());movement_slots_=movement_slots;
        }else if(movement_slots!=movement_slots_)return false;
        if(world.tick()<=tick_)return false;
        tick_=world.tick();out->clear();clear_visit();
        if(!mixer_.begin(kBorgMovementAudioFrames))return false;
        for(unsigned slot=0;slot<slots.size();++slot){
            const auto* bank=slots[slot].movement;
            if(!bank)continue;
            const auto& actor=world.actors()[slot];
            for(unsigned i=0;i<bank->size();++i){
                const auto& clip=(*bank)[i];auto& voice=voices_[slot][i];
                if(clip.empty()||voice.cursor>=clip.size())voice={};
                if(clip.empty())continue;
                const bool loop=i==3,cue=(actor.package_movement_cues&(1u<<i))!=0;
                if(!actor.health||(loop&&!cue)){voice={};continue;}
                if(cue&&(!loop||!voice.active))voice={true,0};
                if(!voice.active)continue;
                std::array<s16,kBorgMovementAudioFrames*2> block{};
                for(auto& sample:block){
                    sample=clip[voice.cursor++];
                    if(voice.cursor==clip.size()){
                        voice.cursor=0;
                        if(!loop){voice.active=false;break;}
                    }
                }
                if(!mixer_.add(AudioBus::Sfx,block,.5f))return false;
                mixed_actors_|=1u<<slot;
            }
        }
        // Reserve space for every bound movement lane, even when silent.
        // Continuing cues never have to be stolen to make a later footstep.
        // Native dry playback uses the remaining shared mixer capacity.
        // The source event priority and group replacement policy are not
        // simulated here. Never steal an active voice from another owner.
        auto available=std::span(shot_voices_).first(PcmMixer::kMaxSources-movement_slots_);
        auto free=available.begin();
        for(const auto& event:world.package_events()){
            if(event.actor>=slots.size())continue;
            const auto& banks=slots[event.actor];
            ShotCue kind;
            unsigned clip=event.value;
            switch(event.kind){
            case BorgBattleEventKind::ReleaseSound:{
                const auto* bank=banks.release;
                if(!bank||event.object)continue;
                const auto found=std::find_if(bank->begin(),bank->end(),[&](const auto& sample){
                    return sample.move==event.move&&sample.frame==event.frame&&!sample.pcm.empty();
                });
                if(found==bank->end())continue;
                clip=unsigned(found-bank->begin());kind=ShotCue::Release;break;
            }
            case BorgBattleEventKind::ActionSound:kind=ShotCue::Action;break;
            case BorgBattleEventKind::GroundSound:
                if(event.move!=255||event.object||clip>=kBorgGroundEntries.size())continue;
                kind=ShotCue::Ground;break;
            case BorgBattleEventKind::AirDashSound:
                if(event.move!=255||event.object||clip)continue;
                kind=ShotCue::AirDash;break;
            case BorgBattleEventKind::MotionSound:{
                const auto& sounds=world.config().packages[event.actor]->neutral_motion_sounds;
                if(!sounds||event.object)continue;
                clip=sounds->index(event.value);
                if(clip>=sounds->samples.size())continue;
                kind=ShotCue::Motion;break;
            }
            case BorgBattleEventKind::NeutralContactSound:
                if(event.move!=255||clip>=2||event.recipient>=slots.size())continue;
                clip+=kBorgNeutralSoundOffset;
                kind=ShotCue::Contact;break;
            case BorgBattleEventKind::ContactSound:
                if(!event.object||event.move>=kBorgBattleMoves||clip>=kBorgContactSoundClips)continue;
                clip+=event.move*kBorgContactSoundClips;
                kind=ShotCue::Contact;break;
            case BorgBattleEventKind::SwingHitSound:
                if(!event.object||event.move>=kBorgBattleMoves||event.recipient>=slots.size())continue;
                clip=kBorgSwingSoundOffset+event.move;
                kind=ShotCue::Contact;break;
            case BorgBattleEventKind::ImpactSound:
                if(!event.object)continue;
                kind=ShotCue::Impact;break;
            case BorgBattleEventKind::LaunchSound:
                if(!event.object)continue;
                kind=ShotCue::Launch;break;
            default:continue;
            }
            const auto* sample=cue_sample(banks,kind,clip);
            if(!sample||sample->empty())continue;
            free=std::find_if(free,available.end(),[](const auto& v){return !v.active;});
            if(free==available.end()){++dropped_;continue;}
            *free++={true,kind,u8(clip),event.actor,0};
            ++stats_[unsigned(kind)].starts;
        }
        for(auto& voice:available){
            if(!voice.active)continue;
            const unsigned slot=voice.owner;
            if(slot>=slots.size())return false;
            const auto* sample=cue_sample(slots[slot],voice.cue,voice.clip);
            if(!sample){voice={};continue;}
            const auto& clip=*sample;
            if(voice.cursor>=clip.size()){voice={};continue;}
            std::array<s16,kBorgMovementAudioFrames*2> block{};
            const auto take=std::min(block.size(),clip.size()-voice.cursor);
            std::copy_n(clip.data()+voice.cursor,take,block.data());
            // Count one tick per contributing kind. The final common mix
            // also contains unrelated voices, including movement loops.
            auto& stats=stats_[unsigned(voice.cue)];
            stats.blocks=1;
            if(!stats.nonzero)
                stats.nonzero=std::any_of(block.begin(),block.begin()+take,[](s16 n){return n!=0;});
            voice.cursor+=take;
            if(voice.cursor==clip.size())voice={};
            if(!mixer_.add(AudioBus::Sfx,block,.35f))return false;
            mixed_actors_|=1u<<slot;
        }
        if(!mixed_actors_)return true;
        return mixer_.finish(out);
    }
private:
    struct Voice {bool active=false;std::size_t cursor=0;};
    std::array<std::array<Voice,4>,kBattleMvpMaxActors> voices_{};
    struct ShotVoice {bool active=false;ShotCue cue=ShotCue::Launch;u8 clip=0,owner=0;std::size_t cursor=0;};
    std::array<ShotVoice,PcmMixer::kMaxSources> shot_voices_{};
    std::array<BorgAudioSlot,kBattleMvpMaxActors> bindings_{};
    static const std::vector<s16>* cue_sample(const BorgAudioSlot& banks,ShotCue kind,unsigned clip){
        const auto lookup=[&](const auto* bank)->const std::vector<s16>*{
            return bank&&clip<bank->size()?&(*bank)[clip]:nullptr;
        };
        switch(kind){
        case ShotCue::Launch:return lookup(banks.launch);
        case ShotCue::Impact:return lookup(banks.impact);
        case ShotCue::Action:return lookup(banks.action);
        case ShotCue::Contact:return lookup(banks.contact);
        case ShotCue::Motion:return lookup(banks.motion);
        case ShotCue::Ground:return lookup(banks.ground);
        case ShotCue::AirDash:return banks.air_dash;
        case ShotCue::Count:return nullptr;
        case ShotCue::Release:return banks.release&&clip<banks.release->size()?&(*banks.release)[clip].pcm:nullptr;
        }
        return nullptr;
    }
    void clear_visit(){
        stats_={};mixed_actors_=dropped_=0;
    }
    std::array<CueStats,unsigned(ShotCue::Count)> stats_{};
    unsigned mixed_actors_=0,dropped_=0,movement_slots_=0;
    std::weak_ptr<const NativeBorgMotionScope> scope_;
    u32 tick_=0;
    PcmMixer mixer_;
};
}
