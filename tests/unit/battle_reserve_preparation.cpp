#include <cstdio>
#include <cstdlib>
#include <set>
#include <tuple>
#include "engine/core/headless_backends.hpp"
#include "engine/gameplay/battle_reserve_round.hpp"
#include "engine/gameplay/portable_battle_duel.hpp"
#include "platform/pc/borg_gameplay_load.hpp"

namespace {
using namespace gf;

void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"reserve preparation: %s\n",why);std::abort();}
}

std::shared_ptr<const BorgGameplayProfile> profile(unsigned hp,bool carrier=false,bool field=false){
    const std::string rules="GFBORG-GAMEPLAY 1\nvariant=normal\nhealth="+std::to_string(hp)+R"(
ko-force-cost=90
movement=grounded-v1|5|13|15
rig-prefix=visual/body.prefix
pose-profile=visual/body.pose
body-record=0
idle=0:0
walk=0:1
air=0:24
dash=0:2
move=opening-slash|b|10|grounded|24|1:1
range=opening-slash|150
melee=opening-slash|9|14|88|38|52|44|12
)"+(carrier?std::string(R"(projectile=late|bullet|1|2|0|0|0|6|120|7|ignore-floor
move=late|x|20|grounded|3|1:1
release=late|1|none|0|late
)"):field?std::string(R"(move=late|x|20|grounded|3|1:1
field=late|1|sphere|40|40|40|120|300|60|95|50|160|80
field-shot-pull=late|enemies|10
)"):std::string{});
    auto parsed=std::make_shared<BorgGameplayProfile>();
    std::string error;
    if(!borg_read_gameplay_profile(rules,parsed.get(),&error))check(false,error.c_str());
    return parsed;
}

BattleMvpConfig config(std::shared_ptr<const BorgGameplayProfile> attacker,
                       std::shared_ptr<const BorgGameplayProfile> receiver,unsigned force){
    BattleMvpConfig c;
    c.packages={std::move(attacker),std::move(receiver)};
    c.spawn={BattlePoint{0,0},BattlePoint{0,100}};
    c.ko_force_pools=BattleKoForcePools{180,u16(force)};
    c.round_rule=BattleMvpRoundRule::ForceExhaustion;
    return c;
}

void visit(NativeBattleMvp& world,bool press=false,const IBattleMvpTerrain* terrain=nullptr,bool held_old_pad=false,
           unsigned attacker=0){
    std::array<GamePadState,2> pads{};
    pads[1-attacker].r=held_old_pad;
    std::array<BorgBattleInputs,2> inputs{};
    if(press)inputs[attacker].pressed=inputs[attacker].held=BorgBattleInputs::b;
    check(world.step_roster(pads,inputs,false,terrain),"shared native combat visit");
}

void fight(NativeBattleMvp& world,const IBattleMvpTerrain* terrain=nullptr,bool held_old_pad=false,unsigned attacker=0){
    for(unsigned n=1;n<=180&&world.result()==BattleMvpResult::Fighting;++n)
        visit(world,n>=8&&(n-8)%32==0,terrain,held_old_pad,attacker);
}

void refuse_and_freeze(){
    const auto defender=profile(1),reserve=profile(220);
    const auto c=config(profile(60),defender,180);
    NativeBattleMvp world;
    check(world.start(c),"start two physical seats");
    BattleReservePreparation preparation,late,wrong_seat;
    check(!preparation.declare(world,2,"test:third",reserve)&&
          !preparation.declare(world,1,"bad",reserve)&&
          !preparation.declare(world,1,"test:old",defender),"refuse extra seat, invalid identity or old binding");
    auto alternate=std::make_shared<BorgGameplayProfile>(*reserve);
    alternate->variant="alternate";
    check(!preparation.declare(world,1,"test:alternate",alternate),"refuse alternate reserve");
    check(preparation.declare(world,1,"test:reserve",reserve)&&
          wrong_seat.declare(world,0,"test:reserve",reserve)&&
          !preparation.declare(world,1,"test:reserve",reserve)&&
          !preparation.at_boundary(world)&&!preparation.body_prepared(world)&&
          !preparation.prepare_body(world,"test:reserve",reserve,{},{},{},{}),"a declaration is not a prepared or live actor");
    fight(world);
    check(world.result()==BattleMvpResult::ContinuationRequired&&world.tick()==17&&
          preparation.at_boundary(world)&&!wrong_seat.at_boundary(world)&&
          !late.declare(world,1,"test:reserve",reserve),"only the predeclared exact KO boundary may prepare");
    const auto clone=std::make_shared<BorgGameplayProfile>(*reserve);
    check(!preparation.prepare_body(world,"test:reserve",clone,{},{},{},{})&&
          !preparation.prepare_body(world,"test:other",reserve,{},{},{},{})&&
          !preparation.prepare_body(world,"test:reserve",reserve,{},{},{},{})&&
          !preparation.body_prepared(world),"reject substituted definition, foreign ID and invalid body bytes");
    visit(world,true);
    check(world.tick()==17&&world.actor_count()==2&&world.actors()[1].health==0&&
          world.config().packages[1]==defender&&(*world.ko_force_remaining())[1]==90,
          "absent valid delivery cannot touch old seat ownership or Force");
    check(world.start(c),"restart exact same slots and profiles");
    fight(world);
    check(world.tick()==17&&world.result()==BattleMvpResult::ContinuationRequired&&!preparation.at_boundary(world),
          "same tick and package pointer in a new round do not revive an old declaration");
    const auto depleted=config(c.packages[0],defender,90);
    BattleReservePreparation no_force;
    check(world.start(depleted)&&no_force.declare(world,1,"test:reserve",reserve),"declare before exact depletion");
    fight(world);
    check(world.result()==BattleMvpResult::GRedWins&&!no_force.at_boundary(world),"exhaustion win never offers a handoff");
    auto default_rule=c;
    default_rule.round_rule=BattleMvpRoundRule::Elimination;
    check(world.start(default_rule)&&!late.declare(world,1,"test:reserve",reserve),"accounting-only mode has no reserve capability");
}

