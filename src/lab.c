#include <gb/gb.h>
#include <stdint.h>
#include <stdio.h>
#include <gbdk/console.h>
#include <string.h>

#define N 24
#define W 20
#define H 15
#define GENES 117
#define FOOD 1
#define HAZARD 2
typedef struct { uint8_t x,y,energy,alive; uint16_t generation; int8_t w[GENES]; } Agent;
static Agent a[N];
static uint8_t world[W*H], screen[W*H], previous[W*H];
static uint16_t rng=0x9a71, births, highest;
static uint8_t cx=10,cy=7,mutation=12,paused,turn,oldkeys,frame,selected;
static const int8_t dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
static const uint8_t tiles[]={
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,24,0,60,0,60,0,24,0,0,0,0,0,
129,129,66,66,36,36,24,24,24,24,36,36,66,66,129,129,
0,0,60,60,126,126,219,219,255,255,126,126,36,36,0,0,
255,0,129,0,129,0,129,0,129,0,129,0,129,0,255,0
};
static uint8_t rnd(void){rng^=rng<<7;rng^=rng>>9;rng^=rng<<8;return (uint8_t)rng;}
static uint16_t idx(uint8_t x,uint8_t y){return y*W+x;}
static uint8_t nx(uint8_t x,uint8_t d){return (x+dx[d]+W)%W;}
static uint8_t ny(uint8_t y,uint8_t d){return (y+dy[d]+H)%H;}
static int8_t clamp(int16_t v){if(v>31)return 31;if(v< -31)return -31;return (int8_t)v;}
static uint8_t occupied(uint8_t x,uint8_t y){uint8_t i;for(i=0;i<N;i++)if(a[i].alive&&a[i].x==x&&a[i].y==y)return 1;return 0;}
static void founder(uint8_t i){uint8_t j;a[i].x=rnd()%W;a[i].y=rnd()%H;a[i].energy=100;a[i].alive=1;a[i].generation=1;for(j=0;j<GENES;j++)a[i].w[j]=(int8_t)(rnd()%17)-8;}
static void seed(void){uint8_t i;memset(world,0,sizeof(world));memset(a,0,sizeof(a));for(i=0;i<60;i++)world[rnd()%W+(rnd()%H)*W]=FOOD;for(i=0;i<8;i++)founder(i);highest=1;}
static uint8_t sense(uint8_t x,uint8_t y){uint8_t v=world[idx(x,y)];return v;}
static uint8_t decide(Agent *p){
int8_t in[8],h[8];int16_t sum,best=-32767;uint8_t i,j,k=0,action=0,v;
for(i=0;i<4;i++){v=sense(nx(p->x,i),ny(p->y,i));in[i]=(v==FOOD)?15:(v==HAZARD)?-15:0;}
in[4]=(int8_t)(p->energy>>4)-8;in[5]=(int8_t)(rnd()&15)-8;in[6]=(int8_t)p->x-10;in[7]=(int8_t)p->y-7;
for(i=0;i<8;i++){sum=(int16_t)p->w[k++]*4;for(j=0;j<8;j++)sum+=(int16_t)p->w[k++]*in[j];h[i]=clamp(sum/16);}
for(i=0;i<5;i++){sum=(int16_t)p->w[k++]*4;for(j=0;j<8;j++)sum+=(int16_t)p->w[k++]*h[j];if(sum>best){best=sum;action=i;}}
return action;
}
static void reproduce(uint8_t i){uint8_t j,k,d,x,y;Agent *p=&a[i];for(j=0;j<N;j++)if(!a[j].alive)break;if(j==N)return;
d=rnd()&3;x=nx(p->x,d);y=ny(p->y,d);if(occupied(x,y)||world[idx(x,y)]==HAZARD)return;
a[j]=*p;a[j].x=x;a[j].y=y;a[j].energy=p->energy/2;p->energy-=a[j].energy;a[j].generation++;if(a[j].generation>highest)highest=a[j].generation;births++;
for(k=0;k<GENES;k++)if(rnd()<mutation)a[j].w[k]=clamp((int16_t)a[j].w[k]+(int8_t)(rnd()%7)-3);
}
static void step(uint8_t i){Agent *p=&a[i];uint8_t d,x,y,cost;uint16_t s;if(!p->alive)return;d=decide(p);if(d<4){x=nx(p->x,d);y=ny(p->y,d);if(!occupied(x,y)){p->x=x;p->y=y;}}s=idx(p->x,p->y);cost=d<4?2:1;if(world[s]==HAZARD)cost+=10;if(p->energy<=cost){p->alive=0;return;}p->energy-=cost;if(world[s]==FOOD){world[s]=0;p->energy=p->energy>215?255:p->energy+40;}if(p->energy>=180)reproduce(i);}
static uint8_t population(void){uint8_t i,n=0;for(i=0;i<N;i++)n+=a[i].alive;return n;}
static void draw(void){uint8_t i,x,y;memcpy(screen,world,sizeof(world));for(i=0;i<N;i++)if(a[i].alive)screen[idx(a[i].x,a[i].y)]=3;if(frame&8)screen[idx(cx,cy)]=4;for(y=0;y<H;y++)for(x=0;x<W;x++){if(screen[(uint16_t)y*W+x]!=previous[(uint16_t)y*W+x]){set_bkg_tile_xy(x,y,128+screen[(uint16_t)y*W+x]);previous[(uint16_t)y*W+x]=screen[(uint16_t)y*W+x];}}}
void main(void){uint8_t keys,press,i;DISPLAY_OFF;printf("NAL NEURAL LIFE");set_bkg_data(128,5,tiles);memset(previous,255,sizeof(previous));seed();SHOW_BKG;DISPLAY_ON;
while(1){wait_vbl_done();frame++;keys=joypad();press=keys&~oldkeys;oldkeys=keys;
if(press&J_START)paused=!paused;if(press&J_SELECT){mutation+=8;if(mutation>60)mutation=4;}
if((frame&3)==0){if(keys&J_LEFT)cx=(cx+W-1)%W;if(keys&J_RIGHT)cx=(cx+1)%W;if(keys&J_UP)cy=(cy+H-1)%H;if(keys&J_DOWN)cy=(cy+1)%H;}
if(press&J_A)world[(uint16_t)cy*W+cx]=FOOD;if(press&J_B){i=world[(uint16_t)cy*W+cx];world[(uint16_t)cy*W+cx]=i==HAZARD?0:HAZARD;}
if(!paused){step(turn);turn++;if(turn==N)turn=0;if((frame&15)==0){uint16_t pos=(uint16_t)(rnd()%H)*W+rnd()%W;if(!world[pos])world[pos]=FOOD;}if((frame&63)==0&&!population()){seed();}}
if((frame&3)==0)draw();if((frame&31)==0){gotoxy(0,15);printf("POP:%02u GEN:%05u",population(),highest);gotoxy(0,16);printf("BIRTH:%05u MUT:%02u",births,mutation);gotoxy(0,17);printf(paused?"PAUSED              ":"A FOOD B HAZARD     ");}
}}
