#pragma once

#include "engine/gameplay/battle_partition_route.hpp"
#include "engine/gameplay/character_movement_input.hpp"
#include "engine/gameplay/native_battle_mvp.hpp"

namespace gf {

// 470 produces both signed axes and held direction bits. Walking consumes
// the bits; adding the stick again would skew diagonal travel.
struct PortableCpuSteering {
    s8 x=0,y=0; // source Y up
    u8 direction=0;
    bool sample(s16 horizontal,s16 vertical){
        constexpr std::array<u8,8> octants{2,10,8,9,1,5,4,6};
        if(!character_movement_stick_nibble(octants,horizontal,vertical,30,&direction))return false;
        x=s8(horizontal);y=s8(vertical);return true;
    }
    void walk(GamePadState& pad)const{
        pad.stick_x=pad.stick_y=0;
        pad.dpad_left=direction&1;pad.dpad_right=direction&2;
        pad.dpad_down=direction&4;pad.dpad_up=direction&8;
    }
};

// The roster supplies a rival position in place of a navigation node.
// The timer uses the old goal even when the new one is much farther away.
struct PortableCpuGoal {
    BattleMvpVec position{};
    u64 expires=0;
    u8 target=255;

    static f32 distance(const BattleMvpVec& a,const BattleMvpVec& b,bool planar){
        const f32 x=a[0]-b[0],y=planar?0.f:a[1]-b[1],z=a[2]-b[2];
        return std::sqrt(std::fma(x,x,y*y)+z*z);
    }
    bool arrived(const BattleMvpVec& actor,const BorgBattleCpuPursuit& policy)const{
        return distance(actor,position,policy.planar)<=policy.arrival;
    }
    void refresh(const BattleMvpVec& actor,u8 rival,const BattleMvpVec& next,u32 tick,
                 const BorgBattleCpuPursuit& policy){
        // 80024824 stores the truncated count in a halfword before doubling.
        const f32 span=target==255?0.f:distance(actor,position,false);
        const u16 visits=u16(u32(span/policy.timer_speed));
        expires=u64(tick)+std::clamp<unsigned>(u16(2u*visits),90,360);
        position=next;
        target=rival;
    }
    // 80024900's continuous heading mode with scaled 80024D1C output.
    bool steer(const BattleMvpVec& actor,const BorgBattleCpuPursuit& policy,
               const NativeBorgMovementFrame& basis,PortableCpuSteering& command)const{
        const f32 dx=position[0]-actor[0],dz=position[2]-actor[2];
        s16 heading=0;
        CharacterMovementHeadingFrame frame;
        if((!dx&&!dz)||!source_heading_s16(dx,dz,&heading)||
           !native_borg_source_heading_frame(basis,{0,1},&frame))return false;
        f32 x,z;
        source_heading_xz(source_heading_wrap(s32(heading)-frame.camera5b0),&x,&z);
        return command.sample(s16(x*policy.amplitude*.8f),s16(-z*policy.amplitude*.8f));
    }
};

struct PortableRosterInput {
    GamePadState movement;
    BorgBattleInputs attack;
    u8 aim_target=255;
    std::optional<PortableCpuSteering> steering{};
};

// Standalone roster CPU: produces ordinary pad and action inputs, never starts
// a move, spends stock, or accepts a hit. Reset with the admitted round.
class PortableRosterAi {
public:
    void reset(){slots_={};round_.reset();generations_={};}

