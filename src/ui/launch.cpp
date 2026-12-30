#include "launch.h"

namespace spira::ui {
namespace {
constexpr int sea=699;
constexpr int art_height=734;
constexpr Color ice=0xabefff,rose=0xffc5dd;

// Map a fixed point in each photograph to the heart of its panel. Receding
// moves the image outwards rather than letting a face slide under the seam.
struct Crop {
    const icons::Photo& photo;
    int left,step;
    Crop(const icons::Photo& p,int game,int lift):photo(p){
        int width=888+std::max(0,lift)*32/Launch::travel;
        step=std::min((p.width-1)*65536/width,(p.height-1)*65536/art_height);
        int anchor=(game?930:310)+lift*(game?-1:1)/3;
        int center=p.center?p.center:(game?p.width*60/100:p.width*42/100);
        int start=game?W-888:0;
        left=std::clamp(center*65536-anchor*step,-start*step,
                        (p.width-1)*65536-(start+888)*step);
    }
    Color sample(int x,int y)const{
        int u=left+step*x,v=step*y;
        auto* a=photo.pixels.data()+(v>>16)*photo.width+(u>>16);
        auto* b=a+photo.width;
        int f=(u>>8)&255;
        return blend(blend(a[0],a[1],f),blend(b[0],b[1],f),(v>>8)&255);
    }
};
Color tone(Color p,int strength,Color shade){
    // Source pixels are RGBA, i.e. R in the low byte on the target.
    unsigned luma=((p&255)*54+((p>>8)&255)*183+((p>>16)&255)*19)>>8;
    Color silver=blend(shade,0xe2ecf9,luma*207/255);
    return strength==255?p:blend(silver,p,strength);
}
void side(Canvas& c,int game,const icons::Photo& cover,const icons::Photo* shot,
          const icons::Photo* previous,int mix,bool title,const Launch& page){
    const int lift=page.shift*(game?-1:1);
    const int weight=157+lift*(lift<0?152:98)/Launch::travel;
    const Color water=game?0x71345c:0x065478;
    const Color deep=game?0x281436:0x071c3c;
    const Color shade=pixel(game?0x1a1526:0x081d29);
    const Color accent=game?rose:ice;
    Crop crop(shot?*shot:cover,game,lift),under(previous?*previous:cover,game,lift);
    for(int y=0;y<H;y++){
        const int line=Launch::edge(y,page.shift);
        const int begin=game?line:0,end=game?W:line;
        const int fade=std::max({0,(119-y)*58/119,(y-sea+115)*100/115});
        Color ground=blend(water,deep,limit(44+(y-sea)*190/(H-sea)));
        Color band=tone(pixel(ground),weight,shade);
        if(title){
            const int glow=limit(248-std::abs(y-889)*2/3);
            auto pearl=blend(game?0xd6c5dd:0xabcee7,0xfffefe,glow);
            const int amount=limit(222+lift*33/Launch::travel+glow/9);
            band=blend(band,pixel(pearl),amount);
        }
        for(int x=begin;x<end;x++){
            Color p=band;
            if(y<art_height){
                Color sample=crop.sample(x,y);
                if(mix<255)sample=blend(under.sample(x,y),sample,mix);
                Color a=tone(sample,weight,shade);
                p=blend(a,y<220?pixel(0x05142d):pixel(deep),fade);
                if(y>=sea)p=blend(p,band,(title?232:190)+(y-sea)*(title?23:65)/(art_height-sea));
            }
            int d=std::abs(x-line);
            if(d<63)p=blend(p,pixel(0x080c22),(63-d)*(lift<0?129:66)/63);
            c.pixels[y*W+x]=p|0xff000000u;
        }
    }
    const int edge=Launch::edge(sea,page.shift);
    int l=game?edge:0,r=game?W:edge;
    c.fill(l,sea,r-l,2,title?white:accent,202);
    c.fill(l,sea+6,r-l,1,accent,51);
    // Faint arcs on the glass, different centres for the two halves.
    int origin=game?W+28:-44;
    for(int r0:{196,207,217,288,291,347}){
        c.arc(origin,1100,r0,r0,game?201:273,game?266:337,r0==207?2:1,title?white:accent,title?124:38);
    }
}
void divider(Canvas& c,const Launch& page){
    float x=Launch::edge(0,page.shift);
    for(int i=-10;i<=10;i++){
        c.line(x+i,0,x-360+i,H,1.5f,0x0c1631,100);
    }
    for(int d:{-1,1}){
        float a=x+9*d;
        c.line(a,0,a-360,H,1.8f,d>0?rose:ice,175);
    }
    c.line(x,0,x-360,H,3.f,white,231);
    int cx=Launch::edge(sea,page.shift);
    c.disc(cx,sea,58,white,89,true);
    c.gem(cx,sea,12,24,0x102445);
    c.gem(cx,sea,10,21,white);
    c.gem(cx,sea,6,14,page.focus==2?0xe772b1:0x3d9ed1);
    c.sparkle(cx,sea,8,white);
}
void motion_control(Canvas& c,bool reduced){
    // A quiet, separate hit target at the outer edge of the upper sky.
    c.hgrad(W-255,33,114,59,0x05132a,0x05132a,0,154);
    c.fill(W-141,33,141,59,0x05132a,154);
    c.type(strong23,W-32,70,reduced?"MOTION OFF":"MOTION ON",white,Right,3);
    for(int i=0;i<2;i++){
        int x=W-196+i*10;
        if(reduced)c.fill(x,51,5,23,rose);
        else{
            c.line(x,51,x+8,62,2.5f,ice);
            c.line(x+8,62,x,73,2.5f,ice);
        }
    }
}
void caption(Canvas& c,int game,const Launch& page,const icons::Photo& logo){
    const int lift=page.shift*(game?-1:1);
    const int mid=(game?879:229)+page.shift/2;
    if(!logo){
        const Color text=lift<0?0xe0e5ee:white;
        c.type(strong36,mid,807,"FINAL FANTASY",text,Center,5);
        c.type(title174,mid,980,game?"X-2":"X",text,Center,-7);
        return;
    }
    // Preserve the markings, letter edges and the thin remaster strip
    // when the panel contracts. Filter premultiplied pixels, then apply tint.
    const int w=game?447+lift*40/Launch::travel:400+lift*70/Launch::travel;
    const int h=w*logo.height/logo.width;
    const int x0=mid-w/2,y0=888-h/2;
    const int chroma=std::clamp(217+lift*(lift<0?198:38)/Launch::travel,0,255);
    for(int y=0;y<h;y++){
        const auto y1=(4*y+1)*logo.height/(4*h);
        const auto y2=(4*y+3)*logo.height/(4*h);
        auto a=logo.pixels.data()+y1*logo.width;
        auto b=logo.pixels.data()+y2*logo.width;
        for(int x=0;x<w;x++){
            int l=(4*x+1)*logo.width/(4*w),r=(4*x+3)*logo.width/(4*w);
            const auto avg=[&](int k){
                return (((a[l]>>k)&255)+((a[r]>>k)&255)+
                        ((b[l]>>k)&255)+((b[r]>>k)&255)+2)/4;
            };
            const unsigned alpha=avg(24);
            if(!alpha)continue;
            auto& dst=c.pixels[(y+y0)*W+x0+x];
            const auto over=[&](int k){
                return std::min(255u,avg(k)+(((dst>>k)&255)*(255-alpha)+127)/255);
            };
            unsigned p=over(0)|(over(8)<<8)|(over(16)<<16);
            const unsigned grey=((p&255)*54+((p>>8)&255)*183+((p>>16)&255)*19)>>8;
            dst=0xff000000u|blend(grey*0x10101u,p,chroma);
        }
    }
}
} // namespace

void LaunchArt::draw(Canvas& c,Canvas& scratch,const EdenDsmodHostApi* host,
                     const Launch& page,bool reduced){
    static_assert(Launch::frames==icons::Movie::frames);
    const bool available=host&&host->read_romfs&&(!host->get_i64||
        host->get_i64(host->userdata,"__source:romfs",-1)!=0);
    const bool expansion=available&&(!host->get_i64||
        host->get_i64(host->userdata,"__source:aoc",-1)!=0);
    const bool entered=last_focus!=page.focus;
    if(available&&(!tried||(!mounted&&entered&&page.focus))){
        tried=true;
        mounted=icons::splash(*host,covers);
        if(mounted&&!logos[0])icons::title_art(*host,false,logos[0]);
    }
    if(mounted&&expansion&&!addon){
        addon=true;
        icons::title_art(*host,true,logos[1]);
    }
    if(!covers[0])landscape(scratch,covers);
    if(entered||!page.release||reduced){
        leaving={};departing=0;
        if(entered&&last_focus&&!reduced&&film[index].still){
            leaving=std::move(film[index].still);
            departing=last_focus;strength=opacity;
        }
    }
    if(entered||!page.focus||page.shot<0){
        film[0]={};film[1]={};part=-1;status=icons::Playback::Idle;
        if(entered&&page.focus)
            for(bool& flag:missing[page.focus-1])flag=false;
    }
    last_focus=page.focus;
    const icons::Photo *shot=nullptr,*under=nullptr;
    opacity=0;
    if(page.focus&&page.shot>=0){
        int game=page.focus-1,take=page.take[game];
        if(take!=part){
            if(part>=0)index=1-index;
            part=take;
        }
        const auto show=[&](int slot,int scene,int frame){
            return film[slot].show(host,game,scene,frame,slot);
        };
        auto& active=film[index];
        for(int i=0;i<3;i++){
            const int scene=(take+i)%3;
            if(missing[game][scene])continue;
            shot=show(index,scene,page.shot);
            if(active.playback!=icons::Playback::Missing)break;
            missing[game][scene]=true;
        }
        status=active.playback;
        if(shot)opacity=reduced?255:Launch::ease(page.shot+1,Launch::overlap);
        auto& other=film[1-index];
        if(!reduced&&page.shot<Launch::overlap&&other.selection>=0){
            // Keep both images moving during the overlap, even on a slow
            // decoder. Neither track is ever decoded with audio.
            under=show(1-index,other.selection%3,Launch::period+page.shot);
        }else if(!reduced&&shot&&page.shot>=Launch::period-6){
            // Prime the next keyframe off the sample thread. Do not skip
            // straight to it when the current movie is still on screen.
            const int next=(take+1)%3;
            if(!missing[game][next])show(1-index,next,0);
        }else if(other.selection>=0)other={};
        if(reduced&&status!=icons::Playback::Waiting){active.decoder.reset();active.clip={};}
    }
    for(int i=0;i<2;i++){
        bool active=page.focus==i+1,out=departing==i+1;
        side(c,i,covers[i],active?shot:out?&leaving:nullptr,active?under:nullptr,
             active?opacity:out?strength*page.release/255:255,bool(logos[i]),page);
    }
    divider(c,page);
    motion_control(c,reduced);
    caption(c,0,page,logos[0]);caption(c,1,page,logos[1]);
}
} // namespace spira::ui
