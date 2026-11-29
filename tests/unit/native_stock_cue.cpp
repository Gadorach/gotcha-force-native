#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/native_battle_mvp.hpp"

namespace {
using namespace gf;
using Event=BorgBattleEventKind;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"native stock cue: %s\n",why);std::abort();}
}
constexpr std::string_view body=R"(GFBORG-GAMEPLAY 1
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
)";
std::string rows(bool tao){
    return std::string(body)+(tao?"stock=shot-stock|5|180\nstock-clock=shot-stock|add-on-debit\n":
                                  "stock=shot-stock|10|180\n")+
        "projectile=shot|bullet|1|32|0|0|0|20|30|1|ignore-floor\norigin=shot|7|0|0|0|fixed\n"
        "move=basic-shot|b|10|grounded|28|3:11\nentry-stock=basic-shot|shot-stock|1\n"
        +std::string(tao?"release=basic-shot|12|shot-stock|1|shot\n":"release=basic-shot|8|shot-stock|1|shot\n");
}
std::string read_profile(){
    std::array<u8,4> header{};
    check(std::fread(header.data(),1,header.size(),stdin)==header.size(),"bounded profile size prefix");
    const unsigned length=unsigned(header[0])*16777216+unsigned(header[1])*65536+unsigned(header[2])*256+header[3];
    check(length&&length<=kBorgGameplayBytes,"profile payload in bounds");
    std::string text(length,'\0');
    check(std::fread(text.data(),1,text.size(),stdin)==text.size(),"complete profile payload");
    return text;
}

BorgGameplayProfile profile(std::string_view text,bool tao){
    BorgGameplayProfile p;
    std::string error;
    if(!borg_read_gameplay_profile(text,&p,&error))check(false,error.c_str());
    check(p.variant=="normal"&&p.movement==BorgBattleMovement::Grounded&&p.stocks.size()==1&&p.projectiles.size()==1&&
          p.moves.size()==1&&p.stocks[0].capacity==(tao?5:10)&&p.stocks[0].refill_ticks==180&&p.stocks[0].add_on_debit==tao&&
          p.projectiles[0].socket&&p.moves[0].button==BorgBattleButton::B&&p.moves[0].entry_stock&&
          p.moves[0].entry_stock->stock==0&&p.moves[0].entry_stock->minimum==1&&p.moves[0].releases.size()==1&&
          p.moves[0].releases[0].frame==(tao?12:8)&&p.moves[0].releases[0].cost==1,
          "exact authored stock, entry check and release definition");
    return p;
}

