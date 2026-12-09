#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "office.h"
#define W OFFICE_W
#define H OFFICE_H
#define N 12
#define G 117
typedef struct {uint8_t x,y,energy,trust,alive; uint16_t gen; int8_t w[G];} Entity;
static Entity e[N];
static uint8_t map[W*H],image[300],last[300];
static uint8_t px,py,frame,old,turn,paused,charge=99,found,message_mode;
static uint8_t talking, speaker, door_hint;
static uint16_t rng=0x9a71,births,highest=1;
static const int8_t dx[]={0,1,0,-1},dy[]={-1,0,1,0};
static const unsigned char tiles[]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,255,255,255,129,129,255,255,255,255,255,255,129,129,255,255,255,0,0,126,126,126,70,126,126,0,126,126,255,0,129,0,129,255,255,255,129,199,185,215,169,199,185,255,129,255,255,0,129,0,0,60,60,90,102,90,102,90,102,60,60,24,24,0,0,255,255,255,129,255,189,255,165,255,189,255,129,255,255,0,129,24,24,60,36,60,60,24,24,60,60,60,60,36,36,36,36,0,0,126,126,66,126,66,126,66,126,126,126,66,66,0,0,24,24,60,36,60,60,24,24,126,126,60,60,36,36,66,66,0,0,60,60,126,126,126,90,126,126,126,126,90,90,0,0,0,0,0,24,24,60,60,102,24,60,0,24,0,0,0,0,255,255,255,129,199,185,199,185,207,185,199,185,255,129,255,255,255,255,255,145,255,145,255,255,255,145,255,145,255,145,255,255,0,0,126,126,66,126,66,126,126,126,0,66,0,66,0,0,255,255,255,129,255,129,255,129,255,145,255,129,255,129,255,255};
static uint8_t rnd(void){rng^=rng<<7;rng^=rng>>9;rng^=rng<<8;return (uint8_t)rng;}
static uint16_t idx(uint8_t x,uint8_t y){return (uint16_t)y*W+x;}
static uint8_t open(uint8_t x,uint8_t y){uint8_t t;if(x>=W||y>=H)return 0;t=map[idx(x,y)];return t==0||t==8||t==10||t==11;}
static uint8_t busy(uint8_t x,uint8_t y){uint8_t i;if(x==px&&y==py)return 1;for(i=0;i<N;i++)if(e[i].alive&&e[i].x==x&&e[i].y==y)return 1;return 0;}
static int8_t clamp(int16_t v){return v>31?31:v< -31?-31:(int8_t)v;}
static uint16_t dist(uint8_t x,uint8_t y){return (x>px?x-px:px-x)+(y>py?y-py:py-y);}
static void spawn(uint8_t i){uint8_t j,x,y;uint16_t k;for(k=0;k<300;k++){x=rnd()%W;y=rnd()%H;if(open(x,y)&&!busy(x,y)){e[i].x=x;e[i].y=y;e[i].alive=1;e[i].energy=100;e[i].trust=0;e[i].gen=1;for(j=0;j<G;j++)e[i].w[j]=(int8_t)(rnd()%17)-8;return;}}}
static uint8_t brain(Entity *p){int8_t in[8],h[8];int16_t s,best=-32767;uint8_t i,j,k=0,a=4,x,y,t;for(i=0;i<4;i++){x=p->x+dx[i];y=p->y+dy[i];in[i]=-15;if(open(x,y)){t=map[idx(x,y)];in[i]=t==10?20:busy(x,y)?-10:0;}}in[4]=(int8_t)(p->energy>>4)-8;in[5]=clamp((int16_t)px-p->x);in[6]=clamp((int16_t)py-p->y);in[7]=(int8_t)(p->trust>>3)-8;for(i=0;i<8;i++){s=(int16_t)p->w[k++]*4;for(j=0;j<8;j++)s+=(int16_t)p->w[k++]*in[j];h[i]=clamp(s/16);}for(i=0;i<5;i++){s=(int16_t)p->w[k++]*4;for(j=0;j<8;j++)s+=(int16_t)p->w[k++]*h[j];if(s>best){best=s;a=i;}}return a;}
static void step(uint8_t i){Entity *p=&e[i];uint8_t d,x,y,j,k;uint16_t pos;if(!p->alive)return;d=brain(p);if(d<4){x=p->x+dx[d];y=p->y+dy[d];if(open(x,y)&&!busy(x,y)){p->x=x;p->y=y;}}pos=idx(p->x,p->y);if(p->energy)p->energy--;else{p->alive=0;return;}if(map[pos]==10){map[pos]=0;p->energy=p->energy>195?255:p->energy+60;}if(p->energy>=180){for(j=0;j<N&&e[j].alive;j++);if(j<N){for(d=0;d<4;d++){x=p->x+dx[d];y=p->y+dy[d];if(open(x,y)&&!busy(x,y)){e[j]=*p;e[j].x=x;e[j].y=y;e[j].energy=p->energy/2;p->energy-=e[j].energy;e[j].gen++;if(e[j].gen>highest)highest=e[j].gen;births++;for(k=0;k<G;k++)if(rnd()<18)e[j].w[k]=clamp((int16_t)e[j].w[k]+(int8_t)(rnd()%7)-3);break;}}}}}
static void draw(void){uint8_t i,x,y,ox,oy;uint16_t k;
ox=px>9?px-9:0;oy=py>7?py-7:0;
if(ox>W-20)ox=W-20;if(oy>H-15)oy=H-15;
for(y=0;y<15;y++)for(x=0;x<20;x++)image[(uint16_t)y*20+x]=map[idx(x+ox,y+oy)];
for(i=0;i<N;i++)if(e[i].alive&&e[i].x>=ox&&e[i].x<ox+20&&e[i].y>=oy&&e[i].y<oy+15)image[(uint16_t)(e[i].y-oy)*20+e[i].x-ox]=9;
image[(uint16_t)(py-oy)*20+px-ox]=8;
for(y=0;y<15;y++)for(x=0;x<20;x++){k=(uint16_t)y*20+x;if(image[k]!=last[k]){set_bkg_tile_xy(x,y,128+image[k]);last[k]=image[k];}}}
static void init(void){uint16_t k;uint8_t i;memcpy(map,office_layout,sizeof(map));px=1;py=1;for(k=0;k<W*H;k++)if(map[k]==8){px=k%W;py=k/W;map[k]=0;}for(i=0;i<10;i++)spawn(i);}
static void talk_screen(uint8_t i){uint8_t x,y;talking=1;speaker=i;DISPLAY_OFF;
for(y=0;y<18;y++){gotoxy(0,y);printf("                    ");}
set_bkg_data(144,16,npc_portraits[i]);
for(y=0;y<4;y++)for(x=0;x<4;x++)set_bkg_tile_xy(8+x,2+y,144+y*4+x);
gotoxy(0,0);printf("YIPP AFTER DARK");
gotoxy(0,7);printf("%.16s",npc_name[i]);
gotoxy(0,9);printf("%s",npc_line[i]);
gotoxy(0,16);printf("A / B  RETURN");
DISPLAY_ON;}
static void close_talk(void){talking=0;DISPLAY_OFF;memset(last,255,sizeof(last));draw();for(uint8_t y=15;y<18;y++){gotoxy(0,y);printf("                    ");}DISPLAY_ON;}
static uint8_t try_talk(void){uint8_t i;for(i=0;i<NPC_COUNT;i++)if(dist(npc_pos[i]%W,npc_pos[i]/W)<=1){talk_screen(i);return 1;}return 0;}
static void interact(uint8_t feed){uint8_t i;for(i=0;i<N;i++)if(e[i].alive&&dist(e[i].x,e[i].y)<=2){if(feed&&charge>=5){charge-=5;e[i].energy=e[i].energy>195?255:e[i].energy+60;if(e[i].trust<247)e[i].trust+=8;/* Reinforce rest near a friendly player. */e[i].w[108]=clamp((int16_t)e[i].w[108]+1);message_mode=1;}else if(!feed){found=i+1;message_mode=2;}return;}if(feed&&charge>=5&&map[idx(px,py)]==0){map[idx(px,py)]=10;charge-=5;message_mode=3;}else message_mode=0;}
void main(void){uint8_t keys,press,x,y,i;uint16_t pos;DISPLAY_OFF;printf("YIPP AFTER DARK");set_bkg_data(128,15,tiles);memset(last,255,sizeof(last));init();draw();SHOW_BKG;DISPLAY_ON;while(1){wait_vbl_done();frame++;keys=joypad();press=keys&~old;old=keys;if(talking){if(press&(J_A|J_B|J_START))close_talk();continue;}if(press&J_START)paused=!paused;if(!paused){if((frame&7)==0){x=px;y=py;if(keys&J_LEFT)x--;else if(keys&J_RIGHT)x++;else if(keys&J_UP)y--;else if(keys&J_DOWN)y++;if(x<W&&y<H&&map[idx(x,y)]==14){map[idx(x,y)]=11;}if(open(x,y)&&((x==px&&y==py)||!busy(x,y))){px=x;py=y;}}if(press&J_A){if(try_talk())continue;interact(1);}if(press&J_B){if(try_talk())continue;interact(0);}if(press&J_SELECT){message_mode=0;found=0;}step(turn);if(++turn==N)turn=0;if((frame&15)==0){pos=(uint16_t)(rnd()%H)*W+rnd()%W;if(map[pos]==0)map[pos]=10;if(charge<99)charge++;}if((frame&127)==0){for(i=0;i<N;i++)if(e[i].alive)break;if(i==N)spawn(0);}}if((frame&3)==0)draw();if((frame&15)==0){gotoxy(0,15);printf("02:13 GEN:%05u    ",highest);gotoxy(0,16);printf("CHARGE:%02u B:%05u   ",charge,births);gotoxy(0,17);if(paused)printf("PAUSED              ");else if(message_mode==2&&found&&e[found-1].alive)printf("E:%02u TRUST:%03u      ",found,e[found-1].trust);else if(message_mode==1)printf("IT REMEMBERS YOU    ");else if(message_mode==3)printf("SIGNAL PLANTED      ");else printf("A TALK/FEED B SCAN  ");}}}
