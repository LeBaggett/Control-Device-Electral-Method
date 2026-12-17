#include "procedure.h"
#include "bench_config.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { IDLE, PREPARE, BASELINE, HEAT, SWITCH, CAPTURE, STABILIZE,
       MEASURE_POINT, REVIEW, FAULT };
enum { NONE, TSP, K_CAL, SENSOR };
enum { START_TSP=1, STOP, START_K, ACCEPT_K, DISCARD_K,
       PREVIEW_SENSOR, ACCEPT_SENSOR, ACK_FAULT, DISCARD_SENSOR };
enum { NO_REPLY, ACCEPTED, BAD_STATE, BAD_PARAMETERS, BAD_SEQUENCE };
enum { EMPTY, RUNNING, COMPLETE, CANCELLED, FAILED, SAVED, DISCARDED };
enum { FORM=64, SEQUENCE=75, STATUS=76, SELECT_SAMPLE=96, FAULT_INPUT=97 };
typedef struct {
    uint32_t time_ms;
    uint16_t vf_mv;
    int16_t temp_tenths;
    uint32_t current_ua;
    uint16_t phase;
} sample_t;
static struct {
    uint16_t form[SEQUENCE-FORM], active[SEQUENCE-FORM];
    uint16_t seq, reply, state, operation, outcome, fault, simulated_fault;
    uint16_t session, count, point, selected, saved_lot;
    uint16_t fit_r2,fit_residual_uv;
    int16_t candidate, saved_k, sensor_offsets[3];
    uint32_t since, started, switched;
    sample_t samples[BENCH_SESSION_SAMPLES];
} p;

static void enter(uint16_t state,uint32_t now)
{
    p.state=state;
    p.since=now;
}

void procedure_init(void)
{
    memset(&p,0,sizeof(p));
}

static void finish(uint16_t outcome,uint32_t now)
{
    p.outcome=outcome;
    enter(outcome==FAILED?FAULT:IDLE,now);
}

static void sample(uint32_t now,uint16_t mv,int16_t temp,uint32_t ua,uint16_t phase)
{
    if(p.count>=BENCH_SESSION_SAMPLES){
        p.fault=16;
        finish(FAILED,now);
        return;
    }
    p.samples[p.count++]=(sample_t){now-p.started,mv,temp,ua,phase};
}

static uint16_t start(uint16_t operation,uint32_t now)
{
    if(p.state!=IDLE)return BAD_STATE;
    if(p.simulated_fault)return BAD_STATE;
    const uint16_t *f=p.form;
    if(operation==TSP){
        int16_t k=(int16_t)f[5];
        if(!k && p.saved_lot==f[1])k=p.saved_k;
        if(!f[1] || (f[2]!=1 && f[2]!=2) || !f[3] || !f[4] ||
           f[4]>BENCH_SIM_MAX_HEAT_S || k>=0 ||
           (f[2]==1 && (f[3]>BENCH_SIM_SOURCE1_MAX_MA || f[3]%BENCH_SIM_SOURCE1_STEP_MA)) ||
           (f[2]==2 && f[3]>BENCH_SOURCE2_MAX_MA))return BAD_PARAMETERS;
        memcpy(p.active,f,sizeof(p.active));
        p.active[5]=(uint16_t)k;
    }else if(operation==K_CAL){
        if(!f[1] || (int16_t)f[6]<BENCH_SIM_CAL_MIN_TENTHS ||
           (int16_t)f[7]>BENCH_SIM_CAL_MAX_TENTHS || f[8]==0 ||
           (int16_t)f[7]<=(int16_t)f[6])return BAD_PARAMETERS;
        unsigned span=(unsigned)((int16_t)f[7]-(int16_t)f[6]);
        if(span%f[8] || span/f[8]+1U<3U || span/f[8]+1U>BENCH_SIM_MAX_POINTS)
            return BAD_PARAMETERS;
        memcpy(p.active,f,sizeof(p.active));
    }else{
        if(f[9]<1 || f[9]>3 || (int16_t)f[10]<BENCH_SIM_CAL_MIN_TENTHS ||
           (int16_t)f[10]>BENCH_SIM_CAL_MAX_TENTHS)return BAD_PARAMETERS;
        memcpy(p.active,f,sizeof(p.active));
    }
    p.operation=operation;
    p.outcome=RUNNING;
    ++p.session;
    p.count=p.point=p.fault=p.selected=0;
    p.fit_r2=p.fit_residual_uv=0;
    p.candidate=0;
    p.started=now;
    enter(PREPARE,now);
    return ACCEPTED;
}

