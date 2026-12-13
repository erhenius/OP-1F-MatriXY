#pragma once
// The base clears its stand-in page each frame. Cache coordinates and colours,
// then replay only the short list of native primitives when the view is static.
namespace matrixy {
namespace ui {
const Op1fCard* const card=&op1f_card_matrixy;
static volatile unsigned visible, slot;
static const unsigned white=OP1F_COLOUR(242,242,238), grey=OP1F_COLOUR(175,178,180);
static const unsigned wire=OP1F_COLOUR(93,100,111), edge=OP1F_COLOUR(64,68,76);
static const unsigned knobs[4]={OP1F_COLOUR(100,166,235),OP1F_COLOUR(224,167,91),
                                 OP1F_COLOUR(195,196,198),OP1F_COLOUR(254,82,45)};
static const unsigned pinColour[3]={OP1F_COLOUR(100,166,235),OP1F_COLOUR(224,167,91),OP1F_COLOUR(254,82,45)};
static const unsigned low[3]={OP1F_COLOUR(50,97,145),OP1F_COLOUR(144,99,42),OP1F_COLOUR(151,57,38)};
static const char dest[9][5]={"off","out","ptch","fold","cut","res","ring","crsh","rate"};
static const char src[9][5]={"off","sine","saw","sqr","nois","lfo","env","s+h","bnce"};
static const char ratios[20][4]={"1:4","1:3","1:2","2:3","3:4","1:1","5:4","4:3","3:2","5:3",
                                  "2:1","5:2","3:1","7:2","4:1","5:1","6:1","7:1","8:1","9:1"};
struct Mark {
    int x,y,tx,ty,height;
    bool on() const { return x && y; }
    bool moving() const { return x!=tx || y!=ty; }
};
struct Model {
    Mark m[3];
    int tilt,tenths;
    bool live;
};
struct Point { short x,y; };
struct Segment { Point a,b; unsigned colour; };
struct View {
    unsigned attached, valid, last, current, page, lastShift, focus;
    Model model;
    Point pin[3], ghost[3];
    unsigned count;
    Segment lines[496];
};
static View view;

static void text(void* c,int x,int y,const char* s,unsigned colour,int size) {
    int len=0;
    while (s[len]) ++len;
    op1f_paint_text(c,x-((len*6-1)*size>>1),y,s,colour,size);
}
static Point at(int x,int y) {
    Point p={(short)x,(short)y}; return p;
}
static void add(Point a,Point b,unsigned colour) {
    if (view.count < sizeof(view.lines)/sizeof(view.lines[0])) {
        Segment& s=view.lines[view.count++];
        s.a=a; s.b=b; s.colour=colour;
    }
}
// Coordinates in half cells. Row nine is the front of the matrix.
static Point project(int x,int y,int z) {
    return at(240+(((x-9)*(144+2*y))>>3),114+((y*18)>>2)-z);
}
static Point overhead(int x,int y) { return at(32+50*x,64+18*y); }
static void ring(void* canvas,Point a,int radius,unsigned colour) {
    // Twelve segments, quarter turns share endpoints.
    static const short x[13]={32,28,16,0,-16,-28,-32,-28,-16,0,16,28,32};
    Point last=at(a.x+radius,a.y);
    for (unsigned j=1;j<=12;++j) {
        Point next=at(a.x+((x[j]*radius+16)>>5),a.y+((x[j<=9?9-j:j-9]*radius+16)>>5));
        op1f_paint_line(canvas,last.x,last.y,next.x,next.y,1,colour);
        last=next;
    }
}
static void marker(void* c,Point p,int i,bool selected) {
    static const char digits[3][2]={"1","2","3"};
    static const unsigned char half[9]={9,9,9,9,8,7,6,5,3};
    for (int j=-8;j<=8;++j) {
        int d=half[j<0?-j:j];
        op1f_paint_box(c,p.x-d,p.y+j,d*2+1,1,selected?white:pinColour[i]);
    }
    text(c,p.x,p.y-7,digits[i],0,2);
    ring(c,p,10,0);
    if (selected) ring(c,p,12,pinColour[i]);
}

static int readSnapshot(int signals[4], unsigned pins[3], int& depth) {
    unsigned ticket=request;
    if (!ticket || (ticket&7u)!=slot) return 0;
    unsigned newest=0;
    int found=0;
    for (unsigned j=0;j<6;++j) {
        const Meter& m=meters[j];
        if (m.stamp!=ticket) continue;
        unsigned serial=m.serial;
        if (found && (int)(serial-newest)<=0) continue;
        unsigned route[3]; int signal[4];
        for (int i=0;i<3;++i) route[i]=m.pins[i];
        for (int i=0;i<4;++i) signal[i]=(int)m.values[i];
        int d=(int)m.depth;
        if (m.stamp!=ticket || m.serial!=serial) continue;
        newest=serial; found=1;
        for (int i=0;i<3;++i) pins[i]=route[i];
        for (int i=0;i<4;++i) signals[i]=signal[i];
        depth=d;
    }
    return found;
}

// A normalized contribution of this pin, before any other pin in its column.
// Audio-rate rows show depth. Never subsample a fast oscillator for display.
static int level(int x,int y,int depth,const int signal[4]) {
    if (!x || !y) return 0;
    if (y<=4) return x==1 ? one : depth;
    int s=clamp(signal[y-5],-one,one);
    int q=mul(s,depth);
    switch (x-1) {
        case cut: return clamp(one-depth+q,0,one);
        case res: case crsh: return clamp(mul(depth,19660)+mul(q,13107),0,one);
        case out: return clamp(one-depth+mul(positive(y-1,s),depth),0,one);
        case fold: return clamp((depth+q)>>1,0,one);
        case matrixy::ring: return clamp(one-depth+q,0,one);
        default: return q<0?-q:q;
    }
}
static void sample(Model& next) {
    int k[8];
    for (unsigned i=0;i<8;++i) {
        int n=0;
        if (op1f_param_heard(card,0,slot,i,&n)!=0) op1f_param_get(card,0,slot,i,&n);
        k[i]=clamp(n,0,one);
    }
    next.tilt=k[2]*20>>15;
    next.tenths=(k[3]*10+16384)>>15;
    int depth=11468+next.tilt*1121;
    int sig[4]={0,0,0,0}; unsigned pins[3]={0,0,0};
    next.live=readSnapshot(sig,pins,depth)!=0;
    view.current+=8;
    if (!view.current) view.current=8;
    request=view.current|slot;
    for (int i=0;i<3;++i) {
        Mark& m=next.m[i];
        m.tx=k[knob_x[i]]*9>>15;
        m.ty=k[knob_y[i]]*9>>15;
        m.x=next.live ? pins[i]&15 : m.tx;
        m.y=next.live ? (pins[i]>>4)&15 : m.ty;
        int n=next.live ? level(m.x,m.y,depth,sig) : depth;
        if (next.live && (pins[i]>>8)<32767) n=mul(n,(int)(pins[i]>>8));
        m.height=m.on() ? (n*60+16384)>>15 : 0;
    }
}
static bool changed(const Model& a,const Model& b) {
    if (a.tilt!=b.tilt || a.tenths!=b.tenths || a.live!=b.live) return true;
    for (int i=0;i<3;++i) {
        const Mark& p=a.m[i]; const Mark& q=b.m[i];
        if (p.x!=q.x || p.y!=q.y || p.tx!=q.tx || p.ty!=q.ty || p.height!=q.height) return true;
    }
    return false;
}

// Radial kernel sampled on a half-cell grid. The strongest surface owns each
// vertex so neighbouring pins do not make a falsely high reading.
static Point node(int x,int y,unsigned& col) {
    static const unsigned char fall[5][5]={
        {128,109,60,10,0},{111,93,49,6,0},{70,55,22,0,0},{24,16,2,0,0},{0,0,0,0,0}
    };
    int z=0; col=wire;
    if (x==0 || x==18 || y==0 || y==18) return project(x,y,0);
    for (int i=0;i<3;++i) {
        const Mark& p=view.model.m[i];
        if (!p.on()) continue;
        int dx=x-2*p.x,dy=y-2*p.y;
        if (dx<0) dx=-dx;
        if (dy<0) dy=-dy;
        if (dx>3 || dy>3) continue;
        int h=(fall[dy][dx]*p.height+64)>>7;
        if (h>z) { z=h; col=fall[dy][dx]>=40 ? pinColour[i] : low[i]; }
    }
    return project(x,y,z);
}
#ifndef MX_WIRE_ONLY
static void contour(int i,int h,int radius) {
    static const short cosine[13]={64,55,32,0,-32,-55,-64,-55,-32,0,32,55,64};
    Point centre=view.pin[i];
    centre.y+=view.model.m[i].height-h;
    int vertical=radius>>2;
    Point prev=at(centre.x+radius,centre.y);
    for (int j=1;j<=12;++j) {
        Point next=at(centre.x+((radius*cosine[j]+32)>>6),
                      centre.y+((vertical*cosine[j<=9?9-j:j-9]+32)>>6));
        add(prev,next,j<=6?low[i]:pinColour[i]); prev=next;
    }
}
#endif
static void geometry(bool flat) {
    view.count=0;
    if (!flat) {
        Point a=project(0,0,0),b=project(18,0,0),c=project(18,18,0),d=project(0,18,0);
        add(a,b,edge);add(b,c,edge);add(c,d,edge);add(d,a,edge);
        for (int axis=0;axis<2;++axis) for (int row=2;row<=16;row+=2) {
            unsigned colour=wire;
            Point prev=node(axis?row:0,axis?0:row,colour);
            for (int n=1;n<=18;++n) {
                unsigned nextColour;
                Point next=node(axis?row:n,axis?n:row,nextColour);
                add(prev,next,nextColour==wire?colour:nextColour);
                colour=nextColour;prev=next;
            }
        }
    }
    for (int i=0;i<3;++i) {
        const Mark& m=view.model.m[i];
        view.pin[i]=flat?overhead(m.x,m.y):project(2*m.x,2*m.y,m.height);
        unsigned col;
        view.ghost[i]=flat?overhead(m.tx,m.ty):node(2*m.tx,2*m.ty,col);
        if (!m.on()) continue;
#ifndef MX_WIRE_ONLY
        // Four iso-lines at 20, 40, 60 and 80 percent of full scale.
        static const short radius[16]={0,14,20,24,28,32,35,38,40,43,46,48,50,52,54,56};
        if (!flat && view.model.live) for (int h=12;h<=48 && h<=m.height;h+=12) {
            int r=radius[(m.height-h+3)>>2];
            if (r) contour(i,h,r);
        }
#endif
    }
    // Offset coincident labels only. The actual matrix coordinates stay fixed.
    for (int i=0;i<3;++i) if (view.model.m[i].on()) {
        for (int j=0;j<i;++j) if (view.model.m[j].on()) {
            int dx=view.pin[i].x-view.pin[j].x,dy=view.pin[i].y-view.pin[j].y;
            if (dx*dx+dy*dy<484) {
                int offset=view.pin[i].x>350?-23:23;
                view.pin[i].x=view.pin[j].x+offset;
            }
        }
    }
}
static void header(void* c,bool flat) {
    const Model& v=view.model;
    char t[5]={'0','.',(char)('0'+v.tenths),'s',0};
    if (v.tenths==10) { t[0]='1'; t[2]='0'; }
    static const char labels[8][5]={"x1","y1","tilt","snap","x2","y2","x3","y3"};
    const char* values[8]={dest[v.m[0].tx],src[v.m[0].ty],ratios[v.tilt],v.tenths?t:"inst",
        dest[v.m[1].tx],src[v.m[1].ty],dest[v.m[2].tx],src[v.m[2].ty]};
    for (int j=0;j<4;++j) {
        int n=(flat?4:0)+j,x=60+120*j;
        text(c,x,4,labels[n],grey,2);
        text(c,x,23,values[n],knobs[j],3);
    }
}
static void draw(void* c,bool flat) {
    header(c,flat);
    if (flat) {
        for (int k=1;k<=8;++k) {
            unsigned a=grey,b=grey;
            for (int i=0;i<3;++i) {
                const Mark& m=view.model.m[i];
                if (m.x==k && m.on()) a=pinColour[i];
                if (m.y==k && m.on()) b=pinColour[i];
            }
            text(c,overhead(k,0).x,53,dest[k],a,2);
            text(c,28,overhead(0,k).y-7,src[k],b,2);
            for (int j=1;j<=8;++j) {
                Point p=overhead(j,k);
                op1f_paint_box(c,p.x-1,p.y-1,3,3,wire);
            }
        }
    }
    for (unsigned j=0;j<view.count;++j) {
        const Segment& s=view.lines[j];
        op1f_paint_line(c,s.a.x,s.a.y,s.b.x,s.b.y,1,s.colour);
    }
    for (int i=0;i<3;++i) {
        const Mark& p=view.model.m[i];
        if (p.moving() && p.tx && p.ty) ring(c,view.ghost[i],7,pinColour[i]);
        if (p.on()) {
            Point anchor=flat?overhead(p.x,p.y):project(2*p.x,2*p.y,p.height);
            if (anchor.x!=view.pin[i].x)
                op1f_paint_line(c,anchor.x,anchor.y,view.pin[i].x,view.pin[i].y,1,pinColour[i]);
            marker(c,view.pin[i],i,(unsigned)i==view.focus);
        }
        if (flat) continue;
        int x=80+160*i;
        unsigned colour=pinColour[i];
        if (!p.on()) { text(c,x,203,"off",colour,2); continue; }
        text(c,x-36,203,src[p.y],colour,2);
        op1f_paint_line(c,x-5,210,x+6,210,1,colour);
        op1f_paint_line(c,x+3,207,x+6,210,1,colour);
        op1f_paint_line(c,x+3,213,x+6,210,1,colour);
        text(c,x+36,203,dest[p.x],colour,2);
    }
}
static void frame(const Op1fFrame& f) {
    if (f.bytes<40) return;
    if (!view.attached) view.attached=op1f_page_stand_in(card,0,0)!=0;
    if (!(visible&OP1F_SHOWN_UP) || f.page!=card || !f.canvas || slot>7) {
        request=0;view.valid=0;return;
    }
    if (visible&OP1F_SHOWN_OFF) {
        request=0; view.valid=0;
        text(f.canvas,240,100,"switched off",knobs[3],3);return;
    }
    bool flat=f.shift!=0;
    bool refresh=!view.valid || view.page!=slot || view.lastShift!=(unsigned)flat;
    if (refresh || f.ms-view.last>=50) {
        Model next;
        sample(next);
        if (!flat) view.focus=0;
        else if (refresh) view.focus=1;
        if (flat && view.valid) for (unsigned i=1;i<3;++i)
            if (next.m[i].tx!=view.model.m[i].tx || next.m[i].ty!=view.model.m[i].ty) view.focus=i;
        if (refresh || changed(next,view.model)) {
            view.model.tenths=next.tenths; view.model.tilt=next.tilt;view.model.live=next.live;
            for (int i=0;i<3;++i) {
                Mark& m=view.model.m[i]; const Mark& n=next.m[i];
                m.x=n.x; m.y=n.y; m.tx=n.tx; m.ty=n.ty; m.height=n.height;
            }
            geometry(flat);
        }
        view.page=slot;view.valid=1;view.lastShift=flat;view.last=f.ms;
    }
    draw(f.canvas,flat);
}
}
}
extern "C" void mx_shown(unsigned where,unsigned how) {
    matrixy::ui::slot=where;
    matrixy::ui::visible=how;
}
extern "C" void mx_frame(const Op1fFrame* now) {
    if (now) matrixy::ui::frame(*now);
}
