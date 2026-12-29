#include "xport.h"
#include "psx.h"
#include "psx_gpu.h"

// zero selects the native GPU and CD owners
const uint32 xport_gpu_graph_type_address = 0;

const uint32 xport_cd_sync_callback_address = 0;
const uint32 xport_cd_ready_callback_address = 0;
const uint32 xport_cd_status_address = 0;
const uint32 xport_cd_setloc_table_address = 0;

extern void RunGame(void);

void xport_main(void)
{
    RunGame();
}