void retained_work(unsigned owner,bool field=false){
    auto c=config(profile(60,owner==0&&!field,owner==0&&field),profile(1,owner==1&&!field,owner==1&&field),180);
    c.spawn[1]={0,146}; // Both bodies are inside melee reach, outside an early carrier overlap.
    NativeBattleMvp world;
    BattleReservePreparation prep;
    check(world.start(c)&&prep.declare(world,1,"test:reserve",profile(220)),"declare retained carrier control");
    check(!prep.audit_gameplay(world),"live battle is outside release audit");
    for(unsigned n=1;n<=24&&world.result()==BattleMvpResult::Fighting;++n){
        const std::array<GamePadState,2> pads{};
        std::array<BorgBattleInputs,2> move{};
        if(n==1)move[owner].pressed=move[owner].held=BorgBattleInputs::x;
        if(n==8)move[0].pressed=move[0].held=BorgBattleInputs::b;
        check(world.step_roster(pads,move,false),"launch then ordinary KO");
    }
    const auto audit=prep.audit_gameplay(world);
    if(!audit||!audit->incumbent_bound||audit->retained_carriers!=unsigned(!field)||audit->deferred_work!=field||
       !audit->historical_ko_debit||
       audit->contact_windows!=1||audit->spent_melee_windows!=1){
        std::fprintf(stderr,"owner=%u tick=%u result=%s shots=%u carriers=%u melee=%u\n",owner,world.tick(),
            battle_mvp_result_name(world.result()),world.shots_spawned(),audit?audit->retained_carriers:0,
            audit?audit->spent_melee_windows:0);
        check(false,"the frozen boundary retains a real carrier and spent strike");
    }
    check(std::count_if(world.projectiles().begin(),world.projectiles().end(),
                       [&](const auto& shot){return shot.active&&shot.owner==owner;})==unsigned(!field)&&
          std::count_if(world.fields().begin(),world.fields().end(),
                       [&](const auto& area){return area.id&&area.owner==owner;})==unsigned(field),
          "live work has exact old or surviving owner");
    auto view=std::make_unique<NativeBattleMvpView>();
    headless::Render backend;RenderEngine render(backend);
    std::string error;
    check(!prep.retire_gameplay(world,*view,render,&error)&&error.find("live carrier, effect")!=std::string::npos&&
          !world.retired_gameplay_seat()&&world.config().packages[1]==c.packages[1],
          "live work refuses before any ownership mutation or presentation check");
    const auto tick=world.tick();
    visit(world);
    check(world.tick()==tick&&prep.audit_gameplay(world)->retained_carriers==unsigned(!field)&&
          prep.audit_gameplay(world)->deferred_work==field,"an idle pad cannot drain frozen work");
}

class AuditFiles final:public IFileSystem {
public:
    bool read(const std::string& path,std::vector<u8>& bytes)override{
        u64 size=0;
        if(!file_size(path,&size)||!size||size>(32u<<20))return false;
        std::ifstream file(path,std::ios::binary);
        bytes.resize(std::size_t(size));
        return bool(file.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(size)));
    }
    bool file_size(const std::string& path,u64* size)override{
        std::error_code error;const auto type=std::filesystem::symlink_status(path,error);
        if(error||!std::filesystem::is_regular_file(type)||!size)return false;
        *size=std::filesystem::file_size(path,error);return !error;
    }
    bool exists(const std::string& path)override{u64 size=0;return file_size(path,&size);}
    bool write(const std::string&,const u8*,std::size_t)override{return false;}
    bool erase(const std::string&)override{return false;}
};

class AuditRender final:public IRenderBackend {
public:
    std::set<u32> textures,draw_textures,returned;
    unsigned releases=0,uploads=0,refuse_upload=0;
    u32 refuse_release=0;
    bool initialize(const RenderConfig&,IWindowBackend*,std::string*)override{return true;}
    void shutdown()override{textures.clear();}
    RenderCapabilities capabilities()const override{return {4096,false,false,"reserve audit"};}
    bool upload_texture(u32 handle,const TextureDesc&)override{
        textures.insert(handle);return ++uploads!=refuse_upload;
    }
    bool release_texture(u32 handle)override{
        ++releases;
        if(handle==refuse_release||!textures.erase(handle))return false;
        returned.insert(handle);return true;
    }
    bool upload_vertices(const Vertex*,std::size_t)override{return true;}
    bool upload_matrix(u32,const f32*)override{return true;}
    void begin_frame(const FrameDesc&)override{draw_textures.clear();}
    void submit(const DrawCall& call)override{
        if(call.texture){check(textures.contains(call.texture),"draw must use a resident texture");draw_textures.insert(call.texture);}
    }
    void end_frame()override{}
    void present()override{}
};