    PortableRosterInput input(const NativeBattleMvp& world,unsigned slot,const IBattleMvpTerrain* terrain=nullptr){
        const unsigned first_cpu=world.config().roster_local_players;
        if(slot<first_cpu||slot>=world.actor_count()||!world.ready()||world.paused()||
           world.result()!=BattleMvpResult::Fighting||!world.actor_participating(slot))return {};
        if(!world.owns_motion_scope(round_)){
            reset();
            round_=world.presentation_scope();
        }
        // A replacement may occupy the same seat and tick as a cached
        // command. Discard routes to the old incarnation, but keep unrelated
        // actors' held buttons and attack timers.
        for(unsigned i=0;i<world.actor_count();++i){
            const auto generation=world.actor_generation(i);
            if(generations_[i]==generation)continue;
            generations_[i]=generation;
            if(i>=first_cpu)slots_[i-first_cpu]={};
            for(auto& other:slots_){
                if(other.goal.target==i)other.goal={};
                if(other.route_target==i){other.route_target=255;other.route.count=0;other.burst_leg=BurstLeg::None;}
                if(other.chase_target==i)other.chase_target=255;
                if(other.output.aim_target==i||other.sampled_target==i){
                    other.burst_leg=BurstLeg::None;
                    other.output={};
                    other.sampled=unsampled;
                }
            }
        }
        const auto nearest=world.roster_cpu_target(slot);
        const auto& profile=world.config().packages[slot];
        if(!profile||profile->movement==BorgBattleMovement::NormalGRed)return {};

        const unsigned cpu=slot-first_cpu;
        auto& state=slots_[cpu];
        const auto tick=world.tick();
        if(state.sampled==tick&&state.sampled_target==nearest)return state.output;
        if(state.sampled_target!=nearest)state.burst_leg=BurstLeg::None;
        state.sampled_target=nearest;
        if(nearest==255){
            state.goal={};state.burst_leg=BurstLeg::None;
            state.route_target=state.chase_target=255;
            state.sampled=tick;state.output={};
            state.output.attack.released=std::exchange(state.button,u8(0));
            return state.output;
        }
        const bool previous_boost=state.sampled!=unsampled&&state.output.movement.b;
        const bool previous_dash=state.sampled!=unsampled&&state.output.movement.l;
        const auto opening=cpu==0?0u:30u-5u*cpu; // spread opening attacks by CPU order
        if(state.sampled==unsampled&&!state.next_start)state.next_start=opening;
        state.sampled=tick;
        state.output={world.roster_ai_pad(slot),{}};
        auto& [pad,attack,aim,steering]=state.output;
        pad.a=pad.b=false; // no legacy fire bit or periodic jump in this mode

        const auto& self=world.actors()[slot];
        const auto& action=world.package_action(slot);
        const bool boost_leg=state.burst_leg==BurstLeg::Boost;
        const bool dash_leg=state.burst_leg==BurstLeg::Dash;
        const bool burst_active=(boost_leg&&profile->cruise&&self.package_boosting&&self.package_boost_meter.value736>0)||
            (dash_leg&&self.grounded&&self.dash_ticks&&!self.dash_airborne);
        if(state.burst_leg_until>tick&&burst_active&&!self.hit_flash&&self.movement_speed>.05f&&
           action.move==BorgBattleActionState::none){
            // Keep the checked stick direction through the native burst.
            // Collision, interruption and stock can still end the plan.
            pad.stick_x=state.burst_leg_x;pad.stick_y=state.burst_leg_y;pad.b=boost_leg;pad.l=dash_leg;
            return state.output;
        }
        state.burst_leg=BurstLeg::None;
        u8 field_rival=255;
        const bool alternate_aim=world.config().local_aim_cycle&&!profile->cpu_scan_radius;
        const bool field_planning=world.config().local_aim_cycle&&self.grounded&&profile->movement==BorgBattleMovement::Grounded;
        const auto escape_field=[&](){
            const auto* field=hostile_damage_field(world,slot,state.evade_field);
            if(!field){state.evade_field=0;return false;}
            const auto escape=field_escape(world,slot,nearest,*field,terrain,field_rival);
            if(!escape)return false;
            pad.stick_x=s8(std::lround(127*escape->x));pad.stick_y=s8(std::lround(127*escape->z));
            if(state.button){
                attack.released=std::exchange(state.button,u8(0));
                state.next_start=std::min(state.next_start,u64(tick)+12);
            }
            return true;
        };
        if(field_planning){
            const auto* active=action.move<profile->moves.size()?&profile->moves[action.move]:nullptr;
            if(self.hit_flash&&active&&borg_battle_direct_melee(*active)&&action.frame<active->melee->first){
                for(const auto& e:world.package_events()){
                    if(e.kind!=BorgBattleEventKind::Hit||e.recipient!=slot||!e.object)continue;
                    if(hostile_damage_field(world,slot,e.object)){state.evade_field=e.object;break;}
                }
            }
            if(escape_field())return state.output;
        }else state.evade_field=0;
        const auto preferred=std::any_of(profile->moves.begin(),profile->moves.end(),[](const auto& move){
            return move.button==BorgBattleButton::B&&supported(move);
        })?BorgBattleButton::B:BorgBattleButton::X;
        const auto fits_context=[&](const auto& move){
            if(move.chain_only)return false;
            const auto stance=BorgLand::stance(profile->landing_end,self.landing_ticks);
            if(move.landing_strike)return self.grounded&&stance==BorgLand::Stance::Landing;
            if(move.step_strike)return self.stepping(*profile);
            if((move.strike_slide||move.chain_strike)&&(stance==BorgLand::Stance::Landing||self.stepping(*profile)))return false;
            const bool grounded=self.grounded&&stance!=BorgLand::Stance::Airborne;
            return move.context==BorgBattleContext::Any||(move.context==BorgBattleContext::Grounded)==grounded;
        };
        const f32 radius=world.config().actor_radius;
        const f32 body_height=world.config().actor_height;
        const auto height_overlaps=[&](const BorgBattleMelee& shape,f32 target_y){
            return native_borg_melee_height_overlap(self.position[1]+shape.height,shape.half_height,target_y,body_height);
        };

        f32 any_reach=0,current_reach=0;
        for(const auto& move:profile->moves){
            if(move.button!=preferred||!supported(move))continue;
            const auto reach=attack_reach(*profile,move,radius,body_height);
            any_reach=std::max(any_reach,reach);
            if(fits_context(move))current_reach=std::max(current_reach,reach);
        }
        const auto reach=current_reach>0?current_reach:any_reach;
        const bool short_range=reach>0&&std::isfinite(reach);
        const bool melee_only=short_range&&std::none_of(profile->moves.begin(),profile->moves.end(),[](const auto& move){
            return supported(move)&&!borg_battle_direct_melee(move);
        });
        const auto point=[&](unsigned actor){const auto& p=world.actors()[actor].position;return BattlePoint{p[0],p[2]};};
        const auto start=point(slot);
        const auto has_entry_stock=[&](const BorgBattleMove& move){
            return !move.entry_stock||action.stock_ready(*profile,move.entry_stock->stock,move.entry_stock->minimum);
        };
        const auto ready_attack=[&](unsigned rival,bool blocked_approach)->const BorgBattleMove*{
            const auto goal=point(rival);
            const auto distance=std::hypot(goal.x-start.x,goal.z-start.z);
            const auto toward=native_borg_direction(start,goal,self.facing);
            const f32 facing=self.facing.x*toward.x+self.facing.z*toward.z;
            std::array<const BorgBattleMove*,2> presses{},charges{};
            for(const auto& move:profile->moves){
                if(!has_entry_stock(move)||!fits_context(move)||(move.entry_range&&distance>move.entry_range))continue;
                if(move.turning_volley&&std::hypot(distance,world.actors()[rival].position[1]-self.position[1])
                   <=move.turning_volley->close_range)continue;
                // Select the top entry before probing later debits. Don't
                // bypass a shadowing press or an empty ungated priority move.
                const auto button=unsigned(move.button);
                if(move.activation==BorgBattleActivation::Press){
                    if(!presses[button]||move.priority>presses[button]->priority)presses[button]=&move;
                }else if(move.activation==BorgBattleActivation::ReleaseWindow&&move.maximum_hold){
                    if(!charges[button]||move.priority>charges[button]->priority)charges[button]=&move;
                }
            }
            for(unsigned button=0;button<presses.size();++button){
                const auto* move=presses[button]?presses[button]:charges[button];
                if(!move||!supported(*move)||!first_stock_ready(*profile,action,*move))continue;
                const bool melee=borg_battle_direct_melee(*move);
                if(blocked_approach&&!melee)continue;
                if(distance>attack_reach(*profile,*move,radius,body_height)&&
                   (blocked_approach||!follow_charge_reaches(world,slot,rival,*move,distance,terrain)))continue;
                if(melee&&(!height_overlaps(*move->melee,world.actors()[rival].position[1])||
                           !native_borg_melee_path_clear(terrain,start,goal)))continue;
                if(!field_height_allows(world,slot,rival,*move))continue;
                const bool needs_heading=move->melee||move->charge||(damaging_field(*move)&&move->field->forward>0)||
                    slow_drop(*profile,*move);
                if(!needs_heading||facing>=.7f)return move; // ready B before ready X
            }
            return nullptr;
        };
        if(field_planning&&terrain&&melee_only&&!state.evade_field&&!state.button&&!self.dash_ticks&&!self.hit_flash&&
           action.move==BorgBattleActionState::none){
            if(const auto* field=field_on_approach(world,slot,nearest,reach,*terrain);field&&!ready_attack(nearest,false)){
                state.evade_field=field->id;
                if(escape_field())return state.output;
            }
        }
        auto target=field_rival==255?nearest:field_rival;
        if(target!=nearest)aim=target;
        const bool can_dash=profile->movement==BorgBattleMovement::Grounded&&self.grounded&&
            !profile->dash_disabled&&profile->dash>profile->walk&&!self.dash_ticks&&!self.dash_cooldown&&
            !self.hit_flash&&!state.button&&action.move==BorgBattleActionState::none;
        bool detour=false,keep_route_probe=false;
        const BorgBattleMove* close_strike=nullptr;
        if(target==nearest&&short_range&&profile->movement==BorgBattleMovement::Grounded&&
           terrain&&!terrain->body_partitions().empty()){
            const auto clear=[&](unsigned rival){return battle_partition_route_clear(*terrain,start,point(rival),radius);};
            detour=!clear(nearest);
            // The padded body route and the authored melee line are
            // separate. Don't abandon a visible rival already in reach.
            if(detour)close_strike=ready_attack(nearest,true);
            if(alternate_aim&&!close_strike){
                const bool height_limited=std::none_of(profile->moves.begin(),profile->moves.end(),[](const auto& move){
                    return supported(move)&&!borg_battle_direct_melee(move)&&!simple_field_height(move);
                });
                const auto can_reach=[&](unsigned rival,bool allow_other_enemy){
                    const auto& rival_profile=world.config().packages[rival];
                    // Ordinary airborne opponents can land. Only filter
                    // sustained cruise height when the CPU has no attack
                    // with unknown height reach or a ranged fallback.
                    if(!height_limited||!rival_profile||!rival_profile->cruise)return true;
                    const auto y=world.actors()[rival].position[1];
                    f32 support=self.position[1];
                    if(!self.grounded&&!profile->cruise&&
                       (!terrain->height(start.x,start.z,self.position[1],&support)||!std::isfinite(support)||
                        std::abs(support)>20000||support>self.position[1]))return true;
                    return std::any_of(profile->moves.begin(),profile->moves.end(),[&](const auto& move){
                        if(!supported(move))return false;
                        if(simple_field_height(move)){
                            // Don't forecast placement after an ordinary jump
                            // or landing; a cruiser never takes that ground route.
                            if(!fits_context(move))return !profile->cruise;
                            return field_height_allows(world,slot,rival,move,allow_other_enemy);
                        }
                        if(!borg_battle_direct_melee(move))return false;
                        if(fits_context(move)&&height_overlaps(*move.melee,y))return true;
                        if(profile->cruise)return false;
                        const auto& shape=*move.melee;
                        if(move.context!=BorgBattleContext::Airborne&&native_borg_melee_height_overlap(
                            support+shape.height,shape.half_height,y,body_height))return true;
                        return move.context!=BorgBattleContext::Grounded&&
                            melee_height_reachable(shape,support,y,body_height,profile->jump,world.config().gravity);
                    });
                };
                if(detour||!can_reach(nearest,true)){
                    f32 best=std::numeric_limits<f32>::infinity();
                    for(u8 i=0;i<world.actor_count();++i){
                        const auto& other=world.actors()[i];
                        if(i==nearest||!world.actor_participating(i)||other.team==self.team)continue;
                        const auto p=point(i);
                        const f32 dx=p.x-start.x,dz=p.z-start.z,d=dx*dx+dz*dz;
                        if(d<=best&&clear(i)&&can_reach(i,false)){best=d;target=i;}
                    }
                    if(target!=nearest){
                        if(detour&&can_reach(nearest,false)){
                            const auto nearby=point(nearest);
                            const auto half_straight=.5*std::sqrt(f64(best));
                            if(std::hypot(f64(nearby.x)-start.x,f64(nearby.z)-start.z)<half_straight){
                                // Keep the clear route unless the nearer
                                // rival's detour saves over half the walk.
                                if(route_needs_replan(state,*terrain,start,nearby,radius,nearest,tick))
                                    remember_route(state,battle_partition_route(*terrain,start,nearby,world.config().arena_half,radius),
                                                   nearby,nearest,tick);
                                keep_route_probe=true;
                                if(battle_partition_route_length(start,state.route,state.waypoint)<half_straight)target=nearest;
                            }
                        }
                        if(target!=nearest){aim=target;detour=false;}
                    }else if(detour){
                        const auto routable=[&](unsigned rival){
                            const auto& other=world.actors()[rival];
                             return world.actor_participating(rival)&&other.team!=self.team&&can_reach(rival,false);
                        };
                        const auto cached=state.route_target;
                        if(cached>=world.actor_count()||(!routable(cached)&&(state.route.count||cached!=nearest))||
                           route_needs_replan(state,*terrain,start,point(cached),radius,cached,tick)){
                            // Compare only when a plan expires or becomes
                            // invalid, not once per rival on every tick.
                            const auto preferred_route=state.route.count?cached:nearest;
                            f64 best_length=std::numeric_limits<f64>::infinity();
                            BattlePartitionRoute best_route;
                            u8 choice=nearest;
                            for(u8 i=0;i<world.actor_count();++i)if(routable(i)){
                                const auto route=battle_partition_route(*terrain,start,point(i),world.config().arena_half,radius);
                                // A one-radius preference avoids switching
                                // sides for a negligible route saving.
                                const auto length=battle_partition_route_length(start,route)-(i==preferred_route?radius:0.f);
                                if(length<best_length){best_length=length;best_route=route;choice=i;}
                            }
                            remember_route(state,best_route,point(choice),choice,tick);
                        }
                        if(state.route.count&&state.route_target!=nearest){
                            aim=target=state.route_target;
                            close_strike=ready_attack(target,true);
                        }
                    }
                }
            }
        }
        // A short-range fighter can get stuck tailing the nearest runner.
        // Only native stage rosters can supply the one-tick rival hint.
        if(!detour&&target==nearest&&melee_only&&self.grounded&&profile->movement==BorgBattleMovement::Grounded&&
           alternate_aim&&terrain&&!terrain->body_partitions().empty()){
            const auto alternate=[&](unsigned i){
                const auto& other=world.actors()[i];
                return i!=nearest&&world.actor_participating(i)&&other.team!=self.team&&other.grounded&&
                    std::hypot(other.velocity.x,other.velocity.z)<=profile->walk*.5f&&
                    battle_partition_route_clear(*terrain,start,point(i),radius)&&
                    std::any_of(profile->moves.begin(),profile->moves.end(),[&](const auto& move){
                        return supported(move)&&borg_battle_direct_melee(move)&&fits_context(move)&&
                            height_overlaps(*move.melee,other.position[1]);
                    });
            };
            const bool busy=state.button||self.hit_flash||self.dash_ticks||action.move!=BorgBattleActionState::none;
            const bool can_switch=!busy&&!ready_attack(nearest,false);
            if((busy||can_switch)&&state.chase_target<world.actor_count()&&
               (busy||tick<state.chase_until)&&alternate(state.chase_target)){
                aim=target=state.chase_target;
            }else{
                state.chase_target=255;
                if(can_switch){
                    const auto& rival=world.actors()[nearest];
                    const auto p=point(nearest),toward=native_borg_direction(start,p,self.facing);
                    const f32 away=toward.x*rival.velocity.x+toward.z*rival.velocity.z;
                    const auto horizon=std::min(30u,world.config().dash_cooldown);
                    const BattlePoint projected{p.x+horizon*rival.velocity.x,p.z+horizon*rival.velocity.z};
                    const auto bound=world.config().arena_half-radius;
                    if(rival.grounded&&!rival.hit_flash&&!rival.dash_ticks&&away>profile->walk+.5f&&
                       std::hypot(p.x-start.x,p.z-start.z)>reach&&std::abs(projected.x)<=bound&&std::abs(projected.z)<=bound&&
                       battle_partition_route_clear(*terrain,p,projected,radius)){
                        f32 best=std::hypot(projected.x-start.x,projected.z-start.z)-radius;
                        for(u8 i=0;i<world.actor_count();++i)if(alternate(i)){
                            const auto q=point(i);
                            const auto& other=world.actors()[i];
                            const f32 cost=std::hypot(q.x-start.x,q.z-start.z)+horizon*std::hypot(other.velocity.x,other.velocity.z);
                            if(cost<best){best=cost;target=i;}
                        }
                        if(target!=nearest){
                            aim=state.chase_target=target;
                            state.chase_until=u64(tick)+horizon;
                        }
                    }
                }
            }
        }else state.chase_target=255;
        const auto goal=point(target);
        const BattlePoint delta{goal.x-start.x,goal.z-start.z};
        const f32 distance=std::hypot(delta.x,delta.z);
        const BattlePoint toward=distance>0?BattlePoint{delta.x/distance,delta.z/distance}:self.facing;
        const f32 facing=self.facing.x*toward.x+self.facing.z*toward.z;

        const auto& enemy=world.actors()[target];
        const auto burst_travel=ground_dash_travel_bound(*profile,world.config().dash_duration);
        const bool timed_dash=std::any_of(profile->ground_dash.begin(),profile->ground_dash.end(),
                                         [](const auto& timing){return timing.has_value();});
        const auto height_now=[&](const BorgBattleMelee& shape){
            return height_overlaps(shape,enemy.position[1]);
        };
        const auto clear_burst=[&](BattlePoint direction,f32 travel){
            const BattlePoint end{start.x+travel*direction.x,start.z+travel*direction.z};
            return !terrain||battle_partition_route_clear(*terrain,start,end,radius+4.f);
        };
        const auto dash_fits=[&](BattlePoint displacement,f32 span,f32 reserve){
            return can_dash&&span>burst_travel+reserve&&clear_burst({displacement.x/span,displacement.z/span},burst_travel);
        };
        const auto chase_dash_fits=[&](f32 reserve){
            if(timed_dash||!can_dash||previous_dash||!melee_only||!world.config().local_aim_cycle||!terrain||
               distance<=reach||facing<.8f||!enemy.grounded||enemy.dash_ticks||enemy.hit_flash)return false;
            const f32 away=toward.x*enemy.velocity.x+toward.z*enemy.velocity.z;
            if(away<=profile->walk+.5f||away>=profile->dash)return false;
            const auto visits=world.config().dash_duration;
            const f32 travel=profile->dash*visits;
            const f32 gap=distance+(away-profile->dash)*visits;
            const f32 across=(toward.x*enemy.velocity.z-toward.z*enemy.velocity.x)*visits;
            // A running rival opens a longer runway than its current
            // gap. Only use that estimate if the burst could end in
            // striking range while still leaving the normal stop reserve.
            if(gap<reserve||std::hypot(gap,across)>reach||!clear_burst(toward,travel))return false;
            const BattlePoint step{toward.x*travel,toward.z*travel};
            const BattlePoint end{start.x+step.x,start.z+step.z};
            const BattlePoint projected{goal.x+enemy.velocity.x*visits,goal.z+enemy.velocity.z*visits};
            const auto bound=world.config().arena_half-radius;
            if(std::abs(end.x)>bound||std::abs(end.z)>bound||std::abs(projected.x)>bound||std::abs(projected.z)>bound||
               !battle_partition_route_clear(*terrain,goal,projected,radius))return false;
            f32 own_floor=0,enemy_floor=0;
            if(!terrain->height(end.x,end.z,self.position[1],&own_floor)||own_floor!=self.position[1]||
               !terrain->height(projected.x,projected.z,enemy.position[1],&enemy_floor)||enemy_floor!=enemy.position[1])return false;
            for(unsigned i=0;i<world.actor_count();++i){
                const auto& peer=world.actors()[i];
                f32 portion=0;
                if(i!=slot&&i!=target&&peer.health&&std::abs(peer.position[1]-self.position[1])<body_height&&
                   body_blocks_leg(start,step,peer,radius,&portion))return false;
            }
            return true;
        };
        const auto steer_around_ally=[&](BattlePoint direction,f32 room){
            if(profile->movement!=BorgBattleMovement::Grounded||!self.grounded||
               self.dash_ticks||self.hit_flash||state.button||action.move!=BorgBattleActionState::none)return false;
            const auto burst=pad.l?burst_travel:0.f;
            const auto lookahead=std::min(room,std::max(3*radius,burst));
            if(const auto side=pass_ally(world,slot,start,direction,lookahead,terrain)){
                pad.l=false;
                pad.stick_x=s8(std::lround(127*side->x));
                pad.stick_y=s8(std::lround(127*side->z));
                return true;
            }
            return false;
        };
        const auto boost_travel=[&]()->f32{
            if(!profile->cruise||self.grounded||profile->dash<=profile->walk||
               self.hit_flash||state.button||action.move!=BorgBattleActionState::none)return 0;
            const auto& spec=*profile->cruise;
            // A new boost cannot cancel until the authored minimum. Once
            // latched, release as the leg runs out; the mover owns the latch.
            const unsigned visits=self.package_boosting?1u:spec.minimum;
            return self.package_boost_meter.value736>=int(visits*spec.cost)?profile->dash*visits:0.f;
        };
        const auto boost_toward=[&](BattlePoint destination,f32 reserve){
            const f32 travel=boost_travel();
            if(travel<=0||std::hypot(destination.x-start.x,destination.z-start.z)<=travel+reserve)return false;
            const auto direction=native_borg_direction(start,destination);
            if(std::abs(native_borg_aim_delta(self.facing,direction))>
               std::min(.08f,world.config().turn_per_tick*.5f))return false;
            return clear_burst(direction,travel);
        };
        const auto* candidate=detour?close_strike:ready_attack(target,false);
        bool air_in_range=false,jump_for_melee=false;
        if(!detour&&!candidate)for(const auto& move:profile->moves){
            if(!has_entry_stock(move))continue;
            if(supported(move)&&distance<=attack_reach(*profile,move,radius,body_height)&&first_stock_ready(*profile,action,move)){
                const bool melee=borg_battle_direct_melee(move);
                if(move.button==preferred&&!melee&&move.context==BorgBattleContext::Airborne)air_in_range=true;
                // Do not invent an aerial variant of a grounded move or
                // assume powered flight. Check the ordinary hop envelope.
                if(melee&&self.grounded&&!profile->cruise&&move.context!=BorgBattleContext::Grounded&&
                   (move.context==BorgBattleContext::Airborne||!height_now(*move.melee))&&
                   melee_height_reachable(*move.melee,self.position[1],enemy.position[1],body_height,
                                          profile->jump,world.config().gravity))
                    jump_for_melee=true;
            }
        }
        if(detour){
            // Keep a legal close strike in place rather than moving away
            // during its windup. Otherwise, steer only along the routed leg.
            pad.stick_x=pad.stick_y=0;pad.l=false;
            const f32 arrival=profile->cruise?std::max(6.f,2*profile->walk):6.f;
            if(!candidate)if(const auto waypoint=route_waypoint(state,*terrain,start,goal,world.config().arena_half,radius,target,tick,arrival)){
                const BattlePoint step{waypoint->x-start.x,waypoint->z-start.z};
                const f32 span=std::hypot(step.x,step.z);
                if(span>0){
                    const f32 pace=std::clamp(span/std::max(12.f,6*profile->walk),.12f,1.f);
                    pad.stick_x=s8(std::lround(127*step.x*pace/span));
                    pad.stick_y=s8(std::lround(127*step.z*pace/span));
                    // A long leg can use an ordinary ground dash. Leave room
                    // to slow before the corner, and check the padded sweep
                    // for this burst rather than dashing at the rival.
                    pad.l=dash_fits(step,span,radius);
                    pad.b=boost_toward(*waypoint,radius);
                    if(!steer_around_ally({step.x/span,step.z/span},span)&&!pad.l&&!pad.b){
                        const auto dash_ticks=world.config().dash_duration;
                        const f32 heading=(self.facing.x*step.x+self.facing.z*step.z)/span;
                         const bool extend_dash=!timed_dash&&can_dash&&!previous_dash&&heading>=.8f&&
                            profile->dash*dash_ticks>span&&span>=4*profile->walk*dash_ticks;
                        const bool extend_boost=!previous_boost&&!self.package_boosting&&boost_travel()>span;
                        const auto visits=extend_boost?profile->cruise->minimum:dash_ticks;
                        if((extend_dash||extend_boost)&&
                           route_burst_extension_fits(world,slot,*terrain,state.route,state.waypoint,pad,visits,extend_boost)){
                            state.burst_leg=extend_boost?BurstLeg::Boost:BurstLeg::Dash;
                            state.burst_leg_x=s8(pad.stick_x);state.burst_leg_y=s8(pad.stick_y);
                            state.burst_leg_until=u64(tick)+visits;
                            pad.b=extend_boost;pad.l=extend_dash;
                        }
                    }
                }
            }
        }else if(!keep_route_probe){state.route_target=255;state.route.count=0;}
        bool pursuing=false;
        if(const auto& policy=profile->cpu_pursuit;policy&&!detour&&!candidate&&self.grounded&&
           !self.dash_ticks&&!self.hit_flash&&!state.button&&action.move==BorgBattleActionState::none&&
           PortableCpuGoal::distance(self.position,enemy.position,policy->planar)>policy->arrival&&
           (!terrain||battle_partition_route_clear(*terrain,start,goal,radius))){
            auto& destination=state.goal;
            const auto clear=[&]{
                return !terrain||battle_partition_route_clear(*terrain,start,
                    {destination.position[0],destination.position[2]},radius);
            };
            if(destination.target!=target||tick>=destination.expires||destination.arrived(self.position,*policy)||!clear())
                destination.refresh(self.position,target,enemy.position,tick,*policy);
            PortableCpuSteering command;
            if(destination.steer(self.position,*policy,{},command)){
                pursuing=true;
                pad.l=false;
                const BattlePoint to{destination.position[0],destination.position[2]};
                GamePadState requested;
                command.walk(requested);
                const auto heading=native_borg_move_direction(f32(requested.dpad_right)-f32(requested.dpad_left),
                    f32(requested.dpad_down)-f32(requested.dpad_up),{});
                const auto room=std::hypot(to.x-start.x,to.z-start.z);
                if(!clear_burst(heading,std::min(room,profile->walk*2)))pursuing=false;
                else if(!steer_around_ally(heading,room)){
                    steering=command;
                    command.walk(pad);
                }
            }
        }
        if(!detour&&!pursuing&&short_range){
            const auto stop=std::max(2*radius+4,reach*.77f);
            const f32 pace=profile->cruise?1.f:
                distance>stop||facing<.8f?std::clamp((distance-stop)/70.f,.35f,1.f):0.f;
            pad.stick_x=s8(std::lround(127*toward.x*pace));
            pad.stick_y=s8(std::lround(127*toward.z*pace));
            // Finish a direct burst short of the rival with room to walk
            // into range. A ready move (including X) takes precedence.
            pad.l=!candidate&&(dash_fits(delta,distance,stop)||chase_dash_fits(stop));
            pad.b=!candidate&&boost_toward(goal,std::max(stop,reach-profile->dash));
            if(!candidate&&distance>reach)steer_around_ally(toward,distance-stop);
        }

        if(state.button){
            const bool interrupted=self.hit_flash||(state.release_window&&!(action.armed&state.button));
            const auto* active=action.move<profile->moves.size()?&profile->moves[action.move]:nullptr;
            const bool empty=active&&active->held_fire&&BorgBattleInputs::button(active->button)==state.button&&
                !action.stock_ready(*profile,active->held_fire->stock,active->held_fire->cost);
            if(!interrupted&&!empty&&tick<state.release_at)attack.held=state.button;
            else{
                attack.released=std::exchange(state.button,u8(0));
                if(interrupted||empty)state.next_start=std::min(state.next_start,u64(tick)+12);
            }
            return state.output;
        }
        if(tick<state.next_start||self.hit_flash||(self.dash_ticks&&!(candidate&&candidate->step_strike))||
           action.move!=BorgBattleActionState::none)
            return state.output;
        // CPU stand-in for the unqualified command decision. Use the
        // existing attack cadence and send an ordinary fresh X edge. Only
        // the simulation may choose, close or refund a published carrier.
        if(self.grounded&&command_area(*profile)){
            const auto [stock,projectile]=*profile->placement_command;
            const BattleMvpProjectile* first=nullptr;
            for(const auto& shot:world.projectiles())
                if(shot.placement_published()&&shot.owner==slot&&shot.package_projectile==projectile&&
                   shot.package_return_stock==stock&&(!first||shot.id<first->id))first=&shot;
            const auto& clock=command_area(*profile)->clock;
            if(first&&(!action.stocks[stock].current||
               std::hypot(first->position[0]-enemy.position[0],first->position[1]-enemy.position[1]-body_height*.5f,
                          first->position[2]-enemy.position[2])<=clock.radius(clock.cap))){
                state.button=attack.pressed=attack.held=BorgBattleInputs::x;
                state.release_window=false;
                state.release_at=u64(tick)+1;
                state.next_start=u64(tick)+30;
                return state.output;
            }
        }
        if(!candidate){
            if(self.grounded&&profile->movement!=BorgBattleMovement::Stationary&&
               (jump_for_melee||(!current_reach&&air_in_range))){
                pad.b=true;pad.l=false;
            }
            return state.output;
        }
        const auto hold=hold_for(*candidate);
        state.button=attack.pressed=attack.held=BorgBattleInputs::button(candidate->button);
        state.release_window=candidate->activation==BorgBattleActivation::ReleaseWindow;
        state.release_at=u64(tick)+hold;
        state.next_start=u64(tick)+std::max(30u,hold+8);
        return state.output;
    }
private:
    static constexpr u32 unsampled=std::numeric_limits<u32>::max();
    enum class BurstLeg:u8 {None,Dash,Boost};
    struct Slot {
        u32 sampled=unsampled;
        u64 release_at=0,next_start=0,replan_at=0,burst_leg_until=0,chase_until=0;
        u32 evade_field=0;
        u8 button=0,route_target=255,chase_target=255;
        s8 burst_leg_x=0,burst_leg_y=0;
        BurstLeg burst_leg=BurstLeg::None;
        bool release_window=false;
        PortableRosterInput output{};
        u8 sampled_target=255;
        PortableCpuGoal goal{};
        BattlePoint route_goal{};
        BattlePartitionRoute route{};
        unsigned waypoint=0;
    };
    std::array<Slot,kBattleMvpMaxActors-1> slots_{};
    std::weak_ptr<const NativeBorgMotionScope> round_;
    std::array<u32,kBattleMvpMaxActors> generations_{};

