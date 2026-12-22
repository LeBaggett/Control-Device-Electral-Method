"""Host test of the bench-only HTTP trim and DAC calculation."""
from pathlib import Path
import subprocess
import tempfile

app=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as directory:
    root=Path(directory)
    (root/'lwip/apps').mkdir(parents=True)
    (root/'lwip/apps/httpd.h').write_text('''
#include <stdint.h>
typedef uint16_t u16_t; typedef uint8_t u8_t; typedef int err_t;
#define ERR_OK 0
#define ERR_VAL -1
''')
    (root/'lwip/pbuf.h').write_text('''
#include <stdint.h>
typedef uint16_t u16_t;
struct pbuf {u16_t tot_len; const char *data;};
u16_t pbuf_copy_partial(const struct pbuf *,void *,u16_t,u16_t);
u8_t pbuf_free(struct pbuf *);
''')
    (root/'test.c').write_text(r'''
#include "source2.h"
#include "lwip/apps/httpd.h"
#include "lwip/pbuf.h"
#include <assert.h>
#include <string.h>
u16_t pbuf_copy_partial(const struct pbuf *p,void *out,u16_t n,u16_t off){memcpy(out,p->data+off,n);return n;}
u8_t pbuf_free(struct pbuf *p){(void)p;return 1;}
uint32_t source2_port_init(void){return 0;}
uint32_t source2_port_write(uint16_t code){(void)code;return 0;}
err_t httpd_post_begin(void *,const char *,const char *,u16_t,int,char *,u16_t,u8_t *);
err_t httpd_post_receive_data(void *,struct pbuf *);
void httpd_post_finished(void *,char *,u16_t);
int main(void){
 char response[64]={0};int connection=1;
 const char header[]=" HTTP/1.1\r\nX-CAIS-Calibration: 1\r\n";
 source2_init(0);assert(source2_get_offset_ua()==0);
 assert(httpd_post_begin(&connection,"/api/source2/calibration","",0,4,response,64,0)==ERR_VAL);
 assert(httpd_post_begin(&connection,"/api/source2/calibration",header,sizeof(header)-1,4,response,64,0)==ERR_OK);
 struct pbuf a={2,"-5"},b={2,"00"};
 assert(httpd_post_receive_data(&connection,&a)==ERR_OK);
 assert(httpd_post_receive_data(&connection,&b)==ERR_OK);
 httpd_post_finished(&connection,response,64);
 assert(!strcmp(response,"/api/source2") && source2_get_offset_ua()==-500);
 assert(source2_code_for_ma(1000)==1364 && source2_code_for_ma(0)==0);
 assert(!source2_set_offset_ua(10001));
 g_source2_debug.enabled=1;assert(!source2_set_offset_ua(0));g_source2_debug.enabled=0;
 assert(httpd_post_begin(&connection,"/api/source2/calibration",header,sizeof(header)-1,3,response,64,0)==ERR_OK);
 struct pbuf bad={3,"abc"};assert(httpd_post_receive_data(&connection,&bad)==ERR_OK);
 httpd_post_finished(&connection,response,64);
 assert(!strcmp(response,"/api/source2/calibration-error") && source2_get_offset_ua()==-500);
 assert(httpd_post_begin(&connection,"/api/source2/calibration",header,sizeof(header)-1,3,response,64,0)==ERR_OK);
 httpd_post_finished(&connection,response,64);assert(source2_get_offset_ua()==-500);
 source2_init(0);assert(source2_get_offset_ua()==0);
 return 0;
}
''')
    executable=root/'test.exe'
    subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-DTHERMA_BENCH_IO=1',
                    '-I'+str(root),'-I'+str(app),str(root/'test.c'),str(app/'source2.c'),
                    str(app/'ui/source2_cal_http.c'),'-o',str(executable)],check=True)
    subprocess.run([str(executable)],check=True)
print('PASS: bench trim, HTTP fragments, validation, busy guard and reset')