void release_audit(const pc::BorgBattlePackageFiles& tau,const pc::BorgBattlePackageFiles& bomber,const char* art){
    const auto c=config(tau.definition,tau.definition,180);
    AuditFiles files;AuditRender backend;RenderEngine render(backend);
    std::string error;
    check(render.initialize({},nullptr,&error),"initialize audit renderer");
    auto view=std::make_unique<NativeBattleMvpView>();
    const std::array visuals{tau.visuals(),tau.visuals()};
    if(!view->load_packages(files,art,render,std::span(c.packages).first(2),visuals,&error))
        check(false,error.c_str());
    NativeBattleMvp world;
    BattleReservePreparation prep;
    check(world.start(c,view.get())&&prep.declare(world,1,bomber.identity.id,bomber.definition)&&view->update(world,&error),
          "active packaged view before KO");
    auto old=view->source_binding(1);
    auto survivor=view->source_binding(0);
    fight(world,view.get(),true);
    check(world.result()==BattleMvpResult::ContinuationRequired&&!prep.audit_presentation(world,*view,render)&&
          view->update(world,&error),"stale view refused until its frozen-seat pose is observed");
    const auto body=bomber.visuals();
    check(prep.prepare_body(world,bomber.identity.id,bomber.definition,body.model,body.prefix,body.pose,body.motions,&error),
          "prepare detached Time Bomber while the original view is retained");
    const auto gameplay=prep.audit_gameplay(world);
    const auto presented=prep.audit_presentation(world,*view,render);
    check(gameplay&&gameplay->incumbent_bound&&gameplay->retiring_input_or_action&&gameplay->contact_windows==1&&
          gameplay->spent_melee_windows==1&&gameplay->numeric_history_edges==5&&gameplay->published_event_edges==1&&
          !gameplay->retained_carriers&&!gameplay->deferred_work&&gameplay->historical_ko_debit,
          "exact gameplay owners and old-seat journal edges");
    check(presented&&presented->model_binding&&!presented->external_model_borrow&&!presented->frame_open&&
          presented->retained_shared_body_textures&& !old.expired()&&!survivor.expired(),"exact old body binding and shared texture ownership");
    const auto stored=render.shared_texture_receipt(12000);
    check(render.shared_texture_handle(stored)==12000&&backend.textures.contains(12000)&&
          !render.release_texture(12000)&&backend.releases==0,"shared cache cannot be released by the private texture operation");
    check(!prep.retire_presentation(world,*view,render)&&!old.expired()&&!backend.releases,
          "shared incumbent has no scoped retirement authority");
    AuditRender foreign_backend;RenderEngine foreign(foreign_backend);
    const u8 pixel[4]{255,255,255,255};
    check(foreign.upload_texture_shared(12000,{1,1,pixel})&&!prep.audit_presentation(world,*view,foreign),
          "equal numeric handle on a foreign renderer is not the incumbent texture owner");
    foreign.shutdown();
    {
        auto borrowed=old.lock();
        render.begin_frame({});
        const auto in_flight=prep.audit_presentation(world,*view,render);
        check(borrowed&&in_flight&&in_flight->frame_open&&in_flight->external_model_borrow,
              "queued frame and retained model loan are independent blockers");
        check(render.end_frame(),"close the audit frame without releasing a texture");
    }
    const auto stopped=world.tick();
    visit(world,false,view.get());
    const auto drained_input=prep.audit_gameplay(world);
    check(world.tick()==stopped&&drained_input&&!drained_input->retiring_input_or_action&&
          drained_input->numeric_history_edges==5&&drained_input->spent_melee_windows==1&&
          prep.body_prepared(world),"clearing the raw pad cannot discharge gameplay or asset ownership");
    const auto reused=12000+presented->retained_shared_body_textures-1;
    if(reused!=12000){
        const auto previous=render.shared_texture_receipt(reused);
        check(render.upload_texture(reused,{1,1,pixel})&&render.upload_texture_shared(reused,{1,1,pixel})&&
              !render.shared_texture_handle(previous)&&!prep.audit_presentation(world,*view,render),
              "replacing an interior texture at the same handle does not preserve its old receipt");
    }
    view.reset(); // Control: whole-view teardown is not actor-local release.
    check(old.expired()&&survivor.expired()&&render.shared_texture_handle(stored)==12000&&
          prep.audit_gameplay(world)->incumbent_bound,"whole-view drop expires both models, not the shared renderer cache or old world actor");
    render.shutdown();
    check(!render.shared_texture_handle(stored)&&backend.textures.empty()&&world.tick()==stopped&&
          world.config().packages[1]==tau.definition&&world.result()==BattleMvpResult::ContinuationRequired,
          "global renderer shutdown is not a seat commit");
    std::printf("reserve-audit: %u %u %u %u %u %u %u %u %u 1 1 1 continuation-required\n",
        stopped,prep.seat(),gameplay->contact_windows,gameplay->spent_melee_windows,
        gameplay->numeric_history_edges,gameplay->published_event_edges,gameplay->retained_carriers,
        unsigned(gameplay->deferred_work),presented->retained_shared_body_textures);
}

enum class PendingCase {None,Bind,UploadRefused,Readiness};

