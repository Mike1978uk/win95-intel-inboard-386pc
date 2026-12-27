// Replays dock faults against the firmware's own dock check (hub_watch in usb_dock.cpp) on a PC.
//   python extract.py watch.inc && g++ -O1 -static -w dockwatch_test.cpp -o t.exe && t.exe
// extract.py cuts the check out of C:/bs/src; the USB host around it is a stub, so this proves the
// decisions, not the USB driver. Exit code: the number of failed cases.
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdarg>
#include <string>
#define CFG_TUH_DEVICE_MAX 8
#define CFG_TUH_HUB 3
enum{XFER_RESULT_SUCCESS,XFER_RESULT_FAILED};
struct tuh_xfer_t{int result;uint8_t*buffer;};
struct tuh_bus_info_t{uint8_t hub_addr,hub_port;};
union st_u{uint16_t value;struct{uint16_t connection:1,port_enable:1;};};
struct hub_port_status_response_t{st_u status,change;};
static uint32_t T; static uint32_t get_absolute_time(){return T;} static uint32_t to_ms_since_boot(uint32_t t){return t;}
static std::string L; static int resets;
static void dlog(const char*f,...){char b[300];va_list a;va_start(a,f);vsnprintf(b,300,f,a);va_end(a);printf("   [%6u] %s\n",T,b);L+=b;L+="\n";}
static void logmsg(const char*a,const char*b){dlog("%s%s",a,b);}
static bool s_port_here,port=true,eth,silent; static int glitch; static uint8_t unclaimed; static uint16_t mounted;
static bool tuh_mounted(uint8_t a){return mounted>>a&1;}
static const uint8_t H[12]={0,9,0,11,10,10,0,0,0,0,9,10},P[12]={0,1,0,2,2,3,0,0,0,0,4,1};
static bool tuh_bus_info_get(uint8_t a,tuh_bus_info_t*b){b->hub_addr=H[a];b->hub_port=P[a];return true;}
static bool hcd_port_connect_status(int){return port;}
static void hcd_event_device_remove(int,bool){resets++;mounted=0;eth=false;}
static uint32_t back_at; static uint8_t next_unclaimed; static bool next_silent;
extern "C" uint8_t usb_eth_daddr(void){return 1;}
extern "C" bool usb_eth_active(void){return eth;}
extern "C" void usb_enum_fresh(void){}
extern "C" void usb_host_restart(void){back_at=T+3000;}
typedef void(*cb)(tuh_xfer_t*); static cb pend; static uint32_t pend_at; static int pr; static hub_port_status_response_t buf;
static bool hub_port_get_status(uint8_t h,uint8_t p,void*,cb c,int){
 if(pend)return false; pend=c; pend_at=T+(silent?2500:1); pr=silent?1:0;
 int n=h==9?4:h==10?3:2; if(p>n)pr=1; if(glitch&&p==1){glitch--;pr=1;}
 uint16_t v=0x100; for(int a=1;a<12;a++)if(a!=2&&a!=6&&a!=7&&a!=8&&a!=9&&H[a]==h&&P[a]==p)v=0x103; if(h==11&&p==1)v=0x303; buf.status.value=v; return true;}
#include "watch.inc"
static const uint16_t ALL=(1<<1)|(1<<3)|(1<<4)|(1<<5)|(1<<9)|(1<<10)|(1<<11);
static void run(uint32_t ms){for(uint32_t e=T+ms;T<e;T++){ if(back_at&&T>=back_at){back_at=0;mounted=ALL;eth=true;silent=next_silent;unclaimed=next_unclaimed;}
 if(pend&&T>=pend_at){cb c=pend;pend=0;tuh_xfer_t x{pr,(uint8_t*)&buf};c(&x);} hub_watch(T);}}
static void clean(){memset(&hk,0,sizeof hk);hk_tries=0;hk_gone_at=0;hk_asked=false;hk_fresh=true;pend=0;T=1000;port=true;eth=true;silent=false;glitch=0;unclaimed=0;mounted=ALL;resets=0;back_at=0;next_unclaimed=0;next_silent=false;L="";}
static void pull(){port=false;mounted=0;eth=false;run(10000);port=true;mounted=ALL;eth=true;}
static int bad; static void want(const char*n,int r,const char*txt){bool ok=resets==r&&(!txt||L.find(txt)!=std::string::npos);printf("%s  %s: resets %d, wanted %d\n\n",ok?"PASS":"FAIL",n,resets,r);bad+=!ok;}
int main(){
 clean();run(60000);want("start-up, all well",0,0);
 clean();pull();run(60000);want("pull, all back",0,0);
 clean();pull();mounted=(1<<1)|(1<<9)|(1<<10)|(1<<11);silent=true;run(90000);want("pull 4: dock silent, network chip only",1,"does not answer");
 clean();pull();silent=true;run(90000);want("dock silent with every device started",1,"does not answer");
 clean();pull();unclaimed=3;run(60000);want("pull 2: printer port not claimed after a plug-in",1,"never started");
 clean();pull();unclaimed=3;next_unclaimed=3;run(120000);want("printer never claimed: one reset, then the network is left alone",1,"network is in use");
 clean();unclaimed=3;run(60000);want("start-up, printer not claimed: one reset",1,"never started");
 clean();run(20000);unclaimed=3;mounted&=~8;run(3000);mounted|=8;run(60000);want("later, one device drops out, network in use: left alone",0,"network is in use");
 clean();glitch=1;run(60000);want("one bad transfer",0,0);
 clean();silent=true;next_silent=true;run(300000);want("dock stays silent: gives up after two",2,"leaving it");
 printf("%d failed\n",bad);return bad;}
