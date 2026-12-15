#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "units.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <numeric>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif
namespace {
using Steady=std::chrono::steady_clock;
struct Camera {
    float x=64,y=64,zoom=1;
    SDL_FPoint project(float gx,float gy,int w,int h)const{return {w*.5f+(gx-x-gy+y)*16*zoom,h*.5f+(gx-x+gy-y)*8*zoom};}
    SDL_FPoint inverse(float sx,float sy,int w,int h)const{float a=(sx-w*.5f)/(16*zoom),b=(sy-h*.5f)/(8*zoom);return {x+(a+b)*.5f,y+(b-a)*.5f};}
    void clamp(){x=std::clamp(x,0.f,128.f);y=std::clamp(y,0.f,128.f);}
};
constexpr std::array<SDL_FColor,8> colors{{
    {.44f,.61f,.30f,1},{.39f,.55f,.27f,1},{.73f,.63f,.45f,1},
    {.76f,.70f,.31f,1},{.22f,.43f,.22f,1},{.56f,.58f,.56f,1},
    {.27f,.55f,.72f,1},{.68f,.39f,.24f,1}}};
struct Mesh {
    std::vector<SDL_Vertex> vertices;std::vector<int> indices;
    explicit Mesh(int capacity){vertices.reserve(capacity*4);indices.reserve(capacity*6);}
    void clear(){vertices.clear();indices.clear();}
    void quad(SDL_FPoint a,SDL_FPoint b,SDL_FPoint c,SDL_FPoint d,SDL_FColor color,float u0=0,float u1=0){
        int i=int(vertices.size());vertices.push_back({a,color,{u0,0}});vertices.push_back({b,color,{u1,0}});vertices.push_back({c,color,{u1,1}});vertices.push_back({d,color,{u0,1}});
        for(int j:{0,1,2,0,2,3})indices.push_back(i+j);
    }
    bool draw(SDL_Renderer* r,SDL_Texture* t=nullptr)const{return indices.empty()||SDL_RenderGeometry(r,t,vertices.data(),int(vertices.size()),indices.data(),int(indices.size()));}
    int fill(const pollo::World& world,const pollo::Units& units,const Camera& cam,int w,int h){
        clear();float minx=128,miny=128,maxx=0,maxy=0;
        for(auto p:{cam.inverse(-32,-32,w,h),cam.inverse(float(w)+32,-32,w,h),cam.inverse(-32,float(h)+32,w,h),cam.inverse(float(w)+32,float(h)+32,w,h)}){
            minx=std::min(minx,p.x);maxx=std::max(maxx,p.x);miny=std::min(miny,p.y);maxy=std::max(maxy,p.y);}
        int x0=std::clamp(int(std::floor(minx))-1,0,128),x1=std::clamp(int(std::ceil(maxx))+1,0,128);
        int y0=std::clamp(int(std::floor(miny))-1,0,128),y1=std::clamp(int(std::ceil(maxy))+1,0,128),count=0;
        for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x){
            auto p=cam.project(x+.5f,y+.5f,w,h);
            if(p.x+16*cam.zoom<0||p.x-16*cam.zoom>w||p.y+8*cam.zoom<0||p.y-8*cam.zoom>h)continue;
            auto col=colors[static_cast<std::size_t>(world.at(x,y))];
            if(units.obstacle(y*128+x))col={.31f,.22f,.16f,1};
            if((x+y)%2==0){col.r*=.96f;col.g*=.96f;col.b*=.96f;}
            quad(cam.project(float(x),float(y),w,h),cam.project(x+1.f,float(y),w,h),cam.project(x+1.f,y+1.f,w,h),cam.project(float(x),y+1.f,w,h),col);++count;
        }return count;
    }
};
// Original temporary sprite, shared by every unit. Two leg frames in one atlas.
SDL_Texture* chicken(SDL_Renderer* r){
    constexpr const char* rows[16]={
        "................","..........rr....",".........ryyr...",".........yyyy...",
        ".........yykyoo.","........yyyyoo..","...y...yyyyyy...","..yyy.yyyyyyy...",
        "..yyyyyyyyyyy...","...yyyyyssyyy...","...yyyyyssyy....","....yyyyyyy.....",
        ".....yyyyy......","......o.o.......",".....oo.oo......","................"};
    std::array<std::uint8_t,32*16*4> data{};
    for(int frame=0;frame<2;++frame)for(int y=0;y<16;++y)for(int x=0;x<16;++x){
        char c=rows[y][x];if(frame&&y>=13&&y<=14){c=(y==13&&(x==5||x==9))||(y==14&&(x==4||x==5||x==9||x==10))?'o':'.';}
        std::array<std::uint8_t,4> p{};
        switch(c){case 'y':p={247,215,96,255};break;case 's':p={224,171,54,255};break;case 'r':p={207,81,54,255};break;case 'o':p={207,125,40,255};break;case 'k':p={46,35,23,255};break;default:break;}
        std::copy(p.begin(),p.end(),data.begin()+((y*32+frame*16+x)*4));
    }
    auto* t=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,32,16);
    if(t&&(!SDL_UpdateTexture(t,nullptr,data.data(),32*4)||!SDL_SetTextureBlendMode(t,SDL_BLENDMODE_BLEND)||!SDL_SetTextureScaleMode(t,SDL_SCALEMODE_NEAREST))){SDL_DestroyTexture(t);return nullptr;}return t;
}
SDL_FPoint position(const pollo::Unit& u,const pollo::World& world,const Camera& cam,int w,int h,float frac){
    float a=u.moved_tick?std::clamp((float(world.tick-u.moved_tick)+frac)/pollo::move_ticks,0.f,1.f):1.f;
    float x=float(u.previous%128)+(float(u.cell%128)-float(u.previous%128))*a;
    float y=float(u.previous/128)+(float(u.cell/128)-float(u.previous/128))*a;
    return cam.project(x+.5f,y+.5f,w,h);
}
struct DrawUnit{int id;SDL_FPoint p;};
struct Command{bool obstacle;int cell;std::vector<int> ids;};
int cell_at(const Camera& cam,float x,float y,int w,int h){auto p=cam.inverse(x,y,w,h);int gx=int(std::floor(p.x)),gy=int(std::floor(p.y));return gx>=0&&gx<128&&gy>=0&&gy<128?gy*128+gx:-1;}
SDL_FPoint mouse_point(SDL_Window* window,int w,int h,float x,float y){int ww=0,wh=0;SDL_GetWindowSize(window,&ww,&wh);return {x*w/std::max(1,ww),y*h/std::max(1,wh)};}
#ifdef _WIN32
bool memory(double& working,double& privateMiB){PROCESS_MEMORY_COUNTERS_EX m{};m.cb=sizeof(m);if(!GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m),sizeof(m)))return false;working=double(m.WorkingSetSize)/1048576.;privateMiB=double(m.PrivateUsage)/1048576.;return true;}
#else
bool memory(double&,double&){return false;}
#endif
}
int main(int,char**){
    if(!SDL_Init(SDL_INIT_VIDEO)){std::fprintf(stderr,"SDL_Init: %s\n",SDL_GetError());return 1;}
    SDL_Window* window=nullptr;SDL_Renderer* renderer=nullptr;
    if(!SDL_CreateWindowAndRenderer("Pollolandia | S0-B",1280,720,SDL_WINDOW_RESIZABLE,&window,&renderer)){std::fprintf(stderr,"Window: %s\n",SDL_GetError());SDL_Quit();return 2;}
    auto* sprite=chicken(renderer);if(!sprite){std::fprintf(stderr,"Sprite: %s\n",SDL_GetError());SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return 3;}
    bool vsync=SDL_SetRenderVSync(renderer,1);
    std::printf("S0-B | renderer: %s | map: 128x128 | tick: 20 Hz\n",SDL_GetRendererName(renderer));
    pollo::World world;pollo::Units units(world,500);pollo::Clock clock;Camera cam;Mesh mesh(16384),sprites(1000),rings(1000);
    std::vector<int> selected;std::vector<Command> commands;std::vector<DrawUnit> visibleUnits;visibleUnits.reserve(1000);
    std::array<bool,pollo::max_units> marked{};
    bool running=true,drag=false;SDL_FPoint dragStart{},dragEnd{};int result=0,w=1280,h=720,lastAccepted=0;unsigned lastSpeed=1;
    auto last=Steady::now(),sample=last;unsigned frames=0,ticks=0;double fps=0,tps=0,avgTick=0,tickUs=0,working=0,privateMiB=0;bool memOk=false;
    while(running){
        auto now=Steady::now();auto elapsed=std::chrono::duration_cast<std::chrono::nanoseconds>(now-last).count();last=now;
        clock.add(static_cast<std::uint64_t>(std::max<std::int64_t>(0,elapsed)));
        if(!SDL_GetCurrentRenderOutputSize(renderer,&w,&h)){result=3;break;}
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_EVENT_QUIT)running=false;
            if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST)drag=false;
            if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){
                int reset=0;
                switch(e.key.key){
                    case SDLK_ESCAPE:running=false;break;
                    case SDLK_SPACE:if(clock.speed){lastSpeed=clock.speed;clock.speed=0;}else clock.speed=lastSpeed;break;
                    case SDLK_1:clock.speed=lastSpeed=1;break;case SDLK_2:clock.speed=lastSpeed=2;break;case SDLK_4:clock.speed=lastSpeed=4;break;
                    case SDLK_HOME:cam=Camera{};break;
                    case SDLK_F1:reset=50;break;case SDLK_F2:reset=100;break;case SDLK_F3:reset=250;break;case SDLK_F4:reset=500;break;case SDLK_F5:reset=1000;break;
                    case SDLK_A:if(e.key.mod&SDL_KMOD_CTRL){selected.resize(units.all().size());std::iota(selected.begin(),selected.end(),0);}break;
                    default:break;
                }
                if(reset){world=pollo::World{};units=pollo::Units(world,reset);clock.pending_ns=0;selected.clear();commands.clear();drag=false;lastAccepted=0;}
            }
            if(e.type==SDL_EVENT_MOUSE_WHEEL)cam.zoom=std::clamp(cam.zoom*std::pow(1.15f,e.wheel.y),.45f,2.5f);
            if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN){auto p=mouse_point(window,w,h,e.button.x,e.button.y);
                if(p.y<136&&p.x<670)continue;if(p.y>h-34)continue;
                if(e.button.button==SDL_BUTTON_LEFT){drag=true;dragStart=dragEnd=p;}
                if(e.button.button==SDL_BUTTON_RIGHT&&!selected.empty()){int c=cell_at(cam,p.x,p.y,w,h);if(c>=0)commands.push_back({false,c,selected});}
                if(e.button.button==SDL_BUTTON_MIDDLE){int c=cell_at(cam,p.x,p.y,w,h);if(c>=0)commands.push_back({true,c,{}});}
            }
            if(e.type==SDL_EVENT_MOUSE_MOTION&&drag)dragEnd=mouse_point(window,w,h,e.motion.x,e.motion.y);
            if(e.type==SDL_EVENT_MOUSE_BUTTON_UP&&e.button.button==SDL_BUTTON_LEFT&&drag){
                drag=false;dragEnd=mouse_point(window,w,h,e.button.x,e.button.y);selected.clear();
                float dx=std::abs(dragEnd.x-dragStart.x),dy=std::abs(dragEnd.y-dragStart.y);
                float frac=std::min(1.f,float(clock.pending_ns)/float(pollo::tick_ns));float size=std::max(9.f,25.f*cam.zoom);
                if(dx<5&&dy<5){float best=size*size;int found=-1;
                    for(const auto& u:units.all()){auto p=position(u,world,cam,w,h,frac);float x=p.x-dragEnd.x,y=p.y-size*.4f-dragEnd.y;float d=x*x+y*y;if(d<best){best=d;found=u.id;}}
                    if(found>=0)selected.push_back(found);
                }else{
                    float l=std::min(dragStart.x,dragEnd.x),r=std::max(dragStart.x,dragEnd.x),t=std::min(dragStart.y,dragEnd.y),b=std::max(dragStart.y,dragEnd.y);
                    for(const auto& u:units.all()){auto p=position(u,world,cam,w,h,frac);if(p.x>=l&&p.x<=r&&p.y-size*.4f>=t&&p.y-size*.4f<=b)selected.push_back(u.id);}
                }
            }
        }
        if(!running)break;
        const bool* k=SDL_GetKeyboardState(nullptr);float dt=std::min(.1f,float(elapsed)/1e9f),pan=18*dt/cam.zoom;
        bool ctrl=k[SDL_SCANCODE_LCTRL]||k[SDL_SCANCODE_RCTRL];
        float horiz=float(k[SDL_SCANCODE_D]||k[SDL_SCANCODE_RIGHT])-float((k[SDL_SCANCODE_A]&&!ctrl)||k[SDL_SCANCODE_LEFT]);
        float vert=float(k[SDL_SCANCODE_S]||k[SDL_SCANCODE_DOWN])-float(k[SDL_SCANCODE_W]||k[SDL_SCANCODE_UP]);
        if(!drag){cam.x+=(horiz+vert)*pan;cam.y+=(-horiz+vert)*pan;cam.clamp();}
        for(int i=0;i<16&&clock.take();++i){auto begin=Steady::now();
            for(auto& cmd:commands){if(cmd.obstacle)units.toggle_obstacle(world,cmd.cell);else lastAccepted=units.order(world,cmd.ids,cmd.cell);}commands.clear();
            world.step();units.step(world);tickUs+=std::chrono::duration<double,std::micro>(Steady::now()-begin).count();++ticks;}
        if(w<=0||h<=0){SDL_Delay(10);continue;}
        int visible=mesh.fill(world,units,cam,w,h);visibleUnits.clear();sprites.clear();rings.clear();marked.fill(false);for(int id:selected)marked[id]=true;
        float frac=std::min(1.f,float(clock.pending_ns)/float(pollo::tick_ns)),size=std::max(9.f,25.f*cam.zoom);
        for(const auto& u:units.all()){auto p=position(u,world,cam,w,h,frac);if(p.x+size>=0&&p.x-size<=w&&p.y+size>=0&&p.y-size<=h)visibleUnits.push_back({u.id,p});}
        std::sort(visibleUnits.begin(),visibleUnits.end(),[](const DrawUnit&a,const DrawUnit&b){return a.p.y==b.p.y?a.id<b.id:a.p.y<b.p.y;});
        for(auto d:visibleUnits){auto p=d.p;const auto& u=units.all()[d.id];float a=size*.52f,b=size*.21f;
            if(marked[d.id])rings.quad({p.x-a,p.y},{p.x,p.y-b},{p.x+a,p.y},{p.x,p.y+b},{.80f,1,.36f,1});
            bool walking=u.moved_tick&&world.tick-u.moved_tick<pollo::move_ticks;float uv=walking&&(world.tick+u.id)%4>=2?.5f:0.f;
            sprites.quad({p.x-size*.5f,p.y-size},{p.x+size*.5f,p.y-size},{p.x+size*.5f,p.y},{p.x-size*.5f,p.y},{1,1,1,1},uv,uv+.5f);
        }
        ++frames;double seconds=std::chrono::duration<double>(now-sample).count();if(seconds>=1){fps=frames/seconds;tps=ticks/seconds;avgTick=ticks?tickUs/ticks:0;memOk=memory(working,privateMiB);frames=ticks=0;tickUs=0;sample=now;}
        const SDL_FRect hud{8,8,662,126},footer{0,float(h-34),float(w),34};
        if(!SDL_SetRenderDrawColor(renderer,24,37,29,255)||!SDL_RenderClear(renderer)||!mesh.draw(renderer)||!rings.draw(renderer)||!sprites.draw(renderer,sprite)){result=3;break;}
        if(drag){SDL_FRect r{std::min(dragStart.x,dragEnd.x),std::min(dragStart.y,dragEnd.y),std::abs(dragEnd.x-dragStart.x),std::abs(dragEnd.y-dragStart.y)};SDL_SetRenderDrawColor(renderer,218,255,151,255);SDL_RenderRect(renderer,&r);}
        if(!SDL_SetRenderDrawColor(renderer,20,29,24,255)||!SDL_RenderFillRect(renderer,&hud)||!SDL_RenderFillRect(renderer,&footer)||!SDL_SetRenderDrawColor(renderer,232,241,224,255)){result=3;break;}
        char line[256];bool ok=true;auto text=[&](float x,float y,const char* s){if(!SDL_RenderDebugText(renderer,x,y,s))ok=false;};
        text(16,16,"POLLOLANDIA RTS | S0-B | MOVIMIENTO | MAPA 128 x 128");
        std::snprintf(line,sizeof(line),"Tick %llu | objetivo %u/s | medido %.1f/s | %s",(unsigned long long)world.tick,clock.speed*20,tps,clock.speed?"ACTIVO":"PAUSA");text(16,32,line);
        std::snprintf(line,sizeof(line),"FPS %.1f | tick medio %.2f us | pendientes %llu",fps,avgTick,(unsigned long long)(clock.pending_ns/pollo::tick_ns));text(16,48,line);
        if(memOk)std::snprintf(line,sizeof(line),"RAM WS %.1f MiB | Private %.1f MiB",working,privateMiB);else std::snprintf(line,sizeof(line),"RAM: N/D");text(16,64,line);
        std::snprintf(line,sizeof(line),"Unidades %zu | seleccion %zu | con destino %d | espera %d",units.all().size(),selected.size(),units.active(),units.waiting());text(16,80,line);
        std::snprintf(line,sizeof(line),"Casillas %d/16384 | visibles %zu | zoom %.2fx",visible,visibleUnits.size(),cam.zoom);text(16,96,line);
        std::snprintf(line,sizeof(line),"Ultima orden aceptada: %d | ordenes en cola: %zu",lastAccepted,commands.size());text(16,112,line);
        text(8,float(h-29),"F1/F2/F3/F4/F5: 50/100/250/500/1000 | clic izq/arrastre: seleccionar | Ctrl+A: todos | clic der: mover");
        text(8,float(h-15),"Clic medio: obstaculo | WASD/flechas: camara | rueda: zoom | espacio: pausa | 1/2/4 | Inicio | ESC");
        if(!ok||!SDL_RenderPresent(renderer)){result=3;break;}if(!vsync)SDL_Delay(16);
    }
    if(result)std::fprintf(stderr,"S0-B render error: %s\n",SDL_GetError());
    std::printf("S0-B | tick=%llu units=%zu active=%d hash=%016llx | %s\n",(unsigned long long)world.tick,units.all().size(),units.active(),(unsigned long long)units.hash(world),result?"ERROR":"CIERRE CORRECTO");
    SDL_DestroyTexture(sprite);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return result;
}