void owned_release(const pc::BorgBattlePackageFiles& tau,const pc::BorgBattlePackageFiles& bomber,const char* art,
                   unsigned retired,bool fail_backend=false,bool gameplay_release=false,
                   PendingCase pending_case=PendingCase::None){
    const auto c=config(tau.definition,tau.definition,180);
    AuditFiles files;AuditRender backend;RenderEngine render(backend);
    NativeBattleMvpView view;
    const std::array visuals{tau.visuals(),tau.visuals()};
    std::string error;
    check(render.initialize({},nullptr,&error),"initialize temporary renderer");
    if(!view.load_packages(files,art,render,std::span(c.packages).first(2),visuals,&error,"",BattleBodyTextures::OwnedTwoSeat))
        check(false,error.c_str());
    NativeBattleMvp world;
    BattleReservePreparation prep;
    check(world.start(c,&view)&&prep.declare(world,u8(retired),bomber.identity.id,bomber.definition)&&view.update(world,&error),
          "start a two-seat Force trial with separate body owners");
    const auto old=view.source_binding(retired),survivor=view.source_binding(1-retired);
    std::vector<u32> bodies;
    for(auto handle:backend.textures)if(!render.texture_is_shared(handle))bodies.push_back(handle);
    check(bodies.size()==20&&!old.expired()&&!survivor.expired(),"two distinct complete ten-texture Tau sets");
    const auto old_ids=std::span(bodies).subspan(retired*10,10),other_ids=std::span(bodies).subspan((1-retired)*10,10);
    const auto stage_count=backend.textures.size()-bodies.size();
    const auto draw=[&]{
        render.begin_frame({});render.reset_arena();
        check(view.draw(render,world,640,480,&error)>0&&render.end_frame(),"record the actual packaged view draws");
    };
    const auto used=[&](auto ids){return std::any_of(ids.begin(),ids.end(),[&](u32 id){return backend.draw_textures.contains(id);});};
    draw();
    check(view.package_body_draws(retired)>0&&view.package_body_draws(1-retired)>0&&used(old_ids)&&used(other_ids),
          "each initial body samples its own set");
    fight(world,&view,gameplay_release,1-retired);
    check(world.result()==BattleMvpResult::ContinuationRequired&&world.tick()==145&&view.update(world,&error),
          "same frozen normal Tau KO boundary");
    const auto body=bomber.visuals();
    check(prep.prepare_body(world,bomber.identity.id,bomber.definition,body.model,body.prefix,body.pose,body.motions,&error),
          "stage the detached successor without uploading it");
    const auto audit=prep.audit_presentation(world,view,render);
    check(audit&&audit->owned_body_textures==10&&!audit->retained_shared_body_textures&&audit->model_binding,
          "retirement request resolves the incumbent lease, not the shared cache");
    if(gameplay_release)
        check(!prep.retire_gameplay(world,view,render,&error)&&error.find("presentation retirement")!=std::string::npos&&
              !world.retired_gameplay_seat()&&world.config().packages[retired]==tau.definition,
              "body preparation and positive Force cannot substitute for a presentation receipt");
    if(pending_case!=PendingCase::None)
        check(!prep.bind_pending_reserve(world,view,render)&&world.actor_generation(retired)==1,
              "prepared assets cannot bind over an incumbent");
    {
        auto loan=old.lock();
        check(loan&&!prep.retire_presentation(world,view,render)&&backend.releases==0,
              "an external model borrower prevents retirement");
    }
    render.begin_frame({});
    check(!prep.retire_presentation(world,view,render)&&backend.releases==0&&!old.expired()&&
          render.end_frame(),"no texture deletes during an open frame");
    if(fail_backend)backend.refuse_release=old_ids[1];
    check(prep.retire_presentation(world,view,render,&error)!=fail_backend&&
          prep.retired_presentation_textures(world,view,render)==(fail_backend?0u:10u)&&old.expired()&&
          !prep.retire_presentation(world,view,render),"consume the old draw binding once; partial delete issues no receipt");
    const auto returned=fail_backend?1u:10u;
    check(backend.returned.size()==returned&&backend.releases==(fail_backend?2u:10u)&&
          std::equal(backend.returned.begin(),backend.returned.end(),old_ids.begin())&&
          backend.textures.size()==stage_count+20-returned&&
          std::all_of(other_ids.begin(),other_ids.end(),[&](u32 id){return backend.textures.contains(id);}),
          "return only incumbent texture handles; preserve stage and survivor");
    check(view.update(world,&error)&&survivor.lock()==view.source_binding(1-retired).lock()&&
          view.source_binding(retired).expired(),"survivor model binding is not rebuilt");
    draw();
    check(view.package_body_draws(1-retired)>0&&view.package_body_draws(retired)==0&&used(other_ids)&&!used(old_ids),
          "survivor draws after the old body is unavailable");
    if(!gameplay_release)visit(world,true,&view);
    check(world.tick()==145&&world.config().packages[retired]==tau.definition&&world.actors()[retired].health==0&&
          prep.body_prepared(world)&&prep.audit_gameplay(world)->incumbent_bound&&
          world.ko_force_debits()[retired]->after==90,"presentation receipt is not gameplay retirement or new generation");
    if(gameplay_release&&fail_backend){
        check(!prep.retire_gameplay(world,view,render,&error)&&!world.retired_gameplay_seat()&&
              error.find("presentation retirement")!=std::string::npos,"partial texture return cannot release gameplay");
    }else if(gameplay_release){
        const auto other=1-retired;
        const auto frozen=world.presentation_scope();
        const auto& debit=*world.ko_force_debits()[retired];
        const auto before=*world.ko_force_remaining();
        const auto tally=world.team_tally();
        const auto hits=world.hits();
        const auto survivor_snapshot=[&]{
            const auto& a=world.actors()[other];const auto& action=world.package_action(other);
            return std::tuple{a.position,a.facing.x,a.facing.z,a.velocity.x,a.velocity.z,a.action,a.health,
                a.package_move,a.package_frame,a.package_action_born,a.damage_credited,a.damage_taken,a.hits_dealt,
                a.hits_taken,a.hit_history_index,a.hit_history_count,a.hit_history_total,action.move,action.frame,action.cycle};
        };
        const auto owner=survivor_snapshot();
        check(world.package_action(other).move!=BorgBattleActionState::none,"survivor owns a real action at the boundary");
        auto history=world.actors()[other].hit_history;
        for(auto& entry:history)if(entry.type&&entry.slot==retired)entry.slot=BattleMvpHitRecord::retired_slot;
        const auto event_fields=[](const BorgBattleEvent& e){return std::tuple{e.kind,e.tick,e.object,e.actor,e.move,e.recipient,e.frame,e.value};};
        using EventFields=decltype(event_fields(BorgBattleEvent{}));
        std::vector<EventFields> survivor_events,after_events;
        for(const auto& e:world.package_events())
            if(e.actor!=retired&&e.recipient!=retired)survivor_events.push_back(event_fields(e));
        check(!survivor_events.empty()&&prep.audit_gameplay(world)->retiring_input_or_action,
              "keep unrelated events and retire the old held pad");
        auto foreign=std::make_unique<NativeBattleMvpView>();
        check(!prep.retire_gameplay(world,*foreign,render)&&world.config().packages[retired]==tau.definition,
              "a different view cannot spend a receipt");
        check(prep.retire_gameplay(world,view,render,&error),"retire only the frozen incumbent gameplay");
        const auto receipt=prep.retired_gameplay(world);
        const auto& archived=world.retired_gameplay_seat();
        check(receipt&&receipt->spent_windows_closed==1&&receipt->history_edges_invalidated==5&&
              receipt->journal_edges_removed==1&&archived&&archived->seat==retired&&archived->team==retired&&
              archived->maximum_health==60&&archived->damage_taken==60&&archived->hits_taken==5,
              "seal exact invalidations while archiving outgoing combat totals");
        for(const auto& e:world.package_events())after_events.push_back(event_fields(e));
        check(survivor_snapshot()==owner&&world.actors()[other].hit_history==history&&after_events==survivor_events&&
              world.config().packages[other]==tau.definition&&world.team_tally()==tally&&world.hits()==hits&&
              *world.ko_force_remaining()==before&&debit.cost==90&&debit.after==90&&debit.tick==145,
              "retain survivor state, unrelated journal events and round accounting");
        check(!world.config().packages[retired]&&world.maximum_health(retired)==60&&world.target_of(retired)==255&&
              world.package_action(retired).move==BorgBattleActionState::none&&world.actor_count()==2&&
              world.owns_motion_scope(frozen)&&!prep.at_boundary(world)&&!prep.audit_gameplay(world)&&
              !prep.retire_gameplay(world,view,render)&&prep.retired_presentation_textures(world,view,render)==10&&
              prep.body_prepared(world),"vacant seat is a round-local tombstone and both receipts remain valid");
        std::array<GamePadState,2> pads{};std::array<BorgBattleInputs,2> inputs{};
        pads[0].y=true;inputs[retired].pressed=BorgBattleInputs::b;
        check(!world.step_roster(pads,inputs,false,&view)&&!world.set_paused(true)&&world.tick()==145&&
              world.result()==BattleMvpResult::ContinuationRequired&&view.update(world,&error),
              "old pad and restart edges cannot resume the vacancy");
        draw();
        check(view.package_body_draws(other)>0&&view.package_body_draws(retired)==0&&used(other_ids)&&!used(old_ids),
              "gameplay detachment preserves survivor draw with both seat orientations");
        if(pending_case==PendingCase::None){
            std::printf("gameplay-release: %u %u %u %u %u %u %u %u continuation-required\n",retired,world.tick(),
                receipt->spent_windows_closed,receipt->history_edges_invalidated,receipt->journal_edges_removed,
                unsigned(debit.after),archived->damage_taken,world.actor_count());
        }else{
            const auto prior_textures=backend.textures;
            check(!prep.bind_pending_reserve(world,*foreign,render)&&world.actor_generation(retired)==1,
                  "matching view is required even after both retirements");
            render.begin_frame({});
            check(!prep.bind_pending_reserve(world,view,render)&&backend.textures==prior_textures&&
                  !world.pending_reserve()&&render.end_frame(),"an open frame cannot publish a pending body");
            if(pending_case==PendingCase::UploadRefused){
                backend.refuse_upload=backend.uploads+2;
                check(!prep.bind_pending_reserve(world,view,render,&error)&&
                      error.find("texture group")!=std::string::npos&&!prep.pending_binding(world,view,render)&&
                      !world.pending_reserve()&&world.actor_generation(retired)==1&&
                      !world.config().packages[retired]&&backend.textures==prior_textures&&
                      prep.retired_gameplay(world)&&prep.retired_presentation_textures(world,view,render)==10&&
                      !prep.bind_pending_reserve(world,view,render),
                      "a partial upload returns the attempted handles without installing or retrying a generation");
                draw();
                check(view.package_body_draws(other)>0&&view.source_binding(retired).expired(),"failed delivery keeps the survivor view");
            }else{
                if(!prep.bind_pending_reserve(world,view,render,&error))check(false,error.c_str());
                const auto bound=prep.pending_binding(world,view,render);
                const auto& entry=world.actors()[retired];
                const auto& action=world.package_action(retired);
                check(bound&&bound->entry.generation==2&&bound->entry.seat==retired&&bound->entry.tick==145&&
                      bound->rigid_parts==2&&bound->textures>0&&world.actor_generation(other)==1&&
                      world.config().packages[retired]==bomber.definition&&world.actor_count()==2&&
                      world.maximum_health(retired)==220&&entry.health==220&&entry.team==retired&&
                      !entry.damage_taken&&!entry.damage_credited&&!entry.hit_history_index&&!entry.package_damage_serial&&
                      action.move==BorgBattleActionState::none&&!action.armed&&!action.frame&&
                      action.stocks[0]==WeaponStockState{10,10,0,0}&&action.stocks[1]==WeaponStockState{3,3,0,0},
                      "new binding uses a fresh incarnation, HP, stock and rigid-part pose");
                check(!prep.body_prepared(world)&&!prep.retired_gameplay(world)&&!prep.retired_presentation_textures(world,view,render)&&
                      !prep.bind_pending_reserve(world,view,render)&&world.owns_motion_scope(frozen)&&
                      *world.ko_force_remaining()==before&&archived->damage_taken==60&&debit.after==90&&
                      world.team_tally()==tally&&survivor_snapshot()==owner&&
                      world.actors()[other].hit_history==history,
                      "binding is one-shot and does not spend Force or alter the survivor and retired accounting");
                BattleMvpVec low{},high{};
                check(!world.actor_participating(retired)&&world.actor_participating(other)&&
                      world.target_of(other)==255&&world.aim_target_of(other)==255&&
                      world.target_of(retired)==255&&!view.actor_bounds(retired,&low,&high),
                      "fresh HP and bound parts do not admit a receiving target");
                check(!world.step_roster(pads,inputs,false,&view)&&world.tick()==145&&
                      world.result()==BattleMvpResult::ContinuationRequired&&view.update(world,&error),
                      "held input and restart edge still cannot sample the pending generation");
                draw();
                check(view.package_body_draws(other)>0&&used(other_ids)&&!used(old_ids)&&
                      view.package_body_draws(retired)==0&&view.package_part_draws(retired)==0&&
                      !view.source_binding(retired).expired()&&survivor.lock()==view.source_binding(other).lock()&&
                      backend.textures.size()==prior_textures.size()+bound->textures&&
                      std::all_of(backend.draw_textures.begin(),backend.draw_textures.end(),
                                  [&](u32 handle){return prior_textures.contains(handle);}),
                      "owned successor resources are retained but undisplayed; survivor keeps its own draws");
                if(pending_case==PendingCase::Bind)
                    std::printf("pending-reserve: %u 145 2 220 10 3 220 90 %u 2 0 0 continuation-required\n",
                                retired,bound->textures);
                else{
                    const BorgBattleInputs fresh{BorgBattleInputs::b,BorgBattleInputs::b,0};
                    const BorgBattleInputs held{0,BorgBattleInputs::b,0},release{0,0,BorgBattleInputs::b};
                    GamePadState old_pad;old_pad.r=true;
                    AuditRender foreign_backend;RenderEngine wrong_render(foreign_backend);
                    check(!prep.accept_first_reserve_input(world,view,render,{},fresh)&&
                          !prep.publish_reserve_receiver(world,view,render)&&!prep.resume_reserve(world,view,render,{},{})&&
                          !prep.open_reserve_input(world,*foreign,render,{},{})&&
                          !prep.open_reserve_input(world,view,wrong_render,{},{})&&
                          !prep.open_reserve_input(world,view,render,old_pad,{})&&
                          !prep.open_reserve_input(world,view,render,{},held),
                          "binding alone is not input, and a held raw pad or package button is not neutral");
                    check(prep.open_reserve_input(world,view,render,{},{},&error)&&
                          !prep.open_reserve_input(world,view,render,{},{})&&
                          !prep.accept_first_reserve_input(world,view,render,{},held)&&
                          !prep.accept_first_reserve_input(world,view,render,{},release),
                          "require a fresh edge after the new neutral baseline");
                    view.reset_control_test_pose();
                    check(!prep.accept_first_reserve_input(world,view,render,{},fresh)&&view.update(world,&error)&&
                          prep.accept_first_reserve_input(world,view,render,{},fresh)&&
                          !prep.accept_first_reserve_input(world,view,render,{},fresh)&&
                          !prep.resume_reserve(world,view,render,{},{})&&
                          !world.actor_participating(retired)&&world.target_of(other)==255&&
                          !view.actor_bounds(retired,&low,&high)&&world.tick()==145&&
                          action.move==BorgBattleActionState::none&&world.package_events().size()==after_events.size(),
                          "accept one fresh sample without ticking or admitting a receiving query");
                    render.begin_frame({});
                    check(!prep.publish_reserve_receiver(world,view,render)&&render.end_frame()&&
                          !prep.publish_reserve_receiver(world,*foreign,render)&&
                          !prep.publish_reserve_receiver(world,view,wrong_render)&&
                          prep.publish_reserve_receiver(world,view,render,&error),
                          "publish only the exact owned generation at a closed frame");
                    check(!prep.publish_reserve_receiver(world,view,render)&&world.tick()==145&&
                          world.result()==BattleMvpResult::ContinuationRequired&&world.actor_participating(retired)&&
                          portable_duel_end(world,world.tick())==PortableDuelEnd::ContinuationRequired&&
                          world.target_of(other)==retired&&world.aim_target_of(retired)==other&&
                          view.actor_bounds(retired,&low,&high)&&survivor_snapshot()==owner&&
                          world.actors()[other].hit_history==history&&*world.ko_force_remaining()==before,
                          "receiver queries open without simulating either actor or charging Force");
                    draw();
                    check(view.package_body_draws(retired)>0&&view.package_part_draws(retired)>0&&used(other_ids)&&
                          !used(old_ids)&&survivor.lock()==view.source_binding(other).lock(),
                          "published reserve draws its own body and rigid parts");

                    check(!world.step_roster(pads,inputs,false,&view)&&
                          !prep.step_resumed_reserve(world,view,render,pads,inputs)&&
                          !prep.resume_reserve(world,view,render,pads[0],{})&&
                          !prep.resume_reserve(world,view,wrong_render,{},{}),
                          "publishing a receiver cannot bypass the explicit resume or honor a restart");
                    check(prep.resume_reserve(world,view,render,{},{},&error)&&
                          !prep.resume_reserve(world,view,render,{},{})&&world.tick()==146&&
                          world.result()==BattleMvpResult::Fighting&&!world.pending_reserve()&&
                          world.owns_motion_scope(frozen)&&world.actor_generation(retired)==2&&
                          world.actor_generation(other)==1&&*world.ko_force_remaining()==before&&
                          world.team_tally()==tally&&world.hits()==hits&&world.actors()[retired].health==220,
                          "first shared visit resumes this round and does not revive the old strike");
                    const auto started=[&]{
                        return std::any_of(world.package_events().begin(),world.package_events().end(),[&](const auto& e){
                            return e.kind==BorgBattleEventKind::Started&&e.actor==retired&&e.tick==world.tick()&&e.move==0;
                        });
                    };
                    check(started()&&action.move==0&&world.actors()[retired].package_action_born==146&&
                          action.stocks[0].current==10&&action.stocks[1].current==3,
                          "the shared action scheduler consumes the first fresh B without spending dormant stock");

                    pads={};inputs={};
                    check(!prep.step_resumed_reserve(world,view,render,pads,inputs)&&world.tick()==146,
                          "a stale pose cannot authorize the next trial tick");
                    u32 first_received=0;
                    for(unsigned n=0;n<680&&world.result()==BattleMvpResult::Fighting;++n){
                        check(view.update(world,&error),"publish the current active trial pose");
                        inputs[other]=n>=27&&(n-27)%32==0?fresh:BorgBattleInputs{};
                        const auto hp=world.actors()[retired].health;
                        check(prep.step_resumed_reserve(world,view,render,pads,inputs),"advance shared normal melee only");
                        check(!started(),"do not replay the captured fresh input");
                        if(!first_received&&world.actors()[retired].health<hp){
                            check(std::any_of(world.package_events().begin(),world.package_events().end(),[&](const auto& e){
                                return e.kind==BorgBattleEventKind::Hit&&e.actor==other&&e.recipient==retired;
                            }),"new receiving target takes an actual shared melee hit");
                            first_received=world.tick();
                        }
                    }
                    const auto& new_debit=world.ko_force_debits()[retired];
                    check(first_received>146&&new_debit&&new_debit->tick>first_received&&new_debit->cost==220&&
                          new_debit->before==90&&new_debit->after==0&&new_debit->source==other&&
                          archived->ko_debit.cost==90&&archived->ko_debit.before==180&&archived->ko_debit.after==90&&
                          archived->ko_debit.tick==145&&world.actors()[other].health==48&&
                          world.result()==(retired==0?BattleMvpResult::SasukeWins:BattleMvpResult::GRedWins)&&
                          portable_duel_end(world,world.tick())==PortableDuelEnd::UnsupportedBattle&&
                          view.update(world,&error)&&!prep.step_resumed_reserve(world,view,render,pads,inputs),
                          "generation two can deal and receive damage; its own KO debit cannot erase the retired debit");
                    std::printf("reserve-readiness: %u 2 145 145 146 %u %u 90 220 %s\n",
                                retired,first_received,new_debit->tick,battle_mvp_result_name(world.result()));
                }
            }
        }
    }else if(!fail_backend)
        std::printf("owned-release: %u %u 10 10 1 0 continuation-required\n",retired,world.tick());
    check(world.start(c,&view)&&!view.update(world,&error)&&!prep.retired_presentation_textures(world,view,render)&&
          !prep.retired_gameplay(world)&&!world.retired_gameplay_seat()&&!prep.pending_binding(world,view,render)&&
           !world.pending_reserve()&&world.actor_generation(retired)==1&&
           !prep.open_reserve_input(world,view,render,{},{})&&!prep.publish_reserve_receiver(world,view,render)&&
           !prep.resume_reserve(world,view,render,{},{}),
          "a new round cannot use the partially retired view or its proof");
    render.shutdown();
}

