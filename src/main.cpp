#include "render.hpp"
#include <csignal>
#include <iostream>
#include <memory>
#include <random>

constexpr const char* names[]={"conway","immigration","highlife","brain"};
using life::Scene;
constexpr int sceneCount=int(Scene::Count);
static_assert(std::size(life::sceneNames)==sceneCount);
static volatile std::sig_atomic_t stopped=0;
static void stop(int) { stopped=1; }

struct Options {
    int w=1152,h=648,pitch=10,frames=0,rate=9,seconds=32,rule=-1;
    int scene=-1;
    unsigned seed=std::random_device{}();
    bool fullscreen=false,saver=false;
    std::string output;
};

int number(const std::string& s,int lo,int hi) {
    size_t end;
    int n=std::stoi(s,&end);
    if(end!=s.size() || n<lo || n>hi) throw std::invalid_argument("Valor inválido: "+s);
    return n;
}

Options parse(int argc,char** argv) {
    Options o;
    for(int i=1;i<argc;i++) {
        std::string arg=argv[i];
        auto next=[&]() -> std::string {
            if(++i>=argc) throw std::invalid_argument("Falta um valor para "+arg);
            return argv[i];
        };
        if(arg=="--help" || arg=="-h") {
            std::cout << R"(Life Saver
  --rule auto|conway|immigration|highlife|brain   padrão auto
  --scene NAME    abertura (auto por padrão, use --list-scenes)
  --seconds N     segundos por variante em auto (32)
  --rate N        gerações por segundo (9)
  --cell N        tamanho da célula em pixels (10)
  --size WxH      tamanho da janela ou da imagem (1152x648)
  --seed N        semente para reproduzir uma partida
  --fullscreen    tela cheia em um monitor
  --screensaver   tela cheia em todos os monitores
  --frames N      encerrar após N gerações
  --snapshot PNG  salvar a geração solicitada sem abrir janela
1–4 variante | 0 automático | ← → cenas | R reiniciar | Espaço pausar
Clique para semear | Ponto avança uma geração | Esc, Enter ou Q sair
)";
            std::exit(0);
        } else if(arg=="--list-scenes") {
            for(auto name:life::sceneNames) std::cout<<name<<"\n";
            std::exit(0);
        } else if(arg=="--scene") {
            auto s=next();
            int k=0;
            while(k<sceneCount && s!=life::sceneNames[k]) ++k;
            if(k==sceneCount && s!="auto") throw std::invalid_argument("Cena inválida: "+s);
            o.scene=k==sceneCount?-1:k;
        } else if(arg=="--rule") {
            auto s=next();
            int k=0;
            while(k<4 && s!=names[k]) ++k;
            if(k==4 && s!="auto") throw std::invalid_argument("Variante inválida: "+s);
            o.rule=k==4?-1:k;
        } else if(arg=="--seconds") o.seconds=number(next(),5,86400);
        else if(arg=="--rate") o.rate=number(next(),1,60);
        else if(arg=="--cell") o.pitch=number(next(),4,48);
        else if(arg=="--frames") o.frames=number(next(),1,10000000);
        else if(arg=="--seed") o.seed=number(next(),0,2147483647);
        else if(arg=="--fullscreen") o.fullscreen=true;
        else if(arg=="--screensaver") o.saver=o.fullscreen=true;
        else if(arg=="--snapshot") o.output=next();
        else if(arg=="--size") {
            auto s=next();
            auto x=s.find('x');
            if(x==std::string::npos) throw std::invalid_argument("Use WxH");
            o.w=number(s.substr(0,x),160,8192);
            o.h=number(s.substr(x+1),120,8192);
        } else throw std::invalid_argument("Opção desconhecida: "+arg);
    }
    if(!o.output.empty() && o.fullscreen) throw std::invalid_argument("Use --snapshot sem tela cheia");
    return o;
}

