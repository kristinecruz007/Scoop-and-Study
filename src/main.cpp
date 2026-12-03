#include "game.hpp"
#include "raylib.h"
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <functional>

namespace fs=std::filesystem;
using namespace scoop;
namespace {
constexpr float W=1280,H=800;
// Cozy seaside parlor palette with warm outlines and high-contrast ink.
const Color ink{62,46,54,255},muted{114,96,106,255},cream{255,250,240,255};
const Color espresso{86,58,60,255},warmBorder{214,193,182,255};
const Color pink{236,144,166,255},rose{174,69,103,255},mint{184,226,210,255},green{52,114,96,255};
const Color outline{216,198,188,255},lavender{226,216,242,255};
const Color woodLight{246,214,176,255},woodMid{218,166,124,255},woodDark{176,124,92,255};
const Color butter{252,226,154,255},seafoam{210,236,226,255};

Font regular{},bold{};
Texture2D bgParlor{};
std::array<Texture2D,8> animalTex{};
std::array<Texture2D,6> scoopTex{};
constexpr Rectangle scoopSource{29,31,202,167}; // Visible part of each supplied transparent sprite.
bool artLoaded=false;

enum class Cue { Temmie, Toriel, Bling, BlipBleep, DoubleKnock, ZipZap, Whistle, Yay, Count };
std::array<Sound,static_cast<size_t>(Cue::Count)> sounds{};
Music backgroundMusic{};
void setEffectsVolume(float volume) {
    for(size_t i=0;i<sounds.size();++i)
        if(IsSoundValid(sounds[i])) SetSoundVolume(sounds[i],volume*(i<2?.55f:.75f));
}
void loadSounds(const fs::path& assets) {
    InitAudioDevice();
    if(!IsAudioDeviceReady()) return;
    const char* files[]={"Temmie","Toriel","Bling","Blip Bleep","Double Knock","Zip Zap","Whistle","Yay Roblox"};
    for(size_t i=0;i<sounds.size();++i){
        sounds[i]=LoadSound((assets/"audio"/(std::string(files[i])+".wav")).string().c_str());

    }
    backgroundMusic=LoadMusicStream((assets/"audio"/"Parlor.mp3").string().c_str());
    if(IsMusicValid(backgroundMusic)){
        backgroundMusic.looping=true;
        SetMusicVolume(backgroundMusic,0);
        PlayMusicStream(backgroundMusic);
    }
}
void playCue(Cue cue) {
    Sound sound=sounds[static_cast<size_t>(cue)];
    if(IsSoundValid(sound)) PlaySound(sound);
}
void dialogueAudio(bool speaking,bool rare) {
    for(Cue cue:{Cue::Temmie,Cue::Toriel}){
        Sound sound=sounds[static_cast<size_t>(cue)];
        if(!IsSoundValid(sound)) continue;
        bool wanted=speaking && (cue==Cue::Toriel)==rare;
        if(wanted && !IsSoundPlaying(sound)) PlaySound(sound);
        if(!wanted && IsSoundPlaying(sound)) StopSound(sound);
    }
}
void unloadSounds() {
    if(!IsAudioDeviceReady()) return;
    for(auto sound:sounds) if(IsSoundValid(sound)) UnloadSound(sound);
    if(IsMusicValid(backgroundMusic)) UnloadMusicStream(backgroundMusic);
    backgroundMusic={};
    sounds={};
    CloseAudioDevice();
}

Vector2 mouse{}; bool clicked=false,hand=false,textHovered=false;int active=0;bool selected=false;
float scale=1,offsetX=0,offsetY=0;

void loadArt(const fs::path& assetDir) {
    const fs::path artDir=assetDir/"art";
    const char* files[8]={
        "animal_0_maple.png","animal_1_clover.png","animal_2_pip.png","animal_3_mochi.png",
        "animal_4_juniper.png","animal_5_plum.png","animal_6_zip.png","animal_7_sprinkles.png"
    };
    if(fs::exists(artDir/"bg_parlor.png")) {
        bgParlor=LoadTexture((artDir/"bg_parlor.png").string().c_str());
        SetTextureFilter(bgParlor,TEXTURE_FILTER_BILINEAR);
    }
    for(int i=0;i<8;++i) {
        fs::path p=artDir/files[i];
        if(fs::exists(p)) {
            animalTex[i]=LoadTexture(p.string().c_str());
            SetTextureFilter(animalTex[i],TEXTURE_FILTER_BILINEAR);
        }
    }
    const char* scoops[]={"vanilla","chocolate","strawberry","mint_chip","cookies_cream","cookie_monster"};
    for(size_t i=0;i<scoopTex.size();++i){
        scoopTex[i]=LoadTexture((artDir/(std::string("scoop_")+scoops[i]+".png")).string().c_str());
        if(scoopTex[i].id) SetTextureFilter(scoopTex[i],TEXTURE_FILTER_BILINEAR);
    }
    artLoaded=true;
}
void unloadArt() {
    if(!artLoaded) return;
    if(bgParlor.id) UnloadTexture(bgParlor);
    for(auto& t:animalTex) if(t.id) UnloadTexture(t);
    for(auto& t:scoopTex) if(t.id) UnloadTexture(t);
    scoopTex={}; bgParlor={}; animalTex={}; artLoaded=false;
}

Color flavorColor(int n) {
    if(n==4) return {236,224,207,255}; // Cookies and Cream
    if(n==5) return {102,192,242,255}; // Cookie Monster bright blue
    const Color a[]={{252,235,194,255},{148,96,76,255},{246,164,182,255},{162,218,188,255}};
    return a[std::clamp(n,0,3)];
}
bool hover(Rectangle r){return CheckCollisionPointRec(mouse,r);}

void drawParlorBackdrop() {
    if(bgParlor.id) {
        DrawTexturePro(bgParlor,{0,0,float(bgParlor.width),float(bgParlor.height)},{0,0,W,H},{0,0},0,WHITE);
        return;
    }
    // Procedural seaside parlor fallback when textures are not loaded (e.g. headless UI tests).
    ClearBackground(Color{252,246,236,255});
    for(int x=0;x<int(W);x+=48) DrawRectangle(x,0,24,int(H*0.64f),Color{255,251,244,110});
    DrawRectangle(0,int(H*0.64f),int(W),int(H*0.36f),seafoam);
    for(int x=0;x<int(W);x+=32) DrawLine(x,int(H*0.64f),x,int(H),Color{184,216,204,255});
    DrawRectangle(0,int(H*0.64f)-6,int(W),10,cream);
    for(int i=0;i<22;++i) {
        Color col=i%2==0?pink:cream;
        DrawRectangle(i*64-10,0,64,46,col);
        DrawCircle(i*64+22,46,32,col);
    }
}

void panel(Rectangle r,Color color=cream,float radius=.12f) {
    DrawRectangleRounded({r.x,r.y+5,r.width,r.height},radius,10,Fade(espresso,.10f));
    DrawRectangleRounded(r,radius,10,color);
    DrawRectangleRoundedLinesEx(r,radius,10,2.f,warmBorder);
}
void text(const std::string& s,float x,float y,float size=20,Color c=ink,bool strong=false) {DrawTextEx(strong?bold:regular,s.c_str(),{x,y},size,0,c);}
float tw(const std::string& s,float size,bool strong=false){return MeasureTextEx(strong?bold:regular,s.c_str(),size,0).x;}
void center(const std::string& s,Rectangle r,float size=20,Color c=ink,bool strong=false){text(s,r.x+(r.width-tw(s,size,strong))/2,r.y+(r.height-size)/2,size,c,strong);}
std::vector<std::string> wrapLines(const std::string& s,float width,float size,bool strong=false) {
    std::string word,line;
    std::vector<std::string> lines;
    std::istringstream paragraphs(s);std::string paragraph;
    while(std::getline(paragraphs,paragraph)) {
        std::istringstream stream(paragraph);line.clear();
        while(stream>>word) {
            if(!line.empty() && tw(line+" "+word,size,strong)>width) {lines.push_back(line);line.clear();}
            while(tw(word,size,strong)>width && word.size()>1) {
                size_t split=0,last=0;
                while(split<word.size()) {last=split;++split;while(split<word.size() && (static_cast<unsigned char>(word[split])&0xc0)==0x80) ++split;if(tw(word.substr(0,split),size,strong)>width) {split=last?last:split;break;}}
                lines.push_back(word.substr(0,split));word.erase(0,split);
            }
            if(!line.empty()) line+=' ';
            line+=word;
        }
        lines.push_back(line);
    }
    return lines;
}
void wrapped(const std::string& s,Rectangle r,float size=20,Color c=ink,bool strong=false) {
    auto lines=wrapLines(s,r.width,size,strong);float y=r.y;const float step=size*1.32f;
    for(size_t i=0;i<lines.size() && y+size<=r.y+r.height;++i,y+=step) {
        auto output=lines[i];
        if(y+size+step>r.y+r.height && i+1<lines.size()) {while(!output.empty() && tw(output+"...",size,strong)>r.width) output.pop_back();output+="...";}
        text(output,r.x,y,size,c,strong);
    }
}
bool button(const std::string& label,Rectangle r,Color color=green,bool enabled=true,bool quiet=false) {
    bool over=hover(r);if(over && enabled) hand=true;
    Color fill=enabled?(over?ColorBrightness(color,quiet?-.04f:.07f):color):Color{225,220,218,255};
    if(enabled) DrawRectangleRounded({r.x,r.y+3,r.width,r.height},.28f,10,Fade(espresso,.12f));
    DrawRectangleRounded(r,.28f,10,fill);
    DrawRectangleRoundedLinesEx(r,.28f,10,enabled?1.8f:1.2f,enabled?(quiet?warmBorder:ColorBrightness(color,-.22f)):Color{202,196,194,255});
    float size=18;
    while(size>12 && tw(label,size,true)>r.width-12) --size;
    center(label,r,size,enabled?(quiet?ink:WHITE):Color{138,130,136,255},true);
    return enabled && over && clicked;
}
void tag(const std::string& label,Rectangle r,Color fill=mint,Color fg=green) {
    DrawRectangleRounded({r.x,r.y+2,r.width,r.height},.8f,12,Fade(espresso,.08f));
    DrawRectangleRounded(r,.8f,12,fill);
    DrawRectangleRoundedLinesEx(r,.8f,12,1.5f,Fade(espresso,.18f));
    center(label,r,15,fg,true);
}
void eraseLast(std::string& s) {if(s.empty()) return;size_t i=s.size()-1;while(i>0 && (static_cast<unsigned char>(s[i])&0xc0)==0x80) --i;s.erase(i);}
void field(int id,std::string& value,Rectangle r,const std::string& hint,bool multi=false,size_t limit=700) {
    bool focus=active==id;
    if(hover(r)) {textHovered=true;if(clicked){active=id;selected=false;focus=true;}}
    DrawRectangleRounded(r,.12f,8,focus?WHITE:Color{255,253,248,255});
    DrawRectangleRoundedLinesEx(r,.12f,8,focus?2.4f:1.5f,focus?green:outline);
    if(focus) {
        bool mod=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL)||IsKeyDown(KEY_LEFT_SUPER)||IsKeyDown(KEY_RIGHT_SUPER);
        if(mod && IsKeyPressed(KEY_A)) selected=true;
        if(mod && IsKeyPressed(KEY_C) && selected) SetClipboardText(value.c_str());
        if(mod && IsKeyPressed(KEY_X) && selected){SetClipboardText(value.c_str());value.clear();selected=false;}
        if(mod && IsKeyPressed(KEY_V)) {
            const char* clipboard=GetClipboardText();
            if(clipboard){if(selected)value.clear();std::string v=clipboard;if(!multi)for(char& ch:v)if(ch=='\n'||ch=='\r'||ch=='\t')ch=' ';if(value.size()+v.size()<=limit)value+=v;selected=false;}
        }
        int code;
        while((code=GetCharPressed())>0) if(!mod && code>=32 && value.size()+4<=limit) {
            if(selected)value.clear();
            selected=false;int length=0;const char* encoded=CodepointToUTF8(code,&length);value.append(encoded,length);
        }
        if(IsKeyPressed(KEY_BACKSPACE)||IsKeyPressedRepeat(KEY_BACKSPACE)){if(selected)value.clear();else eraseLast(value);selected=false;}
        if(IsKeyPressed(KEY_DELETE) && selected){value.clear();selected=false;}
        if(IsKeyPressed(KEY_ENTER)){if(multi && value.size()<limit)value+='\n';else active=0;}
    }
    if(focus && selected)DrawRectangleRounded({r.x+5,r.y+5,r.width-10,r.height-10},.1f,8,Fade(mint,.6f));
    std::string visible=value.empty()?hint:value;
    if(focus && !selected && int(GetTime()*2)%2==0) visible+='|';
    if(id==8 && focus && visible.size()>1000) visible="...\n"+visible.substr(visible.size()-1000);
    wrapped(visible,{r.x+12,r.y+10,r.width-24,r.height-16},id==8?16:18,value.empty()?muted:ink);
}