// None of the native visits supply a muzzle provider. This forces a paid
// request to refuse at the native socket boundary, not in the source allocator.
struct Test {bool tao=false,source_operands=false,entry=true;int press_from_refill=0;bool late_press=false;};
struct Result {
    unsigned first=0,last=0,first_refilled=0,cap_refilled=0,second_clock=0,
        press=0,started=0,entry_refused=0,marker=0,spent=0,debit_refused=0,payments=0,final_stock=0;
};
Result sample(const BorgGameplayProfile& initial,const Test& plan){
    auto p=initial;
    if(plan.source_operands){
        p.stocks[0].refill_ticks=300;
        p.moves[0].releases.front().frame=9;
    }
    if(!plan.entry)p.moves[0].entry_stock.reset();
    BattleMvpConfig config;
    config.packages={std::make_shared<BorgGameplayProfile>(std::move(p)),std::make_shared<BorgGameplayProfile>(initial)};
    config.spawn={BattlePoint{-500,0},BattlePoint{500,0}};
    config.team_force={48,62};
    NativeBattleMvp world;
    check(world.start(config),"authored normal duel admission");
    const auto& spec=*config.packages[0];
    const auto cue=spec.moves[0].releases[0].frame;
    const auto cap=spec.stocks[0].capacity;
    const auto early_last=unsigned((plan.tao?52:532)+cue);
    const auto expiry=early_last+spec.stocks[0].refill_ticks;
    Result out;
    if(plan.late_press)out.press=unsigned(int(expiry)+plan.press_from_refill);
    const unsigned first_press=plan.tao?52u:532u;
    for(unsigned n=1;n<=(plan.tao?400u:900u);++n){
        const bool early=plan.tao?(n==12||n==52):(n>=12&&n<=first_press&&((n-12)%120==0||(n-12)%120==40));
        const bool press=early||(out.press&&n==out.press);
        std::array<BorgBattleInputs,2> input{};
        if(press)input[0]={1,1,0};
        const auto before=world.package_action(0).stocks[0];
        check(world.step({},false,nullptr,nullptr,nullptr,nullptr,input)&&world.tick()==n,"ordinary native scheduler returns");
        const auto after=world.package_action(0).stocks[0];
        std::vector<Event> ordered;
        for(const auto& e:world.package_events()){
            check(e.actor==0,"opponent never emits a gameplay request");
            if(e.kind==Event::StockRefilled){
                if(!out.first_refilled)out.first_refilled=n;
                if(e.value==cap)out.cap_refilled=n;
            }
            if(e.kind==Event::StockSpent){
                if(!out.first)out.first=n;
                if(++out.payments==2)out.second_clock=unsigned(after.refill_clock);
                if(n<=early_last)out.last=n;
                else out.spent=n;
            }
            if(n>early_last){
                if(e.kind==Event::Started)out.started=n;
                if(e.kind==Event::EntryStockRefused)out.entry_refused=n;
                if(e.kind==Event::Marker)out.marker=n;
                if(e.kind==Event::StockRefused)out.debit_refused=n;
            }
            ordered.push_back(e.kind);
        }
        const auto has=[&](Event kind){return std::find(ordered.begin(),ordered.end(),kind)!=ordered.end();};
        if(has(Event::StockSpent)){
            const auto tail=std::vector{Event::StockSpent,Event::SocketRefused,Event::EmitRefused};
            check(ordered.size()>=tail.size()&&std::equal(tail.rbegin(),tail.rend(),ordered.rbegin())&&
                  !has(Event::StockReturned),"the cue spends once then attempts the refused socket, without refund");
        }
        if(n==out.press)
            check(before.current==0&&after.current==0&&has(plan.entry?Event::EntryStockRefused:Event::Started),
                  "only the entry-stock row changes whether the empty-press action starts");
        if(n==expiry&&plan.late_press&&!plan.entry&&out.press+cue==n)
            check(ordered==std::vector{Event::StockRefilled,Event::Marker,Event::StockSpent,Event::SocketRefused,Event::EmitRefused}&&
                  before.current==0&&after.current==cap-1,"refill precedes a same-visit cue's debit");
        check(!world.shots_spawned()&&!world.hits()&&world.actors()[0].health==initial.health&&
              world.actors()[1].health==initial.health,"no hit, stock return, or gameplay allocation from a refused socket");
        out.final_stock=unsigned(after.current);
    }
    const auto expect_cue=plan.late_press&&!plan.entry?out.press+cue:0;
    check(out.first==12u+cue&&out.last==early_last&&out.cap_refilled==(plan.tao?384u:expiry)&&
          out.first_refilled==(plan.tao?205u:expiry)&&out.second_clock==(plan.tao?320u:0u),
          "separate authored launch lag and refill clock");
    check(out.started==(expect_cue?out.press:0)&&out.entry_refused==(plan.entry?out.press:0)&&out.marker==expect_cue&&
          out.spent==(expect_cue>=expiry?expect_cue:0)&&out.debit_refused==(expect_cue<expiry?expect_cue:0)&&
          out.payments==(plan.tao?2u:10u+unsigned(out.spent!=0))&&out.final_stock==cap-unsigned(out.spent!=0),
          "causal comparison preserves start, cue, paid/refused debit, and later refill separately");
    return out;
}
}

int main(int argc,char** argv){
    const bool installed=argc==2&&std::string_view(argv[1])=="--installed";
    check(argc==1||installed,"expected no arguments or bounded installed profiles");
    const auto tao=profile(installed?read_profile():rows(true),true);
    const auto gold=profile(installed?read_profile():rows(false),false);
    if(installed)check(std::getc(stdin)==EOF&&!std::ferror(stdin),"exact installed profile extent");
    constexpr std::array tests{
        Test{true,false,true,0,false},       // authored mode 1
        Test{false,false,true,-2,true},      // authored mode 0 unchanged
        Test{false,true,true,-2,true},       // numeric alignment does not bypass the entry check
        Test{false,true,false,-2,true},      // cue lands after refill
        Test{false,true,false,0,false},      // no press
        Test{false,true,false,-12,true},     // cue lands before refill
        Test{false,true,false,-9,true},      // cue lands on the refill visit
    };
    for(unsigned i=0;i<tests.size();++i){
        const auto& t=tests[i];const auto r=sample(t.tao?tao:gold,t);
        std::printf("native-stock-cue: %u %u %u %u %u %u %u %u %u %u %u %u %u %u\n",i,r.first,r.last,r.first_refilled,
                    r.cap_refilled,r.second_clock,r.press,r.started,r.entry_refused,r.marker,r.spent,r.debit_refused,r.payments,r.final_stock);
    }
}