template<class T,void (*Free)(T*)> using Handle=std::unique_ptr<T,decltype(Free)>;
struct Screen {
    Handle<SDL_Window,SDL_DestroyWindow> window{nullptr,SDL_DestroyWindow};
    Handle<SDL_Surface,SDL_FreeSurface> surface{nullptr,SDL_FreeSurface};
    Handle<SDL_Renderer,SDL_DestroyRenderer> renderer{nullptr,SDL_DestroyRenderer};
    Handle<SDL_Texture,SDL_DestroyTexture> texture{nullptr,SDL_DestroyTexture};
    Options options;
    Palette palette;
    std::unique_ptr<World> world;
    int w=0,h=0,cols=0,rows=0,index=0,ticks=0;
    unsigned seed;
    std::array<Scene,sceneCount> deck{};
    int slot=0;
    Scene scene=Scene::BigBang;
    bool opening=true;
    Uint64 opened=0;
    static constexpr Uint64 introMs=1800;
    // Pair the two opposing armies with Immigration during automatic playback.
    void shuffle() {
        for(int i=0;i<sceneCount;i++) deck[i]=Scene(i);
        std::mt19937 rng(seed);
        std::shuffle(deck.begin(),deck.end(),rng);
        const int war=(int(Rule::Immigration)-index+4)%4;
        std::iter_swap(std::find(deck.begin(),deck.end(),Scene::War),deck.begin()+war);
        if(deck[0]==scene && world && war!=0) std::swap(deck[0],deck[4]);
        slot=0;
    }
    Screen(Options o,int display):options(o),seed(o.seed+display*2654435761u) {
        if(!o.output.empty()) {
            surface.reset(SDL_CreateRGBSurfaceWithFormat(0,o.w,o.h,32,SDL_PIXELFORMAT_RGBA32));
            check(bool(surface));
            renderer.reset(SDL_CreateSoftwareRenderer(surface.get()));
        } else {
            int pos=SDL_WINDOWPOS_CENTERED_DISPLAY(display);
            Uint32 flags=SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE;
            if(o.fullscreen) flags|=SDL_WINDOW_FULLSCREEN_DESKTOP;
            window.reset(SDL_CreateWindow("Life Saver",pos,pos,o.w,o.h,flags));
            check(bool(window));
            renderer.reset(SDL_CreateRenderer(window.get(),-1,SDL_RENDERER_ACCELERATED));
            if(!renderer) {
                SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER,"software",SDL_HINT_OVERRIDE);
                renderer.reset(SDL_CreateRenderer(window.get(),-1,SDL_RENDERER_SOFTWARE));
            }
        }
        check(bool(renderer));
        index=o.rule<0?int(seed%4):o.rule;
        if(o.rule<0 && o.scene==int(Scene::War)) index=int(Rule::Immigration);
        shuffle();
        resize();
    }
    void resize() {
        int x,y;
        check(SDL_GetRendererOutputSize(renderer.get(),&x,&y)==0);
        if(x==w && y==h) return;
        w=x; h=y;
        cols=std::max(8,w/options.pitch); rows=std::max(8,h/options.pitch);
        start();
    }
    void start() {
        ticks=0;
        scene=options.scene<0?deck[slot]:Scene(options.scene);
        world=std::make_unique<World>(cols,rows,Rule(index),seed,scene);
        opening=true;
        opened=SDL_GetTicks64();
        texture.reset(sprite(renderer.get(),Rule(index),options.pitch));
        if(window) SDL_SetWindowTitle(window.get(),("Life Saver · "+std::string(names[index])+" · "+life::sceneNames[int(scene)]).c_str());
    }
    void launch(const SDL_MouseButtonEvent& mouse) {
        if(mouse.windowID!=SDL_GetWindowID(window.get())) return;
        int ww,wh;
        SDL_GetWindowSize(window.get(),&ww,&wh);
        if(ww<=0 || wh<=0) return;
        const int p=options.pitch;
        int x=(mouse.x*w/ww-(w-cols*p)/2)/p;
        int y=(mouse.y*h/wh-(h-rows*p)/2)/p;
        world->launch(x,y,mouse.button==SDL_BUTTON_RIGHT);
        opening=false;
    }
    void browse(int direction) {
        options.scene=(int(scene)+direction+sceneCount)%sceneCount;
        if(options.rule<0 && options.scene==int(Scene::War)) index=int(Rule::Immigration);
        start();
    }
    void step() {
        opening=false;
        if(options.rule<0 && ++ticks>=options.seconds*options.rate) {
            index=(index+1)%4;
            ++seed;
            if(options.scene<0 && ++slot==sceneCount) shuffle();
            start();
        } else world->step();
    }
    void draw(float reveal=1.f) {
        auto r=renderer.get();
        auto bg=palette.bg;
        SDL_SetRenderDrawColor(r,bg.r,bg.g,bg.b,255);
        SDL_RenderClear(r);
        const int p=options.pitch;
        float fade=1.f;
        if(options.rule<0 && ticks>0)
            fade=std::min(1.f,float(options.seconds*options.rate-ticks)/options.rate);
        for(int y=0;y<rows;y++) for(int x=0;x<cols;x++) {
            const auto& c=world->at(x,y);
            if(!c.age && !c.trail) continue;
            auto ink=palette.ink(c,Rule(index));
            if(opening && index!=int(Rule::Immigration)) {
                // Tint the seed by position. After the reveal, color tracks cell age.
                const float u=(x+.5f)/cols, v=(y+.5f)/rows;
                const float d=std::min(1.f,1.8f*std::hypot(u-.5f,v-.5f));
                if(index==int(Rule::HighLife)) ink=mix(palette.gold,palette.rose,d);
                else if(index==int(Rule::Brain)) ink=mix(palette.lilac,palette.gold,u);
                else ink=mix(palette.mint,palette.lilac,(u+v)/2.f);
            }
            float light=fade;
            if(reveal<1.f) {
                // Let a pulse travel through the actual seed before generation one.
                const float u=(x+.5f)/cols, v=(y+.5f)/rows;
                float distance=std::hypot(u-.5f,v-.5f)*1.414214f;
                if(scene==Scene::Omarchy) distance=.82f*u+.18f*v;
                if(scene==Scene::War || scene==Scene::Invasion)
                    distance=1.f-std::abs(2.f*u-1.f);
                const float t=std::clamp((1.32f*reveal-distance)/.32f,0.f,1.f);
                if(t==0.f) continue;
                light*=t*t*(3.f-2.f*t);
                ink=mix(ink,rgb(0xfff8ec),4.f*t*(1.f-t));
            }
            SDL_SetTextureColorMod(texture.get(),ink.r*light,ink.g*light,ink.b*light);
            SDL_Rect dst{(w-cols*p)/2+(x-1)*p,(h-rows*p)/2+(y-1)*p,3*p,3*p};
            check(SDL_RenderCopy(r,texture.get(),nullptr,&dst)==0);
        }
        if(!options.output.empty()) snapshot(r,w,h,options.output);
        else SDL_RenderPresent(r);
    }
};