void authored_round_refusals(const pc::BorgBattlePackageFiles& tau,const pc::BorgBattlePackageFiles& bomber){
    const auto c=config(tau.definition,tau.definition,180);
    NativeBattleMvp world;
    BattleReserveRound round,wrong_id;
    const BattleRosterPresetReserve wrong_seat{0,bomber.identity.id,"normal"};
    check(world.start(c)&&!wrong_id.arm(wrong_seat,tau.identity.id,bomber.definition,bomber.visuals(),world)&&
          round.arm(wrong_seat,bomber.identity.id,bomber.definition,bomber.visuals(),world),
          "only the exact installed reserve can be staged at tick zero");
    fight(world); // Seat 1 loses, but only seat 0 has a declaration.
    const auto stopped=world.tick();
    auto view=std::make_unique<NativeBattleMvpView>();
    AuditRender backend;RenderEngine render(backend);
    round.poll(world,*view,render,{});
    check(round.phase()==BattleReserveRound::Phase::Blocked&&round.refusal()=="no declared reserve for this KO"&&
          world.result()==BattleMvpResult::ContinuationRequired&&
          world.tick()==stopped&&world.actor_generation(1)==1&&!world.pending_reserve()&&!world.retired_gameplay_seat()&&
          *world.ko_force_remaining()==BattleKoForcePools{180,90}&&!backend.releases,
          "a wrong-seat KO cannot borrow the other seat's declaration");
}

