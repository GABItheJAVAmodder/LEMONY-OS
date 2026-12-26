/* lemonydesk - the Lemony OS desktop: window manager, taskbar, Start menu, wallpaper */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/cursorfont.h>
#include <X11/Xft/Xft.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <time.h>
#include <unistd.h>

#define FOREST 0x163D2B
#define SAGE   0xA8BFA3
#define LIME   0xB8E35A
#define MOSS   0x637B4B
#define CREAM  0xE8E6D8
#define NIGHT  0x17221D
#define BAR 40
#define TITLE 28
#define MENUW 240
#define ITEM 36
#define MAXW 32

static Display *d; static Window root, bar, menu; static int scr, W, H, menuopen;
static XftFont *font; static GC gc;
typedef struct { Window frame, client; int x, y, w, h, hidden, max, ox, oy, ow, oh; } Win;
static Win wins[MAXW]; static int nw; static Window focused;

static const char *term = "xterm -fa 'DejaVu Sans Mono' -fs 11 -bg '#17221D' -fg '#E8E6D8' -cr '#B8E35A' -e bash -l";
static struct { const char *name, *cmd, *arg; } items[] = {
    {"Terminal", 0, 0}, {"Text editor", "-e", "nano"}, {"System monitor", "-e", "htop"},
    {"Restart", "systemctl reboot", ""}, {"Shut down", "systemctl poweroff", ""} };
#define NITEMS (int)(sizeof items / sizeof *items)