    static bool body_blocks_leg(BattlePoint from,BattlePoint step,const BattleMvpActor& body,f32 radius,f32* fraction){
        const BattlePoint p{body.position[0],body.position[2]};
        return (p.x-from.x)*step.x+(p.z-from.z)*step.z>0&&battle_swept_hit(from,step,p,2*radius,fraction);
    }

    static bool hostile_damage_field(const NativeBattleMvp& world,unsigned slot,const BattleMvpField& f){
        const auto& actors=world.actors();
        if(!f.active()||!f.spec.core_damage||!f.spec.core_damage->damage||
           f.owner>=world.actor_count()||actors[f.owner].team==actors[slot].team)return false;
        const auto scope=f.spec.core_damage->scope;
        if((scope!=BorgFieldScope::Enemies&&scope!=BorgFieldScope::All)||f.born>world.tick())return false;
        const auto age=world.tick()-f.born,interval=u32(f.spec.core_damage->interval);
        // The native world removes the field at age == ticks, before
        // movement or core damage. Its last visible ticks can be harmless.
        return interval&&age<f.spec.ticks&&interval-age%interval<f.spec.ticks-age;
    }
    static const BattleMvpField* hostile_damage_field(const NativeBattleMvp& world,unsigned slot,u32 object){
        if(!object)return nullptr;
        for(const auto& f:world.fields())if(f.id==object&&hostile_damage_field(world,slot,f))return &f;
        return nullptr;
    }
    static f32 field_buffer(const BattleMvpField& field,const BattleMvpActor& actor,const BattleMvpConfig& cfg){
        const f32 dy=field.centre[1]-actor.position[1]-cfg.actor_height*.5f,r=field.spec.core_damage->radius;
        const f32 planar=r*r-dy*dy;
        return planar>0?std::sqrt(planar)+cfg.actor_radius*.5f:0.f;
    }
    static f32 ground_dash_travel_bound(const BorgGameplayProfile& profile,unsigned fallback_ticks){
        const f32 speed=profile.ground_drive?profile.ground_drive->dash:profile.dash;
        f32 bound=0;
        for(const auto& timing:profile.ground_dash){
            f32 travel=speed*fallback_ticks;
            if(timing){
                travel=speed*(timing->cue+timing->hold);
                for(const auto settle_speed:timing->settle)travel+=settle_speed;
            }
            bound=std::max(bound,travel);
        }
        return bound;
    }
    static const BattleMvpField* field_on_approach(const NativeBattleMvp& world,unsigned owner,unsigned rival,
                                                   f32 strike_range,const IBattleMvpTerrain& terrain){
        const auto& cfg=world.config();
        const auto& self=world.actors()[owner];
        const auto& enemy=world.actors()[rival];
        const BattlePoint from{self.position[0],self.position[2]},to{enemy.position[0],enemy.position[2]};
        const auto distance=std::hypot(to.x-from.x,to.z-from.z);
        if(distance<=strike_range||!battle_partition_route_clear(terrain,from,to,cfg.actor_radius))return nullptr;
        const auto span=std::min(distance-strike_range,
            std::max(2*cfg.actor_radius,ground_dash_travel_bound(*cfg.packages[owner],cfg.dash_duration)));
        const BattlePoint step{(to.x-from.x)*span/distance,(to.z-from.z)*span/distance};
        const BattleMvpField* first=nullptr;
        f32 nearest=1.f;
        for(const auto& field:world.fields()){
            // A plain owner-following core stays with the rival being
            // approached. Use its current footprint, never a forecast
            // of a different carrier, animated socket, or drifting core.
            if(field.spec.drift||(field.spec.follow&&(field.owner!=rival||field.spec.socket))||
               !hostile_damage_field(world,owner,field))continue;
            const auto buffer=field_buffer(field,self,cfg);
            f32 fraction=0;
            if(buffer>0&&battle_swept_hit(from,step,{field.centre[0],field.centre[2]},buffer,&fraction)&&fraction<=nearest){
                first=&field;nearest=fraction;
            }
        }
        return first;
    }

