// Optional BIOS diagnostic, requires user-supplied BIOS and cartridge paths.
// Outputs a limited CPU trace. Does not constitute game-boot verification.
#include "cipherlynx/core_api.h"
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <iomanip>
int main(int argc,char** argv) {
    if(argc<3){std::cerr<<"Usage: cipherlynx_boot_probe <bios.img> <game.lnx|lyx> [steps] [trace_every]\n";return 2;}
    const uint64_t steps=argc>3?std::strtoull(argv[3],nullptr,10):200000;
    const uint64_t interval=argc>4?std::strtoull(argv[4],nullptr,10):20000;
    cl_machine* m=cl_machine_create();if(!m)return 2;
    char err[512]{};
    auto reportError=[&](cl_status result){if(result!=CL_OK){std::cerr<<err<<"\n";cl_machine_destroy(m);return true;}return false;};
    if(reportError(cl_machine_load_bios(m,argv[1],err,sizeof(err))))return 3;
    if(reportError(cl_machine_load_cartridge(m,argv[2],err,sizeof(err))))return 3;
    for(uint64_t i=0;i<steps;){
        cl_cpu_state c{};cl_machine_debug_cpu_state(m,&c);
        if(i<20 || (interval && i%interval==0)) {
            std::cout<<"i="<<i<<" pc=$"<<std::hex<<std::setw(4)<<std::setfill('0')<<c.pc
                     <<" a="<<std::setw(2)<<unsigned(c.a)<<" x="<<std::setw(2)<<unsigned(c.x)
                     <<" y="<<std::setw(2)<<unsigned(c.y)<<" sp="<<std::setw(2)<<unsigned(c.sp)
                     <<" p="<<std::setw(2)<<unsigned(c.p)<<std::dec<<"\n";
        }
        cl_trace_report r{};
        auto batch=i<20 || interval==0?1:(interval-(i%interval));
        batch=std::min<uint64_t>(batch,steps-i);
        if(cl_machine_debug_run_instructions(m,static_cast<uint32_t>(batch),&r)!=CL_OK)break;
        if(!r.executed_instructions){std::cout<<"CPU halted/stalled\n";break;}
        i+=r.executed_instructions;
        if(r.executed_instructions<batch){std::cout<<"CPU halted/stalled\n";break;}
    }
    cl_cpu_state c{};cl_machine_debug_cpu_state(m,&c);
    cl_trace_report r{};cl_machine_debug_run_instructions(m,0,&r);
    std::cout<<"Final pc=$"<<std::hex<<c.pc<<std::dec<<" cycles="<<c.instruction_cycles
             <<" cart_strobes="<<r.cart_strobes<<" block="<<unsigned(r.cart_block)
             <<" offset="<<r.cart_offset<<" IRQ="<<unsigned(r.irq_pending)<<"\n";
    cl_machine_destroy(m);return 0;
}