static void spawn(const char *cmd){ if(fork()==0){ setsid(); execl("/bin/sh","sh","-c",cmd,(char*)0); _exit(1); } }
static void launch(int i){
    char buf[512];
    if(!items[i].cmd) spawn(term);
    else if(items[i].cmd[0]=='-'){ snprintf(buf,sizeof buf,"%.*s%s",(int)(strlen(term)-10),term,"-e "); strcat(buf,items[i].arg); spawn(buf); }
    else spawn(items[i].cmd);
}
static void fill(Drawable w,unsigned long c,int x,int y,int wd,int ht){ XSetForeground(d,gc,c); XFillRectangle(d,w,gc,x,y,wd,ht); }
static void text(Drawable w,unsigned long c,int x,int y,const char *s){
    XftColor col; XRenderColor r={ ((c>>16)&255)*257, ((c>>8)&255)*257, (c&255)*257, 0xffff };
    XftDraw *dr=XftDrawCreate(d,w,DefaultVisual(d,scr),DefaultColormap(d,scr));
    XftColorAllocValue(d,DefaultVisual(d,scr),DefaultColormap(d,scr),&r,&col);
    XftDrawStringUtf8(dr,&col,font,x,y,(const FcChar8*)s,strlen(s));
    XftColorFree(d,DefaultVisual(d,scr),DefaultColormap(d,scr),&col); XftDrawDestroy(dr);
}
/* wallpaper: night sky, lime moon, layered hills */
static void wallpaper(void){
    Pixmap p=XCreatePixmap(d,root,W,H,DefaultDepth(d,scr));
    fill(p,NIGHT,0,0,W,H);
    XSetForeground(d,gc,LIME); XFillArc(d,p,gc,W*7/10,H/7,H/5,H/5,0,360*64);
    unsigned long shade[3]={MOSS,FOREST,0x0F2A1D};
    for(int i=0;i<3;i++){
        int base=H*(55+i*13)/100;
        XSetForeground(d,gc,shade[i]);
        XFillArc(d,p,gc,-W/4+i*W/6,base,W,H,0,360*64);
        XFillArc(d,p,gc,W/2-i*W/5,base+H/20,W,H,0,360*64);
    }
    XSetWindowBackgroundPixmap(d,root,p); XClearWindow(d,root); XFreePixmap(d,p);
}
static Win *find(Window w){ for(int i=0;i<nw;i++) if(wins[i].frame==w||wins[i].client==w) return &wins[i]; return 0; }
static void title_of(Window w,char *out,int n){ char *s=0; snprintf(out,n,"%s",XFetchName(d,w,&s)&&s?s:"Window"); if(s) XFree(s); }
static void drawframe(Win *w){
    char t[64]; title_of(w->client,t,sizeof t); int on=w->client==focused;
    fill(w->frame,on?FOREST:NIGHT,0,0,w->w,TITLE);
    text(w->frame,on?CREAM:SAGE,10,19,t);
    int x=w->w-3*TITLE;                       /* minimize, maximize, close - like Windows */
    fill(w->frame,CREAM,x+8,19,12,2);
    XSetForeground(d,gc,CREAM); XDrawRectangle(d,w->frame,gc,x+TITLE+8,8,11,11);
    fill(w->frame,0xA83A32,x+2*TITLE,0,TITLE,TITLE); text(w->frame,CREAM,x+2*TITLE+9,19,"x");
}
static void drawbar(void){
    fill(bar,NIGHT,0,0,W,BAR); fill(bar,MOSS,0,0,W,1);
    fill(bar,menuopen?SAGE:LIME,4,5,80,BAR-9); text(bar,NIGHT,22,26,"Lemony");
    for(int i=0;i<nw;i++){
        char t[20]; title_of(wins[i].client,t,sizeof t); int x=92+i*164;
        fill(bar,wins[i].client==focused&&!wins[i].hidden?FOREST:0x223129,x,5,160,BAR-9);
        text(bar,CREAM,x+8,26,t);
    }
    char clk[16]; time_t now=time(0); strftime(clk,sizeof clk,"%H:%M",localtime(&now));
    text(bar,CREAM,W-60,26,clk);
}
static void drawmenu(void){
    fill(menu,NIGHT,0,0,MENUW,NITEMS*ITEM+16); fill(menu,LIME,0,0,4,NITEMS*ITEM+16);
    for(int i=0;i<NITEMS;i++) text(menu,CREAM,22,8+i*ITEM+23,items[i].name);
}
static void togglemenu(int open){ menuopen=open; if(open){ XMapRaised(d,menu); drawmenu(); } else XUnmapWindow(d,menu); drawbar(); }
static void focus(Win *w){
    w->hidden=0; focused=w->client; XMapWindow(d,w->frame); XRaiseWindow(d,w->frame); XRaiseWindow(d,bar);
    XSetInputFocus(d,w->client,RevertToPointerRoot,CurrentTime);
    for(int i=0;i<nw;i++) drawframe(&wins[i]);
    drawbar();
}
static void manage(Window c){
    XWindowAttributes a;
    if(find(c)||nw==MAXW||!XGetWindowAttributes(d,c,&a)||a.override_redirect) return;
    Win *w=&wins[nw]; memset(w,0,sizeof *w);
    w->client=c; w->w=a.width<300?300:a.width; w->h=a.height+TITLE; w->x=60+nw*32; w->y=40+nw*32; nw++;
    w->frame=XCreateSimpleWindow(d,root,w->x,w->y,w->w,w->h,1,MOSS,NIGHT);
    XSelectInput(d,w->frame,ExposureMask|ButtonPressMask|ButtonReleaseMask|PointerMotionMask|SubstructureRedirectMask|SubstructureNotifyMask);
    XSelectInput(d,c,PropertyChangeMask);
    XAddToSaveSet(d,c); XReparentWindow(d,c,w->frame,0,TITLE); XResizeWindow(d,c,w->w,w->h-TITLE); XMapWindow(d,c);
    XGrabButton(d,Button1,AnyModifier,c,False,ButtonPressMask,GrabModeSync,GrabModeAsync,None,None);
    focus(w);
}
static void unmanage(Window c){
    Win *w=find(c); if(!w||w->client!=c) return;
    XDestroyWindow(d,w->frame); int i=w-wins; memmove(w,w+1,(--nw-i)*sizeof *w);
    if(nw) focus(&wins[nw-1]); else drawbar();
}
static void place(Win *w){ XMoveResizeWindow(d,w->frame,w->x,w->y,w->w,w->h); XResizeWindow(d,w->client,w->w,w->h-TITLE); }
static void maximize(Win *w){
    if(w->max){ w->x=w->ox; w->y=w->oy; w->w=w->ow; w->h=w->oh; }
    else { w->ox=w->x; w->oy=w->y; w->ow=w->w; w->oh=w->h; w->x=0; w->y=0; w->w=W-2; w->h=H-BAR-2; }
    w->max=!w->max; place(w); drawframe(w);
}
static void closewin(Window c){
    Atom del=XInternAtom(d,"WM_DELETE_WINDOW",False), *p; int n, ok=0;
    if(XGetWMProtocols(d,c,&p,&n)){ while(n--) ok|=p[n]==del; XFree(p); }
    if(!ok){ XKillClient(d,c); return; }
    XEvent e={0}; e.xclient.type=ClientMessage; e.xclient.window=c; e.xclient.format=32;
    e.xclient.message_type=XInternAtom(d,"WM_PROTOCOLS",False); e.xclient.data.l[0]=del;
    XSendEvent(d,c,False,NoEventMask,&e);
}
static int ignore(Display *a,XErrorEvent *b){ (void)a;(void)b; return 0; }