void drawWoodenCounter(float x,float y,float w,float h) {
    // Painted wooden counter body with cozy beadboard planks and cream countertop ledge.
    DrawRectangleRounded({x,y+12,w,h-8},.10f,8,Fade(espresso,.14f));
    DrawRectangleRounded({x+4,y+10,w-8,h-10},.10f,8,woodMid);
    for(float px=x+24;px<x+w-16;px+=26) {
        DrawLineEx({px,y+24},{px,y+h-6},2.f,Color{194,142,104,255});
    }
    // Decorative recessed molding panel
    DrawRectangleRoundedLinesEx({x+18,y+34,w-36,h-48},.12f,8,2.f,Color{236,192,150,255});
    DrawRectangleRoundedLinesEx({x+4,y+10,w-8,h-10},.10f,8,2.5f,espresso);
    // Painted cream-wood countertop ledge
    DrawRectangleRounded({x,y,w,24},.35f,8,woodLight);
    DrawRectangleRounded({x+6,y+3,w-12,7},.4f,6,Fade(cream,.65f));
    DrawRectangleRoundedLinesEx({x,y,w,24},.35f,8,2.5f,espresso);
}

void drawMetalClip(float cx,float topY) {
    // Brushed steel receipt clip gripping the top edge of the ticket holder.
    DrawRectangleRounded({cx-32,topY-15,64,22},.35f,8,Fade(espresso,.18f));
    // Back rail & mounting plate
    DrawRectangleRounded({cx-34,topY-18,68,20},.35f,8,Color{178,186,194,255});
    DrawRectangleRoundedLinesEx({cx-34,topY-18,68,20},.35f,8,2.f,espresso);
    // Metallic sheen
    DrawRectangleRounded({cx-28,topY-14,56,6},.5f,6,Color{234,240,245,255});
    // Lower jaw gripping the paper
    DrawRectangleRounded({cx-22,topY-4,44,18},.4f,8,Color{154,164,174,255});
    DrawRectangleRoundedLinesEx({cx-22,topY-4,44,18},.4f,8,2.f,espresso);
    DrawRectangleRounded({cx-16,topY-1,32,5},.5f,6,Color{225,232,238,255});
    // Center rivet
    DrawCircleV({cx,topY-9},4.2f,Color{116,126,136,255});
    DrawCircleV({cx-1,topY-10},1.6f,WHITE);
}

void animal(int kind,float x,float y,float s,bool happy=true,float mouthOpen=0) {
    float bob=std::sin(float(GetTime())*2.2f+kind)*2.2f*s;
    y+=bob;
    if(kind>=0 && kind<8 && animalTex[kind].id) {
        const Texture2D& tex=animalTex[kind];
        float drawW=238.f*s, drawH=251.f*s;
        DrawTexturePro(tex,{0,0,float(tex.width),float(tex.height)},
            {x-drawW*0.5f,y-drawH*0.49f,drawW,drawH},{0,0},0,WHITE);
        if(mouthOpen>0){
            // The narwhal's smile sits slightly higher on its muzzle.
            float lip=y+(kind==6?15.f:19.f)*s;
            DrawEllipse(int(x),int(lip),6.6f*s,(1.f+4.2f*mouthOpen)*s,espresso);
            if(mouthOpen>.5f) DrawEllipse(int(x),int(lip+2*s),3.2f*s,1.4f*s,pink);
        }
        if(!happy) {
            // Cover the printed smile on the muzzle and draw a downturned mouth.
            const float mouthY=y+(kind==6?15:19)*s;
            DrawEllipse(int(x),int(mouthY),9*s,4.5f*s,Color{255,247,232,255});
            DrawLineBezier({x-6*s,mouthY+2*s},{x,mouthY-s},2*s,espresso);
            DrawLineBezier({x,mouthY-s},{x+6*s,mouthY+2*s},2*s,espresso);
            // A worried expression stays readable even against a patterned character sprite.
            DrawCircleV({x+79*s,y-56*s},16*s,cream);
            DrawCircleV({x+73*s,y-60*s},2*s,espresso);
            DrawCircleV({x+85*s,y-60*s},2*s,espresso);
            DrawLineBezier({x+72*s,y-49*s},{x+79*s,y-53*s},2*s,espresso);
            DrawLineBezier({x+79*s,y-53*s},{x+86*s,y-49*s},2*s,espresso);
            // Subtle concerned sweat drop / flat mouth overlay when order or answer missed
            DrawCircleV({x+54*s,y-24*s},5*s,Color{156,214,242,255});
            DrawCircleLines(int(x+54*s),int(y-24*s),5*s,espresso);
        }
        return;
    }
    // Illustrated vector fallback with warm outlines and distinct silhouettes/accessories
    const Color fur[]={{214,168,124,255},{244,212,206,255},{234,148,98,255},{178,192,208,255},{232,216,192,255},{206,188,218,255}};
    Color f=kind==6?Color{134,204,222,255}:kind==7?Color{236,220,248,255}:fur[kind%6];
    DrawEllipse(int(x),int(y+115*s),int(75*s),int(17*s),Fade(espresso,.10f));
    DrawEllipse(int(x),int(y+78*s),int(57*s),int(63*s),kind%2?pink:green);
    DrawEllipseLines(int(x),int(y+78*s),57*s,63*s,espresso);
    DrawEllipse(int(x),int(y+95*s),int(25*s),int(33*s),cream);
    if(kind==1) {for(int d:{-1,1}) {DrawEllipse(int(x+d*30*s),int(y-70*s),int(19*s),int(53*s),f);DrawEllipseLines(int(x+d*30*s),int(y-70*s),19*s,53*s,espresso);DrawEllipse(int(x+d*30*s),int(y-75*s),int(9*s),int(33*s),Color{246,178,190,255});}}
    else if(kind==2 || kind==3) {for(int d:{-1,1}) {float ex=x+d*40*s;DrawTriangle({ex-25*s,y-25*s},{ex+25*s,y-25*s},{ex+d*5*s,y-80*s},f);DrawTriangle({ex-13*s,y-30*s},{ex+13*s,y-30*s},{ex+d*5*s,y-62*s},pink);}}
    else if(kind<6){for(int d:{-1,1}) {DrawCircleV({x+d*43*s,y-40*s},25*s,f);DrawCircleLines(int(x+d*43*s),int(y-40*s),25*s,espresso);DrawCircleV({x+d*43*s,y-40*s},13*s,ColorBrightness(f,-.14f));}}
    DrawEllipse(int(x),int(y),int(67*s),int(59*s),f);
    DrawEllipseLines(int(x),int(y),67*s,59*s,espresso);
    if(kind>=6){
        for(int d:{-1,1}){
            if(kind==6){DrawEllipse(int(x+d*64*s),int(y+44*s),int(25*s),int(12*s),f);DrawEllipseLines(int(x+d*64*s),int(y+44*s),25*s,12*s,espresso);}
            else DrawEllipse(int(x+d*37*s),int(y-48*s),int(13*s),int(27*s),f);
        }
        DrawTriangle({x-10*s,y-49*s},{x+9*s,y-49*s},{x+10*s,y-102*s},Color{252,220,126,255});
        if(kind==7)for(int i=0;i<3;++i)DrawCircleV({x+(32+i*8)*s,y+(-42+i*13)*s},13*s,i%2?pink:lavender);
    }
    if(kind==4){DrawEllipse(int(x-29*s),int(y),int(22*s),int(20*s),Color{122,100,92,255});DrawEllipse(int(x+29*s),int(y),int(22*s),int(20*s),Color{122,100,92,255});}
    DrawEllipse(int(x),int(y+22*s),int(35*s),int(25*s),cream);
    for(int d:{-1,1}) {DrawEllipse(int(x+d*28*s),int(y-4*s),int(5*s),int(7*s),espresso);DrawCircleV({x+d*29*s-1*s,y-6*s},1.8f*s,WHITE);DrawEllipse(int(x+d*43*s),int(y+17*s),int(11*s),int(6*s),pink);}
    DrawEllipse(int(x),int(y+15*s),int(7*s),int(5*s),espresso);
    if(mouthOpen>0) DrawEllipse(int(x),int(y+30*s),7*s,(1+5*mouthOpen)*s,espresso);
    else if(happy)DrawLineEx({x-8*s,y+27*s},{x,y+32*s},2.2f*s,espresso),DrawLineEx({x,y+32*s},{x+8*s,y+27*s},2.2f*s,espresso);
    else DrawLineEx({x-7*s,y+30*s},{x+7*s,y+30*s},2.2f*s,espresso);
    DrawCircleV({x-48*s,y+71*s},15*s,f);DrawCircleV({x+48*s,y+71*s},15*s,f);
    DrawRectangleRounded({x-30*s,y+49*s,60*s,18*s},.7f,8,cream);
}

