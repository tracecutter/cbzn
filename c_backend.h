#ifndef CBZONE_BACKEND_H
#define CBZONE_BACKEND_H

#include "c_framebuffer.h"

typedef enum {
  CB_FRAME_VECTOR,
  CB_FRAME_SEMANTIC,
  CB_FRAME_OMIT
} CbFrameStyle;

int cb_backend_start(void);
CbFrameStyle cb_backend_frame_style(void);
void cb_backend_present(const CbFramebuffer *framebuffer);
int cb_backend_poll(char *key, int *x, int *y);
void cb_backend_set_position(int x, int y);
void cb_backend_beep(void);
void cb_backend_wait_for_key(char wanted);

#endif
