#include "lwip/apps/fs.h"
#include "lwip/mem.h"
#include "bench_diag.h"
#include "n1040.h"
#include "hmi_service.h"
#include "adc_service.h"
#include "source2.h"
#include "procedure.h"
#ifdef THERMA_PRODUCTION
#include "mvp_analyzer_http.h"
#else
#include "index_html.h"
#include "analyzer_http.h"
#endif
#include <stdio.h>
#include <string.h>
int fs_open_custom(struct fs_file *file,const char *name) {
 memset(file,0,sizeof(*file));
#ifdef THERMA_PRODUCTION
 static const char catalog[] =
     "HTTP/1.0 200 OK\r\nContent-Type: application/json\r\n"
     "Cache-Control: no-store\r\nConnection: close\r\nContent-Length: 14\r\n\r\n"
     "{\"reports\":[]}";
 if(strcmp(name,"/")==0 || strcmp(name,"/index.html")==0 || strcmp(name,"/analyzer")==0){
  file->data=(const char *)mvp_analyzer_http;file->len=sizeof(mvp_analyzer_http);
 }else if(strcmp(name,"/api/reports")==0){
  file->data=catalog;file->len=sizeof(catalog)-1;
 }else return 0;
#else
 if(strcmp(name,"/index.html")==0 || strcmp(name,"/")==0) {
  g_bench_debug.http_requests++;
  file->data=(const char *)bench_index_http;file->len=sizeof(bench_index_http);
 } else if(strcmp(name,"/analyzer")==0) {
  g_bench_debug.http_requests++;
  file->data=(const char *)bench_analyzer_http;file->len=sizeof(bench_analyzer_http);
 } else if(strcmp(name,"/api/reports")==0) {
  g_bench_debug.http_requests++;
  file->data=(const char *)bench_reports_http;file->len=sizeof(bench_reports_http);
 } else if(strcmp(name,BENCH_REPORT_DEMO_PATH)==0) {
  g_bench_debug.http_requests++;
  file->data=(const char *)bench_report_demo_http;file->len=sizeof(bench_report_demo_http);
 } else if((strcmp(name,"/api/status")==0 || strcmp(name,"/api/n1040")==0 || strcmp(name,"/api/hmi")==0 || strcmp(name,"/api/adc")==0 || strcmp(name,"/api/source2")==0 || strcmp(name,"/api/current")==0 || strcmp(name,"/api/session")==0 || strcmp(name,"/api/session.csv")==0)) {
  g_bench_debug.http_requests++;
  const int csv=strcmp(name,"/api/session.csv")==0;
  char body[2560];int length=csv?procedure_csv(body,sizeof(body)):strcmp(name,"/api/session")==0?procedure_json(body,sizeof(body)):strcmp(name,"/api/current")==0?adc_current_json(body,sizeof(body)):strcmp(name,"/api/source2")==0?source2_json(body,sizeof(body)):strcmp(name,"/api/adc")==0?adc_json(body,sizeof(body)):strcmp(name,"/api/n1040")==0?n1040_json(body,sizeof(body)):(strcmp(name,"/api/hmi")==0?hmi_json(body,sizeof(body)):bench_diag_json(body,sizeof(body)));
  if(length<0)return 0;
  char *data=mem_malloc(3072);
  if(!data){g_bench_debug.http_alloc_failures++;return 0;}
  int n=snprintf(data,3072,"HTTP/1.0 200 OK\r\nContent-Type: %s\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: %d\r\n\r\n%s",csv?"text/csv":"application/json",length,body);
  if(n<0 || n>=3072){mem_free(data);return 0;}
  file->data=data;file->len=n;file->pextension=data;
 } else return 0;
#endif
 file->index=file->len;file->flags=FS_FILE_FLAGS_HEADER_INCLUDED;
 return 1;
}
void fs_close_custom(struct fs_file *file) {
 if(file->pextension)mem_free(file->pextension);
 file->pextension=0;
}