int run(Options o) {
    if(!o.output.empty()) {
        Screen screen(o,0);
        for(int i=0;i<o.frames && !stopped;i++) screen.step();
        screen.draw();
        return 0;
    }
    SDL_EnableScreenSaver();
    if(o.fullscreen) SDL_ShowCursor(SDL_DISABLE);
    std::vector<std::unique_ptr<Screen>> screens;
    auto open=[&]() {
        screens.clear();
        int count=o.saver?SDL_GetNumVideoDisplays():1;
        check(count>0);
        for(int i=0;i<count;i++) screens.emplace_back(std::make_unique<Screen>(o,i));
    };
    open();
    bool paused=false,dirty=true;
    int frame=0;
    Uint64 next=SDL_GetTicks64()+1000/o.rate;
    while(!stopped) {
        SDL_Event e;
        bool reconnect=false;
        while(SDL_PollEvent(&e)) {
            if(e.type==SDL_QUIT || (e.type==SDL_WINDOWEVENT && e.window.event==SDL_WINDOWEVENT_CLOSE))
                return 0;
            if(e.type==SDL_DISPLAYEVENT && o.saver &&
                (e.display.event==SDL_DISPLAYEVENT_CONNECTED || e.display.event==SDL_DISPLAYEVENT_DISCONNECTED))
                reconnect=true;
            if(e.type==SDL_WINDOWEVENT && (e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED ||
                e.window.event==SDL_WINDOWEVENT_EXPOSED)) dirty=true;
            if(!o.saver && e.type==SDL_MOUSEBUTTONDOWN) {
                for(auto& s:screens) s->launch(e.button);
                dirty=true;
            }
            if(e.type!=SDL_KEYDOWN || e.key.repeat) continue;
            auto key=e.key.keysym.sym;
            if(key==SDLK_ESCAPE || key==SDLK_RETURN || key==SDLK_KP_ENTER || key==SDLK_q) return 0;
            if(o.saver) continue;
            if(key==SDLK_SPACE) paused=!paused;
            if(key==SDLK_PERIOD) paused=true;
            for(auto& s:screens) {
                if(key>=SDLK_0 && key<=SDLK_4) {
                    s->options.rule=int(key-SDLK_0)-1;
                    if(s->options.rule>=0) s->index=s->options.rule;
                    else { s->options.scene=-1; s->shuffle(); }
                    s->start();
                }
                if(key==SDLK_r) { ++s->seed; s->start(); }
                if(key==SDLK_LEFT || key==SDLK_RIGHT) s->browse(key==SDLK_LEFT?-1:1);
                if(key==SDLK_PERIOD) { s->opening=false; s->step(); }
            }
            dirty=true;
        }
        if(reconnect) { open(); dirty=true; }
        if(dirty) for(auto& s:screens) s->resize();
        auto now=SDL_GetTicks64();
        if(now>=next) {
            next=now+1000/o.rate;
            if(!paused) {
                for(auto& s:screens)
                    if(o.frames || !s->opening || now-s->opened>=Screen::introMs) s->step();
                ++frame; dirty=true;
            }
        }
        bool revealing=false;
        for(auto& s:screens) {
            const auto elapsed=SDL_GetTicks64()-s->opened;
            const bool intro=s->opening && !paused && !o.frames && elapsed<Screen::introMs;
            if(dirty || intro) s->draw(intro?std::min(1.f,elapsed/1100.f):1.f);
            revealing|=intro;
        }
        dirty=false;
        if(o.frames && frame>=o.frames) break;
        auto after=SDL_GetTicks64();
        if(after<next) SDL_WaitEventTimeout(nullptr,int(std::min<Uint64>(next-after,revealing?32:50)));
    }
    return 0;
}

int main(int argc,char** argv) {
    try {
        auto options=parse(argc,argv);
        SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER,"1");
        SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS,"1");
        SDL_SetHint(SDL_HINT_APP_NAME,"Life Saver");
        SDL_SetHint("SDL_APP_ID","life-saver");
        SDL_SetHint("SDL_VIDEO_WAYLAND_WMCLASS","life-saver");
        SDL_SetHint("SDL_VIDEO_X11_WMCLASS","life-saver");
        SDL_SetHint(SDL_HINT_RENDER_DRIVER,"opengles2");
        std::signal(SIGTERM,stop); std::signal(SIGINT,stop);
        check(SDL_Init(options.output.empty()?SDL_INIT_VIDEO:SDL_INIT_TIMER)==0);
        int status=run(options);
        SDL_Quit();
        return status;
    } catch(const std::exception& e) {
        std::cerr<<"life-saver: "<<e.what()<<"\n";
        SDL_Quit();
        return 1;
    }
}
