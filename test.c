#include <stdio.h>
#include <stdarg.h>
#include "obs-face-blur.c"
static void logger(int i,const char*fmt,...){va_list v;va_start(v,fmt);vprintf(fmt,v);puts("");va_end(v);}
int main(){
 void *mp=load_runtime();
 if(!mp)return 2;
 logmsg=logger;
 FN(create,MpFaceLandmarkerCreate);FN(detect,MpFaceLandmarkerDetectForVideo);FN(closemp,MpFaceLandmarkerClose);FN(release,MpFaceLandmarkerCloseResult);FN(img,MpImageCreateFromUint8Data);FN(freeimg,MpImageFree);FN(errfree,MpErrorFree);
 Point p[468]={0};B mask[640*480]={0};
 for(int i=0;i<468;i++){p[i].x=.5f;p[i].y=.5f;}
 p[234].x=.375f;p[454].x=.625f;p[10].y=.25f;p[152].y=.75f;
 if(!cover(mask,640,480,p,0)||!mask[240*640+405]||mask[240*640+440])return 5;
 p[454].z=.16f;p[1].x=.55f;p[4].x=.65f;memset(mask,0,sizeof(mask));
 if(!cover(mask,640,480,p,0)||!mask[240*640+439])return 6;
 p[454].z=.30f;memset(mask,0,sizeof(mask));if(!cover(mask,640,480,p,0)||!mask[240*640+455]||mask[240*640+550])return 7;
 puts("front, partial profile, full profile passed");
 State*s=init(0,0);if(!s->task)return 3;
 Frame f={0};f.p[0]=malloc(640*480*2);f.w=640;f.h=480;f.stride[0]=1280;f.fmt=4;
 for(int k=0;k<15;k++){memset(f.p[0],128,640*480*2);f.p[0][0]=255;if(!process(s,&f)||f.p[0][0]==255)return 4;}
 s->lastw=640;s->lasth=480;s->lastok=s->time;s->miss=0;
 memset(s->buf+9*640*480,77,640*480*2);
 for(int i=1;i<=12;i++){f.t=(s->lastok+33*i)*1000000;memset(f.p[0],128,640*480*2);if(!process(s,&f)||f.p[0][0]!=(i<=10?77:128))return 8;}
 puts("brief dropout and sustained loss passed");
 if(s->cfg[MODE]!=0||s->cfg[BLUR]!=10||s->cfg[SOFT]!=4)return 10;
 B a[20*13*2+1];for(int i=0;i<520;i++)a[i]=i%256;a[520]=93;
 mosaic(a,20,13,6);if(a[0]!=a[4]||a[0]==a[12]||a[520]!=93)return 11;
 mosaic(a,20,13,96);if(a[0]!=a[518]||a[520]!=93)return 12;
 solid(a,260,0);if(a[0]!=16||a[519]!=128||a[520]!=93)return 13;
 solid(a,260,255);if(a[3]!=240)return 14;
 puts("defaults, mosaic and color passed");
 destroy(s);puts("passed");return 0;}