static uint16_t command(uint16_t cmd,uint32_t now)
{
    switch(cmd){
    case START_TSP: return start(TSP,now);
    case START_K: return start(K_CAL,now);
    case PREVIEW_SENSOR: return start(SENSOR,now);
    case STOP:
        if(p.state!=IDLE && p.state!=FAULT)finish(CANCELLED,now);
        return ACCEPTED;
    case ACCEPT_K:
        if(p.state!=REVIEW || p.operation!=K_CAL)return BAD_STATE;
        p.saved_lot=p.active[1];
        p.saved_k=p.candidate;
        finish(SAVED,now);
        return ACCEPTED;
    case ACCEPT_SENSOR:
        if(p.state!=REVIEW || p.operation!=SENSOR)return BAD_STATE;
        p.sensor_offsets[p.active[9]-1]=p.candidate;
        finish(SAVED,now);
        return ACCEPTED;
    case DISCARD_K:
    case DISCARD_SENSOR:
        if(p.state!=REVIEW || p.operation!=(cmd==DISCARD_K?K_CAL:SENSOR))
            return BAD_STATE;
        finish(DISCARDED,now);
        return ACCEPTED;
    case ACK_FAULT:
        if(p.state!=FAULT || p.simulated_fault)return BAD_STATE;
        enter(IDLE,now);
        return ACCEPTED;
    default: return BAD_PARAMETERS;
    }
}

uint8_t procedure_write(uint16_t address,uint16_t value,uint32_t now)
{
    if(address>=FORM && address<SEQUENCE){
        p.form[address-FORM]=value;
        return 0;
    }
    if(address==SEQUENCE){
        if(value==p.seq)return 0;
        if(value!=(uint16_t)(p.seq+1U))return BAD_SEQUENCE;
        p.seq=value;
        p.reply=command(p.form[0],now);
        return 0;
    }
    if(address==SELECT_SAMPLE){p.selected=value;return 0;}
    if(address==FAULT_INPUT){
        if(value>4)return 3;
        p.simulated_fault=value;
        return 0;
    }
    return 2;
}

static void fit_calibration(uint32_t now)
{
    float sx=0,sy=0,sxx=0,sxy=0;
    for(unsigned i=0;i<p.count;i++){
        float x=p.samples[i].temp_tenths/10.0f,y=p.samples[i].vf_mv;
        sx+=x;sy+=y;sxx+=x*x;sxy+=x*y;
    }
    float den=p.count*sxx-sx*sx;
    float slope=den>0?(p.count*sxy-sx*sy)/den:0;
    float k=slope<0?1000.0f/slope:0;
    if(!isfinite(k) || k<-32768.0f || k>-1.0f){
        p.fault=17;
        finish(FAILED,now);
        return;
    }
    float intercept=(sy-slope*sx)/p.count;
    float sse=0,sst=0,peak=0;
    for(unsigned i=0;i<p.count;i++){
        float y=p.samples[i].vf_mv;
        float residual=y-(intercept+slope*p.samples[i].temp_tenths/10.0f);
        float centered=y-sy/p.count;
        sse+=residual*residual;
        sst+=centered*centered;
        if(fabsf(residual)>peak)peak=fabsf(residual);
    }
    float quality=sst>0?1.0f-sse/sst:0;
    p.fit_r2=quality>0?(uint16_t)(10000.0f*quality+0.5f):0;
    p.fit_residual_uv=(uint16_t)(peak*1000.0f+0.5f);
    p.candidate=(int16_t)(k-0.5f);
    enter(REVIEW,now);
}