float stackScale(int second,int third) { return third>=0?.78f:second>=0?.92f:1.f; }
float stackOffset(int second,int third) { return third>=0?24.f:second>=0?8.f:0.f; }

void sundae(float x,float y,float s,int first,int second,int top,int drizzle=0,int vessel=0,int third=-1) {
    s*=stackScale(second,third);
    y+=stackOffset(second,third)*s;

    // Soft grounded shadow under vessel
    DrawEllipse(int(x),int(y+90*s),int(58*s),int(11*s),Fade(espresso,.14f));

    // Vessel with warm espresso outlines & illustrated texture
    if(vessel==1){ // Waffle cone
        Color waffle{226,174,104,255},waffleShade{196,138,72,255};
        Vector2 tl{x-45*s,y+12*s},bot{x,y+90*s},tr{x+45*s,y+12*s};
        DrawTriangle(tl,bot,tr,waffle);
        // Criss-cross waffle grid lines
        for(int i=1;i<5;++i){
            float t=i/5.f;
            float lx=x-45*s*(1-t),rx=x+45*s*(1-t),ly=y+(12+78*t)*s;
            DrawLineEx({lx+4*s,ly},{x+45*s*(1-t*0.35f)-12*s,y+14*s+t*26*s},1.8f*s,waffleShade);
            DrawLineEx({rx-4*s,ly},{x-45*s*(1-t*0.35f)+12*s,y+14*s+t*26*s},1.8f*s,waffleShade);
        }
        DrawLineEx(tl,bot,2.4f*s,espresso);DrawLineEx(tr,bot,2.4f*s,espresso);
        DrawRectangleRounded({x-48*s,y+8*s,96*s,12*s},.5f,8,Color{238,192,126,255});
        DrawRectangleRoundedLinesEx({x-48*s,y+8*s,96*s,12*s},.5f,8,2.2f*s,espresso);
    }else if(vessel==2){ // Striped ice cream cup
        Rectangle cup{x-46*s,y+14*s,92*s,66*s};
        DrawRectangleRounded(cup,.22f,8,mint);
        for(int i=-2;i<=2;++i) DrawRectangleRounded({x+(i*18-5)*s,y+17*s,9*s,60*s},.2f,6,cream);
        DrawRectangleRoundedLinesEx(cup,.22f,8,2.4f*s,espresso);
        DrawRectangleRounded({x-51*s,y+9*s,102*s,13*s},.5f,8,cream);
        DrawRectangleRoundedLinesEx({x-51*s,y+9*s,102*s,13*s},.5f,8,2.2f*s,espresso);
    }else{ // Fluted pink sundae glass dish
        Color bowl{244,186,202,255},rim{234,146,172,255};
        // Stem & pedestal foot
        DrawRectangleRounded({x-8*s,y+52*s,16*s,34*s},.4f,6,rim);
        DrawEllipse(int(x),int(y+86*s),int(33*s),int(8*s),rim);
        DrawEllipseLines(int(x),int(y+86*s),33*s,8*s,espresso);
        // Tulip bowl
        DrawTriangle({x-53*s,y+16*s},{x,y+72*s},{x+53*s,y+16*s},bowl);
        DrawRectangleRounded({x-52*s,y+11*s,104*s,24*s},.45f,8,rim);
        // Glass shine
        DrawLineEx({x-28*s,y+24*s},{x-14*s,y+52*s},3.5f*s,Fade(WHITE,.55f));
        DrawLineEx({x-52*s,y+20*s},{x-6*s,y+66*s},2.3f*s,espresso);
        DrawLineEx({x+52*s,y+20*s},{x+6*s,y+66*s},2.3f*s,espresso);
        DrawRectangleRoundedLinesEx({x-52*s,y+11*s,104*s,24*s},.45f,8,2.3f*s,espresso);
    }

    auto drawScoopBase=[&](int flavor,float cy,float r){
        const float width=2.25f*r*s;
        const float height=width*scoopSource.height/scoopSource.width;
        Rectangle dest{x-width/2,cy-height*.55f,width,height};
        if(scoopTex[flavor].id) DrawTexturePro(scoopTex[flavor],scoopSource,dest,{0,0},0,WHITE);
        else DrawCircleV({x,cy},r*s,flavorColor(flavor));
    };

    if(first>=0) drawScoopBase(first,y,48.f);
    if(second>=0) drawScoopBase(second,y-55*s,41.f);
    if(third>=0) drawScoopBase(third,y-102*s,36.f);

    // Toppings and drizzle appear on EVERY scoop, including the bottom scoop!
    auto decorate=[&](float cy,float r){
        auto pt=[&](float dx,float dy){return Vector2{x+dx*s*(r/46.f),cy+dy*s*(r/46.f)};};
        Color cocoa{72,38,34,255};
        // 1. Drizzle with recognizable color and glossy texture
        if(drizzle){
            Color sauce=drizzle==1?Color{68,36,30,255}:drizzle==2?Color{255,250,232,255}:Color{236,164,28,255};
            Color edge=drizzle==1?Color{44,20,18,220}:drizzle==2?Color{196,170,136,220}:Color{174,106,16,220};
            Color sheen=drizzle==1?Color{136,88,76,170}:drizzle==2?WHITE:Color{255,232,148,220};
            for(int j=-1;j<=1;++j){
                Vector2 p0=pt(-30,j*11-5),p1=pt(-10,j*11+3),p2=pt(10,j*11-4),p3=pt(30,j*11+4);
                DrawLineEx(p0,p1,6.5f*s,edge);DrawLineEx(p1,p2,6.5f*s,edge);DrawLineEx(p2,p3,6.5f*s,edge);
                DrawLineEx(p0,p1,4.4f*s,sauce);DrawLineEx(p1,p2,4.4f*s,sauce);DrawLineEx(p2,p3,4.4f*s,sauce);
                DrawLineEx({p0.x,p0.y-1.2f*s},{p1.x,p1.y-1.2f*s},1.6f*s,sheen);
                DrawLineEx({p2.x,p2.y-1.2f*s},{p3.x,p3.y-1.2f*s},1.6f*s,sheen);
            }
        }
        // 2. Sprinkles: colorful pastel jimmies
        if(top&1){
            const Color spCol[]={pink,green,butter,lavender,Color{116,188,236,255}};
            for(int i=0;i<14;++i){
                float dx=float((i*23+5)%56-28), dy=float((i*17+9)%34-17);
                float ang=float((i%4)-1.5f)*1.8f;
                DrawLineEx(pt(dx,dy),pt(dx+4.5f,dy+ang),3.2f*s,spCol[i%5]);
            }
        }
        // 3. Raspberries (clustered drupelets), Blueberries (round berries w/ shine), Chocolate Chips (teardrop drops)
        for(int j=0;j<3;++j){
            float dx=float(j*22-22);
            if(top&2){ // Raspberries: tiny clustered berries
                Vector2 c=pt(dx,-9+float(j%2*5));
                const float ox[]={-3.2f,3.2f,0.f,-2.2f,2.2f};
                const float oy[]={-2.f,-2.f,-4.2f,2.4f,2.4f};
                for(int d=0;d<5;++d){
                    DrawCircleV({c.x+ox[d]*s,c.y+oy[d]*s},3.1f*s,rose);
                    DrawCircleLines(int(c.x+ox[d]*s),int(c.y+oy[d]*s),3.1f*s,Color{122,38,66,255});
                }
                DrawCircleV({c.x-1.f*s,c.y-3.f*s},1.3f*s,Color{252,188,202,255});
                DrawCircleV({c.x,c.y-6.2f*s},1.8f*s,green);
            }
            if(top&4){ // Blueberries: plump round berries with calyx dimple & highlight
                Vector2 c=pt(dx+6,9-float(j%2*5));
                DrawCircleV(c,5.6f*s,Color{70,88,168,255});
                DrawCircleLines(int(c.x),int(c.y),5.6f*s,espresso);
                DrawCircleV({c.x-1.8f*s,c.y-2.f*s},1.8f*s,Color{174,194,244,255});
                DrawCircleV({c.x+1.8f*s,c.y+1.8f*s},1.4f*s,Color{42,50,104,255});
            }
            if(top&8){ // Chocolate Chips: little cocoa drops
                Vector2 c=pt(dx-5,1+float(j%2*3));
                DrawCircleV({c.x,c.y+2.2f*s},4.2f*s,cocoa);
                DrawTriangle({c.x-4.2f*s,c.y+2.f*s},{c.x+4.2f*s,c.y+2.f*s},{c.x,c.y-5.5f*s},cocoa);
                DrawLineEx({c.x-1.8f*s,c.y+1.f*s},{c.x-0.5f*s,c.y-2.5f*s},1.3f*s,Color{146,102,88,200});
            }
        }
    };
    if(first>=0) decorate(y+(second>=0?11*s:0),46.f);
    if(second>=0) decorate(y-(third<0?55:47)*s,40.f);
    if(third>=0) decorate(y-102*s,35.f);
}

void plant(float x,float y) {
    DrawRectangleRounded({x-15,y,30,38},.22f,8,Color{222,150,118,255});
    DrawRectangleRoundedLinesEx({x-15,y,30,38},.22f,8,2.f,espresso);
    DrawLineEx({x,y+4},{x,y-38},3.5f,green);
    for(int i=0;i<3;++i){
        DrawEllipse(int(x-11),int(y-i*12-4),13,6,green);
        DrawEllipse(int(x+11),int(y-i*12-12),13,6,green);
    }
}

