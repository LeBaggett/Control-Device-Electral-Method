/* Bench-only command trim. No output is enabled by this endpoint. */
#ifdef THERMA_BENCH_IO
#include "source2.h"
#include "lwip/apps/httpd.h"
#include "lwip/pbuf.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static struct {
    void *connection;
    unsigned expected, received;
    char body[7];
    int invalid;
} trim;

static int has_trim_header(const char *data, unsigned length)
{
    static const char header[]="x-cais-calibration: 1";
    for(unsigned i=0;i+sizeof(header)-1U+2U<=length;i++){
        if(i<2U || data[i-2U]!='\r' || data[i-1U]!='\n')continue;
        unsigned j=0;
        for(;j<sizeof(header)-1U;j++){
            char c=data[i+j];
            if(c>='A' && c<='Z')c=(char)(c-'A'+'a');
            if(c!=header[j])break;
        }
        if(j==sizeof(header)-1U && (data[i+j]=='\0' ||
           (data[i+j]=='\r' && data[i+j+1U]=='\n')))return 1;
    }
    return 0;
}

err_t httpd_post_begin(void *connection,const char *uri,const char *request,
                       u16_t request_len,int content_len,char *response,
                       u16_t response_len,u8_t *auto_window)
{
    (void)response;(void)response_len;(void)auto_window;
    if(!connection || trim.connection || strcmp(uri,"/api/source2/calibration") ||
       content_len<1 || content_len>6 || !has_trim_header(request,request_len))return ERR_VAL;
    memset(&trim,0,sizeof(trim));
    trim.connection=connection;trim.expected=(unsigned)content_len;
    return ERR_OK;
}

err_t httpd_post_receive_data(void *connection,struct pbuf *p)
{
    err_t result=ERR_VAL;
    if(connection==trim.connection && p && p->tot_len<=trim.expected-trim.received){
        const unsigned n=p->tot_len;
        if(pbuf_copy_partial(p,trim.body+trim.received,(u16_t)n,0)==n){
            trim.received+=n;result=ERR_OK;
        }
    }
    if(result!=ERR_OK && connection==trim.connection)trim.invalid=1;
    if(p)pbuf_free(p);
    return result;
}

static int parse_offset(int32_t *value)
{
    unsigned i=0;int sign=1;int32_t n=0;
    if(trim.body[0]=='-' || trim.body[0]=='+'){
        sign=trim.body[0]=='-'?-1:1;i++;
    }
    if(i==trim.received)return 0;
    for(;i<trim.received;i++){
        if(trim.body[i]<'0' || trim.body[i]>'9')return 0;
        n=n*10+(trim.body[i]-'0');
    }
    *value=sign*n;return 1;
}

void httpd_post_finished(void *connection,char *response,u16_t length)
{
    int32_t value=0;
    const int ok=connection==trim.connection && !trim.invalid &&
        trim.received==trim.expected && parse_offset(&value) && source2_set_offset_ua(value);
    if(connection==trim.connection)memset(&trim,0,sizeof(trim));
    if(length)snprintf(response,length,"%s",ok?"/api/source2":"/api/source2/calibration-error");
}
#endif
