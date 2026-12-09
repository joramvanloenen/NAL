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
static uint16_t worker_pos[32],worker_home[32],worker_goal[32];
static uint8_t worker_state[32],worker_wait[32],worker_turn;
/* Shared 3-bit reverse routing field. One worker builds a route at a time. */
static uint8_t route_bits[(W*H*3+7)/8];
static uint8_t route_owner=255,route_phase,route_changed;
static uint16_t route_cursor,route_target;
static uint16_t rng=0x9a71,births,highest=1;
static const int8_t dx[]={0,1,0,-1},dy[]={-1,0,1,0};
static const unsigned char tiles[]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,255,255,129,255,129,255,129,255,129,255,129,255,129,255,255,255,0,0,126,126,126,70,126,126,0,126,126,255,0,129,0,129,255,255,255,129,199,185,215,169,199,185,255,129,255,255,0,129,0,0,60,60,90,102,90,102,90,102,60,60,24,24,0,0,255,255,255,129,255,189,255,165,255,189,255,129,255,255,0,129,24,24,60,36,60,60,24,24,60,60,60,60,36,36,36,36,0,0,126,126,66,126,66,126,66,126,126,126,66,66,0,0,24,24,60,36,60,60,24,24,126,126,60,60,36,36,66,66,0,0,60,60,126,126,126,90,126,126,126,126,90,90,0,0,0,0,0,24,24,60,60,102,24,60,0,24,0,0,0,0,0,0,0,0,255,255,255,129,255,129,255,255,0,0,0,0,0,0,0,0,0,0,255,255,255,0,0,0,0,0,0,0,0,0,126,126,66,126,66,126,126,126,0,66,0,66,0,0,0,0,0,0,255,255,129,255,137,255,255,255,0,0,0,0,126,126,126,70,126,126,70,126,86,86,126,70,126,126,0,0,255,255,255,129,255,189,255,165,231,189,255,189,255,129,255,255,0,0,255,255,0,255,255,255,255,0,255,255,0,255,255,255,127,127,93,119,93,119,93,119,93,119,93,119,93,119,127,127,0,0,0,0,0,0,255,255,255,0,0,0,0,0,0,0,24,16,24,16,24,16,24,16,24,16,24,16,24,16,24,16,0,0,255,255,128,255,128,255,128,255,255,255,128,128,0,0,0,0,255,255,125,255,125,199,125,255,255,255,1,1,0,0,126,126,66,126,66,126,66,126,66,126,66,126,66,126,66,126,66,126,126,126,126,70,126,126,66,126,66,126,126,126,0,0,60,60,126,66,66,126,126,126,60,60,24,24,36,36,0,0,60,60,126,70,126,126,60,60,126,126,66,126,60,60,0,0,0,255,137,118,153,102,0,255,49,206,27,228,0,255,0,255,0,255,126,129,126,129,0,255,239,16,239,16,0,255,255,0,0,255,0,255,0,255,0,195,0,195,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,60,60,60,36,60,36,60,36,60,36,60,36,60,36,60,60,60,60,36,60,36,60,36,60,52,60,36,60,36,60,60,60};
static const unsigned char water_anim[64]={0,255,137,118,153,102,0,255,49,206,27,228,0,255,0,255,0,255,38,217,102,153,0,255,196,59,108,147,0,255,0,255,0,255,152,103,153,102,0,255,19,236,177,78,0,255,0,255,0,255,98,157,102,153,0,255,76,179,198,57,0,255,0,255};
static uint8_t rnd(void){rng^=rng<<7;rng^=rng>>9;rng^=rng<<8;return (uint8_t)rng;}
static uint16_t idx(uint8_t x,uint8_t y){return (uint16_t)y*W+x;}
static uint8_t open(uint8_t x,uint8_t y){uint8_t t;if(x>=W||y>=H)return 0;t=map[idx(x,y)];return t==0||t==8||t==10||t==11||t==17||t==18||t==25||t==28||t==29||t==30||t==31;}
static uint8_t busy(uint8_t x,uint8_t y){uint8_t i;if(x==px&&y==py)return 1;for(i=0;i<NPC_COUNT;i++)if(worker_pos[i]==idx(x,y))return 1;for(i=0;i<N;i++)if(e[i].alive&&e[i].x==x&&e[i].y==y)return 1;return 0;}
static uint8_t walkable(uint16_t p){uint8_t t=map[p];return t==0||t==8||t==10||t==11||t==14||t==17||t==18||t==25||t==28||t==29||t==30;}
static uint16_t gap(uint16_t a,uint16_t b){int16_t x=(int16_t)(a%W)-(b%W),y=(int16_t)(a/W)-(b/W);return (x<0?-x:x)+(y<0?-y:y);}
static uint16_t neighbor(uint16_t p,uint8_t d){uint8_t x=p%W,y=p/W;if((d==0&&!y)||(d==1&&x==W-1)||(d==2&&y==H-1)||(d==3&&!x))return 65535;return idx(x+dx[d],y+dy[d]);}
static uint8_t route_get(uint16_t p){uint16_t bit=p*3,b=bit>>3;uint8_t shift=bit&7;uint16_t v=route_bits[b];if(shift>5)v|=(uint16_t)route_bits[b+1]<<8;return (v>>shift)&7;}
static void route_set(uint16_t p,uint8_t n){uint16_t bit=p*3,b=bit>>3;uint8_t shift=bit&7;uint16_t v=route_bits[b];if(shift>5)v|=(uint16_t)route_bits[b+1]<<8;v=(v&~((uint16_t)7<<shift))|((uint16_t)n<<shift);route_bits[b]=(uint8_t)v;if(shift>5)route_bits[b+1]=(uint8_t)(v>>8);}
/* Reverse flood fill: 0 unvisited, 1..4 direction toward destination, 5 destination.
   Scan incrementally to keep the handheld responsive. */
