#include "bsp.h"

void bsp_init(void)
{
    btn_init();
    encoder_init();
    tft_init(TFT_YELLOW, TFT_D2U_L2R);
    tft_set_back_light(1);
}