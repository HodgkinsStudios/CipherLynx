#include "cipherlynx/core_api.h"
#include <assert.h>
int main(void){
    cl_machine* a=cl_machine_create(),*b=cl_machine_create();
    assert(a&&b);cl_model model=CL_MODEL_LYNX_I;
    assert(cl_machine_get_model(a,&model)==CL_OK&&model==CL_MODEL_LYNX_II);
    assert(cl_machine_debug_read(a,0xfff9)==0xf0);
    cl_machine_debug_write(a,0x1234,0x99);
    assert(cl_machine_set_model(a,CL_MODEL_LYNX_II)==CL_OK);
    assert(cl_machine_debug_read(a,0x1234)==0x99);
    assert(cl_machine_set_model(a,CL_MODEL_LYNX_I)==CL_OK);
    assert(cl_machine_debug_read(a,0x1234)==0);
    assert(cl_machine_debug_read(a,0xfff9)==0);
    assert(cl_machine_get_model(a,&model)==CL_OK&&model==CL_MODEL_LYNX_I);
    cl_machine_reset(a);assert(cl_machine_debug_read(a,0xfff9)==0);
    assert(cl_machine_get_model(b,&model)==CL_OK&&model==CL_MODEL_LYNX_II);
    assert(cl_machine_set_model(a,(cl_model)3)==CL_BAD_ARGUMENT);
    assert(cl_machine_get_model(a,&model)==CL_OK&&model==CL_MODEL_LYNX_I);
    assert(cl_machine_set_model(0,CL_MODEL_LYNX_I)==CL_BAD_ARGUMENT);
    assert(cl_machine_get_model(a,0)==CL_BAD_ARGUMENT);
    assert(cl_machine_set_model(a,CL_MODEL_LYNX_II)==CL_OK);
    assert(cl_machine_debug_read(a,0xfff9)==0xf0);
    cl_machine_destroy(a);cl_machine_destroy(b);
}