void queue_return_refusal(const pc::BorgBattlePackageFiles& tau,const pc::BorgBattlePackageFiles& bomber,const char* art){
    const auto c=config(tau.definition,tau.definition,350);
    AuditFiles files;AuditRender backend;RenderEngine render(backend);
    NativeBattleMvpView view;
    NativeBattleMvp world;
    BattleReserveRound round;
    auto authored=std::make_shared<BorgGameplayProfile>(*tau.definition);
    authored->health=24;authored->ko_force_cost=220;authored->moves[0].melee->damage=3;
    const std::shared_ptr<const BorgGameplayProfile> middle=authored;
    const BattleRosterPresetReserve first{1,"example:queue-middle","normal"},last{1,bomber.identity.id,"normal"};
    const std::array queue{BattleReserveRound::Candidate{first,first.borg,middle,tau.visuals()},
                           BattleReserveRound::Candidate{last,last.borg,bomber.definition,bomber.visuals()}};
    const std::array visuals{tau.visuals(),tau.visuals()};
    std::string error;
    check(render.initialize({},nullptr,&error)&&
          view.load_packages(files,art,render,std::span(c.packages).first(2),visuals,&error,"",BattleBodyTextures::OwnedTwoSeat)&&
          world.start(c,&view)&&view.update(world,&error)&&round.arm_queue(queue,world,&error),
          "open two body-only retirement opportunities in order");
    const auto initial=backend.textures;
    const auto survivor=view.source_binding(0);
    fight(world,&view);
    check(world.tick()==145&&view.update(world,&error),"first queued KO");
    round.poll(world,view,render,{});
    round.poll(world,view,render,{});
    GamePadState attack;attack.a=true;
    round.poll(world,view,render,attack);
    round.poll(world,view,render,attack);
    const auto movement=NativeBattleMvpView::roster_movement_frame(world);
    check(round.phase()==BattleReserveRound::Phase::Ready&&round.entries_bound()==1&&
          round.bound_id()==first.borg&&round.step(world,view,render,{},{},movement,&error)&&view.update(world,&error),
          "publish and start only the first reserve");
    const auto incumbent=view.source_binding(1);
    std::vector<u32> intermediate;
    for(u32 handle:backend.textures)if(!initial.contains(handle))intermediate.push_back(handle);
    check(intermediate.size()==10&&backend.returned.size()==10&&!incumbent.expired(),
          "first reserve owns ten newly leased body textures");
    for(unsigned n=0;n<110&&world.result()==BattleMvpResult::Fighting;++n){
        std::array<BorgBattleInputs,2> buttons{};
        if(world.tick()%32==7)buttons[0]={BorgBattleInputs::b,BorgBattleInputs::b,0};
        check(round.step(world,view,render,{},buttons,movement,&error)&&view.update(world,&error),
              "same stage and survivor continue to second KO");
    }
    const auto stopped=world.tick();
    check(world.result()==BattleMvpResult::ContinuationRequired&&(*world.ko_force_remaining())[1]==40,
          "second KO qualifies for queue selection but not for bypassing resource return");
    backend.refuse_release=intermediate[1];
    round.poll(world,view,render,{});
    backend.refuse_release=0; // A partially returned lease is not retryable.
    round.poll(world,view,render,{});
    const auto* old=world.retired_gameplay_generation(1,1);
    check(round.phase()==BattleReserveRound::Phase::Blocked&&round.entries_bound()==1&&
          round.refusal().find("partial presentation retirement")!=std::string::npos&&
          world.tick()==stopped&&world.actor_generation(1)==2&&!world.pending_reserve()&&
          !world.retired_gameplay_generation(1,2)&&old&&old->ko_debit.before==350&&old->ko_debit.after==260&&
          world.config().packages[1]==middle&&world.ko_force_debits()[1]->after==40&&
          incumbent.expired()&&survivor.lock()==view.source_binding(0).lock()&&
          backend.releases==12&&backend.returned.size()==11&&backend.textures.contains(intermediate[1]),
          "partial second return cannot consume the next entry, rewrite history, or advance the clock");
    render.begin_frame({});render.reset_arena();
    check(view.draw(render,world,640,480,&error)>0&&render.end_frame()&&view.package_body_draws(0)>0&&
          view.package_body_draws(1)==0,"failed second retirement leaves the survivor draw usable");
    render.shutdown();
}

