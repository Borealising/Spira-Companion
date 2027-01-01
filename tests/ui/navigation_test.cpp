#include "ui/navigation.h"
#include <cassert>
#include <iostream>

using spira::ui::MenuPad;

int main(){
    MenuPad pad;
    constexpr unsigned keys=0xff00;
    assert(!pad.request(12)); // No auxiliary screen.
    assert(!pad.update(1,16,true,false));
    assert(!pad.request(-1)&&!pad.request(7)&&!pad.request(16));
    assert(pad.request(8)&&!pad.request(9));
    assert(!pad.update(2,32,true,false));
    assert(!pad.consume(keys)); // Missing a new sample drops the press.
    assert(pad.request(12));
    pad.sampled();
    assert(!pad.update(3,48,true,true));
    assert(!pad.consume(keys&~(1u<<12))&&!pad.consume(keys));
    assert(pad.request(12));
    pad.sampled();
    assert(!pad.update(4,64,true,true));
    assert(pad.consume(keys)==12&&!pad.consume(keys));
    for(int i=4;i<10;++i){
        assert(pad.held()==12&&pad.releasing()==(i==8));
        // The real A may still be down when the host's virtual A expires.
        assert(!pad.request(12)&&!pad.request(9));
        assert(!pad.update(i+1,(i+1)*16,true,true));
        assert(!pad.consume(keys));
    }
    assert(!pad.held());
    assert(pad.request(9));
    pad.sampled();
    assert(pad.update(11,176,true,false)); // Physical B hands control back.
    assert(!pad.consume(keys));
    assert(pad.request(13));
    pad.sampled();
    assert(pad.update(12,192,false,false));
    assert(!pad.consume(keys)&&!pad.request(13));
    assert(!pad.update(13,208,true,false));
    assert(pad.request(14)); // Touch input works without controller focus.
    pad.sampled();
    assert(pad.update(15,240,true,false)); // A skipped tick.
    assert(!pad.consume(keys));
    assert(pad.request(15));
    pad.sampled();
    assert(pad.update(16,500,true,false)); // Delayed tick after a pause.
    assert(!pad.consume(keys));
    assert(pad.request(10));
    pad.sampled();
    assert(pad.update(17,499,true,false));
    assert(!pad.consume(keys));
    assert(pad.request(11));
    pad.sampled();
    pad.clear(); // Canceled before delivery.
    assert(!pad.update(18,515,true,false));
    assert(!pad.consume(keys));
    assert(pad.request(11));
    pad.sampled();
    assert(pad.update(19,531,true,false,2)); // Host pause and resume.
    assert(!pad.consume(keys));
    std::cout<<"Controller focus, delayed samples, handoff and single-press guards passed\n";
}
