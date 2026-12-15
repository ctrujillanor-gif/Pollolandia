#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "sim.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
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
    float x=64,y=64, zoom=1;
    SDL_FPoint project(float gx,float gy,int w,int h) const {
        return {w*0.5f+(gx-x-gy+y)*16*zoom,h*0.5f+(gx-x+gy-y)*8*zoom};
    }
    SDL_FPoint inverse(float sx,float sy,int w,int h) const {
        float a=(sx-w*0.5f)/(16*zoom), b=(sy-h*0.5f)/(8*zoom);
        return {x+(a+b)*0.5f,y+(b-a)*0.5f};
    }
    void clamp(){ x=std::clamp(x,0.f,128.f);y=std::clamp(y,0.f,128.f); }
};
constexpr std::array<SDL_FColor,8> colors{{
    {.44f,.61f,.30f,1},{.39f,.55f,.27f,1},{.73f,.63f,.45f,1},
    {.76f,.70f,.31f,1},{.22f,.43f,.22f,1},{.56f,.58f,.56f,1},
    {.27f,.55f,.72f,1},{.68f,.39f,.24f,1}}};
struct Mesh {
    std::vector<SDL_Vertex> vertices;
    std::vector<int> indices;
    Mesh(){ vertices.reserve(16384*4); indices.reserve(16384*6); }
    void quad(SDL_FPoint a,SDL_FPoint b,SDL_FPoint c,SDL_FPoint d,SDL_FColor color){
        int i=static_cast<int>(vertices.size());
        for(auto p:{a,b,c,d}) vertices.push_back(SDL_Vertex{p,color,{0,0}});
        for(int j:{0,1,2,0,2,3}) indices.push_back(i+j);
    }
    int fill(const pollo::World& world,const Camera& cam,int w,int h){
        vertices.clear();indices.clear();
        float minx=128,miny=128,maxx=0,maxy=0;
        for(auto p:{cam.inverse(-32,-32,w,h),cam.inverse(float(w)+32,-32,w,h),cam.inverse(-32,float(h)+32,w,h),cam.inverse(float(w)+32,float(h)+32,w,h)}){
            minx=std::min(minx,p.x); maxx=std::max(maxx,p.x); miny=std::min(miny,p.y);maxy=std::max(maxy,p.y);
        }
        int x0=std::clamp(int(std::floor(minx))-1,0,128), x1=std::clamp(int(std::ceil(maxx))+1,0,128);
        int y0=std::clamp(int(std::floor(miny))-1,0,128), y1=std::clamp(int(std::ceil(maxy))+1,0,128);
        int count=0;
        for(int y=y0;y<y1;++y) for(int x=x0;x<x1;++x){
            auto center=cam.project(x+.5f,y+.5f,w,h);
            if(center.x+16*cam.zoom<0||center.x-16*cam.zoom>w||center.y+8*cam.zoom<0||center.y-8*cam.zoom>h)continue;
            auto col=colors[static_cast<std::size_t>(world.at(x,y))];
            if((x+y)%2==0){ col.r*=.96f;col.g*=.96f;col.b*=.96f; }
            quad(cam.project(float(x),float(y),w,h),cam.project(x+1.f,float(y),w,h),cam.project(x+1.f,y+1.f,w,h),cam.project(float(x),y+1.f,w,h),col);
            ++count;
        }
        return count;
    }
};
#ifdef _WIN32
bool memory(double& working,double& privateMiB){
    PROCESS_MEMORY_COUNTERS_EX m{};m.cb=sizeof(m);
    if(!GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m),sizeof(m)))return false;
    working=double(m.WorkingSetSize)/1048576.;privateMiB=double(m.PrivateUsage)/1048576.;return true;
}
#else
bool memory(double&,double&){return false;}
#endif
}
int main(int,char**){
    if(!SDL_Init(SDL_INIT_VIDEO)){std::fprintf(stderr,"SDL_Init: %s\n",SDL_GetError());return 1;}
    SDL_Window* window=nullptr;SDL_Renderer* renderer=nullptr;
    if(!SDL_CreateWindowAndRenderer("Pollolandia | S0-A",1280,720,SDL_WINDOW_RESIZABLE,&window,&renderer)){
        std::fprintf(stderr,"Window: %s\n",SDL_GetError());SDL_Quit();return 2;
    }
    bool vsync=SDL_SetRenderVSync(renderer,1);
    std::printf("S0-A | renderer: %s | map: 128x128 | tick: 20 Hz\n",SDL_GetRendererName(renderer));
    pollo::World world;pollo::Clock clock;Camera cam;Mesh mesh;
    bool running=true;int result=0;unsigned lastSpeed=1;
    auto last=Steady::now(),sample=last;unsigned frames=0,ticks=0;double fps=0,tps=0,avgTick=0,tickUs=0,working=0,privateMiB=0;bool memOk=false;
    while(running){
        auto now=Steady::now();auto elapsed=std::chrono::duration_cast<std::chrono::nanoseconds>(now-last).count();last=now;
        clock.add(static_cast<std::uint64_t>(std::max<std::int64_t>(0,elapsed)));
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_EVENT_QUIT)running=false;
            if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){
                switch(e.key.key){
                    case SDLK_ESCAPE:running=false;break;
                    case SDLK_SPACE:if(clock.speed){lastSpeed=clock.speed;clock.speed=0;}else clock.speed=lastSpeed;break;
                    case SDLK_1:clock.speed=lastSpeed=1;break;
                    case SDLK_2:clock.speed=lastSpeed=2;break;
                    case SDLK_4:clock.speed=lastSpeed=4;break;
                    case SDLK_HOME:cam=Camera{};break;
                    default:break;
                }
            }
            if(e.type==SDL_EVENT_MOUSE_WHEEL)cam.zoom=std::clamp(cam.zoom*std::pow(1.15f,e.wheel.y),.45f,2.5f);
        }
        if(!running)break;
        const bool* k=SDL_GetKeyboardState(nullptr);
        float dt=std::min(.1f,float(elapsed)/1e9f), pan=18*dt/cam.zoom;
        float horiz=float(k[SDL_SCANCODE_D]||k[SDL_SCANCODE_RIGHT])-float(k[SDL_SCANCODE_A]||k[SDL_SCANCODE_LEFT]);
        float vert=float(k[SDL_SCANCODE_S]||k[SDL_SCANCODE_DOWN])-float(k[SDL_SCANCODE_W]||k[SDL_SCANCODE_UP]);
        cam.x+=(horiz+vert)*pan;cam.y+=(-horiz+vert)*pan;cam.clamp();
        // Bounded per frame; excess work is retained, never discarded.
        for(int i=0;i<16&&clock.take();++i){auto begin=Steady::now();world.step();tickUs+=std::chrono::duration<double,std::micro>(Steady::now()-begin).count();++ticks;}
        int w=0,h=0;
        if(!SDL_GetCurrentRenderOutputSize(renderer,&w,&h)){result=3;break;}
        if(w<=0||h<=0){SDL_Delay(10);continue;}
        int visible=mesh.fill(world,cam,w,h);
        ++frames;
        double seconds=std::chrono::duration<double>(now-sample).count();
        if(seconds>=1){fps=frames/seconds;tps=ticks/seconds;avgTick=ticks?tickUs/ticks:0;memOk=memory(working,privateMiB);frames=ticks=0;tickUs=0;sample=now;}
        char line[256],mem[128];
        if(memOk)std::snprintf(mem,sizeof(mem),"RAM WS %.1f MiB | Private %.1f MiB",working,privateMiB);else std::snprintf(mem,sizeof(mem),"RAM: N/D");
        const SDL_FRect hud{8,8,590,110},footer{0,float(h-28),float(w),28};
        if(!SDL_SetRenderDrawColor(renderer,24,37,29,255)||!SDL_RenderClear(renderer)||
            (!mesh.indices.empty()&&!SDL_RenderGeometry(renderer,nullptr,mesh.vertices.data(),static_cast<int>(mesh.vertices.size()),mesh.indices.data(),static_cast<int>(mesh.indices.size())))||
            !SDL_SetRenderDrawColor(renderer,20,29,24,255)||!SDL_RenderFillRect(renderer,&hud)||!SDL_RenderFillRect(renderer,&footer)||!SDL_SetRenderDrawColor(renderer,232,241,224,255)) {result=3;break;}
        bool ok=true;
        auto text=[&](float x,float y,const char* s){if(!SDL_RenderDebugText(renderer,x,y,s))ok=false;};
        text(16,16,"POLLOLANDIA RTS | S0-A | MAPA 128 x 128 | SIN UNIDADES");
        std::snprintf(line,sizeof(line),"Tick %llu | objetivo %u/s | medido %.1f/s | %s",static_cast<unsigned long long>(world.tick),clock.speed*20,tps,clock.speed?"ACTIVO":"PAUSA");text(16,32,line);
        std::snprintf(line,sizeof(line),"FPS %.1f | tick medio %.2f us | pendientes %llu",fps,avgTick,static_cast<unsigned long long>(clock.pending_ns/pollo::tick_ns));text(16,48,line);
        text(16,64,mem);
        std::snprintf(line,sizeof(line),"Casillas dibujadas %d/16384 | Zoom %.2fx",visible,cam.zoom);text(16,80,line);
        text(16,96,"Amarillo: alimento | Verde oscuro: madera | Gris: piedra | Azul: agua");
        text(8,float(h-20),"WASD/Flechas: camara | Rueda: zoom | Espacio: pausa | 1/2/4: velocidad | Inicio: centrar | ESC: salir");
        if(!ok||!SDL_RenderPresent(renderer)){result=3;break;}
        if(!vsync)SDL_Delay(16);
    }
    if(result)std::fprintf(stderr,"S0-A render error: %s\n",SDL_GetError());
    std::printf("S0-A | tick=%llu hash=%016llx | %s\n",static_cast<unsigned long long>(world.tick),static_cast<unsigned long long>(world.hash()),result?"ERROR":"CIERRE CORRECTO");
    SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return result;
}
