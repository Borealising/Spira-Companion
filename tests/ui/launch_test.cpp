#include "ui/view.h"
#include <cassert>
#include <cstdio>

using namespace spira;
using namespace spira::ui;

int main(){
    static_assert(Launch::edge(0)==800&&Launch::edge(H-1)==440);
    int left=0;
    for(int y=0;y<H;y++){
        left+=Launch::edge(y);
        for(int tilt:{-Launch::travel,0,Launch::travel}){
            int x=Launch::edge(y,tilt);
            assert(Launch::side(x-1,y,tilt)==1&&Launch::side(x,y,tilt)==2);
            assert(Launch::side(206,y,tilt)==1&&Launch::side(919,y,tilt)==2);
        }
    }
    assert(left==W*H/2&&!Launch::side(-1,40)&&!Launch::side(W,H));
    Launch focus;
    for(int i=0,t=1000;i<7;i++,t+=6000){
        for(int side:{1,2}){
            int at=t+2500*(side-1);
            focus.tick(side,at,false);
            assert(focus.playing&&focus.shot==-1&&focus.take[side-1]==i%3);
            focus.tick(side,at+100,false);
            assert(std::abs(focus.shift)<Launch::travel);
            focus.tick(side,at+Launch::duration,false);
            assert(focus.shift==(side==1?Launch::travel:-Launch::travel)&&focus.shot==0);
            focus.tick(side,at+2300,false);
            assert(focus.playing&&focus.shot>Launch::overlap&&focus.take[side-1]==i%3);
        }
    }
    for(int side:{1,2}){
        Launch loop;
        int64_t clock=1000;
        loop.tick(side,clock,false);
        for(int pass=0;pass<8;pass++){
            for(int i=0;i<Launch::period;i++){
                loop.tick(side,clock+Launch::duration,false);
                assert(loop.playing&&loop.take[side-1]==pass%3&&loop.shot==i);
                clock+=Launch::frame_ms;
            }
        }
        loop.tick(0,clock+Launch::duration,false);
        assert(loop.release==255&&loop.shot==-1);
        loop.tick(0,clock+1000,false);
        assert(!loop.playing&&!loop.shift&&!loop.release);
        loop.tick(side,clock+2000,true);
        auto prev=loop;
        loop.tick(side,clock+80000,true);
        assert(!prev.changed(loop)&&loop.shot==Launch::frames/2&&!loop.playing);
    }
    focus.tick(0,60000,true);
    assert(!focus.shift&&!focus.playing&&focus.shot==-1);
    Journal j;
    View view;
    EdenDsmodHostApi host{};
    int reads=0;
    host.userdata=&reads;
    host.read_romfs=[](void* p,const char* path,uint64_t,void*,size_t)->size_t{
        assert(!std::strcmp(path,"data/metamenu.vbf"));
        ++*static_cast<int*>(p);
        return 0;
    };
    assert(j.launcher());
    const auto initial=view.paint(j).pixels;
    assert(view.paint(j,&host).pixels==initial&&reads==1);
    for(auto game:{Game::X,Game::X2}){
        j.reduced_motion=true;
        const auto off=view.paint(j,&host).pixels;
        assert(off!=initial);
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            int at=y*W+x;
            assert((off[at]>>24)==255);
            if(off[at]!=initial[at])assert(x>=960&&y<115);
        }
        const int side=game==Game::X?1:2;
        j.launch.tick(side,0,true);
        const auto selected=view.paint(j,&host).pixels;
        assert(selected!=off&&selected!=initial);
        auto prev=j.launch;
        j.launch.tick(side,1500,true);
        assert(!prev.changed(j.launch)&&!j.launch.playing);
        assert(view.paint(j,&host).pixels==selected);
        auto saturation=[&](int start){
            int n=0;
            for(int y=140;y<680;y+=3)for(int x=start;x<start+240;x+=3){
                auto p=selected[y*W+x];
                int r=p&255,g=(p>>8)&255,b=(p>>16)&255;
                n+=std::max({r,g,b})-std::min({r,g,b});
            }
            return n;
        };
        assert(saturation(side==1?50:945)>2*saturation(side==1?945:50));
        j.launch.tick(0,1600,true);
        j.reduced_motion=false;
        assert(view.paint(j,&host).pixels==initial);
        assert(j.act("browse",game==Game::X2));
        assert(view.paint(j).pixels!=initial);
        j.set_program(game);
        View fresh;
        assert(view.paint(j).pixels==fresh.paint(j).pixels);
        j.set_program(Game::Unknown);
        assert(j.launcher()&&view.paint(j,&host).pixels==initial);
    }
    std::puts("Even split, moving hit tests, three shots, still mode, fallback and both handoffs passed");
}