const std::array<std::string,8> names{{"Maple","Clover","Pip","Mochi","Juniper","Plum","Zip","Sprinkles"}};
enum class Screen{Naming,Collection,Home,Study,Import,Shop,Play};
struct App {
    Notebook book;bool firstVisit=false;int vessel=0,confirmDelete=-1;
    Game game;Screen screen=Screen::Home;
    std::vector<Question> deck;std::string title="My study set",notice;
    Question draft{};int editing=-1,listOffset=0;std::string imported;
    std::vector<Question> pendingImport;bool previewImport=false;int previewIndex=0;
    int first=-1,second=-1,third=-1,top=0;int shopTab=0,chosenSauce=0,drizzled=0;bool wasWrong=false;float meter=0,questionScroll=0;
    struct ToppingMark { int kind; Vector2 position; };
    std::vector<ToppingMark> marks;
    std::vector<std::vector<Vector2>> strokes;
    int toppingTool=-1;
    int timedSauce=0;
    bool painting=false;
    float patience=1;
    static constexpr Rectangle buildZone{1010,380,140,205};
    static constexpr Vector2 stand{1080,502};
    bool orderRevealed=false,takingOrder=true,ticketDragging=false,ticketDocked=false;double orderStart=0;
    bool dragging=false;Vector2 grabOffset{};double celebrationStart=-10;
    fs::path savePath;bool savingEnabled=true;
    explicit App(bool isolated=false):savingEnabled(!isolated) {
        const char* base=nullptr;
#ifdef _WIN32
        base=std::getenv("APPDATA");savePath=base?fs::path(base)/"ScoopAndStudy":fs::current_path()/"ScoopAndStudyData";
#elif defined(__APPLE__)
        base=std::getenv("HOME");savePath=base?fs::path(base)/"Library"/"Application Support"/"ScoopAndStudy":fs::current_path()/"ScoopAndStudyData";
#else
        base=std::getenv("XDG_DATA_HOME");if(base)savePath=fs::path(base)/"scoop-and-study";else{base=std::getenv("HOME");savePath=base?fs::path(base)/".local"/"share"/"scoop-and-study":fs::current_path()/"ScoopAndStudyData";}
#endif
        savePath/="progress.scoop";
        if(savingEnabled && fs::exists(savePath)) {std::ifstream in(savePath);if(!readSave(in,game.progress,title,deck,&book)){notice="Couldn't read the save. Original kept; saving is disabled until the file is repaired or moved.";savingEnabled=false;}}
        if(book.player.empty()||book.shop.empty())screen=Screen::Naming;
    }
    void save() {
        if(!savingEnabled)return;
        try {
            fs::create_directories(savePath.parent_path());auto tmp=savePath;tmp+=".tmp";
            {std::ofstream out(tmp);writeSave(out,game.progress,title,deck,book);out.flush();if(!out)throw std::runtime_error("Write failed");}
            auto backup=savePath;backup+=".bak";
            if(fs::exists(savePath))fs::copy_file(savePath,backup,fs::copy_options::overwrite_existing);
#ifdef _WIN32
            if(fs::exists(savePath))fs::remove(savePath);
#endif
            fs::rename(tmp,savePath);
        } catch(const std::exception&) {notice="Progress couldn't be saved. Check folder permissions and free space.";}
    }
    int editorIndex=-1; // -1 identifies the selected set stored in the save header.
    bool dirty() const {const auto& cards=editorIndex<0?deck:book.others.at(editorIndex).questions;if(editing<0)return !draft.prompt.empty()||std::any_of(draft.answers.begin(),draft.answers.end(),[](const auto& s){return !s.empty();})||!draft.explanation.empty();if(size_t(editing)>=cards.size())return false;const auto& q=cards[editing];return q.prompt!=draft.prompt||q.answers!=draft.answers||q.correct!=draft.correct||q.explanation!=draft.explanation;}
    void resetBuild(){vessel=0;firstVisit=false;if(game.stage==Stage::Quiz){unsigned mask=1u<<game.order.animal;firstVisit=!(book.seen&mask);book.seen|=mask;}clearSundae();patience=1;wasWrong=false;questionScroll=0;dragging=false;celebrationStart=-10;takingOrder=true;ticketDragging=ticketDocked=false;orderRevealed=false;orderStart=GetTime();}
    void clearSundae() {
        first=second=third=-1;
        top=drizzled=chosenSauce=timedSauce=0;
        toppingTool=-1;
        marks.clear();
        strokes.clear();
        painting=dragging=false;
    }
    void addScoop(int flavor) {
        if(first==-1) first=flavor;
        else if(second==-1 && (game.progress.owned[4]||game.progress.owned[13])) second=flavor;
        else if(third==-1 && game.progress.owned[13]) third=flavor;
        else first=flavor;
    }
    void updatePatience(float seconds) {
        if(game.stage==Stage::Build && ticketDocked){
            patience=std::max(0.f,patience-seconds/50.f);
            if(patience==0 && game.leaveOnTimeout()){
                dragging=painting=false;
                save();
            }
        }
    }
    bool sad() const { return (game.stage==Stage::Feedback && !game.good) || patience<=.25f; }
    const char* mood() const {
        if(patience==0) return "Customer left";
        if(game.stage==Stage::Feedback) return game.good?"Delighted!":"Needs practice";
        if(game.stage==Stage::Quiz && !takingOrder) return "Waiting happily (Quiz paused)";
        if(patience<=.25f) return "Hurry!";
        return patience>.6f?"Happy":"Waiting...";
    }
    bool brushReady() const { return chosenSauce!=0 && timedSauce==chosenSauce; }
    void stopSpoon(float position) {
        if(chosenSauce && position>=.4f && position<=.6f) timedSauce=chosenSauce;
    }
    void decorateInput(bool pressed,bool held) {
        if(!held || !hover(buildZone) || first<0 || dragging) { painting=false; return; }
        const float factor=stackScale(second,third);
        Vector2 point{(mouse.x-stand.x)/factor,(mouse.y-stand.y)/factor-.90f*stackOffset(second,third)};
        if(pressed && toppingTool>=0) {
            marks.push_back({toppingTool,point});
            top |= 1<<toppingTool;
        }
        if(!brushReady()) return;
        if(drizzled!=chosenSauce) {
            strokes.clear(); // Each order has one sauce. Repainting starts a fresh coat.
            drizzled=chosenSauce;
        }
        if(!painting) strokes.emplace_back();
        auto& stroke=strokes.back();
        if(stroke.empty() || stroke.back().x!=point.x || stroke.back().y!=point.y) stroke.push_back(point);
        painting=true;
    }
    void drawTreat(float x,float y,float size) const {
        sundae(x,y,size,first,second,0,0,vessel,third);
        float ratio=size*stackScale(second,third)/.90f;
        y+=size*stackScale(second,third)*stackOffset(second,third);
        auto position=[&](Vector2 p){return Vector2{x+p.x*ratio,y+p.y*ratio};};
        const Color sauce[]={WHITE,{82,45,32,255},{255,245,211,255},{223,154,48,255}};
        for(const auto& stroke:strokes) for(size_t i=0;i<stroke.size();++i) {
            Vector2 point=position(stroke[i]);
            if(i) DrawLineEx(position(stroke[i-1]),point,4*ratio,sauce[drizzled]);
            DrawCircleV(point,2*ratio,sauce[drizzled]);
        }
        for(size_t i=0;i<marks.size();++i) {
            Vector2 point=position(marks[i].position);
            switch(marks[i].kind) {
            case 0: { const Color colors[]={pink,green,butter,lavender};
                DrawLineEx(point,{point.x+4*ratio,point.y-2*ratio},3*ratio,colors[i%4]); break; }
            case 1: for(Vector2 d: {Vector2{-2,0},Vector2{2,0},Vector2{0,3}}){
                DrawCircleV({point.x+d.x*ratio,point.y+d.y*ratio},3*ratio,rose);
                }
                break;
            case 2: DrawCircleV(point,4*ratio,{77,84,150,255});
                DrawCircleV({point.x-ratio,point.y-ratio},ratio,lavender); break;
            case 3: DrawPoly(point,3,5*ratio,-90,{82,48,37,255}); break;
            }
        }
    }
    std::string toppingText() const {
        std::string result;
        for(int i=0;i<4;++i)if(game.order.topping&(1<<i)){if(!result.empty())result+=", ";result+=toppings[i];}
        return result;
    }
    std::string orderText() const {
        return std::string(game.order.vessel==1?"Waffle cone\n":game.order.vessel==2?"Cup\n":"")+flavors[game.order.flavor]+(game.order.second>=0?" + "+flavors[game.order.second]:"")+(game.order.third>=0?" + "+flavors[game.order.third]:"")+
            (game.order.topping==0?"\nPlain - no toppings":"\nwith "+toppingText())+
            (game.order.drizzle?"\nand "+sauces[game.order.drizzle]+" drizzle":"");
    }
    std::string dialogue() const {
        return "Could I have "+flavors[game.order.flavor]+(game.order.second>=0?" and "+flavors[game.order.second]:"")+(game.order.third>=0?" and "+flavors[game.order.third]:"")+" ice cream"+(game.order.vessel==1?" in a waffle cone":game.order.vessel==2?" in a cup":"")+
            (game.order.topping==0?", plain with nothing on it":", with "+toppingText())+
            (game.order.drizzle?" and "+sauces[game.order.drizzle]+" drizzle":"")+", please?";
    }
    double writingProgress() const {return orderRevealed?1.0:std::clamp((GetTime()-orderStart)*30.0/double(dialogue().size()),0.0,1.0);}
    void receipt(float x,float y,bool small=false,bool clipped=false) {
        float w=small?290:318,h=small?242:187;
        // Illustrated cream paper receipt with subtle ruled lines & perforated top edge
        DrawRectangleRounded({x+2,y+6,w,h},.08f,8,Fade(espresso,.14f));
        DrawRectangleRounded({x,y,w,h},.08f,8,Color{255,253,245,255});
        // Subtle pastel notepad horizontal lines
        for(float ly=y+68;ly<y+h-14;ly+=24) DrawLineEx({x+14,ly},{x+w-14,ly},1.f,Color{232,222,214,150});
        // Header band
        DrawRectangleRounded({x+4,y+4,w-8,34},.2f,6,Color{252,238,240,255});
        DrawLineEx({x+12,y+40},{x+w-12,y+40},1.5f,Color{230,192,200,255});
        DrawRectangleRoundedLinesEx({x,y,w,h},.08f,8,2.2f,espresso);
        text(names[game.order.animal]+"  /  ORDER #"+std::to_string(game.customers+1),x+15,y+12,18,rose,true);
        auto content=orderText();if(takingOrder)content=content.substr(0,size_t(content.size()*writingProgress()));
        float font=22;
        while(font>12 && (wrapLines(orderText(),w-30,font,true).size()*1.32f-.32f)*font>h-54)--font;
        wrapped(content,{x+15,y+46,w-30,h-54},font,green,true);
        if(clipped) drawMetalClip(x+w*0.5f,y+2);
    }
    bool showIntro() const {return game.stage==Stage::Quiz && game.progress.attempted==0;}
    bool recipeComplete() const {return ticketDocked && first>=0;}
    float bounce(double now) const {
        double elapsed=now-celebrationStart;
        return game.stage==Stage::Feedback && game.good && elapsed>=0 && elapsed<1.4
            ? -22.f*std::abs(std::sin(float(elapsed)*3.f*PI/1.4f)) : 0.f;
    }
    void serveRecipe() {
        if(game.stage!=Stage::Build || !recipeComplete())return;
        dragging=false;
        bool served=game.serve(first,second,top,drizzled,drizzled!=0,vessel,third);
        playCue(served?Cue::Yay:Cue::Whistle);
        if(served){celebrationStart=GetTime();patience=1;}
        save();
    }
    void dragInput(bool pressed,bool released) {
        if(game.stage!=Stage::Build || takingOrder){dragging=ticketDragging=false;return;}
        if(!ticketDocked){
            if(pressed && hover({57,186,318,187})){ticketDragging=true;grabOffset={mouse.x-57,mouse.y-186};}
            if(ticketDragging && released){ticketDragging=false;if(hover({930,132,290,242}))ticketDocked=true;}
            return;
        }
        if(pressed && recipeComplete() && toppingTool<0 && !chosenSauce && hover(buildZone)) {
            dragging=true;grabOffset={mouse.x-1080,mouse.y-502};
        }
        if(dragging && released){
            dragging=false;
            if(hover({57,385,318,270}))serveRecipe();
        }
        // A release outside the customer simply returns the sundae to its stand.
    }
    double pausedAt=-1;
    void endPausedShift(){
        if(pausedAt>=0){pausedAt=-1;game.stage=Stage::Closed;}
    }
    void resumeShift(){
        const double elapsed=GetTime()-pausedAt;
        orderStart+=elapsed;
        celebrationStart+=elapsed;
        pausedAt=-1;
        screen=Screen::Play;
        notice.clear();
    }
    void openDay(){if(game.start(deck)){playCue(Cue::Bling);resetBuild();screen=Screen::Play;notice.clear();save();}}
    void header(const std::string& subtitle) {
        // Warm cream ribbon so shop title, day, and coins stay legible over the striped awning.
        DrawRectangleRounded({24,14,1232,78},.22f,10,Fade(cream,.92f));
        DrawRectangleRoundedLinesEx({24,14,1232,78},.22f,10,2.f,warmBorder);
        wrapped(book.shop.empty()?"scoop & study":book.shop,{42,22,screen==Screen::Play?620.f:742.f,36},29,green,true);text(subtitle,43,60,15,muted);
        tag("DAY "+std::to_string(game.progress.days+1),{939,29,108,42},Color{255,248,236,255},muted);
        tag(std::to_string(game.progress.coins)+" coins",{1060,25,180,48},butter,ink);
    }
    void footer(const std::string& s) {
        if(notice.empty()){
            DrawRectangleRounded({28,750,1224,38},.35f,8,Fade(cream,.86f));
            text(s,44,760,15,muted);
        }else{
            panel({35,746,1210,46},Color{255,237,211,255});wrapped(notice,{48,752,1183,38},15,ink);
        }
    }
    void naming(){
        header("Opening day");
        panel({210,140,860,510});text("Name your ice cream shop",250,180,34,ink,true);
        text("Shop name",250,265,19,green,true);field(20,book.shop,{250,300,760,55},"Your shop name",false,42);
        text("Your name",250,390,19,green,true);field(21,book.player,{250,425,760,55},"Your name",false,32);
        if(button("Open my shop",{250,548,250,52})){
            playCue(Cue::Bling);
            if(trim(book.shop).empty())book.shop="Scoop & Study";
            if(trim(book.player).empty())book.player="Scoopkeeper";
            active=0;screen=Screen::Home;save();
        }
        text("Leave either field blank to use its default name.",250,610,17,muted);
    }
    void editSet(int index){
        editorIndex=index;
        editing=-1; draft={}; listOffset=0; active=0; confirmDelete=-1;
        notice.clear();
        screen=Screen::Study;
    }
    void selectSet(int index){
        if(index>=0){
            endPausedShift();
            auto& other=book.others.at(index);
            std::swap(title,other.name);
            deck.swap(other.questions);
        }
        editorIndex=-1; editing=-1; draft={}; confirmDelete=-1; active=0;
        screen=Screen::Home;
        notice.clear();
        save();
    }
    void collection(){
        header("Your study sets");
        if(button("Back",{35,110,120,42},mint,true,true)){confirmDelete=-1;screen=Screen::Home;}
        text("Choose a set to edit or play",185,117,25,ink,true);
        if(button("New study set",{980,110,260,42},green,book.others.size()<9)){
            book.others.push_back({"New study set",{}});editSet(int(book.others.size())-1);save();return;
        }
        for(int i=0;i<=int(book.others.size());++i){
            Rectangle r{35.f+(i%2)*611.f,178.f+(i/2)*104.f,588,89};panel(r);
            const auto& name=i?book.others[i-1].name:title;
            wrapped(name,{r.x+12,r.y+10,267,45},20,ink,true);
            text(std::to_string(i?book.others[i-1].questions.size():deck.size())+" questions",r.x+12,r.y+57,16,muted);
            if(button(i?"Select":"Selected",{r.x+282,r.y+20,86,42},i?green:mint,true,i==0)){selectSet(i-1);return;}
            if(button("Edit",{r.x+376,r.y+20,74,42},lavender,true,true)){editSet(i-1);return;}
            if(button(confirmDelete==i?"Confirm":"Delete",{r.x+457,r.y+20,117,42},lavender,true,true)){
                if(confirmDelete!=i){confirmDelete=i;return;}
                if(!i) endPausedShift();
                if(i)book.others.erase(book.others.begin()+i-1);
                else if(!book.others.empty()){title=book.others.back().name;deck=std::move(book.others.back().questions);book.others.pop_back();}
                else{title="My study set";deck.clear();}
                editing=-1;draft={};listOffset=0;confirmDelete=-1;save();return;
            }
        }
        footer(std::to_string(book.others.size()+1)+" of 10 study sets");
    }
    void shopSign(Rectangle bounds,const std::string& name) const {
        float size=30;
        while(size>12 && tw(name,size,true)>bounds.width-12) --size;
        center(name,bounds,size,green,true);
    }
    void shutdownScene() {
        // Use the parlor wood, striped valance and original character sprites.
        DrawRectangle(0,0,1280,800,Fade(lavender,.62f));
        panel({280,90,720,436},woodLight);
        panel({315,130,650,75},cream);
        shopSign({330,145,620,46},book.shop);
        Rectangle shutter{336,250,608,236};
        DrawRectangleRec(shutter,Color{150,157,168,255});
        for(int y=253;y<482;y+=20){
            DrawLineEx({338.f,float(y)},{942.f,float(y)},2,Color{190,195,199,255});
            DrawLineEx({338.f,float(y+15)},{942.f,float(y+15)},2,muted);
        }
        for(int i=0;i<12;++i){
            Color stripe=i%2?cream:pink;
            DrawRectangle(280+i*60,208,60,34,stripe);
            DrawEllipse(310+i*60,242,30,16,stripe);
        }
        drawWoodenCounter(304,482,672,44);
        DrawLineEx({640,286},{562,338},3,espresso);
        DrawLineEx({640,286},{718,338},3,espresso);
        DrawCircle(640,286,4,espresso);
        panel({548,333,184,60},cream);
        center("CLOSED",{550,338,180,50},29,rose,true);
        for(int i=0;i<4;++i){
            const int kinds[]={1,0,2,3};
            const float xs[]={235,409,871,1045};
            float y=(i==0||i==3)?457:484;
            animal(kinds[i],xs[i],y,1.35f,false);
        }
        panel({160,595,960,172},cream);
        center("Oops!! I guess running a business just isn't your thing",{178,607,924,50},29,ink,true);
        center("Shop balance: "+std::to_string(game.progress.coins)+" coins",{200,660,880,28},19,rose,true);
        if(button("Reopen with 25 coins",{490,705,300,43})){
            playCue(Cue::Bling);
            game.progress.coins=Progress{}.coins;
            game.stage=Stage::Closed;
            screen=Screen::Home;
            notice.clear();
            save();
        }
    }
    void home() {
        header("A little learning. A little sweetness.");
        panel({35,117,775,617},Color{249,236,230,255});
        // Illustrated parlor awning inside the storefront showcase
        for(int i=0;i<10;++i) {
            Color c=i%2?cream:pink;
            DrawRectangle(45+i*76,127,76,58,c);
            DrawCircle(83+i*76,182,38,c);
        }
        panel({128,246,588,112},cream);
        center("Welcome to:",{146,260,552,30},21,rose,true);
        shopSign({146,296,552,44},book.shop+"!!");
        // Coastal windows flanking the counter
        for(float wx:{67.f,551.f}){
            DrawRectangleRounded({wx,412,224,185},.12f,8,Color{196,230,242,255});
            DrawRectangle(int(wx+6),518,212,74,Color{140,208,220,255});
            DrawRectangleRoundedLinesEx({wx,412,224,185},.12f,8,3.f,cream);
        }
        animal(1,180,494,.92f);animal(0,420,474,1.12f);animal(2,658,494,.92f);
        drawWoodenCounter(46,594,753,124);
        sundae(420,572,.70f,2,3,7,1,0,-1);plant(88,582);plant(751,582);
        panel({833,117,412,617});wrapped("Welcome, "+book.player,{857,142,360,49},20,green,true);
        text("Ready for a",859,200,35,ink,true);text("sweet study session?",859,240,31,ink,true);
        wrapped("Bring your questions, open the shop, and learn one order at a time.",{859,298,350,76},20,muted);
        panel({858,394,361,92},Color{244,238,249,255});
        wrapped(deck.empty()?"Your recipe for learning":title,{875,411,325,28},20,ink,true);
        text(deck.empty()?"Add a study set to get started.":std::to_string(deck.size())+" questions ready to play",875,447,17,muted);
        if(button(pausedAt>=0?"Resume order":deck.empty()?"Create a study set":"Open the shop",{859,512,360,53})){if(pausedAt>=0)resumeShift();else if(deck.empty()){editSet(-1);}else openDay();}
        if(button("Study sets",{859,579,174,47},lavender,true,true)){screen=Screen::Collection;active=0;}
        if(button("Shop upgrades",{1045,579,174,47},mint,true,true))screen=Screen::Shop;
        if(deck.empty() && button("Try the math demo",{859,647,360,42},Color{245,235,222,255},true,true)){deck=sampleDeck();title="Math cafe · sample set";save();}
        if(!deck.empty())text("6 customers per day · no quiz timer",877,657,16,muted);
        footer("Answer a question. Build a sundae. Grow your shop.");
    }
    void study() {
        auto& cards=editorIndex<0?deck:book.others.at(editorIndex).questions;
        auto& setName=editorIndex<0?title:book.others.at(editorIndex).name;
        header("Your study notebook");
        if(button("Back to shop",{35,113,157,40},mint,!dirty(),true)){save();editorIndex=-1;editing=-1;draft={};screen=Screen::Home;active=0;}
        if(button("Import questions",{991,113,254,40},green,!dirty())){screen=Screen::Import;active=0;previewImport=false;pendingImport.clear();notice.clear();}
        panel({35,175,315,563});text("STUDY SET",55,195,15,green,true);
        field(1,setName,{54,223,276,47},"Name your study set",false,80);
        text(std::to_string(cards.size())+" saved questions",55,292,17,muted);
        if(hover({54,321,276,318}))listOffset=std::clamp(listOffset-int(GetMouseWheelMove()),0,std::max(0,int(cards.size())-5));
        for(int row=0;row<5 && row+listOffset<int(cards.size());++row){int i=row+listOffset;Rectangle r{54,float(326+row*62),276,54};bool over=hover(r);if(over && !dirty())hand=true;DrawRectangleRounded(r,.15f,8,editing==i?mint:Color{247,242,236,255});DrawRectangleRoundedLinesEx(r,.15f,8,1.5f,editing==i?green:warmBorder);wrapped(std::to_string(i+1)+". "+cards[i].prompt,{r.x+10,r.y+8,r.width-20,40},16);if(over&&clicked&&!dirty()){editing=i;draft=cards[i];active=0;notice.clear();}}
        if(button("+ New question",{55,672,274,44},green,!dirty())){draft=Question{};editing=-1;active=2;notice.clear();}
        panel({371,175,874,563});
        text(editing<0?"Create a question":"Edit question "+std::to_string(editing+1),394,194,26,ink,true);
        text("Enter all choices, then mark the correct answer.",395,234,17,muted);
        field(2,draft.prompt,{395,268,826,90},"Your question...",true,700);
        for(int i=0;i<4;++i){float x=395+(i%2)*423,y=379+(i/2)*96;Rectangle radio{x,y,30,30};if(hover(radio))hand=true;DrawCircle(int(x+14),int(y+14),12,draft.correct==i?green:outline);if(draft.correct==i)DrawCircle(int(x+14),int(y+14),5,WHITE);if(hover(radio)&&clicked)draft.correct=i;text(std::string(1,char('A'+i)),x+39,y+3,16,muted,true);field(3+i,draft.answers[i],{x+64,y-6,338,76},"Answer choice",true,200);}
        text("Why is it correct? (optional)",395,569,15,muted);
        field(7,draft.explanation,{395,593,826,60},"A short explanation helps after a missed answer.",true,500);
        if(button("Save question",{395,676,191,42})){
            auto error=validate(draft);if(!error.empty())notice=error;else{if(editorIndex<0 && dirty()) endPausedShift();if(editing<0){cards.push_back(draft);editing=int(cards.size())-1;listOffset=std::max(0,editing-4);}else cards[editing]=draft;notice="Question saved. Your study set is ready.";save();active=0;}
        }
        if(button("Discard draft",{600,676,180,42},lavender,dirty(),true)){draft=editing>=0?cards[editing]:Question{};active=0;notice.clear();}
        if(button("Delete question",{986,676,235,42},Color{245,215,222,255},editing>=0,true)){if(editorIndex<0) endPausedShift();cards.erase(cards.begin()+editing);editing=-1;draft=Question{};listOffset=std::min(listOffset,std::max(0,int(cards.size())-5));save();}
        footer(dirty()?"Unsaved draft · save or discard before changing questions or leaving.":"Click a field to type · Ctrl/Cmd+A selects all · Ctrl/Cmd+V pastes · mouse wheel scrolls the list");
    }
    void importScreen() {
        auto& cards=editorIndex<0?deck:book.others.at(editorIndex).questions;
        header("Bring your own study material");
        if(button("Back to notebook",{35,112,208,42},mint,true,true)){screen=Screen::Study;active=0;notice.clear();}
        panel({35,176,1210,558});
        if(!previewImport) {
            text("Paste your study set",61,199,31,ink,true);
            text("Multiple-choice TSV",62,256,21,green,true);
            wrapped("One row per question: question [TAB] A [TAB] B [TAB] C [TAB] D [TAB] correct letter [TAB] explanation (optional).",{62,315,1146,58},19,muted);
            field(8,imported,{60,388,1158,224},"Paste your text here. You can also drop a .tsv or .txt file into this window.",true,std::string::npos);
            text("Use real TAB characters. Empty choices, duplicates, and invalid keys are rejected.",62,630,17,muted);
            if(button("Preview import",{961,672,257,43})){try{pendingImport=importText(imported);previewImport=true;previewIndex=0;active=0;notice.clear();}catch(const std::exception& e){notice=e.what();}}
            if(IsFileDropped()){auto files=LoadDroppedFiles();if(files.count){std::ifstream f(files.paths[0],std::ios::binary);std::ostringstream contents;contents<<f.rdbuf();if(!f)notice="Couldn't read that file.";else imported=contents.str();}UnloadDroppedFiles(files);}
        } else {
            text("Review before adding",62,202,30,ink,true);
            text(std::to_string(pendingImport.size())+" questions found · card "+std::to_string(previewIndex+1),63,249,18,muted);
            const auto& q=pendingImport[previewIndex];wrapped(q.prompt,{63,297,1120,92},25,ink,true);
            for(int i=0;i<4;++i){float x=63+(i%2)*578,y=403+(i/2)*91;panel({x,y,557,77},i==q.correct?mint:Color{244,239,248,255});text(std::string(1,char('A'+i)),x+16,y+25,20,green,true);wrapped(q.answers[i],{x+51,y+12,485,57},18);}
            text("Green marks the supplied correct answer. You can edit cards in your notebook.",63,603,17,muted);
            if(button("Previous",{62,662,147,43},lavender,previewIndex>0,true))--previewIndex;
            if(button("Next card",{222,662,147,43},lavender,previewIndex+1<int(pendingImport.size()),true))++previewIndex;
            if(button("Edit pasted text",{384,662,200,43},mint,true,true))previewImport=false;
            if(button("Add reviewed questions",{915,662,303,43},green,true)){if(editorIndex<0) endPausedShift();cards.insert(cards.end(),pendingImport.begin(),pendingImport.end());save();pendingImport.clear();screen=Screen::Study;editing=-1;draft=Question{};notice="Imported questions added. Select any card to edit it.";}
        }
        footer("Review your questions before adding them to the current set.");
    }
    void shop() {
        header("The supply cupboard");
        if(button("Back to shop",{35,112,166,42},mint,true,true))screen=Screen::Home;
        const char* tabs[]={"Toppings","Ice Cream Flavors","Drizzles","Equipment"};
        const std::vector<int> items[]={{0,1,6},{2,3,7,8},{5,9,10},{4,11,12,13}};
        for(int t=0;t<4;++t)if(button(tabs[t],{220.f+t*255,112,241,42},shopTab==t?green:lavender,true,shopTab!=t)){shopTab=t;notice.clear();}
        for(int k=0;k<int(items[shopTab].size());++k){
            int i=items[shopTab][k];
            float x=35+(k%3)*411,y=181+(k/3)*275;panel({x,y,389,250});
            // Soft pastel display pedestal behind the preview sundae
            DrawRectangleRounded({x+18,y+22,86,122},.2f,8,Color{248,242,234,255});
            DrawRectangleRoundedLinesEx({x+18,y+22,86,122},.2f,8,1.5f,warmBorder);
            sundae(x+61,y+86,.52f,shopTab==1?k+2:0,(i==4||i==13)?1:-1,shopTab==0?(2<<k):0,shopTab==2?k+1:0,i==11?1:i==12?2:0,i==13?2:-1);
            text(upgrades[i].name,x+118,y+32,21,ink,true);wrapped(upgrades[i].detail,{x+118,y+68,250,76},17,muted);
            bool owned=game.progress.owned[i];bool afford=game.progress.coins>=upgrades[i].price;
            if(owned) center("Already in your shop",{x+20,y+182,349,45},18,green,true);
            else if(button(std::to_string(upgrades[i].price)+" coins · Unlock",{x+20,y+182,349,45},green,!owned&&afford&&pausedAt<0)){game.buy(i);save();notice=upgrades[i].name+" unlocked! It will appear in future orders.";}
            if(!owned&&!afford)text("Save "+std::to_string(upgrades[i].price-game.progress.coins)+" more coins",x+22,y+151,16,muted);
        }
        footer(pausedAt>=0?"Purchases open after the sixth customer. Resume your order from Home.":"Ingredients are permanent unlocks. Customers will only order what you own.");
    }
    void play() {
        header(title+" · customer "+std::to_string(std::min(6,game.customers+1))+" of 6");
        button("Home",{680,28,106,44},mint,true,true);
        if(game.stage==Stage::Summary){summary();return;}
        const bool revealing=takingOrder && writingProgress()<1;
        const bool skipped=revealing && clicked;
        dialogueAudio(revealing && !skipped,game.rareCustomer());
        if(skipped) orderRevealed=true;
        float mouthOpen=0;
        if(revealing && !skipped){
            const auto speech=dialogue();
            size_t visible=size_t(writingProgress()*speech.size());
            if(visible>0 && visible<speech.size() && std::isalpha(static_cast<unsigned char>(speech[visible-1])))
                mouthOpen=.5f-.5f*std::cos(float(visible)*PI/3.f);
        }
        // Left seaside counter window bay where the animal waits
        panel({35,117,362,619},Fade(Color{246,238,232,255},.62f));
        if(!ticketDocked||game.stage==Stage::Feedback){
            tag("ORDER TICKET",{57,140,148,30},Color{254,238,242,255},rose);
            if(!ticketDragging)receipt(57,186,false,false);
        }
        if(patience>0) animal(game.order.animal,216,496+bounce(GetTime()),1.02f,!sad(),mouthOpen);
        // Painted wooden counter conceals lower body while keeping face & upper body clear
        drawWoodenCounter(46,568,340,148);
        if(game.rareCustomer() && takingOrder)
            tag("V.I.S.!! Very Important Scoop!!",{62,572,308,31},butter,ink);
        center(mood(),{54,605,322,27},17,ink,true);
        DrawRectangleRounded({85,635,262,7},1,8,cream);
        if(patience>0) DrawRectangleRounded({85,635,262*patience,7},1,8,sad()?rose:green);
        if(showIntro())center("One question before we scoop!",{55,644,322,40},17,cream,true);
        if(dragging){
            DrawRectangleRounded({57,385,318,270},.12f,8,Fade(mint,.16f));
            DrawRectangleRoundedLinesEx({57,385,318,270},.12f,8,3.5f,green);
            tag("DROP TO SERVE",{142,400,148,30},mint,green);
        }
        if(game.stage==Stage::Feedback && game.good)drawTreat(216,548,.57f);
        panel({418,117,827,619},Fade(cream,.96f));
        if(takingOrder){
            tag("TAKING YOUR ORDER",{444,139,250,34},mint,green);
            text((firstVisit?"Meet ":"")+names[game.order.animal]+(firstVisit?(game.order.animal==6?" the narwhal":game.order.animal==7?" the unicorn":""):" says..."),445,210,29,ink,true);
            panel({445,280,751,230},Color{246,242,252,255});
            DrawTriangle({445,330},{415,350},{445,370},Color{246,242,252,255});
            auto speech=dialogue();speech=speech.substr(0,size_t(speech.size()*writingProgress()));
            wrapped(speech,{469,307,701,182},28,ink,true);
            if(writingProgress()<1) text("Click anywhere to finish reading the order",469,528,17,muted);
            else if(button("Answer the question",{879,666,340,47}) && !skipped){
                takingOrder=false;
                playCue(Cue::BlipBleep);
            }
        } else if(game.stage==Stage::Quiz) {
            tag("1  ·  STUDY",{443,139,156,34},mint,green);tag("2  ·  SCOOP",{611,139,156,34},Color{242,239,235,255},muted);
            text("A scoop of knowledge",444,198,30,ink,true);
            Rectangle viewport{444,248,775,432};
            float questionH=std::max(132.f,float(wrapLines(game.question().prompt,748,27,true).size())*35.64f+18);
            std::array<float,4> heights{};float total=questionH;
            for(int i=0;i<4;++i){heights[i]=std::max(57.f,float(wrapLines(game.question().answers[game.choices[i]],675,18).size())*23.76f+18);total+=heights[i]+9;}
            float maxScroll=std::max(0.f,total-viewport.height);
            if(hover(viewport))questionScroll=std::clamp(questionScroll-GetMouseWheelMove()*42,0.f,maxScroll);
            BeginScissorMode(444,248,775,432);
            wrapped(game.question().prompt,{445,248-questionScroll,748,questionH},27,ink,true);
            float answerY=248+questionH-questionScroll;
            for(int i=0;i<4;++i){Rectangle r{444,answerY,757,heights[i]};answerY+=heights[i]+9;bool over=hover(r)&&hover(viewport);DrawRectangleRounded(r,.2f,8,over?mint:Color{246,242,250,255});DrawRectangleRoundedLinesEx(r,.2f,8,1.5f,over?green:warmBorder);tag(std::string(1,char('A'+i)),{r.x+12,r.y+11,36,34},WHITE,green);wrapped(game.question().answers[game.choices[i]],{r.x+62,r.y+9,675,r.height-16},18);if(over)hand=true;if((over&&clicked)||IsKeyPressed(KEY_ONE+i)){bool correct=game.answer(i);
                playCue(correct?Cue::ZipZap:Cue::Whistle);
                for(size_t j=0;j<deck.size();++j){deck[j].attempts=game.deck[j].attempts;deck[j].lastSeen=game.deck[j].lastSeen;}
                wasWrong=!correct;save();break;}}
            EndScissorMode();
            if(maxScroll>0){DrawRectangleRounded({1211,248,5,432},.5f,6,lavender);DrawRectangleRounded({1211,248+(questionScroll/maxScroll)*350,5,82},.5f,6,green);}
            text(maxScroll>0?"Scroll to read the full card · keys 1–4 select an answer":"Take your time · no quiz timer · keys 1–4 select an answer",445,694,16,muted);
        } else if(game.stage==Stage::Build) build();
        else if(game.stage==Stage::Feedback) {
            tag(patience==0?"TIME IS UP":game.good?"HAPPY CUSTOMER":"A LITTLE PRACTICE",{444,139,240,34},game.good?mint:lavender,game.good?green:rose);
            text(patience==0?"The customer left.":game.good?"Sweet work!":wasWrong?"Let's learn this one.":"Check the order ticket.",444,205,32,ink,true);
            wrapped(game.message,{445,260,750,80},24,game.good?green:rose,true);
            if(wasWrong){text("The correct answer is:",445,359,18,muted);wrapped(game.question().answers[game.question().correct],{445,397,748,96},25,green,true);wrapped(game.question().explanation.empty()?"This question will return to the study rotation.":game.question().explanation,{445,512,748,108},20,muted);}
            else if(patience>0){drawTreat(829,482,1.05f);text(game.good?"Another little step toward your next upgrade.":"Match every scoop and topping before serving.",480,618,20,muted);}
            if(button(game.customers==5?"Finish the day":"Next customer",{879,666,340,47})){game.next();resetBuild();save();}
        }
        if(ticketDragging){hand=true;receipt(mouse.x-grabOffset.x,mouse.y-grabOffset.y,false,false);}
        if(dragging)drawTreat(mouse.x-grabOffset.x,mouse.y-grabOffset.y,.90f);
        footer("Coins and study material save automatically. Finish six customers to visit the upgrade shop.");
    }
    void build() {
        if(!ticketDocked){
            tag("CORRECT ANSWER",{443,139,220,34},mint,green);
            wrapped("Drag the receipt to the ticket holder above your workstation.",{445,207,450,130},28,ink,true);
            panel({930,132,290,242},Color{238,247,242,255});
            DrawRectangleRoundedLinesEx({930,132,290,242},.10f,8,3.f,ticketDragging?green:mint);
            drawMetalClip(1075,134);
            center("TICKET HOLDER",{945,204,260,45},22,green,true);
            center("Drop receipt here",{945,262,260,45},20,green);
            if(hover({57,186,318,187}))hand=true;
            return;
        }
        // Docked readable receipt held by the metal clip
        receipt(930,132,true,true);
        tag("1  ·  CORRECT!",{443,139,180,34},mint,green);tag("2  ·  SCOOP",{635,139,155,34},pink,ink);
        text("Make their little treat",444,192,30,ink,true);
        if(game.progress.owned[11]||game.progress.owned[12]){
            const char* labels[]={"Dish","Waffle cone","Cup"};
            for(int i=0;i<3;++i)if(i==0||game.progress.owned[10+i]){
                if(button(labels[i],{445.f+i*150,235,140,37},vessel==i?mint:lavender,true,true))vessel=i;
            }
        }
        // Frosted glass flavor & topping case frame
        Rectangle glassCase{436,278,480,266};
        DrawRectangleRounded(glassCase,.08f,8,Color{234,246,244,200});
        DrawLineEx({462,282},{442,324},4.f,Fade(WHITE,.65f));
        DrawLineEx({480,282},{450,342},2.f,Fade(WHITE,.55f));
        DrawRectangleRoundedLinesEx(glassCase,.08f,8,2.2f,Color{156,196,190,255});

        // Prep mat beneath the sundae stand (lowered for 3-scoop headroom below receipt)
        DrawEllipse(1080,582,82,16,Color{236,226,214,255});
        DrawEllipseLines(1080,582,82,16,warmBorder);
        if(!dragging)drawTreat(stand.x,stand.y,.90f);
        if(recipeComplete() && (dragging||hover(buildZone)))hand=true;

        text("FLAVORS",448,287,15,green,true);
        for(int i=0;i<6;++i){
            bool unlocked=i<2||game.progress.owned[flavorSlot[i]];if(!unlocked)continue;
            float x=445+(i%2)*222,y=318+(i/2)*44;
            // Handwritten-style flavor card inside the glass case
            Rectangle r{x,y,207,39};
            bool over=hover(r);if(over)hand=true;
            Color fc=flavorColor(i);
            DrawRectangleRounded({r.x,r.y+2,r.width,r.height},.22f,8,Fade(espresso,.10f));
            DrawRectangleRounded(r,.22f,8,over?ColorBrightness(cream,-.03f):cream);
            DrawRectangleRounded({r.x+4,r.y+4,26,r.height-8},.35f,6,fc);
            DrawRectangleRoundedLinesEx({r.x+4,r.y+4,26,r.height-8},.35f,6,1.5f,espresso);
            DrawRectangleRoundedLinesEx(r,.22f,8,1.8f,over?green:warmBorder);
            text(flavors[i],r.x+37,r.y+10,16,ink,true);
            if(scoopTex[i].id) DrawTexturePro(scoopTex[i],scoopSource,{r.x+5,r.y+9,24,20},{0,0},0,WHITE);
            if(over && clicked){addScoop(i);playCue(Cue::DoubleKnock);}
        }
        text("TOPPINGS · Select, then click to place",448,460,15,green,true);
        for(int i=0;i<4;++i){
            if(i && !game.progress.owned[toppingSlot[i]]) continue;
            if(button(toppings[i],{445.f+i*117,490,113,42},toppingTool==i?mint:lavender,true,true)){
                playCue(Cue::DoubleKnock);
                toppingTool=i; chosenSauce=0; painting=false;
            }
        }
        if(button("Hand / move",{995,591,170,35},(chosenSauce||toppingTool>=0)?lavender:mint,true,true)){
            toppingTool=-1; chosenSauce=0; painting=false;
        }
        if(button("Clear sundae",{995,632,170,35},lavender,true,true)) clearSundae();
        if(game.progress.owned[5] || game.progress.owned[9] || game.progress.owned[10]){
            text("DRIZZLE · Stop the spoon in the green",445,549,15,green,true);
            for(int j=1;j<=3;++j) if(game.progress.owned[sauceSlot[j]] &&
                button(sauces[j],{445.f+(j-1)*157,572,150,36},chosenSauce==j?mint:lavender,true,true)){
                playCue(Cue::DoubleKnock);
                chosenSauce=j; toppingTool=-1; painting=false;
            }
        }
        if(brushReady()) text("Perfect! Drag to drizzle.",445,624,20,green,true);
        else if(chosenSauce){
            meter=(std::sin(float(GetTime())*2.2f)+1)/2;
            DrawRectangleRounded({445,631,260,14},.4f,8,lavender);
            DrawRectangle(549,631,52,14,mint);
            DrawCircle(int(445+meter*260),638,8,rose);
            if(button("Stop spoon",{719,619,137,37})) stopSpoon(meter);
        }
        text("Drag your Sundae to the customer",700,680,23,recipeComplete()?green:muted,true);
    }
    void summary() {
        panel({192,142,896,583});tag("SHOP CLOSED · NICE WORK",{466,165,349,34},mint,green);
        text("That's a wrap, scoopkeeper.",373,224,34,ink,true);
        animal(0,349,387,.8f);animal(1,928,387,.8f);
        center(std::to_string(game.dayCorrect)+" / 6",{487,318,305,80},57,green,true);center("questions answered correctly",{464,412,350,33},20,muted);
        center(std::to_string(game.dayServed)+" happy customers   ·   "+(game.dayDelta>=0?"+":"")+std::to_string(game.dayDelta)+" coins",{346,489,590,42},24,ink,true);
        if(button("Shop upgrades",{325,580,295,51})){screen=Screen::Shop;game.stage=Stage::Closed;}
        if(button("Play another day",{643,580,312,51},pink))openDay();
        if(button("Back to your notebook",{480,652,324,39},lavender,true,true)){screen=Screen::Study;game.stage=Stage::Closed;active=0;}
        footer("Your coins, upgrades, questions, and lifetime progress have been saved.");
    }
    void drawScreen() {
        ClearBackground(cream);
        drawParlorBackdrop();
        if(game.progress.coins<0){shutdownScene();return;}
        if(screen==Screen::Play && clicked && hover({680,28,106,44})){
            if(game.stage==Stage::Summary) game.stage=Stage::Closed;
            else pausedAt=GetTime();
            dialogueAudio(false,false);
            dragging=ticketDragging=painting=false;
            screen=Screen::Home;
            clicked=false;
            save();
        }
        if(screen==Screen::Play){
            updatePatience(GetFrameTime());
            dragInput(clicked,IsMouseButtonReleased(MOUSE_BUTTON_LEFT));
            if(game.stage==Stage::Build && ticketDocked)
                decorateInput(clicked,clicked||IsMouseButtonDown(MOUSE_BUTTON_LEFT));
        }
        if(!IsWindowFocused())dragging=ticketDragging=false;
        if(IsKeyPressed(KEY_TAB)){active=(active>=1&&active<7)?active+1:1;selected=false;}
        switch(screen){case Screen::Naming:naming();break;case Screen::Collection:collection();break;case Screen::Home:home();break;case Screen::Study:study();break;case Screen::Import:importScreen();break;case Screen::Shop:shop();break;case Screen::Play:play();break;}
    }
    bool volumeOpen=false;
    int slider=-1,pausedVoice=-1;
    double volumeOpenedAt=0;
    float musicMix=1,appliedSfx=-1;