    // Input-only response to a field that actually interrupted a windup.
    // No direction resumes ordinary planning (possibly with a clear rival
    // hint); a zero vector holds outside a field across the approach.
    static std::optional<BattlePoint> field_escape(const NativeBattleMvp& world,unsigned owner,unsigned rival,
                                                   const BattleMvpField& field,const IBattleMvpTerrain* terrain,u8& clear_rival){
        const auto& cfg=world.config();
        const auto& actors=world.actors();
        const auto& self=actors[owner];
        const auto& goal=actors[rival].position;
        const BattlePoint centre{field.centre[0],field.centre[2]},start{self.position[0],self.position[2]};
        const auto buffer=field_buffer(field,self,cfg);
        if(buffer<=0)return {};
        if(std::hypot(start.x-centre.x,start.z-centre.z)>=buffer){
            const auto crosses=[&](BattlePoint to){
                const BattlePoint step{to.x-start.x,to.z-start.z};
                f32 fraction=0;
                return (centre.x-start.x)*step.x+(centre.z-start.z)*step.z>0&&
                    battle_swept_hit(start,step,centre,buffer,&fraction);
            };
            if(!crosses({goal[0],goal[2]}))return {};
            // An alternate is only an aim hint on stages that admit one.
            // Keep the old wait when reaching any rival would enter the
            // observed core, or when a direct grounded strike is unknown.
            if(!cfg.packages[owner]->cpu_scan_radius&&terrain&&!terrain->body_partitions().empty()){
                f32 best=std::numeric_limits<f32>::infinity();
                for(u8 i=0;i<world.actor_count();++i){
                    const auto& other=actors[i];
                    if(!world.actor_participating(i)||other.team==self.team||!other.grounded)continue;
                    const BattlePoint to{other.position[0],other.position[2]};
                    const auto distance=std::hypot(to.x-start.x,to.z-start.z);
                    if(distance>=best||crosses(to)||!battle_partition_route_clear(*terrain,start,to,cfg.actor_radius))continue;
                    if(!std::any_of(cfg.packages[owner]->moves.begin(),cfg.packages[owner]->moves.end(),[&](const auto& move){
                        return supported(move)&&borg_battle_direct_melee(move)&&move.context!=BorgBattleContext::Airborne&&
                            native_borg_melee_height_overlap(self.position[1]+move.melee->height,move.melee->half_height,
                                                            other.position[1],cfg.actor_height);
                    }))continue;
                    best=distance;clear_rival=i;
                }
                if(clear_rival!=255)return {};
            }
            return BattlePoint{};
        }
        const auto away=native_borg_direction(centre,start,{-self.facing.x,-self.facing.z});
        const BattlePoint side{-away.z,away.x};
        const f32 span=std::max(2.f,4*cfg.packages[owner]->walk);
        for(const auto direction:{away,BattlePoint{(away.x+side.x)*.70710678f,(away.z+side.z)*.70710678f},
                                       BattlePoint{(away.x-side.x)*.70710678f,(away.z-side.z)*.70710678f}}){
            const BattlePoint step{direction.x*span,direction.z*span},end{start.x+step.x,start.z+step.z};
            const auto bound=cfg.arena_half-cfg.actor_radius;
            if(std::abs(end.x)>bound||std::abs(end.z)>bound)continue;
            if(terrain){
                f32 support=0;
                if(!battle_partition_route_clear(*terrain,start,end,cfg.actor_radius)||
                   !terrain->height(end.x,end.z,self.position[1],&support)||support!=self.position[1])continue;
            }
            bool occupied=false;
            for(unsigned i=0;i<world.actor_count();++i){
                const auto& peer=actors[i];
                f32 fraction=0;
                if(i!=owner&&peer.health&&std::abs(peer.position[1]-self.position[1])<cfg.actor_height&&
                   body_blocks_leg(start,step,peer,cfg.actor_radius,&fraction)){occupied=true;break;}
            }
            if(!occupied)return direction;
        }
        return {};
    }

