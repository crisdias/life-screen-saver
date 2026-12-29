// Exercise the same SDL event loop without taking focus on the desktop.
#define main life_entry
#include "../src/main.cpp"
#undef main
#include <cassert>

int main() {
    SDL_SetHint(SDL_HINT_VIDEODRIVER,"dummy");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER,"software");
    check(SDL_Init(SDL_INIT_VIDEO)==0);
    Options o;
    o.seed=0; o.w=360; o.h=240; o.rate=9; o.seconds=5;
    {
        Screen s(o,0);
        for(int rule=0;rule<4;rule++) {
            assert(s.index==rule);
            s.draw();
            for(int k=0;k<45;k++) s.step();
        }
        assert(s.index==0);
    }
    for(bool saver:{true,false}) {
        o.saver=o.fullscreen=saver;
        for(auto end:{SDLK_ESCAPE,SDLK_RETURN,SDLK_q}) {
            for(auto key:{SDLK_1,SDLK_2,SDLK_3,SDLK_4,SDLK_0,SDLK_r,SDLK_SPACE,end}) {
                SDL_Event event{};
                event.type=SDL_KEYDOWN;
                event.key.keysym.sym=key;
                check(SDL_PushEvent(&event)==1);
            }
            if(run(o)!=0) return 1;
        }
    }
    SDL_Quit();
}
