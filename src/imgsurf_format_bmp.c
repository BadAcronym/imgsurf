#include "imgsurf_main.h"
#include "im_print_macros.h"

u08* loadBMP
(
    BinBuffer *file,
    u32       *width,
    u32       *height,
    u08       channels,
    u64       *bytesRead
){
    IM_WARN("BMP loading not implemented yet.");
    return 0;
}

bool writeBMP
(
    FILE *file,
    u08  *data,
    u32  width,
    u32  height,
    u08  channels
){
    IM_WARN("BMP writing not implemented yet.");
    return 0;
}