void installed(const char* root,const char* art=nullptr,bool owned=false,bool gameplay=false,
               PendingCase pending=PendingCase::None,bool queue=false){
    const auto catalogue=pc::scan_borg_packages(root);
    pc::BorgBattlePackageFiles tau,bomber;
    std::string error;
    const bool ok=pc::load_borg_battle_package(root,catalogue,"gg4e08:0807","normal",&tau,&error)&&
                  pc::load_borg_battle_package(root,catalogue,"gg4e08:0106","normal",&bomber,&error);
    check(ok,error.c_str());
    check(tau.definition->health==60&&tau.definition->ko_force_cost==90&&bomber.definition->health==220,
          "actual normal Tau/Time Bomber package scope");
    if(queue){queue_return_refusal(tau,bomber,art);return;}
    if(art&&pending!=PendingCase::None){
        check(bomber.definition->ko_force_cost==220&&bomber.definition->stocks.size()==2,
              "generate the opt-in Time Bomber reserve package first");
        owned_release(tau,bomber,art,0,false,true,pending);
        owned_release(tau,bomber,art,1,false,true,pending);
        if(pending==PendingCase::Bind)owned_release(tau,bomber,art,1,false,true,PendingCase::UploadRefused);
        if(pending==PendingCase::Readiness)authored_round_refusals(tau,bomber);
        return;
    }
    if(art&&owned){
        owned_release(tau,bomber,art,0,false,gameplay);
        owned_release(tau,bomber,art,1,false,gameplay);
        owned_release(tau,bomber,art,1,true,gameplay);
        return;
    }
    if(art){release_audit(tau,bomber,art);return;}
    const auto c=config(tau.definition,tau.definition,180);
    NativeBattleMvp world;
    BattleReservePreparation prep;
    check(world.start(c)&&prep.declare(world,1,bomber.identity.id,bomber.definition),"declare exact outgoing seat and incoming package");
    const auto bytes=bomber.visuals(),older=tau.visuals();
    NativeBattleMvpBorg old_view;
    check(old_view.load_package(tau.definition,older.model,older.prefix,older.pose,older.motions,&error),
          "load the old Tau presentation through the same Borg loader");
    check(old_view.update(world.actors()[1],world.tick(),&error),"old seat has its own initial pose");
    fight(world);
    check(world.result()==BattleMvpResult::ContinuationRequired&&prep.at_boundary(world),"installed Tau reaches the same Force refusal");
    const auto tick=world.tick();
    check(!prep.prepare_body(world,bomber.identity.id,bomber.definition,bytes.model,bytes.prefix,bytes.pose,{},&error),
          "incomplete motion delivery must not stage a reserve body");
    if(!prep.prepare_body(world,bomber.identity.id,bomber.definition,bytes.model,bytes.prefix,bytes.pose,bytes.motions,&error))
        check(false,error.c_str());
    check(prep.body_prepared(world)&&prep.seat()==1&&prep.reserve_id()=="gg4e08:0106"&&
          !prep.prepare_body(world,bomber.identity.id,bomber.definition,bytes.model,bytes.prefix,bytes.pose,bytes.motions),
          "prepare one detached successor body, not another actor or duplicate delivery");
    visit(world,true);
    check(world.config().packages[1]==tau.definition&&world.tick()==tick&&world.actors()[1].health==0&&
          world.actor_count()==2&&world.result()==BattleMvpResult::ContinuationRequired&&
          *world.ko_force_remaining()==BattleKoForcePools{180,90}&&world.actors()[0].damage_credited==60,
          "preflight and later pad cannot release, resume or advance the old actor");
    std::printf("native-reserve: %u 1 60 0 220 90 1 2 continuation-required\n",tick);
    check(world.start(c)&&!prep.body_prepared(world)&&!prep.at_boundary(world),"prepared body no longer belongs after restart");
}
}

int main(int argc,char** argv){
    if(argc==3&&std::string_view(argv[1])=="--installed"){installed(argv[2]);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--release-audit"){installed(argv[2],argv[3]);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--owned-release"){installed(argv[2],argv[3],true);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--gameplay-release"){installed(argv[2],argv[3],true,true);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--pending-reserve"){installed(argv[2],argv[3],true,true,PendingCase::Bind);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--reserve-readiness"){installed(argv[2],argv[3],true,true,PendingCase::Readiness);return 0;}
    if(argc==4&&std::string_view(argv[1])=="--reserve-queue-refusal"){installed(argv[2],argv[3],true,true,PendingCase::None,true);return 0;}
    check(argc==1,"expected --installed BORGS_ROOT or a reserve trial option with BORGS_ROOT ART_ROOT");
    refuse_and_freeze();
    retained_work(0);retained_work(1);retained_work(0,true);
}
