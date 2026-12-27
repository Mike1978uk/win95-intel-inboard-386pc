import sys
s=open('C:/bs/src/lib/BlueSCSI_platform_RP2MCU/usb_dock.cpp',encoding='utf-8').read()
a=s.index('#define HUB_FIRST '); b=s.index('extern "C" void usb_dock_poll()')
body=s[a:b]
i=body.index('static bool hk_unclaimed'); j=body.index('static bool hk_port_used')
open(sys.argv[1],'w').write(body[:i]+'static bool hk_unclaimed(uint8_t a){return a==unclaimed;}\n'+body[j:])