static uint8_t route_slice(uint16_t source){
uint8_t n,d;uint16_t p,q;uint8_t count=0;
while(count++<48){
p=route_cursor++;n=route_get(p);
if(n){for(d=0;d<4;d++){q=neighbor(p,d);if(q!=65535&&!route_get(q)&&walkable(q)){route_set(q,((d+2)&3)+1);route_changed=1;}}}
if(route_get(source))return 1;
if(route_cursor>=W*H){route_cursor=0;if(!route_changed)return 2;route_changed=0;}
}return 0;}
static uint16_t next_worker(uint8_t i,uint16_t target){uint16_t p=worker_pos[i],q;uint8_t n,j;
if(route_owner!=i||route_target!=target){route_owner=i;route_target=target;route_cursor=0;route_changed=0;route_phase=0;memset(route_bits,0,sizeof(route_bits));route_set(target,5);}
if(!route_phase)route_phase=route_slice(p);
if(route_phase!=1)return p;
n=route_get(p);if(!n||n>4)return p;q=neighbor(p,n-1);
if(q==65535||q==idx(px,py))return p;
for(j=0;j<NPC_COUNT;j++)if(j!=i&&worker_pos[j]==q)return p;
for(j=0;j<N;j++)if(e[j].alive&&idx(e[j].x,e[j].y)==q)return p;
if(map[q]==14)map[q]=11;else if(map[q]==32)map[q]=31;return q;}
static uint16_t coffee_target(uint16_t p){uint16_t k,q,best=65535,score=65535,distance;uint8_t d;for(k=0;k<W*H;k++)if(map[k]==15)for(d=0;d<4;d++){q=neighbor(k,d);if(q!=65535&&walkable(q)){distance=gap(p,q);if(distance<score){score=distance;best=q;}}}return best;}
static void workers_init(void){uint8_t i,j,used;uint16_t k,best,score,distance,p;for(i=0;i<NPC_COUNT;i++){worker_pos[i]=npc_pos[i];worker_home[i]=npc_pos[i];if(map[npc_pos[i]]==6)map[npc_pos[i]]=0;}for(i=0;i<NPC_COUNT;i++){p=worker_pos[i];best=p;score=65535;for(k=0;k<W*H;k++)if(map[k]==25){used=0;for(j=0;j<i;j++)if(worker_home[j]==k)used=1;if(!used){distance=gap(p,k);if(distance<score){score=distance;best=k;}}}worker_home[i]=best;worker_goal[i]=best;worker_state[i]=3;worker_wait[i]=20+(rnd()%80);}}
static void workers_step(void){uint8_t i,j;uint16_t before;
if(!NPC_COUNT)return;
for(j=0;j<NPC_COUNT;j++)if(worker_wait[j])worker_wait[j]--;
if(route_owner!=255)i=route_owner;else{
i=worker_turn;if(++worker_turn>=NPC_COUNT)worker_turn=0;
if(worker_wait[i])return;
}
if(worker_state[i]==0){worker_goal[i]=coffee_target(worker_pos[i]);if(worker_goal[i]==65535){worker_wait[i]=80;route_owner=255;return;}worker_state[i]=1;}
else if(worker_state[i]==2){worker_goal[i]=worker_home[i];worker_state[i]=3;}
if(worker_pos[i]==worker_goal[i]){route_owner=255;if(worker_state[i]==1){worker_state[i]=2;worker_wait[i]=12;}else if(worker_state[i]==3){worker_state[i]=0;worker_wait[i]=40+rnd()%80;}return;}
before=worker_pos[i];worker_pos[i]=next_worker(i,worker_goal[i]);
if(route_phase==2){route_owner=255;worker_state[i]=0;worker_wait[i]=80;}
else if(route_phase==1&&before==worker_pos[i]){route_owner=255;worker_wait[i]=10;}
}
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
for(i=0;i<NPC_COUNT;i++){x=worker_pos[i]%W;y=worker_pos[i]/W;if(x>=ox&&x<ox+20&&y>=oy&&y<oy+15)image[(uint16_t)(y-oy)*20+x-ox]=worker_state[i]==0&&map[worker_pos[i]]==25?26:6;}image[(uint16_t)(py-oy)*20+px-ox]=8;
for(y=0;y<15;y++)for(x=0;x<20;x++){k=(uint16_t)y*20+x;if(image[k]!=last[k]){set_bkg_tile_xy(x,y,128+image[k]);last[k]=image[k];}}}
static void init(void){uint16_t k;uint8_t i;memcpy(map,office_layout,sizeof(map));px=1;py=1;for(k=0;k<W*H;k++)if(map[k]==8){px=k%W;py=k/W;map[k]=0;}
#ifdef OFFICE_LAYERED
px=OFFICE_SPAWN%W;py=OFFICE_SPAWN/W;
#endif
workers_init();for(i=0;i<10;i++)spawn(i);}
static void talk_screen(uint8_t i){uint8_t x,y;talking=1;speaker=i;DISPLAY_OFF;
for(y=0;y<18;y++)for(x=0;x<20;x++)set_bkg_tile_xy(x,y,128);move_bkg(0,0);
set_bkg_data(176,16,npc_portraits[i]);
for(y=0;y<4;y++)for(x=0;x<4;x++)set_bkg_tile_xy(8+x,2+y,176+y*4+x);
gotoxy(0,0);printf("YIPP AFTER DARK");
gotoxy(0,7);printf("%.20s",npc_name[i]);
gotoxy(0,9);printf("%s",npc_line[i]);
gotoxy(0,16);printf("A / B  RETURN");
DISPLAY_ON;}
static void close_talk(void){talking=0;DISPLAY_OFF;memset(last,255,sizeof(last));draw();for(uint8_t y=15;y<18;y++)for(uint8_t x=0;x<20;x++)set_bkg_tile_xy(x,y,128);move_bkg(0,0);DISPLAY_ON;}
static uint8_t try_talk(void){uint8_t i;for(i=0;i<NPC_COUNT;i++)if(dist(worker_pos[i]%W,worker_pos[i]/W)<=1){talk_screen(i);return 1;}return 0;}
static void interact(uint8_t feed){uint8_t i;for(i=0;i<N;i++)if(e[i].alive&&dist(e[i].x,e[i].y)<=2){if(feed&&charge>=5){charge-=5;e[i].energy=e[i].energy>195?255:e[i].energy+60;if(e[i].trust<247)e[i].trust+=8;/* Reinforce rest near a friendly player. */e[i].w[108]=clamp((int16_t)e[i].w[108]+1);message_mode=1;}else if(!feed){found=i+1;message_mode=2;}return;}if(feed&&charge>=5&&map[idx(px,py)]==0){map[idx(px,py)]=10;charge-=5;message_mode=3;}else message_mode=0;}
/* Console wraps at column 20 and scrolls the background on row 17.
   Never write the final column via printf; explicitly clear it instead. */
