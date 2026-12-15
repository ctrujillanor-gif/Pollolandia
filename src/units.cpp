#include "units.hpp"
#include <algorithm>
#include <cstdlib>
#include <queue>
#include <tuple>
#include <utility>

namespace pollo {
namespace {
int manhattan(int a,int b){return std::abs(a%side-b%side)+std::abs(a/side-b/side);}
std::array<int,4> neighbors(int c){
    return {c%side<side-1?c+1:-1,c/side<side-1?c+side:-1,c%side>0?c-1:-1,c/side>0?c-side:-1};
}
bool terrain_open(const World& w,int c){
    if(c<0||c>=cells)return false;
    auto t=w.tiles[c];return t!=Tile::water&&t!=Tile::depot;
}
}
Units::Units(const World& w,int count){

    count=std::clamp(count,0,max_units);units_.reserve(count);
    // Dispersed initial formation; reproducible, no random device.
    std::vector<int> candidates;
    for(int y=1;y<side;y+=3)for(int x=1;x<side;x+=3){int c=y*side+x;if(terrain_open(w,c))candidates.push_back(c);}
    std::sort(candidates.begin(),candidates.end(),[](int a,int b){int da=manhattan(a,64*side+64),db=manhattan(b,64*side+64);return std::tie(da,a)<std::tie(db,b);});
    for(int c:candidates){if(int(units_.size())==count)break;Unit u;u.id=int(units_.size());u.cell=u.previous=c;occupancy_[c]=u.id;units_.push_back(std::move(u));}
}
bool Units::passable(const World& w,int c)const{return terrain_open(w,c)&&!obstacles_[c];}
bool Units::toggle_obstacle(const World& w,int c){
    if(!terrain_open(w,c)||occupancy_[c]>=0)return false;
    for(const auto& u:units_)if(u.goal==c)return false;
    obstacles_[c]=!obstacles_[c];
    for(auto& u:units_)if(u.goal>=0){u.path.clear();u.retry_tick=0;u.blocked=0;u.avoid=false;}
    return true;
}
int Units::order(const World& w,const std::vector<int>& ids,int destination){
    if(!passable(w,destination))return 0;
    std::vector<int> sorted;
    std::vector<bool> selected(units_.size(),false);
    for(int id:ids)if(id>=0&&id<int(units_.size())&&!selected[id]){selected[id]=true;sorted.push_back(id);}
    if(sorted.empty())return 0;
    std::array<std::uint8_t,cells> reserved{},visited{};
    for(const auto& u:units_)if(!selected[u.id]&&u.goal>=0)reserved[u.goal]=1;
    // BFS chooses distinct reachable slots, spaced by two tiles to leave corridors.
    std::vector<int> queue{destination},goals;queue.reserve(cells);visited[destination]=1;
    for(std::size_t i=0;i<queue.size()&&goals.size()<sorted.size();++i){
        int c=queue[i];
        if(!reserved[c]&&occupancy_[c]<0&&(c%side)%2==(destination%side)%2&&(c/side)%2==(destination/side)%2)goals.push_back(c);
        for(int n:neighbors(c))if(passable(w,n)&&!visited[n]){visited[n]=1;queue.push_back(n);}
    }
    std::sort(sorted.begin(),sorted.end(),[&](int a,int b){int da=manhattan(units_[a].cell,destination),db=manhattan(units_[b].cell,destination);return std::tie(da,a)<std::tie(db,b);});
    // If not enough slots, reject entire order to avoid ambiguous partial commands.
    if(goals.size()!=sorted.size())return 0;
    for(std::size_t i=0;i<sorted.size();++i){auto& u=units_[sorted[i]];u.goal=goals[i];u.path.clear();u.retry_tick=0;u.blocked=0;u.avoid=false;}
    return int(sorted.size());
}
bool Units::route(const World& w,Unit& u){
    u.path.clear();
    if(u.goal<0||!passable(w,u.goal))return false;
    if(u.cell==u.goal)return true;
    if(++generation_==0){std::fill(seen_.begin(),seen_.end(),0);generation_=1;}
    struct Node{int f,h,c,g;};
    struct Later{bool operator()(const Node& a,const Node& b)const{return std::tie(a.f,a.h,a.c)>std::tie(b.f,b.h,b.c);}};
    std::priority_queue<Node,std::vector<Node>,Later> open;
    auto put=[&](int c,int g,int p){seen_[c]=generation_;distance_[c]=g;parent_[c]=p;int h=manhattan(c,u.goal);open.push({g+h,h,c,g});};
    put(u.cell,0,-1);
    while(!open.empty()){
        auto node=open.top();open.pop();int c=node.c;
        if(distance_[c]!=node.g)continue;
        if(c==u.goal){for(int at=c;at!=u.cell;at=parent_[at])u.path.push_back(at);return true;}
        for(int n:neighbors(c)){
            if(!passable(w,n)||(u.avoid&&occupancy_[n]>=0))continue;
            int g=node.g+1;if(seen_[n]!=generation_||g<distance_[n])put(n,g,c);
        }
    }
    return false;
}
void Units::step(const World& w){
    if(units_.empty())return;
    const std::size_t n=units_.size(),start=w.tick%n;
    int plans=0;
    for(std::size_t j=0;j<n;++j){
        auto& u=units_[(start+j)%n];
        if(u.goal<0)continue;
        if(u.cell==u.goal){u.goal=-1;u.path.clear();u.blocked=0;continue;}
        if(u.path.empty()){
            if(plans>=8||w.tick<u.retry_tick)continue;
            ++plans;
            if(!route(w,u)){u.retry_tick=w.tick+40;continue;}
        }
        if((w.tick+std::uint64_t(u.id))%move_ticks!=0||u.path.empty())continue;
        int next=u.path.back();
        if(!passable(w,next)||occupancy_[next]>=0){
            if(++u.blocked>=3){u.path.clear();u.avoid=true;u.blocked=0;u.retry_tick=w.tick+1;}
            continue;
        }
        occupancy_[u.cell]=-1;u.previous=u.cell;u.cell=next;u.moved_tick=w.tick;occupancy_[next]=u.id;u.path.pop_back();u.blocked=0;
        if(u.cell==u.goal){u.goal=-1;u.path.clear();u.avoid=false;}
    }
}
int Units::active()const{int n=0;for(const auto& u:units_)n+=u.goal>=0;return n;}
int Units::waiting()const{int n=0;for(const auto& u:units_)n+=u.goal>=0&&(u.path.empty()||u.blocked>0);return n;}
bool Units::invariant(const World& w)const{
    std::vector<int> seen(cells,-1);
    std::array<std::uint8_t,cells> goals{};
    for(std::size_t i=0;i<units_.size();++i){const auto& u=units_[i];
        if(u.id!=int(i)||!passable(w,u.cell)||seen[u.cell]>=0)return false;
        seen[u.cell]=u.id;
        if(u.goal>=0){if(!passable(w,u.goal)||goals[u.goal])return false;goals[u.goal]=1;}
        int c=u.cell;for(auto it=u.path.rbegin();it!=u.path.rend();++it){if(!passable(w,*it)||manhattan(c,*it)!=1)return false;c=*it;}
        if(!u.path.empty()&&c!=u.goal)return false;
    }
    return seen==occupancy_;
}
std::uint64_t Units::hash(const World& w)const{
    std::uint64_t h=w.hash();auto add=[&](std::uint64_t v){for(int i=0;i<8;++i){h^=std::uint8_t(v>>(i*8));h*=1099511628211ull;}};
    add(units_.size());for(auto o:obstacles_)add(o);
    for(const auto& u:units_){add(u.id);add(u.cell);add(u.previous);add(std::uint64_t(u.goal));add(u.moved_tick);add(u.retry_tick);add(u.blocked);add(u.avoid);add(u.path.size());for(int c:u.path)add(c);}
    return h;
}
}