    static bool route_burst_extension_fits(const NativeBattleMvp& world,unsigned owner,const IBattleMvpTerrain& terrain,
                                            const BattlePartitionRoute& route,unsigned waypoint,const GamePadState& pad,
                                            unsigned visits,bool cruise){
        if(waypoint+1>=route.count||(!pad.stick_x&&!pad.stick_y))return false; // never extend past the goal
        const auto& self=world.actors()[owner];
        const auto& cfg=world.config();
        const auto& profile=*cfg.packages[owner];
        const auto wish=native_borg_move_direction(native_borg_stick_axis(pad.stick_x),native_borg_stick_axis(pad.stick_y),{});
        if(cruise&&std::abs(native_borg_aim_delta(self.facing,wish))>std::min(.08f,cfg.turn_per_tick*.5f))return false;
        const auto direction=cruise?native_borg_turn(self.facing,wish,cfg.turn_per_tick):native_borg_direction({},wish);
        const f32 travel=profile.dash*visits;
        const BattlePoint from{self.position[0],self.position[2]},step{direction.x*travel,direction.z*travel};
        const BattlePoint to{from.x+step.x,from.z+step.z};
        const auto bound=cfg.arena_half-cfg.actor_radius-4.f;
        if(std::abs(to.x)>bound||std::abs(to.z)>bound||
           !battle_partition_route_clear(terrain,from,to,cfg.actor_radius+4.f))return false;
        const auto remaining=battle_partition_route_length(from,route,waypoint);
        bool progress=false;
        for(unsigned i=waypoint+1;i<route.count&&!progress;++i)
            progress=battle_partition_route_length(to,route,i)+cfg.actor_radius<remaining&&
                battle_partition_route_clear(terrain,to,route.points[i],cfg.actor_radius);
        if(!progress)return false;
        for(unsigned i=0;i<world.actor_count();++i){
            const auto& peer=world.actors()[i];
            f32 portion=0;
            if(i!=owner&&peer.health&&std::abs(peer.position[1]-self.position[1])<cfg.actor_height&&
               body_blocks_leg(from,step,peer,cfg.actor_radius,&portion))return false;
        }
        // Only preview constant-height runs; unknown support or a height
        // change needs ordinary steering, not a long boost commitment.
        const f32 support=self.position[1]-(cruise?profile.cruise->height:0);
        for(unsigned n=1;n<=visits;++n){
            const f32 length=n*profile.dash;
            f32 floor=0;
            if(!terrain.height(from.x+direction.x*length,from.z+direction.z*length,self.position[1],&floor)||
               !std::isfinite(floor)||std::abs(floor-support)>.01f)return false;
        }
        return true;
    }