int main(void){
    if(!(d=XOpenDisplay(0))) return 1;
    signal(SIGCHLD,SIG_IGN); XSetErrorHandler(ignore);
    scr=DefaultScreen(d); root=RootWindow(d,scr); W=DisplayWidth(d,scr); H=DisplayHeight(d,scr);
    gc=XCreateGC(d,root,0,0); font=XftFontOpenName(d,scr,"DejaVu Sans:size=10");
    XSelectInput(d,root,SubstructureRedirectMask|SubstructureNotifyMask|ButtonPressMask);
    XDefineCursor(d,root,XCreateFontCursor(d,XC_left_ptr));
    wallpaper();
    XSetWindowAttributes at={.override_redirect=True,.event_mask=ExposureMask|ButtonPressMask};
    bar=XCreateWindow(d,root,0,H-BAR,W,BAR,0,CopyFromParent,InputOutput,CopyFromParent,CWOverrideRedirect|CWEventMask,&at);
    menu=XCreateWindow(d,root,0,H-BAR-(NITEMS*ITEM+16),MENUW,NITEMS*ITEM+16,0,CopyFromParent,InputOutput,CopyFromParent,CWOverrideRedirect|CWEventMask,&at);
    XMapRaised(d,bar);
    Win *drag=0; int dx=0, dy=0;
    for(;;){
        while(XPending(d)){
            XEvent e; XNextEvent(d,&e); Win *w;
            switch(e.type){
            case MapRequest: if((w=find(e.xmaprequest.window))) focus(w); else manage(e.xmaprequest.window); break;
            case ConfigureRequest: {
                XConfigureRequestEvent *r=&e.xconfigurerequest;
                if((w=find(r->window))){ if(!w->max){ if(r->value_mask&CWWidth) w->w=r->width; if(r->value_mask&CWHeight) w->h=r->height+TITLE; place(w);} }
                else { XWindowChanges c={r->x,r->y,r->width,r->height,r->border_width,r->above,r->detail}; XConfigureWindow(d,r->window,r->value_mask,&c); }
                break; }
            case DestroyNotify: unmanage(e.xdestroywindow.window); break;
            case UnmapNotify: if(e.xunmap.event!=root) unmanage(e.xunmap.window); break;
            case PropertyNotify: if((w=find(e.xproperty.window))){ drawframe(w); drawbar(); } break;
            case Expose: if(e.xexpose.window==bar) drawbar(); else if(e.xexpose.window==menu) drawmenu(); else if((w=find(e.xexpose.window))) drawframe(w); break;
            case ButtonPress: {
                XButtonEvent *b=&e.xbutton;
                if(b->window==bar){
                    int i=(b->x-92)/164;
                    if(b->x<88) togglemenu(!menuopen);
                    else { togglemenu(0); if(b->x>=92&&i<nw){ if(wins[i].client==focused&&!wins[i].hidden){ wins[i].hidden=1; XUnmapWindow(d,wins[i].frame); drawbar(); } else focus(&wins[i]); } }
                } else if(b->window==menu){ int i=(b->y-8)/ITEM; togglemenu(0); if(i>=0&&i<NITEMS) launch(i); }
                else if((w=find(b->window))){
                    togglemenu(0); focus(w);
                    if(b->window==w->client) XAllowEvents(d,ReplayPointer,CurrentTime);
                    else if(b->y<TITLE){
                        int k=b->x-(w->w-3*TITLE);
                        if(k<0){ if(!w->max){ drag=w; dx=b->x_root-w->x; dy=b->y_root-w->y; } }
                        else if(k<TITLE){ w->hidden=1; XUnmapWindow(d,w->frame); drawbar(); }
                        else if(k<2*TITLE) maximize(w);
                        else closewin(w->client);
                    }
                } else togglemenu(0);
                break; }
            case MotionNotify: if(drag){ drag->x=e.xmotion.x_root-dx; drag->y=e.xmotion.y_root-dy; XMoveWindow(d,drag->frame,drag->x,drag->y); } break;
            case ButtonRelease: drag=0; break;
            }
        }
        XFlush(d);
        fd_set fs; FD_ZERO(&fs); FD_SET(ConnectionNumber(d),&fs); struct timeval tv={10,0};
        if(select(ConnectionNumber(d)+1,&fs,0,0,&tv)==0) drawbar();   /* clock tick */
    }
}
