"""Real command policy/codec with a fake DAC, locked and unlocked configurations.
No hardware validation: tests do not model analog offsets or physical isolation.
"""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[2]
harness=r'''
#include "source2.h"
#include "source2_port.h"
#include "bench_config.h"
#include "modbus_slave.h"
#include "modbus_read.h"
#include "hmi_echo.h"
#include <assert.h>
#include <string.h>
static unsigned calls,initializations,fail,last;
uint32_t source2_port_init(void){initializations++;return fail;}
uint32_t source2_port_write(uint16_t code){calls++;last=code;return fail;}
static void crc(uint8_t*q,size_t n){uint16_t c=mb_crc16(q,n);q[n]=(uint8_t)c;q[n+1]=(uint8_t)(c>>8);}
int main(void){
 uint16_t registers[64]={0};uint8_t q[16]={1,6,0,58,4,226},out[133];slave_result_t result;
 source2_init(0);assert(!g_source2_debug.enabled && !g_source2_debug.dac_code);
 assert(source2_code_for_ma(0)==0 && source2_code_for_ma(1000)==1365 && source2_code_for_ma(1750)==2389);
 for(unsigned i=0;i<=1818;i++){
  unsigned code=source2_code_for_ma((uint16_t)i);assert(code*3300U<=2000U*4095U);
  if(i)assert(code>=source2_code_for_ma((uint16_t)(i-1)));
 }
 assert(source2_code_for_ma(1818)==2481);
 assert(source2_write(58,1819,0)==3 && g_source2_debug.requested_ma==0);
 assert(source2_write(59,2,0)==3 && source2_write(57,1,0)==2);
 /* Valid current write, but no implicit enable. FC06 CRC and echo bytes. */
 crc(q,6);assert(mb_slave_handle(q,8,1,registers,64,source2_write,10,out,sizeof(out),&result)==8);
 assert(hmi_is_local_echo(q,8,out,8,10,50));
 assert(!hmi_is_local_echo(q,8,out,8,1000,50)); /* same command, later legitimate retry */
 assert(!hmi_is_local_echo(q,7,out,8,10,50));
 out[3]^=1;assert(!hmi_is_local_echo(q,8,out,8,10,50));out[3]^=1;
 assert(!hmi_is_local_echo(q,0,out,0,10,50));
 assert(result==SLAVE_OK && memcmp(q,out,8)==0 && g_source2_debug.requested_ma==1250 && !g_source2_debug.enabled);
 unsigned before=calls;
 q[4]=0xff;q[5]=0xff;crc(q,6);
 assert(mb_slave_handle(q,8,1,registers,64,source2_write,11,out,sizeof(out),&result)==5 && out[2]==3);
 assert(g_source2_debug.requested_ma==1250 && calls==before);
 q[3]=0;q[4]=0;q[5]=1;crc(q,6);
 assert(mb_slave_handle(q,8,1,registers,64,source2_write,12,out,sizeof(out),&result)==5 && out[2]==2);
 q[3]=59;crc(q,6);q[7]^=1;
 assert(!mb_slave_handle(q,8,1,registers,64,source2_write,13,out,sizeof(out),&result) && result==SLAVE_CRC_ERROR);
 assert(!g_source2_debug.enabled && calls==before);
 q[0]=0;crc(q,6);assert(!mb_slave_handle(q,8,1,registers,64,source2_write,14,out,sizeof(out),&result));
 q[0]=2;crc(q,6);assert(!mb_slave_handle(q,8,1,registers,64,source2_write,15,out,sizeof(out),&result));
 /* FC16 one word succeeds, multiple words rejected without side effects. */
 uint8_t multi[]={1,16,0,58,0,1,2,0x03,0xe8,0,0};crc(multi,9);
 assert(mb_slave_handle(multi,11,1,registers,64,source2_write,16,out,sizeof(out),&result)==8 && result==SLAVE_OK);
 assert(g_source2_debug.requested_ma==1000);
 multi[5]=2;crc(multi,9);
 assert(mb_slave_handle(multi,11,1,registers,64,source2_write,17,out,sizeof(out),&result)==5 && out[2]==3);
 assert(g_source2_debug.requested_ma==1000);
 if(BENCH_SOURCE2_DAC_UNLOCKED){
  assert(initializations==1 && source2_write(59,1,20)==0 && g_source2_debug.enabled && last==1365);
  assert(source2_write(58,1000,21)==0 && g_source2_debug.enabled); /* duplicate retry */
  assert(source2_write(58,1250,22)==0 && !g_source2_debug.enabled && last==0); /* changed setting */
  assert(source2_write(59,1,30)==0);source2_link_seen(100);
  source2_step(5099);assert(g_source2_debug.enabled);
  source2_step(5100);assert(!g_source2_debug.enabled && last==0 && g_source2_debug.last_error==SOURCE2_TIMEOUT);
  source2_link_seen(5200);source2_step(5201);assert(!g_source2_debug.enabled); /* no auto restart */
  assert(source2_write(59,1,0xfffffff0U)==0);source2_step(100);assert(g_source2_debug.enabled);
  source2_step(6000);assert(!g_source2_debug.enabled); /* counter wrap */
  fail=1;assert(source2_write(59,1,7000)==4 && g_source2_debug.state==SOURCE2_FAULT && !g_source2_debug.enabled);
  fail=0;assert(source2_write(59,1,7001)==4); /* latched until init */
  source2_init(0);assert(!g_source2_debug.enabled && !g_source2_debug.requested_ma);
  assert(source2_write(59,1,1)==3); /* no nonzero request */
  fail=1;source2_init(0);assert(g_source2_debug.state==SOURCE2_FAULT && source2_write(59,1,1)==4);
 }else{
  assert(!initializations && !calls && source2_write(59,1,20)==4 && !g_source2_debug.enabled);
  assert(source2_write(59,0,21)==0 && g_source2_debug.state==SOURCE2_LOCKED);
 }
 char json[1024],tiny[2];assert(source2_json(json,sizeof(json))>0);
 assert(strstr(json,"\"current_telemetry\":false"));assert(source2_json(tiny,sizeof(tiny))==-1 && tiny[0]==0);
 assert(source2_json(0,0)==-1);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as td:
 p=Path(td);(p/'test.c').write_text(harness)
 for unlocked in [0,1]:
  exe=p/('test'+str(unlocked)+'.exe')
  subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-DBENCH_SOURCE2_DAC_UNLOCKED='+str(unlocked),'-I'+str(root/'Application'),str(p/'test.c'),str(root/'Application/source2.c'),str(root/'Application/modbus_slave.c'),str(root/'Application/modbus_read.c'),'-o',str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
  print('PASS: source2 unlocked='+str(unlocked)+': DAC ceiling, scaling, CRC, whitelisted FC06/16, no broadcast actuation, retries, timeout, faults and restart')