    void updateAudio(float dt){
        bool quiet=game.progress.coins>=0 && (screen==Screen::Shop || screen==Screen::Collection ||
                    screen==Screen::Study || screen==Screen::Import);
        float target=quiet?.48f:1.f;
        musicMix+=(target-musicMix)*(1.f-std::exp(-2.4f*dt));
        if(IsMusicValid(backgroundMusic)){
            SetMusicVolume(backgroundMusic,game.progress.musicVolume*musicMix);
            UpdateMusicStream(backgroundMusic);
        }
        if(appliedSfx!=game.progress.sfxVolume){
            setEffectsVolume(game.progress.sfxVolume);
            appliedSfx=game.progress.sfxVolume;
        }
    }
    void volumeSlider(int id,const char* label,float y,float& level){
        Rectangle track{872,y+32,298,8};
        Rectangle hit{track.x-10,y+20,track.width+20,34};
        if(hover(hit)) hand=true;
        if(clicked && hover(hit)) slider=id;
        if(slider==id && (clicked || IsMouseButtonDown(MOUSE_BUTTON_LEFT))){
            level=std::clamp((mouse.x-track.x)/track.width,0.f,1.f);
            hand=true;
        }
        text(label,864,y,19,ink,true);
        text(std::to_string(int(std::round(level*100)))+"%",1152,y,18,green,true);
        DrawRectangleRounded(track,1,8,lavender);
        if(level>0) DrawRectangleRounded({track.x,track.y,track.width*level,track.height},1,8,mint);
        DrawCircleV({track.x+track.width*level,track.y+4},10,green);
    }
    void frame(){
        constexpr Rectangle toggle{800,28,125,44},popup{837,101,397,244};
        if(volumeOpen){
            if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) slider=-1;
            if(IsKeyPressed(KEY_ESCAPE) || (clicked && !hover(popup)) ||
               (clicked && hover({1146,119,66,34}))){
                if(screen==Screen::Play && takingOrder) orderStart+=GetTime()-volumeOpenedAt;
                if(pausedVoice>=0) ResumeSound(sounds[pausedVoice]);
                pausedVoice=-1;
                volumeOpen=false;
                slider=-1;
                clicked=false;
                save();
            }
        }else if(clicked && hover(toggle)){
            volumeOpen=true;
            volumeOpenedAt=GetTime();
            for(int i=0;i<2;++i) if(IsSoundValid(sounds[i]) && IsSoundPlaying(sounds[i])){
                PauseSound(sounds[i]);pausedVoice=i;
            }
            dragging=ticketDragging=painting=false;
            clicked=false;
        }
        // The render target retains the game screen while the modal owns input.
        if(!volumeOpen) drawScreen();
        button("Volume",toggle,volumeOpen?mint:cream,true,true);
        if(volumeOpen){
            DrawRectangleRounded(popup,.09f,12,cream);
            DrawRectangleRoundedLinesEx(popup,.09f,12,2,warmBorder);
            text("Volume",864,123,25,green,true);
            button("Done",{1146,119,66,34},mint,true,true);
            volumeSlider(0,"Music",182,game.progress.musicVolume);
            volumeSlider(1,"SFX",257,game.progress.sfxVolume);
        }
        updateAudio(GetFrameTime());
    }
};
}
int main(int argc,char** argv) {
    std::string capture;bool smoke=false;for(int i=1;i<argc;++i){if(std::string(argv[i])=="--smoke")smoke=true;else if(std::string(argv[i])=="--capture"&&i+1<argc)capture=argv[++i];}
    SetConfigFlags(FLAG_WINDOW_RESIZABLE|FLAG_MSAA_4X_HINT);InitWindow(1280,800,"Scoop & Study");
    if(!IsWindowReady())return 1;
    SetWindowMinSize(960,600);SetTargetFPS(60);SetExitKey(KEY_NULL);
    fs::path asset=fs::path(GetApplicationDirectory())/"assets";
    if(!fs::exists(asset/"Regular.ttf")) asset=fs::current_path()/"assets";
#ifdef __APPLE__
    if(!fs::exists(asset/"Regular.ttf"))asset=fs::path(GetApplicationDirectory())/"../Resources/assets";
#endif
    std::vector<int> points;for(int i=32;i<768;++i)points.push_back(i);for(int i=880;i<1024;++i)points.push_back(i);for(int i=8192;i<8304;++i)points.push_back(i);for(int i=8704;i<8960;++i)points.push_back(i);
    regular=LoadFontEx((asset/"Regular.ttf").string().c_str(),32,points.data(),int(points.size()));bold=LoadFontEx((asset/"Bold.ttf").string().c_str(),40,points.data(),int(points.size()));
    SetTextureFilter(regular.texture,TEXTURE_FILTER_BILINEAR);SetTextureFilter(bold.texture,TEXTURE_FILTER_BILINEAR);
    loadArt(asset);
    loadSounds(asset);
    RenderTexture2D canvas=LoadRenderTexture(int(W),int(H));SetTextureFilter(canvas.texture,TEXTURE_FILTER_BILINEAR);
    App app(smoke||!capture.empty());int frame=0;
    int appliedCursor=MOUSE_CURSOR_DEFAULT;
    if(!capture.empty()){app.deck=sampleDeck();app.title="Trigonometry & functions";if(capture=="shutdown"){app.book.shop="Clover Cove Creamery";app.game.progress.coins=-3;}else if(capture=="quiz"||capture=="build"||capture=="feedback"){app.openDay();if(capture=="build"){app.game.answer(int(std::find(app.game.choices.begin(),app.game.choices.end(),app.game.question().correct)-app.game.choices.begin()));}else if(capture=="feedback"){app.game.answer(int(std::find(app.game.choices.begin(),app.game.choices.end(),(app.game.question().correct+1)%4)-app.game.choices.begin()));app.wasWrong=true;}}else if(capture=="study"){app.screen=Screen::Study;app.editing=0;app.draft=app.deck[0];}else if(capture=="upgrades")app.screen=Screen::Shop;}
    while(!WindowShouldClose()) {
        scale=std::min(GetScreenWidth()/W,GetScreenHeight()/H);offsetX=(GetScreenWidth()-W*scale)/2;offsetY=(GetScreenHeight()-H*scale)/2;
        mouse={(GetMouseX()-offsetX)/scale,(GetMouseY()-offsetY)/scale};clicked=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);hand=false;textHovered=false;
        BeginTextureMode(canvas);app.frame();EndTextureMode();
        // Resolve hover first; only change the OS cursor when its shape changes.
        const int desiredCursor=textHovered?MOUSE_CURSOR_IBEAM:(hand?MOUSE_CURSOR_POINTING_HAND:MOUSE_CURSOR_DEFAULT);
        if(desiredCursor!=appliedCursor){SetMouseCursor(desiredCursor);appliedCursor=desiredCursor;}
        BeginDrawing();ClearBackground(Color{234,226,216,255});DrawTexturePro(canvas.texture,{0,0,W,-H},{offsetX,offsetY,W*scale,H*scale},{0,0},0,WHITE);EndDrawing();
        if(++frame==10 && !capture.empty()){Image image=LoadImageFromTexture(canvas.texture);ImageFlipVertical(&image);ExportImage(image,("capture-"+capture+".png").c_str());UnloadImage(image);break;}
        if(smoke && frame>=10)break;
    }
    app.save();unloadSounds();unloadArt();UnloadRenderTexture(canvas);UnloadFont(regular);UnloadFont(bold);CloseWindow();return 0;
}
