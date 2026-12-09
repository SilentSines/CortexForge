#ifndef ENCODER_H
#define ENCODER_H

#define ENC_USE_FIFO		1   
#define ENC_USE_CALLBACK    0  

#if (ENC_USE_FIFO == 1) && (ENC_USE_CALLBACK == 1)
    #error "ENC_USE_FIFO and ENC_USE_CALLBACK cannot be enabled simultaneously!"
#endif

#if 1
    #define ENC_DIR_NONE 0
    #define ENC_DIR_CW   1
    #define ENC_DIR_CCW -1
#else
    #define ENC_DIR_NONE 0
    #define ENC_DIR_CW  -1
    #define ENC_DIR_CCW  1
#endif

typedef void (*encoder_cb_t)(int8_t event);

void encoder_init(void);
void encoder_monitor(void);
void encoder_cmd(bool en);

#if ENC_USE_FIFO == 1
void encoder_put_event(int8_t event);
int8_t encoder_get_event(void);
void encoder_clr_fifo(void);
#endif

#if ENC_USE_CALLBACK == 1
void encoder_register_cb(encoder_cb_t cb);
#endif

#endif