    static bool follow_charge_reaches(const NativeBattleMvp& world,unsigned owner,unsigned rival,const BorgBattleMove& move,
                                      f32 distance,const IBattleMvpTerrain* terrain){
        const auto& cfg=world.config();
        const auto& self=world.actors()[owner];
        if(!self.grounded||!move.charge||move.charge->ticks<2||move.activation!=BorgBattleActivation::Press||
           !field_only_attack(move))return false;
        const auto& field=*move.field;
        const auto& core=*field.core_damage;
        if(!field.follow||field.socket||field.drift||field.slot||core.interval>=field.ticks)return false;
        const auto& profile=*cfg.packages[owner];
        if(profile.movement!=BorgBattleMovement::Grounded||profile.cruise)return false;
        // The dash counter decrements before movement. Only borrow travel
        // up to the first damaging pulse, not the whole following lifetime.
        const auto visits=std::min<unsigned>(move.charge->ticks-1,unsigned(field.frame)+core.interval);
        const f32 travel=profile.dash*visits;
        if(distance<=travel+2*cfg.actor_radius)return false;
        const BattlePoint from{self.position[0],self.position[2]},step{self.facing.x*travel,self.facing.z*travel};
        const BattlePoint to{from.x+step.x,from.z+step.z};
        const auto bound=cfg.arena_half-cfg.actor_radius;
        if(std::abs(to.x)>bound||std::abs(to.z)>bound)return false;
        if(terrain){
            f32 floor=0;
            if(!battle_partition_route_clear(*terrain,from,to,cfg.actor_radius+4.f)||
               !terrain->height(to.x,to.z,self.position[1],&floor)||floor!=self.position[1])return false;
        }
        for(unsigned i=0;i<world.actor_count();++i){
            const auto& peer=world.actors()[i];
            f32 fraction=0;
            if(i!=owner&&peer.health&&std::abs(peer.position[1]-self.position[1])<cfg.actor_height&&
               body_blocks_leg(from,step,peer,cfg.actor_radius,&fraction))return false;
        }
        const auto& goal=world.actors()[rival].position;
        const f32 x=to.x+self.facing.x*field.forward-goal[0],z=to.z+self.facing.z*field.forward-goal[2];
        const f32 y=self.position[1]+field.height-goal[1]-cfg.actor_height*.5f;
        return x*x+y*y+z*z<=f32(core.radius)*core.radius;
    }

