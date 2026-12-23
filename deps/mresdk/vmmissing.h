// There api that missing in MRE SDK
#pragma once 
#include "vmsys.h"

#ifdef __cplusplus
extern "C" {
#endif

// Log
void vm_app_log(char* str); 

// Res
VMINT vm_get_res_header();

// CharSet
VMWSTR vm_ucs2_string(VMSTR s);

// Sys
#define VM_SYSCONF_SIZE (128)

VMINT vm_get_sysconf(char* data); // IDK what is this
VMINT vm_set_sysconf(char* data);


// State
#define VM_APP_STATE_SIZE (8000)

VMINT vm_get_app_state_list(char* data); // IDK what is this
VMINT vm_set_app_state_list(char* data);

#ifdef __cplusplus
}
#endif