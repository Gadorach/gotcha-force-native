// End-to-end view-local wall rendering; the Python runner supplies owned art.
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include "engine/gameplay/native_battle_mvp_view.hpp"

namespace {
using namespace gf;
void check(bool value,const char* message){
    if(!value){std::fprintf(stderr,"stage viewport render: %s\n",message);std::exit(1);}
}
class ReadOnlyFiles final:public IFileSystem {
public:
    bool read(const std::string& path,std::vector<u8>& bytes) override{
        u64 size=0;if(!file_size(path,&size)||size>(32u<<20))return false;
        std::ifstream in(path,std::ios::binary);
        if(!in)return false;
        bytes.assign(std::istreambuf_iterator<char>(in),{});
        return bytes.size()==size;
    }
    bool file_size(const std::string& path,u64* out) override{
        std::error_code ec;const auto size=std::filesystem::file_size(path,ec);
        if(ec||!out)return false;
        *out=size;return true;
    }
    bool exists(const std::string& path) override{
        std::error_code ec;return std::filesystem::exists(path,ec);
    }
    bool write(const std::string&,const u8*,std::size_t) override{return false;}
    bool erase(const std::string&) override{return false;}
};
class Capture final:public IRenderBackend {
public:
    unsigned normal_wall=0,faded_wall=0,normal_rock=0,faded_rock=0;u8 opacity=0,rock_opacity=0;
    unsigned ink_draws=0;u8 ink_alpha=0;
    std::array<unsigned,2> split_draws{};
    struct MarkDraw {unsigned half;u32 colour;f32 x,y;u8 alpha;std::size_t index;};
    std::vector<MarkDraw> marks;
    std::vector<std::array<f32,2>> warning_points;
    std::array<std::vector<unsigned>,2> opaque_owners{};
    std::vector<std::array<unsigned,9>> submissions;
    bool initialize(const RenderConfig&,IWindowBackend*,std::string*) override{return true;}
    void shutdown() override{}
    RenderCapabilities capabilities()const override{return {4096,false,false,"stage viewport capture"};}
    bool upload_vertices(const Vertex* vertex,std::size_t count) override{
        if(!count){vertices_.clear();return true;}
        vertices_.assign(vertex,vertex+count);return true;
    }
    bool upload_texture(u32 handle,const TextureDesc& desc) override{
        if(desc.width==kInkSplatterSize&&desc.height==kInkSplatterSize)ink_texture_=handle;
        return true;
    }
    bool upload_matrix(u32,const f32*) override{return true;}
    void begin_frame(const FrameDesc&) override{normal_wall=faded_wall=normal_rock=faded_rock=ink_draws=0;opacity=rock_opacity=ink_alpha=0;submissions.clear();split_draws={};opaque_owners={};marks.clear();warning_points.clear();}
    void submit(const DrawCall& call) override{
        if(call.viewport!=RenderViewport{}){
            const unsigned half=call.viewport.y!=0;
            check(call.viewport==RenderViewport{0,half?240u:0u,640,half?241u:240u,640,481},
                  "both halves cover the odd-height canvas without overlap");
            ++split_draws[half];
        }
        const auto start=std::size_t(call.vertex_first),count=std::size_t(call.vertex_count);
        check(start<=vertices_.size()&&count<=vertices_.size()-start,"submitted vertex range");
        if(!count)return;
        const auto first=vertices_.begin()+start,last=first+count;
        const auto alpha=first->a;
        if(!call.texture&&!call.depth_test&&(count==60||count==351||count==354))
            warning_points.push_back({first->x,first->y});
        if(call.texture>=31000&&call.texture<32000){
            check(call.blend&&call.texture_colour_lerp&&!call.depth_test&&!call.depth_write,"foreground target material");
            marks.push_back({unsigned(call.viewport.y!=0),call.texture_high_colour,first->x,first->y,alpha,submissions.size()});
        }
        if(call.texture>=32000&&call.texture<33000)
            check(call.blend&&!call.depth_test&&!call.depth_write&&!call.texture_colour_lerp&&count==72,
                  "name strip uses its own palette above the world");
        if(call.viewport!=RenderViewport{}&&!call.blend&&call.depth_test&&call.depth_write){
            const unsigned rgb=(unsigned(first->r)<<16)|(unsigned(first->g)<<8)|first->b;
            auto& owners=opaque_owners[call.viewport.y!=0];
            const unsigned owner=rgb==0x4ba6a3?2:rgb==0xd55848?1:rgb==0x314255?3:0;
            if(owner&&(owners.empty()||owners.back()!=owner))owners.push_back(owner);
            // Workshop has no archive rig. Even a face turned away from
            // the directional light receives material ambient * 180/255.
            if(owner)for(auto it=first;it!=last;++it){
                check(it->light[0]>=it->r*180/255&&it->light[1]>=it->g*180/255&&
                      it->light[2]>=it->b*180/255,"fallback ambient reaches both fighters and floor");
            }
        }
        if(ink_texture_&&call.texture==ink_texture_){
            check(call.blend&&!call.depth_test&&!call.depth_write&&count==6,"ink is a textured UI quad only");
            ++ink_draws;ink_alpha=alpha;
        }
        submissions.push_back({unsigned(count),call.blend,call.depth_test,call.depth_write,call.texture,first->r,first->g,first->b,alpha});
        if(!call.blend&&call.depth_test&&call.depth_write&&alpha==255&&
           std::all_of(first,last,[](const auto& v){return v.r==0x7a&&v.g==0x87&&v.b==0x94&&v.a==255;}))++normal_wall;
        if(!call.blend&&call.depth_test&&call.depth_write&&alpha==255&&
           std::all_of(first,last,[](const auto& v){return v.r==0x54&&v.g==0x78&&v.b==0x60&&v.a==255;}))++normal_rock;
        if(call.blend&&call.depth_test&&!call.depth_write&&!call.texture&&alpha>0&&alpha<255&&
           std::all_of(first,last,[alpha](const auto& v){return !v.r&&!v.g&&!v.b&&v.a==alpha;})){
            ++faded_wall;opacity=alpha;
        }
        if(call.blend&&call.depth_test&&!call.depth_write&&alpha>0&&alpha<255&&
           std::all_of(first,last,[alpha](const auto& v){return v.r==0x20&&v.g==0x30&&v.b==0x29&&v.a==alpha;})){
            ++faded_rock;rock_opacity=alpha;
        }
    }
    void end_frame() override{}
    void present() override{}
    void describe()const{
        std::fprintf(stderr,"normal=%u faded=%u opacity=%u; count blend test write tex r g b a:\n",normal_wall,faded_wall,unsigned(opacity));
        for(const auto& row:submissions){for(auto value:row)std::fprintf(stderr,"%u ",value);std::fputc('\n',stderr);}
    }
private:
    std::vector<Vertex> vertices_;
    u32 ink_texture_=0;
};
}
int main(int argc,char** argv){
    {
        BattleIncomingClock clock;
        auto visit=[&](u32 tick,u8 mask,u32 owner=1){clock.visit(tick,owner,mask,30,4096);};
        visit(1,1);
        check(clock.sectors[0].left==29&&clock.sectors[0].phase==4096&&clock.sectors[0].visible,
              "first warning includes the first pulse and decrements the hold");
        visit(1,1);
        check(clock.sectors[0].left==29&&clock.sectors[0].phase==4096,"same publication is idempotent");
        for(unsigned t=2;t<=30;++t)visit(t,t==5?3:0);
        check(clock.sectors[0].visible&&!clock.sectors[0].left&&clock.sectors[1].left==4,
              "refresh does not restart the timer; sectors have independent ages");
        visit(31,1);visit(32,0);
        check(!clock.sectors[0].visible&&clock.sectors[1].visible,"a live request can outlast the hold");
        visit(33,1);
        check(clock.sectors[0].phase==0&&clock.sectors[0].left==29,"phase resumes across hidden visits");
        visit(34,8,2);
        check(!clock.sectors[0].visible&&!clock.sectors[1].visible&&clock.sectors[3].visible,
              "seat replacement clears the previous owner's indicators");
        visit(36,0,2);
        check(!clock.sectors[3].visible,"missing publication cannot retain a warning");
    }
    {
        BattleTargetMark mark;mark.point={300,400,0};
        const auto sample=[&](f32 range,f32 scale,f32 timer,u16 flags,bool melee=true){
            battle_target_mark_state(mark,{}, {500,range},scale,timer,flags,melee);
        };
        sample(499,1,0,0);
        check(!mark.melee&&mark.in_range&&!mark.protected_target,"XYZ distance, inclusive outer ring");
        sample(500,1,.01f,0);
        check(mark.melee&&mark.in_range&&mark.protected_target,"exact melee threshold and positive timer");
        sample(800,1,.01f,0,false);
        check(!mark.melee&&mark.in_range&&mark.protected_target,"ranged B keeps the protected gear inside the HUD cutoff");
        battle_target_mark_state(mark,{},{0,500},1,0,0,false);
        check(mark.in_range&&!mark.melee,"close range alone retains the gear when B cannot start melee");
        battle_target_mark_state(mark,{},{0,499},1,0,0,true);
        check(!mark.in_range&&!mark.melee,"outside both cockpit ranges uses only the distant ring");
        sample(400,2,0,2);
        check(mark.melee&&mark.protected_target,"enlarged reach and protection flag");
        sample(900,.5f,0,1);
        check(!mark.melee&&!mark.protected_target,"reduced reach and unrelated flag");
        BattlePreparedTarget prepared{{{1,1,8},{60,80,0}},1,{},1};
        battle_target_mark_state(mark,{}, {99,100},1,0,0,true,&prepared);
        check(mark.melee&&mark.in_range&&mark.point==BattleMvpVec{300,400,0},
              "previous centre controls close range while current centre projects");
        prepared.target.center64[1]=81;
        battle_target_mark_state(mark,mark.point,{99,100},1,0,0,true,&prepared);
        check(!mark.melee&&!mark.in_range,"current root cannot retroactively change prepared range");
        CollisionRegistrationOwnerFields owner;
        owner.declared=owner.present=true;owner.active00=1;owner.active76c=8;owner.timer720=60;owner.suppressed272=2;
        Mat4 frame;frame.at(2,3)=40;
        std::optional<BattleMvpVec> anchor;
        auto publish=[&]{return battle_target_anchor_point(owner,3,frame,{0,1,0},&anchor);};
        check(publish()&&anchor==BattleMvpVec{0,1,40},"protected receiver remains a target");
        owner.active76c=4;check(publish()&&!anchor,"joint masked");
        owner.active76c=8;owner.suppressed272=0x400;check(publish()&&!anchor,"target list masked");
        owner.suppressed272=0;frame.at(0,0)=.01f;check(publish()&&!anchor,"degenerate column equality");
        frame.at(0,0)=.0101f;check(publish()&&anchor,"nonuniform live column");
        frame.at(2,3)=NAN;check(!publish(),"nonfinite target pose refuses");
        mark.point={};
        sample(0,1,0,0);
        check(!mark.melee,"zero melee range disables spikes even at coincidence");
        Camera camera;camera.viewport_width=1920;camera.viewport_height=1080;
        check(BattleTargetHud::pixel_scale(camera,false)==2.25f,"widescreen keeps square HUD units");
        camera.viewport_height=540;
        check(BattleTargetHud::pixel_scale(camera,true)==2.25f,"horizontal split retains the same pixel aspect");
    }
    {
        BattleMvpProjectile shot{};
        const auto colour=[&](bool friendly){
            const auto c=battle_projectile_colour(shot,friendly);return std::array<u8,3>{c.r,c.g,c.b};
        };
        shot.owner=3;shot.from_package=true;
        check(colour(true)==std::array<u8,3>{120,180,255}&&colour(false)==std::array<u8,3>{255,100,65},
              "procedural tint depends on viewer relation, independent of owner seat");
        shot.package_look={18,{255,150,60}};
        check(colour(true)==shot.package_look.rgb&&colour(false)==shot.package_look.rgb,"authored colour stays fixed");
        shot={};
        shot.velocity={0,0,32};shot.position={11,12,13};shot.born_tick=50;
        BorgProjectileRecordLook look{15,100,-4096};
        Mat4 first,other;
        const auto sample=[&](u32 at,Mat4* out){
            return NativeBattleMvpView::spinning_record_world(shot,at,look,out);
        };
        check(!sample(49,&first)&&sample(50,&first)&&std::abs(first.at(0,2)+.38268343f)<1e-6f&&
              std::abs(first.at(0,0)-.92387953f)<1e-6f&&first.at(1,1)==1&&
              first.at(0,3)==11&&first.at(1,3)==12&&first.at(2,3)==13,"first spin on allocation, local Y");
        const auto same=[&]{return std::equal(std::begin(first.m),std::end(first.m),std::begin(other.m));};
        check(sample(50,&other)&&same()&&sample(51,&other)&&!same()&&
              sample(66,&other)&&same(),"repeat views, visit advance and 16-visit wrap");
        shot.velocity={32,0,0};look.scale_percent=200;
        check(sample(65,&other)&&other.at(0,2)==2&&other.at(1,1)==2&&other.at(2,0)==-2,
              "velocity basis before local spin and scale");
        shot.velocity={0,32,0};check(sample(65,&other)&&other.at(1,2)==2,"vertical fallback");
        shot.velocity={};check(!sample(65,&other),"degenerate flight refuses");
        look={14,200,6144,true};shot.record_launch_yaw=10240;
        check(sample(50,&first)&&std::abs(first.at(0,2)-2)<1e-6f&&first.at(1,1)==2&&first.at(1,3)==12,
              "upright launch yaw includes first active visit");
        shot.velocity={2,-7,1};
        check(sample(50,&other)&&same()&&sample(51,&other)&&!same()&&other.at(1,1)==2&&
              sample(82,&other)&&same(),"yaw ignores gravity, wraps, and repeats under redraw");
    }
    check(argc==2,"generated stage root argument required");
    const std::string root=argv[1];ReadOnlyFiles files;Capture backend;RenderEngine render(backend);
    std::string error;
    check(render.initialize({640,480,false,true,"stage view"},nullptr,&error),error.c_str());
    BattleMvpConfig config;
    std::array<BorgBattleVisualAssets,2> assets{};
    std::array<std::array<std::vector<u8>,4>,2> bytes;
    for(unsigned i=0;i<2;++i){
        const auto base=root+"/borgs/"+(i==0?"flight-stick/":"jump-stick/");
        std::vector<u8> declaration;
        check(files.read(base+"gameplay.txt",declaration),"package declaration");
        auto profile=std::make_shared<BorgGameplayProfile>();
        const bool parsed=borg_read_gameplay_profile({reinterpret_cast<const char*>(declaration.data()),declaration.size()},profile.get(),&error);
        check(parsed,error.c_str());config.packages[i]=profile;
        constexpr std::array names{"body.hsd","body.prefix","body.pose","body.motions"};
        const auto view=[&](unsigned index){return ByteView{bytes[i][index].data(),bytes[i][index].size()};};
        for(unsigned j=0;j<names.size();++j)check(files.read(base+names[j],bytes[i][j]),"owned rig asset");
        assets[i]={view(0),view(1),view(2),view(3)};
    }
    NativeBattleMvp world;NativeBattleMvpView scene;
    const auto* hud_root=std::getenv("GF_TARGET_HUD");
    const bool names=hud_root&&files.exists(std::string(hud_root)+"/badges.gfh");
    const bool arrows=hud_root&&files.exists(std::string(hud_root)+"/arrows.gfh");
    const auto bind_hud=[&](NativeBattleMvpView& view,bool split){
        if(!hud_root)return;
        std::vector<u8> data;
        check(files.read(std::string(hud_root)+(split?"/split.gfh":"/single.gfh"),data),"cockpit fixture");
        const ByteView hud{data.data(),data.size()};
        BattleTargetHud probe;
        check(!probe.load(hud,!split,render,&error)&&!probe.load({hud.data,23},split,render,&error),"wrong layout or size refuses");
        std::vector<u8> team;
        if(arrows){
            check(files.read(std::string(hud_root)+"/arrows.gfh",team)&&team.size()==10,"team target fixture");
            auto duplicate=team;
            duplicate[8]=team[6];duplicate[9]=team[7];
            check(!probe.load(hud,split,render,&error,{},{team.data(),9})&&
                  !probe.load(hud,split,render,&error,{},{duplicate.data(),duplicate.size()}),
                  "truncated or duplicate arrow records refuse");
        }
        const ByteView arrow_bank{team.data(),team.size()};
        check(probe.load(hud,split,render,&error,{},arrow_bank)&&probe.has_arrows()==arrows,"load isolated target fixture");
        Camera camera;camera.eye[2]=1000;camera.far_plane=3000;camera.target[2]=0;
        camera.viewport_width=640;camera.viewport_height=split?240:480;
        BattleTargetMark mark;mark.seat=1;mark.point={0,0,0};
        BattleTargetHud::Projection projected;
        check(probe.project(camera,mark,&projected)&&projected.x==320&&projected.y==camera.viewport_height*.5f,
              "camera centre maps to the viewport centre");
        mark.point[2]=1100;
        check(!probe.project(camera,mark,&projected),"behind camera cannot mirror a ring");
        mark.point={100000,0,0};
        check(!probe.project(camera,mark,&projected),"fully offscreen ring skipped");
        mark.point={0,0,0};
        const auto plain=[&](f32 distance){
            battle_target_mark_state(mark,{0,0,distance},{5500,800},1,1,0,false);
            render.begin_frame({0,0,0,0});render.reset_arena();
            check(probe.project(camera,mark,&projected)&&probe.draw_ring(render,camera,mark,0,projected)==1&&
                  render.end_frame()&&backend.marks.size()==1,"ranged B never submits the spike mesh");
            return backend.marks.front();
        };
        const auto close=plain(500),ranged=plain(5500),distant=plain(5501);
        check(close.x==ranged.x&&close.y==ranged.y&&close.colour==0xffea0000&&
              (ranged.x!=distant.x||ranged.y!=distant.y),"only beyond lock range uses the broken ring");
        battle_target_mark_state(mark,{0,0,500},{5500,800},1,1,0,true);
        auto sample=[&](u32 tick){
            render.begin_frame({tick,0,0,0});render.reset_arena();
            check(probe.project(camera,mark,&projected)&&probe.draw_ring(render,camera,mark,tick,projected)==2&&
                  render.end_frame()&&backend.marks.size()==2,"close ring and spikes");
            check(backend.marks[0].colour==0xffea0000&&backend.marks[1].colour==0xffea0000,
                  "protected colour selector on both meshes");
            return backend.marks;
        };
        const auto initial=sample(0),half=sample(4),wrap=sample(8),turn=sample(64);
        check(initial[0].x==ranged.x&&initial[0].y==ranged.y,"melee adds spikes to the same ranged gear");
        check(initial[1].alpha==255&&(half[1].alpha==127||half[1].alpha==128)&&wrap[1].alpha==255&&
              initial[0].x!=half[0].x&&initial[0].x==turn[0].x&&initial[0].y==turn[0].y,
              "eight-visit spike pulse and 64-visit rotation");
        if(arrows){
            const auto arrow=[&](u32 tick,bool in_range,bool protected_target){
                mark.in_range=in_range;mark.protected_target=protected_target;
                render.begin_frame({tick,0,0,0});render.reset_arena();
                check(probe.draw_arrows(render,camera,mark,tick,projected)==1&&render.end_frame()&&
                      backend.marks.size()==1,"teammate draws one arrow group without status or spikes");
                const auto& draw=backend.marks.front();
                check(draw.colour==(protected_target?0xffea0000:0x005eff00)&&draw.alpha==255,
                      "team arrow colour follows the target protection selector");
                return std::pair{draw,backend.submissions.at(draw.index)[4]};
            };
            const auto [start,filled]=arrow(0,true,false);
            const auto [quarter,outline]=arrow(16,false,false);
            const auto [full,again]=arrow(64,true,true);
            check(filled!=outline&&filled==again&&start.x==full.x&&start.y==full.y,"two arrow records and full turn");
            check(std::abs(quarter.x-projected.x+start.y-projected.y)<.001f&&
                  std::abs(quarter.y-projected.y-start.x+projected.x)<.001f,"clockwise quarter turn in screen space");
        }
        std::vector<u8> incoming;
        const auto path=std::string(hud_root)+(split?"/incoming-split.gfh":"/incoming.gfh");
        if(files.exists(path)){
            check(files.read(path,incoming),"incoming HUD fixture");
            const ByteView warning{incoming.data(),incoming.size()};
            const bool legacy=!split&&incoming.size()==BattleIncomingHud::legacy_bytes;
            check(legacy||incoming.size()==BattleIncomingHud::bytes(split),"warning profile extent");
            const int layer=legacy?28:44;
            const auto refuses=[&](int offset,u8 value){
                auto bad=incoming;bad[offset]=value;
                check(!probe.load(hud,split,render,&error,{},arrow_bank,{bad.data(),bad.size()}),
                      "bad layout, clock, lens, lights, channel or placement refuses");
            };
            check(!probe.load(hud,split,render,&error,{},arrow_bank,{warning.data,warning.size-1}),
                  "truncated incoming HUD");
            refuses(5,3);refuses(7,!split);refuses(9,0);refuses(13,3);
            refuses(layer+1,39);refuses(layer+7,0);refuses(layer+8,0x7f);refuses(layer+21,32);
            if(!legacy){
                refuses(28,0);refuses(32,0);refuses(36,0x7f);refuses(40,0);
                if(split)refuses(layer+160+12,incoming[layer+12]); // bottom row in top viewport
                if(!split){
                    auto v1=incoming;v1[5]=1;
                    v1.erase(v1.begin()+28,v1.begin()+44);
                    check(probe.load(hud,false,render,&error,{},arrow_bank,{v1.data(),v1.size()}),
                          "legacy single-view profile remains supported");
                }
            }
            check(probe.load(hud,split,render,&error,{},arrow_bank,warning)&&probe.incoming(),
                  "projectile indicator loads");
            f32 first_y=0;
            for(unsigned viewer=0;viewer<(split?2u:1u);++viewer){
                BattleIncomingClock clock;
                probe.incoming()->visit(clock,1,1,15);
                for(unsigned repeat=0;repeat<2;++repeat){
                    render.begin_frame({1,0,0,0});render.reset_arena();
                    if(split)check(render.set_viewport({0,viewer*240,640,240+viewer,640,481}),"odd split viewport");
                    camera.viewport_height=split?240+viewer:480;
                    check(!probe.incoming()->draw(render,camera,clock,1,split?2:1)&&
                          probe.incoming()->draw(render,camera,clock,1,viewer)==8&&
                          render.set_viewport({})&&render.end_frame()&&
                          backend.submissions.size()==8,"four static two-layer warnings");
                    for(unsigned sector=0;sector<4;++sector){
                        const auto& glow=backend.submissions[sector*2];
                        const auto& symbol=backend.submissions[sector*2+1];
                        const bool white=split&&sector; // split record 36 starts on the white border
                        check(glow[0]==(white?354u:351u)&&glow[1]&&!glow[2]&&!glow[3]&&
                              glow[5]==239&&glow[6]==(white?239u:56u)&&glow[7]==(white?239u:0u)&&glow[8]==255&&
                              symbol[0]==60&&!symbol[1]&&!symbol[2]&&!symbol[3]&&
                              symbol[5]==255&&symbol[6]==255&&!symbol[7]&&symbol[8]==255,"lit glow under yellow symbol");
                    }
                    const auto& points=backend.warning_points;
                    check(points.size()==8,"one vertex sample per warning layer");
                    if(legacy){
                        check(points[0][1]<140&&points[1][1]<140&&points[4][1]>310&&points[5][1]>310,
                              "legacy screen offsets");
                    }else if(split){
                        check(std::abs(points[0][1]-(viewer?7.3869f:8.9773f))<.01f&&
                              std::abs(points[1][1]-(viewer?29.1502f:30.5575f))<.01f&&
                              std::abs(points[4][1]-(viewer?202.9579f:210.2808f))<.01f&&
                              std::abs(points[5][1]-(viewer?187.1887f:194.3327f))<.01f,"split cockpit projection");
                        check(backend.split_draws[viewer]==8&&!backend.split_draws[1-viewer],"only the active half draws");
                        if(!viewer)first_y=points[1][1];
                        else check(std::abs(points[1][1]-first_y+1.4073f)<.01f,"distinct lower placement and odd-height centre");
                    }else{
                        check(std::abs(points[0][1]-23.8272f)<.01f&&std::abs(points[1][1]-59.0446f)<.01f&&
                              std::abs(points[4][1]-351.7450f)<.01f&&std::abs(points[5][1]-402.4509f)<.01f,
                              "single cockpit projects both layers at their own depth");
                    }
                    for(unsigned i:{2u,3u})
                        check(points[i][0]<200&&std::abs(points[i][0]+points[i+4][0]-640)<.01f&&
                              points[i][1]==points[i+4][1],"right sector reflects both left layers");
                    check(clock.sectors[0].left==29,"redrawing leaves the pulse alone");
                }
            }
        }
        std::vector<u8> labels;
        if(names){
            check(files.read(std::string(hud_root)+"/badges.gfh",labels),"name fixture");
            check(!view.bind_target_hud(hud,render,&error,{labels.data(),31}),"truncated name bank refuses");
        }
        const auto ok=view.bind_target_hud(hud,render,&error,{labels.data(),labels.size()},arrow_bank,
                                           {incoming.data(),incoming.size()});
        check(ok,error.c_str());
    };
    const std::array<std::shared_ptr<const BorgGameplayProfile>,2> packages{
        config.packages[0],config.packages[1]};
    const bool loaded=scene.load_packages(files,root+"/arena-wall",render,packages,assets,&error);
    check(loaded,error.c_str());
    bind_hud(scene,false);
    check(world.start(config,&scene),"battle placement");
    check(scene.update(world,&error),"first pose publication");
    Camera blocked,clear;
    blocked.eye[1]=140;blocked.eye[2]=680;blocked.target[1]=120;blocked.target[2]=-260;
    // Steep enough that the wall is visible behind the target, not between
    // the eye and target. This lets the clear draw prove the *normal* record.
    clear.eye[1]=340;clear.eye[2]=680;clear.target[1]=120;clear.target[2]=240;
    clear.eye[0]=clear.target[0]=230;
    blocked.fov_y_degrees=80;
    blocked.far_plane=clear.far_plane=3000;
    const BattleMvpVec shot_start{0,120,400},shot_end{0,120,-400};
    NativeBorgStageProjectileHit before;
    check(scene.projectile_stage(shot_start,shot_end,&before)&&before.hit&&before.layer==2&&std::abs(before.fraction-.5f)<.001f,
          "wall collision before recording either viewport");
    const auto draw=[&](unsigned viewer,const Camera& camera){
        render.begin_frame({world.tick(),0,0,0});render.reset_arena();
        const auto count=scene.draw(render,world,640,480,&error,false,viewer,&camera);
        render.end_frame();
        check(count!=0,error.c_str());
    };
    draw(0,blocked);
    if(hud_root){
        check(backend.marks.size()==1,"occluded target draws exactly one ring");
        const auto mark=backend.marks[0];
        check(mark.colour==0xff2c0000&&mark.index&&mark.index+3<backend.submissions.size()&&
              backend.submissions[mark.index+1][5]==255&&backend.submissions[mark.index+2][6]==255,
              "vulnerable selector, then red backing and green HP fill");
        if(names)check(backend.submissions[mark.index+3][4]==32002,"CPU name uses the CPU glyph strip");
        draw(0,blocked);
        check(backend.marks.size()==1&&mark.x==backend.marks[0].x&&mark.y==backend.marks[0].y,
              "same tick redraw keeps spin");
    }
    if(backend.faded_wall!=1||backend.opacity!=127)backend.describe();
    check(backend.faded_wall==1&&!backend.normal_wall&&backend.opacity==127&&scene.stage_view_alpha(0)==.5f,
          "blocked viewport submits black untextured blended wall");
    check(backend.normal_rock==1&&!backend.faded_rock&&scene.stage_view_alpha(0,4)==1.f,
          "same viewport keeps a second obstacle opaque off its camera line");
    draw(1,clear);
    if(backend.normal_wall!=1)backend.describe();
    check(backend.normal_wall==1&&!backend.faded_wall&&scene.stage_view_alpha(1)==1.f,
          "clear viewport submits only original opaque wall");
    check(backend.faded_rock==1&&!backend.normal_rock&&backend.rock_opacity==153&&scene.stage_view_alpha(1,4)==.6f,
          "second camera fades only the second obstacle");
    draw(0,blocked);
    check(backend.faded_wall==1&&!backend.normal_wall&&backend.opacity==127&&scene.stage_view_alpha(1)==1.f&&
          backend.normal_rock==1&&!backend.faded_rock&&scene.stage_view_alpha(1,4)==.6f,
          "repeated same-tick draw neither advances nor leaks opacity");
    check(world.start(config,&scene)&&scene.update(world,&error)&&!scene.stage_view_alpha(0)&&
          !scene.stage_view_alpha(1,4),"same-tick restart clears both obstacle histories");
    draw(1,blocked);
    draw(0,clear);
    check(backend.normal_wall==1&&backend.faded_rock==1&&scene.stage_view_alpha(1)==.5f&&
          scene.stage_view_alpha(0)==1.f,"reversed draw order preserves independent views after restart");
    check(world.start(config,&scene)&&scene.update(world,&error),"restore starting cameras");
    draw(0,blocked);
    check(world.step({},false,&scene)&&scene.update(world,&error),"next simulation tick");
    draw(0,blocked);
    check(backend.faded_wall==1&&backend.opacity<127,"next tick advances only the blocked view");
    NativeBorgStageProjectileHit after;
    check(scene.projectile_stage(shot_start,shot_end,&after)&&after.hit==before.hit&&after.layer==before.layer&&
          after.fraction==before.fraction&&after.triangle==before.triangle,"draws do not change collision geometry");
    config.spawn={BattlePoint{0,200},BattlePoint{0,-30}};
    scene.reset_control_test_pose();check(world.start(config,&scene)&&scene.update(world,&error),"ink fixture restart");
    for(unsigned i=0;i<55&&!world.ink_overlay(0);++i)
        check(world.step({},false,&scene,nullptr,nullptr,nullptr,
                         std::array{BorgBattleInputs{},BorgBattleInputs{u8(i==0?BorgBattleInputs::x:0),0,0}})&&
              scene.update(world,&error),"run bomb to accepted ink contact");
    check(world.ink_overlay(0)&&!world.ink_overlay(1)&&world.actors()[0].package_target_visible,
          "actual opponent is inked without a vision or accuracy penalty");
    draw(0,blocked);check(backend.ink_draws==1&&backend.ink_alpha==225,"only the recipient gets the full splatter");
    draw(1,clear);check(!backend.ink_draws,"second viewport does not draw the ink");
    draw(0,blocked);check(backend.ink_draws==1&&backend.ink_alpha==225,"redrawing does not age ink");
    check(world.step({},false,&scene)&&scene.update(world,&error),"ink advances with simulation");
    draw(0,blocked);check(backend.ink_draws==1&&backend.ink_alpha<225,"alpha falls on the next simulation visit");
    for(unsigned i=0;i<24;++i)check(world.step({},false,&scene)&&scene.update(world,&error),"ink expiry");
    draw(0,blocked);check(!world.ink_overlay(0)&&!backend.ink_draws,"expired ink leaves no overlay");
    scene.set_split_battle(true);
    check(scene.update(world,&error),"publish split cameras after a layout change");
    const auto first=scene.combat_camera(world,0,640,240),second=scene.combat_camera(world,1,640,241);
    check(first&&second&&first->fov_y_degrees==41&&second->fov_y_degrees==41&&
          first->target[2]!=second->target[2],"split cameras own different anchors");
    render.begin_frame({world.tick(),0,0,0});render.reset_arena();
    check(scene.draw_battle(render,world,640,481,&error,false,nullptr)>0&&
          render.viewport()==RenderViewport{}&&render.end_frame(),"split draws and restores the full canvas");
    check(backend.split_draws[0]&&backend.split_draws[1]&&scene.package_body_draws(0)&&
          scene.package_body_draws(1),"both halves receive world and HUD submissions");
    for(const auto& owners:backend.opaque_owners){
        if(owners!=std::vector<unsigned>{2,1,3})backend.describe();
        check(owners==std::vector<unsigned>{2,1,3},"opaque queue submits the later actor, earlier actor and stage in each view");
    }
    check(scene.combat_camera(world,0,640,240)->cache_key()==first->cache_key(),"drawing does not step the camera");
    const auto catch_up=[&](bool draw_each_tick){
        check(world.start(config,&scene)&&scene.update(world,&error),"reset split fade comparison");
        for(unsigned tick=1;tick<=6;++tick){
            check(world.step({},false,&scene)&&scene.update(world,&error),"advance intermediate split pose");
            if(!draw_each_tick&&tick<6){
                check(scene.advance_battle_fades(world,640,481,false,&error),"advance both fades without a draw");
                continue;
            }
            render.begin_frame({world.tick(),0,0,0});render.reset_arena();
            check(scene.draw_battle(render,world,640,481,&error,false,nullptr)&&render.end_frame(),"draw split sample");
        }
        return std::array{scene.stage_view_alpha(0),scene.stage_view_alpha(1),
                          scene.stage_view_alpha(0,4),scene.stage_view_alpha(1,4)};
    };
    const auto every=catch_up(true);
    check(every==catch_up(false),"skipping intermediate draws preserves per-view alpha");
    config.declared_actors=3;config.local_aim_cycle=true;config.teams_declared=true;
    config.teams={0,1,1};config.packages[2]=packages[1];
    config.spawn={BattlePoint{0,200},BattlePoint{0,-100},BattlePoint{500,200}};
    const std::array roster{packages[0],packages[1],packages[1]};
    const std::array bodies{assets[0],assets[1],assets[1]};
    NativeBattleMvpView locked;
    check(locked.load_packages(files,root+"/arena-wall",render,roster,bodies,&error),"lock-on roster loads");
    locked.set_split_battle(true);
    bind_hud(locked,true);
    check(world.start(config,&locked)&&!scene.combat_camera(world,0,640,240)&&locked.update(world,&error),
          "restart discards the previous round's camera");
    const auto actor_heading=world.actors()[0].facing;
    const std::array<GamePadState,3> neutral{};
    const std::array<BorgBattleInputs,3> actions{};
    for(unsigned tick=0;tick<16;++tick){
        check(world.step_roster(neutral,actions,false,&locked,{},nullptr,nullptr,nullptr,{},
                                 {nullptr,u8(tick==0),{}})&&!locked.combat_camera(world,0,640,240)&&
              locked.previous_follow_yaw(world,0)&&locked.previous_follow_yaw(world,1)&&
              !locked.previous_follow_yaw(world,2)&&!scene.previous_follow_yaw(world,0)&&
              locked.update(world,&error),"lock-on publishes only the current simulation tick");
        check(!locked.previous_follow_yaw(world,1),"current camera cannot masquerade as the preceding visit");
    }
    const auto a=locked.combat_camera(world,0,640,240),b=locked.combat_camera(world,1,640,241);
    check(world.target_of(0)==1&&world.aim_target_of(0)==2&&a&&b&&
          NativeBattleMvpView::movement_frame(*a).forward.x>.8f&&
          std::abs(NativeBattleMvpView::movement_frame(*b).forward.x)<.01f&&world.actors()[0].facing==actor_heading,
           "P1 camera follows the selected rival without rotating P1's body or P2's camera");
    if(hud_root){
        render.begin_frame({world.tick(),0,0,0});render.reset_arena();
        check(locked.draw_battle(render,world,640,481,&error,true,nullptr)&&render.end_frame(),"draw selected rivals");
        check(backend.marks.size()==2u+arrows&&!backend.marks[0].half&&backend.marks[1].half,"one reticle per camera");
        if(arrows)check(backend.marks[2].half&&backend.marks[2].colour==0x005eff00&&
                        world.aim_target_of(2)==world.aim_target_of(1),"only P2 sees its CPU teammate's shared lock");
        if(names)for(unsigned i=0;i<2;++i){
            const auto& mark=backend.marks[i];
            const auto target=world.aim_target_of(mark.half);
            check(backend.submissions.at(mark.index+3+(i&&arrows))[4]==32000u+std::min(2u,unsigned(target)),
                  "target switch selects the proper player or CPU name");
        }
    }
    if(arrows){
        config.declared_actors=6;config.roster_local_players=1;config.teams={0,1,1,0,0,1};
        config.spawn={BattlePoint{0,200},BattlePoint{0,-100},BattlePoint{-400,-100},
                      BattlePoint{-400,200},BattlePoint{400,200},BattlePoint{400,-100}};
        for(unsigned i=3;i<6;++i)config.packages[i]=packages[1];
        const std::array six{packages[0],packages[1],packages[1],packages[1],packages[1],packages[1]};
        const std::array rigs{assets[0],assets[1],assets[1],assets[1],assets[1],assets[1]};
        NativeBattleMvpView shared;
        check(shared.load_packages(files,root+"/arena-wall",render,six,rigs,&error),"six-seat target fixture");
        bind_hud(shared,false);
        check(world.start(config,&shared)&&shared.update(world,&error)&&world.aim_target_of(0)==1&&
              world.aim_target_of(3)==2&&world.aim_target_of(4)==5,"three distinct allied targets");
        render.begin_frame({world.tick(),0,0,0});render.reset_arena();
        check(shared.draw_battle(render,world,640,480,&error,true,nullptr)&&render.end_frame(),"draw allied locks");
        check(backend.marks.size()==3&&backend.marks[0].colour==0xff2c0000&&
              backend.marks[1].colour==0x005eff00&&backend.marks[2].colour==0x005eff00&&
              std::abs(backend.marks[1].x-backend.marks[2].x)>20,"two independent arrow groups without extra rings");
    }
    render.shutdown();
    std::puts("stage viewport render: split publication, opacity, geometry, and collision isolation PASS");
}
