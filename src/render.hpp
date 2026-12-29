#pragma once
#include "life.hpp"
#include <SDL.h>
#include <png.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <vector>

using Color = SDL_Color;
using life::Rule;
using life::World;

inline void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}

inline Color rgb(int c) {
    return {Uint8(c >> 16), Uint8(c >> 8), Uint8(c), 255};
}

inline Color mix(Color a, Color b, float t) {
    return {Uint8(a.r+(b.r-a.r)*t), Uint8(a.g+(b.g-a.g)*t),
            Uint8(a.b+(b.b-a.b)*t), 255};
}

struct Palette {
    Color bg=rgb(0x181414), mint=rgb(0x85dacc), coral=rgb(0xf38d70),
          lilac=rgb(0xa8a9eb), gold=rgb(0xf9cc6c), rose=rgb(0xfd6883);
    Palette() {
        const char* home=getenv("HOME");
        if (!home) return;
        std::map<std::string,Color*> keys={{"darker_background",&bg},{"cyan",&mint},
          {"accent",&coral},{"magenta",&lilac},{"yellow",&gold},{"red",&rose}};
        std::ifstream in(std::string(home)+"/.local/state/omarchy/current/theme/colors.toml");
        std::string line,key,eq,value;
        while (std::getline(in,line)) {
            std::istringstream fields(line);
            if (!(fields>>key>>eq>>value) || !keys.count(key) || value.size()!=9 ||
                value.substr(0,2)!="\"#" || value.find_first_not_of("0123456789abcdefABCDEF",2)!=8) continue;
            *keys[key]=rgb(std::stoi(value.substr(2,6),nullptr,16));
        }
        bg=mix(rgb(0x030307),bg,0.48f);
        if (bg.r+bg.g+bg.b>160) bg=rgb(0x101016);
    }
    Color ink(const life::Cell& c,Rule r) const {
        Color white=rgb(0xfff8dc);
        Color base=mint;
        switch(r) {
        case Rule::Conway: base=mix(mint,lilac,std::min(1.f,c.age/15.f)); break;
        case Rule::Immigration: base=c.team?coral:mint; break;
        case Rule::HighLife: base=mix(gold,rose,std::min(1.f,c.age/9.f)); break;
        case Rule::Brain: base=c.age?gold:mix(lilac,rose,c.trail/6.f); break;
        }
        if (!c.age) return mix(rgb(0),base,0.58f*std::pow(c.trail/6.f,1.65f));
        return mix(base,white,c.age==1?(r==Rule::Immigration?0.21f:0.76f):0.04f);
    }
};

// Generate one antialiased luminous sprite per rule, reused by all cells.
inline SDL_Texture* sprite(SDL_Renderer* renderer,Rule rule,int pitch) {
    const int n=3*pitch;
    std::vector<Uint8> bytes(n*n*4,255);
    for(int y=0;y<n;y++) for(int x=0;x<n;x++) {
        float u=std::abs((x+.5f)/pitch-1.5f), v=std::abs((y+.5f)/pitch-1.5f);
        float radius=std::hypot(u,v);
        float d=0;
        switch(rule) {
        case Rule::Conway: d=std::hypot(std::max(0.f,u-.23f),std::max(0.f,v-.23f))-.16f; break;
        case Rule::Immigration: d=radius-.395f; break;
        case Rule::HighLife: d=std::max(v,.8660254f*u+.5f*v)-.37f; break;
        case Rule::Brain: d=.7071f*(u+v-.49f); break;
        }
        float body=std::clamp(.5f-d*pitch,0.f,1.f);
        float halo=.19f*std::exp(-2.7f*radius*radius);
        bytes[4*(y*n+x)+3]=Uint8(255*(body+(1-body)*halo));
    }
    auto* tex=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,n,n);
    check(tex && SDL_UpdateTexture(tex,nullptr,bytes.data(),4*n)==0);
    check(SDL_SetTextureBlendMode(tex,SDL_BLENDMODE_ADD)==0);
    return tex;
}

inline void snapshot(SDL_Renderer* renderer,int w,int h,const std::string& path) {
    std::vector<Uint8> pixels(size_t(w)*h*4);
    check(SDL_RenderReadPixels(renderer,nullptr,SDL_PIXELFORMAT_RGBA32,pixels.data(),w*4)==0);
    png_image img{};
    img.version=PNG_IMAGE_VERSION;
    img.width=w; img.height=h; img.format=PNG_FORMAT_RGBA;
    if(!png_image_write_to_file(&img,path.c_str(),0,pixels.data(),0,nullptr))
        throw std::runtime_error(img.message);
}
