#pragma once
#include "journal.h"
#include "icons/portraits.h"
#include "icons/menu.h"
#include "icons/typeface.h"
#include "art.h"

namespace spira::ui {
// This canvas belongs to the asset worker. Only the small state value crosses threads.
class View {
    using Host=EdenDsmodHostApi;
    icons::Portraits portraits;
    icons::Menu menu;
    icons::Typeface font;
    Canvas c;
    Canvas scene;
    Palette p{};
    int painted=-1;
    bool mounted=false;
    void label(const Host*,const Face&,int,int,const std::string&,int,Color=white,
               Align=Left,int=255,bool=true,int=0);
    void heading(const Journal&,const char*,const Host*);
    void tabs(const Journal&,const Host*);
    void groups(const Journal&,const Host*);
    void list(const Journal&,const Host*);
    void pointer(bool,const Host*,int,int,int);
    void page_number(const Journal&,const Host*);
    void party(const Journal&,const Host*);
    void waiting(const Journal&,const Host*);
    void dialogue(const Journal&,const Host*);
    void member(const Member&,const Recent&,int,int,int,bool,bool,const Host*);
public:
    const Canvas& paint(const Journal&,const Host* host=nullptr);
};
} // namespace spira::ui