    static bool field_height_allows(const NativeBattleMvp& world,unsigned owner,unsigned rival,const BorgBattleMove& move,
                                    bool allow_other_enemy=true){
        if(!simple_field_height(move))return true;
        const auto& field=*move.field;
        const auto& cfg=world.config();
        const auto& actors=world.actors();
        const auto& self=actors[owner];
        const auto stable_height=[&](unsigned slot){
            const auto& profile=cfg.packages[slot];
            return actors[slot].grounded||(profile&&profile->cruise);
        };
        if(!stable_height(owner)||!stable_height(rival))return true;
        const f32 y=self.position[1]+field.height;
        const auto height_delta=[&](unsigned slot){return y-actors[slot].position[1]-cfg.actor_height*.5f;};
        const f32 radius=field.core_damage->radius;
        if(std::abs(height_delta(rival))<=radius)return true;
        if(!allow_other_enemy)return false;
        // The aimed rival cannot touch the core at these heights. A field
        // can still reach a different enemy without any change to aim.
        const f32 x=self.position[0]+self.facing.x*field.forward;
        const f32 z=self.position[2]+self.facing.z*field.forward;
        for(unsigned i=0;i<world.actor_count();++i){
            if(i==rival||!actors[i].health||actors[i].team==self.team)continue;
            const f32 dx=x-actors[i].position[0],dz=z-actors[i].position[2];
            const f32 dy=stable_height(i)?height_delta(i):0.f; // an ordinary airborne body can descend
            if(dx*dx+dy*dy+dz*dz<=radius*radius)return true;
        }
        return false;
    }

    // Local steering only. A snapshot of the solid peers can suggest a
    // sidestep; the mover still sweeps against their accepted positions.
    // No value means no ally obstructs the leg; a zero vector means wait.
    static std::optional<BattlePoint> pass_ally(const NativeBattleMvp& world,unsigned owner,BattlePoint start,
                                                BattlePoint toward,f32 lookahead,const IBattleMvpTerrain* terrain){
        if(lookahead<=0)return {};
        const auto& self=world.actors()[owner];
        const auto& cfg=world.config();
        const auto solid=[&](unsigned i){
            const auto& other=world.actors()[i];
            return i!=owner&&other.health&&std::abs(other.position[1]-self.position[1])<cfg.actor_height;
        };
        const auto blocks=[&](const BattleMvpActor& other,BattlePoint step,f32* fraction){
            return body_blocks_leg(start,step,other,cfg.actor_radius,fraction);
        };
        const BattlePoint forward{toward.x*lookahead,toward.z*lookahead};
        const BattleMvpActor* blocker=nullptr;
        f32 first=1.f;
        for(unsigned i=0;i<world.actor_count();++i){
            const auto& other=world.actors()[i];
            f32 fraction=0;
            if(solid(i)&&other.team==self.team&&blocks(other,forward,&fraction)&&fraction<=first){
                blocker=&other;first=fraction;
            }
        }
        if(!blocker)return {};
        const BattlePoint lateral{-toward.z,toward.x};
        const f32 offset=(blocker->position[0]-start.x)*lateral.x+(blocker->position[2]-start.z)*lateral.z;
        // Prefer the side away from the blocker. These local leg probes
        // are steering hints, not a change to body contacts.
        const f32 sign=offset>0?-1.f:1.f;
        const auto sidestep=[&](f32 side,f32 span)->std::optional<BattlePoint>{
            const BattlePoint dir{side*lateral.x,side*lateral.z};
            const BattlePoint step{dir.x*span,dir.z*span},end{start.x+step.x,start.z+step.z};
            const auto bound=cfg.arena_half-cfg.actor_radius;
            if(std::abs(end.x)>bound||std::abs(end.z)>bound||
               (terrain&&!battle_partition_route_clear(*terrain,start,end,cfg.actor_radius+4.f)))return {};
            for(unsigned i=0;i<world.actor_count();++i){
                f32 fraction=0;
                if(solid(i)&&blocks(world.actors()[i],step,&fraction))return {};
            }
            return dir;
        };
        const auto span=2*cfg.actor_radius+8.f;
        for(const auto side:{sign,-sign})if(const auto dir=sidestep(side,span))return dir;
        // A parked ally that is already off the approach line needs
        // less sideways travel on the open flank. Keep the normal
        // preferences above; only shorten the probe before giving up.
        const auto needed=std::max(8.f,span-std::abs(offset));
        if(needed<span)if(const auto dir=sidestep(sign,needed))return dir;
        return BattlePoint{};
    }