static void draw_hud(void){
gotoxy(0,15);printf("02:13 GEN:%05u    ",highest);
gotoxy(0,16);printf("CHARGE:%02u B:%05u  ",charge,births);
gotoxy(0,17);
if(paused)printf("PAUSED             ");
else if(message_mode==2&&found&&e[found-1].alive)printf("E:%02u TRUST:%03u     ",found,e[found-1].trust);
else if(message_mode==1)printf("IT REMEMBERS YOU   ");
else if(message_mode==3)printf("SIGNAL PLANTED     ");
else printf("A TALK/FEED B SCAN ");
set_bkg_tile_xy(19,15,128);set_bkg_tile_xy(19,16,128);set_bkg_tile_xy(19,17,128);
}
void main(void){uint8_t keys,press,x,y,i;uint16_t pos;DISPLAY_OFF;printf("YIPP AFTER DARK");set_bkg_data(128,33,tiles);memset(last,255,sizeof(last));init();draw();SHOW_BKG;DISPLAY_ON;while(1){wait_vbl_done();frame++;keys=joypad();press=keys&~old;old=keys;if(talking){if(press&(J_A|J_B|J_START))close_talk();continue;}if(press&J_START)paused=!paused;if(!paused){if((frame&7)==0){x=px;y=py;if(keys&J_LEFT)x--;else if(keys&J_RIGHT)x++;else if(keys&J_UP)y--;else if(keys&J_DOWN)y++;if(x<W&&y<H){if(map[idx(x,y)]==14)map[idx(x,y)]=11;else if(map[idx(x,y)]==32)map[idx(x,y)]=31;}if(open(x,y)&&((x==px&&y==py)||!busy(x,y))){px=x;py=y;}}if(press&J_A){if(try_talk())continue;interact(1);}if(press&J_B){if(try_talk())continue;interact(0);}if(press&J_SELECT){message_mode=0;found=0;}if((frame&3)==0)workers_step();step(turn);if(++turn==N)turn=0;if((frame&15)==0){pos=(uint16_t)(rnd()%H)*W+rnd()%W;if(map[pos]==0)map[pos]=10;if(charge<99)charge++;}if((frame&127)==0){for(i=0;i<N;i++)if(e[i].alive)break;if(i==N)spawn(0);}}if((frame&15)==0)set_bkg_data(155,1,water_anim+((frame>>4)&3)*16);if((frame&3)==0)draw();if((frame&15)==0){draw_hud();}}}
