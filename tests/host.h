#pragma once
// Host stand-ins. Target compilation and a separate -m32 check use the SDK header.
#define OP1F_NAMED(x)
#define OP1F_COLOUR(r,g,b) ((((r)&248u)<<8)|(((g)&252u)<<3)|((b)>>3))
enum {OP1F_VOICE_BEGINS=1, OP1F_VOICE_ENDS=2, OP1F_VOICE_FRESH=4,
      OP1F_SHOWN_UP=1, OP1F_SHOWN_OFF=2, OP1F_SHOWN_COVERED=4};
struct Op1fCard {};
struct Op1fVoiceBlock { unsigned bytes,slot,voice,frames,rate; int* out; const int* values;
                        unsigned step; int velocity; unsigned events,period,playing; void* state; };
struct Op1fFrame { unsigned bytes, frame, ms, mode, screen, shift, popup;
                   const Op1fCard* page; unsigned disk; void* canvas; };
int op1f_param_get(const Op1fCard*,unsigned,unsigned,unsigned,int*);
int op1f_param_heard(const Op1fCard*,unsigned,unsigned,unsigned,int*);
int op1f_page_stand_in(const Op1fCard*,unsigned,void*);
extern "C" int op1f_paint_text(void*,int,int,const char*,unsigned,int);
extern "C" void op1f_paint_line(void*,int,int,int,int,int,unsigned);
extern "C" void op1f_paint_box(void*,int,int,int,int,unsigned);