    static bool melee_height_reachable(const BorgBattleMelee& shape,f32 from,f32 target,f32 body_height,
                                       f32 jump_speed,f32 gravity){
        // Native ascent adds v then subtracts gravity. Sum its nonnegative
        // steps as a height bound, not a forecast of the actual hit frame.
        const f64 steps=std::floor(f64(jump_speed)/gravity)+1;
        const f64 apex=steps*jump_speed-.5*f64(gravity)*steps*(steps-1);
        const f64 bottom=f64(from)+shape.height-shape.half_height;
        const f64 top=f64(from)+shape.height+shape.half_height+apex;
        return target<=top&&f64(target)+body_height>=bottom;
    }

    static bool route_needs_replan(const Slot& state,const IBattleMvpTerrain& terrain,BattlePoint start,BattlePoint goal,
                                  f32 radius,u8 target,u32 tick){
        return state.route_target!=target||tick>=state.replan_at||
            std::hypot(goal.x-state.route_goal.x,goal.z-state.route_goal.z)>64||
            (state.waypoint<state.route.count&&!battle_partition_route_clear(terrain,start,state.route.points[state.waypoint],radius));
    }
    static void remember_route(Slot& state,const BattlePartitionRoute& route,BattlePoint goal,u8 target,u32 tick){
        state.route=route;state.route_target=target;state.route_goal=goal;state.replan_at=u64(tick)+36;state.waypoint=0;
    }
    static std::optional<BattlePoint> route_waypoint(Slot& state,const IBattleMvpTerrain& terrain,BattlePoint start,BattlePoint goal,
                                                      f32 arena_half,f32 radius,u8 target,u32 tick,f32 arrival){
        const auto clear=[&](BattlePoint to){return battle_partition_route_clear(terrain,start,to,radius);};
        if(route_needs_replan(state,terrain,start,goal,radius,target,tick))
            remember_route(state,battle_partition_route(terrain,start,goal,arena_half,radius),goal,target,tick);
        if(state.waypoint>=state.route.count)return {};
        while(state.waypoint+1<state.route.count){
            const auto point=state.route.points[state.waypoint];
            if(std::hypot(point.x-start.x,point.z-start.z)>arrival||!clear(state.route.points[state.waypoint+1]))break;
            ++state.waypoint;
        }
        return state.route.points[state.waypoint];
    }

    static bool damaging_field(const BorgBattleMove& move){
        return move.field&&move.field->core_damage&&
            (move.field->core_damage->scope==BorgFieldScope::Enemies||move.field->core_damage->scope==BorgFieldScope::All);
    }
    static bool field_only_attack(const BorgBattleMove& move){
        return !move.melee&&!move.held_fire&&move.releases.empty()&&damaging_field(move);
    }
    static bool simple_field_height(const BorgBattleMove& move){
        return field_only_attack(move)&&!move.charge&&!move.field->socket&&!move.field->drift&&!move.field->slot;
    }
    static bool supported(const BorgBattleMove& move){
        return (move.melee||move.held_fire||!move.releases.empty()||damaging_field(move))&&
            (move.activation==BorgBattleActivation::Press||
             (move.activation==BorgBattleActivation::ReleaseWindow&&move.maximum_hold));
    }
    static bool first_stock_ready(const BorgGameplayProfile& profile,const BorgBattleActionState& action,
                                  const BorgBattleMove& move){
        // The scheduler spends one visit before checking the fresh edge.
        if(move.placement_cooldown&&action.placement_cooldown[&move-profile.moves.data()]>1)return false;
        if(move.held_fire)return action.stock_ready(profile,move.held_fire->stock,move.held_fire->cost);
        // A field-only attack has no other payload if placement cannot pay.
        // Do not gate mixed attacks on an optional field; the native marker
        // still owns each debit and can refuse it independently.
        if(field_only_attack(move)&&move.field->debit){
            const auto& debit=*move.field->debit;
            for(unsigned i=0;i<profile.stocks.size();++i)if(profile.stocks[i].id==debit.stock)
                return debit.cost<=std::numeric_limits<u8>::max()&&action.stock_ready(profile,u8(i),u8(debit.cost));
            return false;
        }
        if(move.melee||damaging_field(move)||move.releases.empty())return true;
        const auto& first=move.releases.front();
        return action.stock_ready(profile,first.stock,first.cost);
    }
    static const BorgBattleProjectileDefinition* slow_drop(const BorgGameplayProfile& profile,const BorgBattleMove& move){
        if(profile.movement!=BorgBattleMovement::Grounded||profile.cruise||move.context!=BorgBattleContext::Grounded||
           move.activation!=BorgBattleActivation::Press||
           move.releases.size()!=1||move.melee||move.held_fire||move.field||move.power_field||move.slow_field||
           move.charge||move.detonation||move.release_gate||move.guard||!move.emitters.empty()||!move.anchors.empty())return nullptr;
        const auto& release=move.releases.front();
        if(release.count||release.return_pair||release.projectile>=profile.projectiles.size())return nullptr;
        const auto& shot=profile.projectiles[release.projectile];
        if(shot.floor!=BorgProjectileFloor::Land||shot.count!=1||!shot.ignore_actors||shot.damage||
           !shot.blast||shot.blast->trigger!=BorgBlastTrigger::Expiry||!shot.blast->damage||shot.blast->include_owner||
           shot.spread||shot.sustained||shot.guidance||shot.attraction||shot.rewind_hit||shot.plant_on_stage!=255||
           shot.fuse_tail||(shot.proximity&&!shot.proximity->blast)||
           shot.blast_children!=255||shot.flight_children||shot.impact_children||shot.impact_hazard||shot.impact_trail||
           (shot.socket&&(shot.socket->bone||shot.socket->aim_height||shot.socket->local[0]!=0||shot.socket->local[2]<0)))
            return nullptr;
        // Only short deployables count here, not thrown bombs. Even
        // unimpeded flight must cover little of the blast radius.
        return shot.speed*shot.lifetime<=shot.blast->radius*.25f?&shot:nullptr;
    }
    static const BorgPlacementTerminalArea* command_area(const BorgGameplayProfile& profile){
        if(!profile.placement_command)return nullptr;
        const auto& area=profile.projectiles[profile.placement_command->projectile].placement_terminal_area;
        return area&&area->trigger==BorgPlacementAreaTrigger::CommandDamageExpiry?&*area:nullptr;
    }
    static f32 attack_reach(const BorgGameplayProfile& profile,const BorgBattleMove& move,f32 body_radius,f32 body_height){
        f32 reach=move.entry_range?move.entry_range:std::numeric_limits<f32>::infinity();
        // Stand-in approach budget for an untargeted lateral placement.
        if(const auto* area=command_area(profile);area&&move.releases.size()==1&&
           move.releases.front().projectile==profile.placement_command->projectile)
            reach=std::min(reach,area->clock.radius(area->clock.cap));
        if(move.melee)reach=std::min(reach,move.melee->reach+move.melee->radius+body_radius);
        else if(!move.held_fire&&move.releases.empty()&&damaging_field(move))
            reach=std::min(reach,move.field->core_damage->radius+std::max(0.f,move.field->forward));
        else if(const auto* shot=slow_drop(profile,move)){
            // Use a flat-floor approach budget, with no credit for
            // launch offset or forward travel before the mine settles.
            const f32 blast=shot->blast->radius,body_centre=body_height*.5f;
            if(blast>body_centre)reach=std::min(reach,std::sqrt(blast*blast-body_centre*body_centre));
        }
        return reach;
    }
    static unsigned hold_for(const BorgBattleMove& move){
        if(move.activation==BorgBattleActivation::ReleaseWindow)
            return std::min<unsigned>(unsigned(move.minimum_hold)+1,move.maximum_hold);
        return move.held_fire?std::max(18u,unsigned(move.held_fire->slow_interval)+1):18u;
    }
};

} // namespace gf