void procedure_step(uint32_t now)
{
    /* Bench plant model. Session progression never depends on a link or UI poll. */
    if(p.state==IDLE || p.state==FAULT)return;
    if(p.state!=REVIEW && p.simulated_fault){
        p.fault=p.simulated_fault;
        finish(FAILED,now);
        return;
    }
    uint32_t age=now-p.since;
    switch(p.state){
    case PREPARE:
        if(age<BENCH_SIM_SETTLE_MS)return;
        if(p.operation==SENSOR){
            p.candidate=(int16_t)p.active[10]-BENCH_SIM_AMBIENT_TENTHS;
            enter(REVIEW,now);
        }else enter(p.operation==TSP?BASELINE:STABILIZE,now);
        break;
    case BASELINE:
        sample(now,600,BENCH_SIM_AMBIENT_TENTHS,BENCH_SIM_MEASURE_UA,1);
        if(p.state!=FAULT)enter(HEAT,now);
        break;
    case HEAT:
        if(age<(uint32_t)p.active[4]*1000U)return;
        sample(now,0,BENCH_SIM_AMBIENT_TENTHS+200,(uint32_t)p.active[3]*1000U,2);
        p.switched=now;
        if(p.state!=FAULT)enter(SWITCH,now);
        break;
    case SWITCH:
        if(age>=BENCH_SIM_SETTLE_MS)enter(CAPTURE,now);
        break;
    case CAPTURE:
        if(p.count>2 && age<BENCH_SIM_CAPTURE_INTERVAL_MS)return;
        sample(now,(uint16_t)(560U+p.count),BENCH_SIM_AMBIENT_TENTHS,
               BENCH_SIM_MEASURE_UA,1);
        if(p.state==FAULT)return;
        if(p.count==BENCH_SESSION_SAMPLES)finish(COMPLETE,now);
        else p.since=now;
        break;
    case STABILIZE:
        if(age>=BENCH_SIM_SETTLE_MS)enter(MEASURE_POINT,now);
        break;
    case MEASURE_POINT:{
        int16_t t=(int16_t)((int16_t)p.active[6]+p.point*p.active[8]);
        sample(now,(uint16_t)(650-t/5),t,BENCH_SIM_MEASURE_UA,1);
        if(p.state==FAULT)return;
        ++p.point;
        if(t==(int16_t)p.active[7])fit_calibration(now);
        else enter(STABILIZE,now);
        break;
    }
    default: break;
    }
}

void procedure_snapshot(uint16_t *r)
{
    memcpy(&r[FORM],p.form,sizeof(p.form));
    r[SEQUENCE]=p.seq;
    r[STATUS]=p.reply;r[77]=p.state;r[78]=p.operation;r[79]=p.outcome;
    r[80]=p.fault;r[81]=p.session;r[82]=p.count;r[83]=p.point;
    r[84]=(uint16_t)p.candidate;r[85]=1;r[86]=p.saved_lot;r[87]=(uint16_t)p.saved_k;
    if(p.selected<p.count){
        const sample_t *s=&p.samples[p.selected];
        r[88]=(uint16_t)s->time_ms;r[89]=(uint16_t)(s->time_ms>>16);
        r[90]=s->vf_mv;r[91]=(uint16_t)s->temp_tenths;
        r[92]=(uint16_t)s->current_ua;r[93]=(uint16_t)(s->current_ua>>16);
        r[94]=s->phase;r[95]=1;
    }
    r[SELECT_SAMPLE]=p.selected;r[FAULT_INPUT]=p.simulated_fault;
    r[98]=p.fit_r2;r[99]=p.fit_residual_uv;
    if(p.operation==TSP && p.count>=2){
        uint32_t elapsed=p.switched-p.started;
        r[100]=(uint16_t)elapsed;r[101]=(uint16_t)(elapsed>>16);
    }
}

int procedure_json(char *out,size_t capacity)
{
    int n=snprintf(out,capacity,
        "{\"simulated\":true,\"session\":%u,\"state\":%u,\"operation\":%u,"
        "\"outcome\":%u,\"fault\":%u,\"samples\":%u,\"k_candidate\":%d,"
        "\"seq\":%u,\"reply\":%u,\"switch_elapsed_ms\":%lu}",
        p.session,p.state,p.operation,p.outcome,p.fault,p.count,p.candidate,
        p.seq,p.reply,(unsigned long)(p.operation==TSP && p.count>=2?p.switched-p.started:0));
    return n>=0 && (size_t)n<capacity?n:-1;
}

int procedure_csv(char *out,size_t capacity)
{
    int length=snprintf(out,capacity,
        "session,lot,mode,simulated,k_c_per_v,elapsed_ms,phase,vf_mv,temp_tenths,current_ua\n");
    if(length<0 || (size_t)length>=capacity)return -1;
    for(unsigned i=0;i<p.count;i++){
        const sample_t *s=&p.samples[i];
        size_t remaining=capacity-(size_t)length;
        int n=snprintf(out+length,remaining,"%u,%u,%u,1,%d,%lu,%u,%u,%d,%lu\n",
            p.session,p.active[1],p.operation,p.operation==TSP?(int16_t)p.active[5]:0,
            (unsigned long)s->time_ms,s->phase,s->vf_mv,
            s->temp_tenths,(unsigned long)s->current_ua);
        if(n<0 || (size_t)n>=remaining)return -1;
        length+=n;
    }
    return length;
}
