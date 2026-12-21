#include "procedure.h"
#include "hmi_register_map.h"
#include "bench_config.h"
#ifdef THERMA_PRODUCTION
#include "n1040.h"
#include "adc_service.h"
#include "mvp_sources.h"
#include "mvp_tsp_switch.h"
#include "source2.h"
#include "lot_qualification.h"
#include "oven_link.h"
#endif
#include <stdbool.h>
#include <stdarg.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { IDLE, PREPARE, BASELINE, HEAT, SWITCH, CAPTURE, STABILIZE,
       MEASURE_POINT, REVIEW, FAULT, SELECT_SOURCE, WAIT_RELAY };
enum { NONE, TSP, K_CAL, SENSOR };
enum { START_TSP=1, STOP, START_K, ACCEPT_K, DISCARD_K,
       PREVIEW_SENSOR, ACCEPT_SENSOR, ACK_FAULT, DISCARD_SENSOR };
enum { NO_REPLY, ACCEPTED, BAD_STATE, BAD_PARAMETERS };
enum { EMPTY, RUNNING, COMPLETE, CANCELLED, FAILED, SAVED, DISCARDED };
typedef struct {
    uint32_t time_ms;
    uint16_t vf_mv;
    int16_t temp_tenths;
    uint32_t current_ua;
    uint16_t phase;
#ifdef THERMA_PRODUCTION
    bool current_valid;
    int16_t novus_tenths[3];
    uint8_t novus_valid;
#endif
} sample_t;
static struct {
    uint16_t form[HMI_REG_SEQUENCE-HMI_REG_COMMAND], active[HMI_REG_SEQUENCE-HMI_REG_COMMAND];
    uint16_t seq, reply, state, operation, outcome, fault, simulated_fault;
    uint16_t session, count, point, selected, saved_lot;
    uint16_t fit_r2,fit_residual_uv;
    int16_t configured_limit,active_limit;
    uint16_t selected_source,relay_on,mosfet_heat;
    int16_t candidate, saved_k, sensor_offsets[3];
    uint32_t since, started, switched;
#ifdef THERMA_PRODUCTION
    uint32_t baseline_block, oven_started;
#endif
    sample_t samples[BENCH_SESSION_SAMPLES];
} p;

#ifdef THERMA_PRODUCTION
/* Immutable handoff, separate from the live session and its sample selector. */
static struct {
    bool pending;
    uint16_t session, last_ack, lot, source, heat_ma, heat_s, count, selected;
    int16_t k, limit;
    sample_t samples[BENCH_SESSION_SAMPLES];
} archive;

static lot_qualification_t qualification;
static uint16_t configured_pn, configured_dut, active_pn, active_dut, active_cal_target;
static double candidate_unrounded;

enum { LOT_DB_HEADER_WORDS=4, LOT_DB_WORDS_PER_DUT=3 };
_Static_assert(HMI_REG_LOT_DB_END-HMI_REG_LOT_DB_FIRST_DUT ==
               MVP_K_REQUIRED_DUTS*LOT_DB_WORDS_PER_DUT,"Lot DB map size");

static uint16_t lot_db_word(const uint8_t *data,unsigned i)
{
    return (uint16_t)(((uint16_t)data[2U*i]<<8)|data[2U*i+1U]);
}

static int32_t lot_db_k(double k)
{
    return (int32_t)lround(k*1000.0);
}

uint8_t procedure_lot_db_load(const uint8_t *words,size_t count)
{
    if(p.state!=IDLE)return 4;
    if(!words || count<LOT_DB_HEADER_WORDS)return 3;
    const uint16_t lot=lot_db_word(words,0), pn=lot_db_word(words,1);
    const uint16_t target=lot_db_word(words,2), total=lot_db_word(words,3);
    if(!lot || lot!=p.form[HMI_REG_LOT-HMI_REG_COMMAND] ||
       !pn || pn!=configured_pn || target!=(uint16_t)p.configured_limit ||
       !lot_plan_points(target) || total>MVP_K_REQUIRED_DUTS ||
       count!=(size_t)LOT_DB_HEADER_WORDS+(size_t)total*LOT_DB_WORDS_PER_DUT)return 3;
    lot_qualification_t loaded={.lot=lot,.partnumber=pn,.target=target};
    for(unsigned i=0;i<total;i++){
        const unsigned base=LOT_DB_HEADER_WORDS+i*LOT_DB_WORDS_PER_DUT;
        const uint32_t bits=(uint32_t)lot_db_word(words,base+1U) |
                            ((uint32_t)lot_db_word(words,base+2U)<<16);
        /* The accepted K range is strictly negative, in milli-°C/V. */
        if(!(bits&UINT32_C(0x80000000)))return 3;
        const int64_t scaled=(int64_t)bits-INT64_C(4294967296);
        if(!lot_accept(&loaded,lot,pn,target,lot_db_word(words,base),
                       (double)scaled/1000.0))return 3;
    }
    /* A delayed database response must not roll back an accepted DUT. */
    if(lot_matches(&qualification,lot,pn,target)){
        for(unsigned i=0;i<qualification.count;i++){
            unsigned j=0;
            while(j<loaded.count && loaded.dut[j]!=qualification.dut[i])++j;
            if(j==loaded.count || lot_db_k(loaded.k[j])!=lot_db_k(qualification.k[i]))
                return 3;
        }
    }
    qualification=loaded;
    return 0;
}

static void lot_db_snapshot(uint16_t *r)
{
    if(!lot_matches(&qualification,p.form[HMI_REG_LOT-HMI_REG_COMMAND],
                    configured_pn,(uint16_t)p.configured_limit) ||
       !qualification.lot)return;
    r[HMI_REG_LOT_DB_LOT]=qualification.lot;
    r[HMI_REG_LOT_DB_PN]=qualification.partnumber;
    r[HMI_REG_LOT_DB_TARGET]=qualification.target;
    r[HMI_REG_LOT_DB_COUNT]=(uint16_t)qualification.count;
    for(unsigned i=0;i<qualification.count;i++){
        const unsigned base=HMI_REG_LOT_DB_FIRST_DUT+i*LOT_DB_WORDS_PER_DUT;
        const uint32_t bits=(uint32_t)lot_db_k(qualification.k[i]);
        r[base]=qualification.dut[i];
        r[base+1U]=(uint16_t)bits;
        r[base+2U]=(uint16_t)(bits>>16);
    }
}

static void archive_complete(void)
{
    archive.session=p.session;
    archive.lot=p.active[HMI_REG_LOT-HMI_REG_COMMAND];
    archive.source=p.active[HMI_REG_SOURCE-HMI_REG_COMMAND];
    archive.heat_ma=p.active[HMI_REG_CURRENT_MA-HMI_REG_COMMAND];
    archive.heat_s=p.active[HMI_REG_HEAT_S-HMI_REG_COMMAND];
    archive.k=(int16_t)p.active[HMI_REG_K-HMI_REG_COMMAND];
    archive.limit=p.active_limit;
    archive.count=p.count;
    archive.selected=0;
    memcpy(archive.samples,p.samples,p.count*sizeof(p.samples[0]));
    archive.pending=true;
}

uint16_t procedure_report_id(void)
{
    return archive.count?archive.session:0U;
}

static bool report_append(char **out,size_t *remaining,const char *format,...)
{
    va_list args;
    va_start(args,format);
    const int n=vsnprintf(*out,*remaining,format,args);
    va_end(args);
    if(n<0 || (size_t)n>=*remaining)return false;
    *out+=n;
    *remaining-=(size_t)n;
    return true;
}

int procedure_report_catalog(char *out,size_t capacity)
{
    char *cursor=out;
    if(!archive.count)
        return report_append(&cursor,&capacity,"{\"reports\":[]}")?(int)(cursor-out):-1;
    return report_append(&cursor,&capacity,
        "{\"reports\":[{\"session_id\":%u,\"lot_id\":%u,\"status\":\"completed\","
        "\"simulated\":false,\"storage\":\"ram\"}]}",
        (unsigned)archive.session,(unsigned)archive.lot)?(int)(cursor-out):-1;
}

int procedure_report_detail(char *out,size_t capacity)
{
    if(archive.count<3U)return -1;
    char *cursor=out;
    if(!report_append(&cursor,&capacity,
        "{\"session_id\":%u,\"lot_id\":%u,\"status\":\"completed\","
        "\"simulated\":false,\"storage\":\"ram\",\"mode\":1,\"k_c_per_v\":%d,"
        "\"conditions\":{\"temperature_role\":\"case\",\"source\":%u,"
        "\"heating_set_ua\":%lu,\"heat_requested_ms\":%lu,"
        "\"heating_voltage_mv\":%u,\"delay_first_us\":%u},\"samples\":[",
        (unsigned)archive.session,(unsigned)archive.lot,(int)archive.k,
        (unsigned)archive.source,(unsigned long)archive.heat_ma*1000UL,
        (unsigned long)archive.heat_s*1000UL,(unsigned)archive.samples[1].vf_mv,
        BENCH_TSP_FIRST_VF_DELAY_US))return -1;
    for(unsigned i=0;i<archive.count;i++){
        const sample_t *point=&archive.samples[i];
        char vf[8]="null",current[12]="null";
        char temps[3][8]={"null","null","null"};
        for(unsigned channel=0;channel<3U;channel++){
            if(point->novus_valid & (1U<<channel))
                (void)snprintf(temps[channel],sizeof(temps[channel]),"%d",
                               (int)point->novus_tenths[channel]);
        }
        if(point->phase==1U)(void)snprintf(vf,sizeof(vf),"%u",(unsigned)point->vf_mv);
        if(point->current_valid)
            (void)snprintf(current,sizeof(current),"%lu",(unsigned long)point->current_ua);
        if(!report_append(&cursor,&capacity,
            "%s{\"elapsed_ms\":%lu,\"phase\":%u,\"vf_mv\":%s,"
            "\"temp_tenths\":%d,\"current_ua\":%s,\"novus_tenths\":[%s,%s,%s]%s}",
            i?",":"",(unsigned long)point->time_ms,(unsigned)point->phase,
            vf,(int)point->temp_tenths,current,temps[0],temps[1],temps[2],i==2U?",\"point\":\"HOT\"":""))return -1;
    }
    return report_append(&cursor,&capacity,"]}")?(int)(cursor-out):-1;
}

static void archive_snapshot(uint16_t *r)
{
    r[HMI_REG_ARCHIVE_ACK]=archive.last_ack;
    if(!archive.pending)return;
    r[HMI_REG_ARCHIVE_PENDING]=1;
    r[HMI_REG_ARCHIVE_SESSION]=archive.session;
    r[HMI_REG_ARCHIVE_LOT]=archive.lot;
    r[HMI_REG_ARCHIVE_SOURCE]=archive.source;
    r[HMI_REG_ARCHIVE_HEAT_MA]=archive.heat_ma;
    r[HMI_REG_ARCHIVE_HEAT_S]=archive.heat_s;
    r[HMI_REG_ARCHIVE_K]=(uint16_t)archive.k;
    r[HMI_REG_ARCHIVE_LIMIT]=(uint16_t)archive.limit;
    r[HMI_REG_ARCHIVE_COUNT]=archive.count;
    r[HMI_REG_ARCHIVE_INDEX]=archive.selected;
    r[HMI_REG_ARCHIVE_DELAY_US]=BENCH_TSP_FIRST_VF_DELAY_US;
    r[HMI_REG_ARCHIVE_PERIOD_US]=MVP_TSP_PERIOD_US;
    const sample_t *sample=&archive.samples[archive.selected];
    r[HMI_REG_ARCHIVE_TIME_LO]=(uint16_t)sample->time_ms;
    r[HMI_REG_ARCHIVE_TIME_HI]=(uint16_t)(sample->time_ms>>16);
    r[HMI_REG_ARCHIVE_VF]=sample->vf_mv;
    r[HMI_REG_ARCHIVE_CASE_TEMP]=(uint16_t)sample->temp_tenths;
    r[HMI_REG_ARCHIVE_CURRENT_LO]=(uint16_t)sample->current_ua;
    r[HMI_REG_ARCHIVE_CURRENT_HI]=(uint16_t)(sample->current_ua>>16);
    r[HMI_REG_ARCHIVE_PHASE]=sample->phase;
    r[HMI_REG_ARCHIVE_NOVUS_VALID]=sample->novus_valid;
    for(unsigned i=0;i<3U;i++)
        r[HMI_REG_ARCHIVE_NOVUS_1_TEMP+i]=(uint16_t)sample->novus_tenths[i];
    /* Bit 0: sample available. Bit 1: current available. Bit 2: first hot Vf. */
    r[HMI_REG_ARCHIVE_FLAGS]=(uint16_t)(1U | (sample->current_valid?2U:0U) |
                                      (archive.selected==2U?4U:0U));
}
#endif

static void enter(uint16_t state,uint32_t now)
{
    p.state=state;
    p.since=now;
}

void procedure_init(void)
{
    memset(&p,0,sizeof(p));
#ifdef THERMA_PRODUCTION
    memset(&archive,0,sizeof(archive));
    memset(&qualification,0,sizeof(qualification));
    configured_pn=configured_dut=active_pn=active_dut=active_cal_target=0;
#endif
}

static void finish(uint16_t outcome,uint32_t now)
{
#ifdef THERMA_PRODUCTION
    if(p.operation==K_CAL)oven_cancel();
    if(p.operation==TSP || p.operation==K_CAL){
        const bool adc_ok=mvp_tsp_switch_stop();
        const bool dac_ok=source2_session_stop();
        if(!adc_ok || !dac_ok){
            p.fault=adc_ok?22U:20U;
            outcome=FAILED;
        }
    }
#endif
    p.mosfet_heat=0;
    p.relay_on=0;
#ifdef THERMA_PRODUCTION
    if(outcome==COMPLETE && p.operation==TSP)archive_complete();
#endif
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
    p.samples[p.count++]=(sample_t){.time_ms=now-p.started,.vf_mv=mv,
        .temp_tenths=temp,.current_ua=ua,.phase=phase};
}

#ifdef THERMA_PRODUCTION
static bool read_novus_celsius(unsigned address,uint32_t now,int32_t *pv)
{
    for(unsigned i=0;i<g_n1040_debug.count && i<N1040_MAX_NODES;i++){
        const n1040_node_t node=g_n1040_debug.node[i];
        if(node.address!=address)continue;
        if(!node.valid || !node.online || !node.pv_seen || !node.status_seen ||
           node.unit_fahrenheit || now-node.last_pv_ms>MVP_SENSOR_PV_MAX_AGE_MS ||
           now-node.last_status_ms>MVP_SENSOR_STATUS_MAX_AGE_MS)return false;
        *pv=node.pv_tenths;
        return true;
    }
    return false;
}

static int sensor_offset(unsigned channel,int16_t reference,uint32_t now,int16_t *offset)
{
    int32_t pv;
    if(!read_novus_celsius(247U-channel,now,&pv))return 0;
    const int32_t correction=reference-pv;
    if(correction<INT16_MIN || correction>INT16_MAX)return 0;
    *offset=(int16_t)correction;
    return 1;
}

uint16_t procedure_case_interlock(int16_t limit_tenths,uint32_t now)
{
    int32_t pv;
    if(limit_tenths<=0 || limit_tenths>BENCH_DUT_MAX_LIMIT_TENTHS ||
       !read_novus_celsius(MVP_CASE_NOVUS_ADDRESS,now,&pv))return 19;
    int32_t cutoff=limit_tenths+MVP_CASE_LIMIT_TOLERANCE_TENTHS;
    if(cutoff>BENCH_DUT_MAX_LIMIT_TENTHS)cutoff=BENCH_DUT_MAX_LIMIT_TENTHS;
    const int32_t corrected=pv+procedure_temperature_offset(247U-MVP_CASE_NOVUS_ADDRESS);
    return (pv>=cutoff || corrected>=cutoff)?18U:0U;
}

int16_t procedure_temperature_offset(unsigned channel)
{
    return channel<3U?p.sensor_offsets[channel]:0;
}
#endif

static uint16_t start(uint16_t operation,uint32_t now)
{
    if(p.state!=IDLE)return BAD_STATE;
    if(p.simulated_fault)return BAD_STATE;
#ifdef THERMA_PRODUCTION
    if(operation==TSP && archive.pending){
        p.fault=24;
        return BAD_STATE;
    }
    if(operation==K_CAL && (!MVP_SOURCES_GPIO_ENABLED || !MVP_TSP_SWITCH_GPIO_ENABLED)){
        p.fault=21;
        return BAD_STATE;
    }
    if(operation==TSP && (!MVP_SOURCES_GPIO_ENABLED || !MVP_TSP_SWITCH_GPIO_ENABLED)){
        p.fault=21;
        return BAD_STATE;
    }
#endif
    const uint16_t *f=p.form;
#ifdef THERMA_PRODUCTION
    if(operation==TSP && p.configured_limit<=0)return BAD_PARAMETERS;
#else
    if(operation!=SENSOR && (p.configured_limit<=BENCH_SIM_AMBIENT_TENTHS ||
                            p.configured_limit>BENCH_DUT_MAX_LIMIT_TENTHS))
        return BAD_PARAMETERS;
#endif
    if(operation==TSP){
#ifdef THERMA_PRODUCTION
        double mean,cv;
        if(!lot_matches(&qualification,f[HMI_REG_LOT-HMI_REG_COMMAND],configured_pn,
                        (uint16_t)p.configured_limit) || !lot_quality(&qualification,&mean,&cv)){
            p.fault=25;
            return BAD_STATE;
        }
        const int16_t k=(int16_t)lround(mean);
#else
        int16_t k=(int16_t)f[HMI_REG_K-HMI_REG_COMMAND];
        if(!k && p.saved_lot==f[HMI_REG_LOT-HMI_REG_COMMAND])k=p.saved_k;
#endif
        if(!f[HMI_REG_LOT-HMI_REG_COMMAND] || (f[HMI_REG_SOURCE-HMI_REG_COMMAND]!=1 && f[HMI_REG_SOURCE-HMI_REG_COMMAND]!=2) || !f[HMI_REG_CURRENT_MA-HMI_REG_COMMAND] || k>=0 ||
#ifndef THERMA_PRODUCTION
           !f[HMI_REG_HEAT_S-HMI_REG_COMMAND] ||
           f[HMI_REG_HEAT_S-HMI_REG_COMMAND]>BENCH_SIM_MAX_HEAT_S ||
           (f[HMI_REG_SOURCE-HMI_REG_COMMAND]==1 && (f[HMI_REG_CURRENT_MA-HMI_REG_COMMAND]>BENCH_SIM_SOURCE1_MAX_MA || f[HMI_REG_CURRENT_MA-HMI_REG_COMMAND]%BENCH_SIM_SOURCE1_STEP_MA)) ||
#endif
           (f[HMI_REG_SOURCE-HMI_REG_COMMAND]==2 && f[HMI_REG_CURRENT_MA-HMI_REG_COMMAND]>BENCH_SOURCE2_MAX_MA))return BAD_PARAMETERS;
#ifdef THERMA_PRODUCTION
        const bool controlled=f[HMI_REG_SOURCE-HMI_REG_COMMAND]==2U;
        if(controlled && !BENCH_SOURCE2_DAC_UNLOCKED){
            p.fault=21;
            return BAD_STATE;
        }
        uint8_t mask;
        if(!controlled && !mvp_source1_mask(f[HMI_REG_CURRENT_MA-HMI_REG_COMMAND],&mask))return BAD_PARAMETERS;
        const uint16_t fault=procedure_case_interlock(p.configured_limit,now);
        if(fault){
            p.fault=fault;
            return BAD_STATE;
        }
#endif
        memcpy(p.active,f,sizeof(p.active));
        p.active[HMI_REG_K-HMI_REG_COMMAND]=(uint16_t)k;
#ifdef THERMA_PRODUCTION
        p.active[HMI_REG_HEAT_S-HMI_REG_COMMAND]=MVP_TSP_HEATING_LIMIT_S;
#endif
    }else if(operation==K_CAL){
#ifdef THERMA_PRODUCTION
        const uint16_t lot=f[HMI_REG_LOT-HMI_REG_COMMAND], target=(uint16_t)p.configured_limit;
        if(!lot || !configured_pn || !configured_dut || !lot_plan_points(target))return BAD_PARAMETERS;
        if(lot_matches(&qualification,lot,configured_pn,target)){
            if(qualification.count>=MVP_K_REQUIRED_DUTS)return BAD_STATE;
            for(unsigned i=0;i<qualification.count;i++)
                if(qualification.dut[i]==configured_dut)return BAD_PARAMETERS;
        }
        if(!oven_request(lot_plan_temperature(target,0)))return BAD_STATE;
        p.oven_started=now;
        memcpy(p.active,f,sizeof(p.active));
#else
        if(!f[HMI_REG_LOT-HMI_REG_COMMAND] || (int16_t)f[HMI_REG_CAL_MIN-HMI_REG_COMMAND]<BENCH_SIM_CAL_MIN_TENTHS ||
           (int16_t)f[HMI_REG_CAL_MAX-HMI_REG_COMMAND]>BENCH_SIM_CAL_MAX_TENTHS || (int16_t)f[HMI_REG_CAL_MAX-HMI_REG_COMMAND]>=p.configured_limit || f[HMI_REG_CAL_STEP-HMI_REG_COMMAND]==0 ||
           (int16_t)f[HMI_REG_CAL_MAX-HMI_REG_COMMAND]<=(int16_t)f[HMI_REG_CAL_MIN-HMI_REG_COMMAND])return BAD_PARAMETERS;
        unsigned span=(unsigned)((int16_t)f[HMI_REG_CAL_MAX-HMI_REG_COMMAND]-(int16_t)f[HMI_REG_CAL_MIN-HMI_REG_COMMAND]);
        if(span%f[HMI_REG_CAL_STEP-HMI_REG_COMMAND] || span/f[HMI_REG_CAL_STEP-HMI_REG_COMMAND]+1U<3U || span/f[HMI_REG_CAL_STEP-HMI_REG_COMMAND]+1U>BENCH_SIM_MAX_POINTS)
            return BAD_PARAMETERS;
        memcpy(p.active,f,sizeof(p.active));
#endif
    }else{
        if(f[HMI_REG_SENSOR_CHANNEL-HMI_REG_COMMAND]<1 || f[HMI_REG_SENSOR_CHANNEL-HMI_REG_COMMAND]>3 || (int16_t)f[HMI_REG_SENSOR_REFERENCE-HMI_REG_COMMAND]<BENCH_SIM_CAL_MIN_TENTHS ||
           (int16_t)f[HMI_REG_SENSOR_REFERENCE-HMI_REG_COMMAND]>BENCH_SIM_CAL_MAX_TENTHS)return BAD_PARAMETERS;
        memcpy(p.active,f,sizeof(p.active));
    }
#ifdef THERMA_PRODUCTION
    active_pn=configured_pn;
    active_dut=configured_dut;
    active_cal_target=(uint16_t)p.configured_limit;
    candidate_unrounded=0;
#endif
    p.operation=operation;
#ifdef THERMA_PRODUCTION
    p.active_limit=operation==TSP?p.configured_limit:0;
#else
    p.active_limit=operation==SENSOR?0:p.configured_limit;
#endif
    p.outcome=RUNNING;
    if(++p.session==0U)++p.session;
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
#ifdef THERMA_PRODUCTION
        if(!lot_accept(&qualification,p.active[HMI_REG_LOT-HMI_REG_COMMAND],
                       active_pn,active_cal_target,active_dut,
                       lot_db_k(candidate_unrounded)/1000.0))
            return BAD_PARAMETERS;
#endif
        p.saved_lot=p.active[HMI_REG_LOT-HMI_REG_COMMAND];
        p.saved_k=p.candidate;
        finish(SAVED,now);
        return ACCEPTED;
    case ACCEPT_SENSOR:
        if(p.state!=REVIEW || p.operation!=SENSOR)return BAD_STATE;
        p.sensor_offsets[p.active[HMI_REG_SENSOR_CHANNEL-HMI_REG_COMMAND]-1]=p.candidate;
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
#ifdef THERMA_PRODUCTION
        if(p.operation==TSP && (procedure_case_interlock(p.active_limit,now) ||
           (p.fault==20U && !g_adc_debug.valid) || p.fault==22U))return BAD_STATE;
#endif
        enter(IDLE,now);
        return ACCEPTED;
    default: return BAD_PARAMETERS;
    }
}

uint8_t procedure_write(uint16_t address,uint16_t value,uint32_t now)
{
    if(address>=HMI_REG_COMMAND && address<HMI_REG_SEQUENCE){
        p.form[address-HMI_REG_COMMAND]=value;
        return 0;
    }
    if(address==HMI_REG_SEQUENCE){
        if(value==p.seq)return 0;
        if(value!=(uint16_t)(p.seq+1U))return 3;
        p.seq=value;
        p.reply=command(p.form[HMI_REG_COMMAND-HMI_REG_COMMAND],now);
        return 0;
    }
#ifdef THERMA_PRODUCTION
    if(address==HMI_REG_ARCHIVE_INDEX){
        if(!archive.pending || value>=archive.count)return 3;
        archive.selected=value;
        return 0;
    }
    if(address==HMI_REG_ARCHIVE_ACK){
        if(!value)return 3;
        if(!archive.pending)return value==archive.last_ack?0:3;
        if(value!=archive.session)return 3;
        archive.last_ack=value;
        archive.pending=false;
        return 0;
    }
#endif
    if(address==HMI_REG_SELECT_SAMPLE){p.selected=value;return 0;}
#ifdef THERMA_PRODUCTION
    if(address==HMI_REG_PARTNUMBER_ID || address==HMI_REG_CAL_DUT_ID){
        if(p.state!=IDLE)return 4;
        if(address==HMI_REG_PARTNUMBER_ID)configured_pn=value;
        else configured_dut=value;
        return 0;
    }
#endif
    if(address==HMI_REG_DUT_LIMIT){
        if((int16_t)value<=0 || (int16_t)value>BENCH_DUT_MAX_LIMIT_TENTHS)return 3;
        p.configured_limit=(int16_t)value;
        return 0;
    }
    if(address==HMI_REG_FAULT_INPUT){
#ifdef THERMA_PRODUCTION
        return 2;
#else
        if(value>4)return 3;
        p.simulated_fault=value;
        return 0;
#endif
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
    p.fit_residual_uv=peak>=65.535f?UINT16_MAX:(uint16_t)(peak*1000.0f+0.5f);
    p.candidate=(int16_t)(k-0.5f);
#ifdef THERMA_PRODUCTION
    candidate_unrounded=k;
#endif
    enter(REVIEW,now);
}

#ifdef THERMA_PRODUCTION
static void tsp_fail(uint16_t fault,uint32_t now)
{
    p.fault=fault;
    finish(FAILED,now);
}

static void tsp_record_novus(sample_t *point,uint32_t now)
{
    static const unsigned addresses[]={BENCH_N1040_ADDR1,BENCH_N1040_ADDR2,BENCH_N1040_ADDR3};
    for(unsigned i=0;i<3U;i++){
        int32_t pv;
        if(!read_novus_celsius(addresses[i],now,&pv))continue;
        pv+=procedure_temperature_offset(247U-addresses[i]);
        if(pv<INT16_MIN || pv>INT16_MAX)continue;
        point->novus_tenths[i]=(int16_t)pv;
        point->novus_valid|=(uint8_t)(1U<<i);
    }
}

static void tsp_live_sample(uint32_t now,uint16_t mv,int16_t temperature,uint16_t phase)
{
    uint32_t ua=0;
    const bool valid=adc_current_read_ua(&ua);
    const unsigned index=p.count;
    sample(now,mv,temperature,ua,phase);
    if(p.count>index){
        p.samples[index].current_valid=valid;
        tsp_record_novus(&p.samples[index],now);
    }
}

static void k_real_step(uint32_t now)
{
    if(p.state==REVIEW)return;
    int16_t temperature=0;
    const unsigned oven=oven_status(&temperature);
    if(oven==OVEN_ERROR || now-p.oven_started>=MVP_OVEN_WAIT_TIMEOUT_MS){
        tsp_fail(23,now);
        return;
    }
    const uint16_t target=lot_plan_temperature(active_cal_target,p.point);
    const bool in_band=temperature>=(int32_t)target-MVP_OVEN_CAPTURE_BAND_TENTHS &&
                       temperature<=(int32_t)target+MVP_OVEN_CAPTURE_BAND_TENTHS;
    switch(p.state){
    case PREPARE:
        if(oven!=OVEN_STABLE || !in_band)return;
        if(!mvp_sources_begin(1U,MVP_K_MEASUREMENT_SOURCE_MA,now)){
            tsp_fail(21,now);
            return;
        }
        enter(SELECT_SOURCE,now);
        break;
    case SELECT_SOURCE:
    case BASELINE:
        if(oven!=OVEN_STABLE || !in_band){
            mvp_sources_stop();
            p.relay_on=0;
            p.selected_source=0;
            enter(PREPARE,now);
            return;
        }
        if(p.state==SELECT_SOURCE){
            if(now-p.since>1000U){tsp_fail(21,now);return;}
            if(mvp_sources_step(now,false)){
                p.selected_source=1;
                p.relay_on=1;
                p.baseline_block=g_adc_debug.blocks;
                enter(BASELINE,now);
            }
            return;
        }
        if(now-p.since>500U){tsp_fail(20,now);return;}
        if(!g_adc_debug.valid || g_adc_debug.blocks-p.baseline_block<2U)return;
        if(!g_adc_debug.millivolts || g_adc_debug.max_raw>=4095U){tsp_fail(20,now);return;}
        tsp_live_sample(now,(uint16_t)g_adc_debug.millivolts,temperature,1);
        if(p.state==FAULT)return;
        mvp_sources_stop();
        p.relay_on=0;
        p.selected_source=0;
        enter(MEASURE_POINT,now);
        break;
    case MEASURE_POINT:
        if(oven!=OVEN_STABLE || !in_band){
            /* The readback changed before the capture acknowledgement. */
            --p.count;
            enter(PREPARE,now);
        }else if(oven_confirm()){
            enter(CAPTURE,now);
        }
        break;
    case CAPTURE:
        if(oven!=OVEN_CONFIRMED)return;
        ++p.point;
        if(p.point==lot_plan_points(active_cal_target)){
            fit_calibration(now);
            return;
        }
        if(!oven_request(lot_plan_temperature(active_cal_target,p.point))){
            tsp_fail(23,now);
            return;
        }
        p.oven_started=now;
        enter(PREPARE,now);
        break;
    default:
        tsp_fail(23,now);
        break;
    }
}

static void tsp_real_step(uint32_t now)
{
    const uint32_t age=now-p.since;
    const unsigned source=p.active[HMI_REG_SOURCE-HMI_REG_COMMAND];
    const uint16_t milliamps=p.active[HMI_REG_CURRENT_MA-HMI_REG_COMMAND];
    const uint16_t fault=procedure_case_interlock(p.active_limit,now);
    int32_t case_pv;
    if(fault || !read_novus_celsius(MVP_CASE_NOVUS_ADDRESS,now,&case_pv)){
        tsp_fail(fault?fault:19U,now);
        return;
    }
    const int16_t temperature=(int16_t)(case_pv+
        procedure_temperature_offset(247U-MVP_CASE_NOVUS_ADDRESS));

    if(source==2U && p.state!=PREPARE && !source2_session_ready()){
        tsp_fail(22,now);
        return;
    }
    switch(p.state){
    case PREPARE:
        if(!mvp_sources_begin(source,milliamps,now)){
            tsp_fail(21,now);
            return;
        }
        if(source==2U && !source2_session_start(milliamps)){
            tsp_fail(22,now);
            return;
        }
        enter(SELECT_SOURCE,now);
        break;
    case SELECT_SOURCE:
        if(age>1000U){tsp_fail(21,now);return;}
        if(mvp_sources_step(now,source2_session_ready())){
            p.selected_source=(uint16_t)source;
            p.relay_on=1;
            p.baseline_block=g_adc_debug.blocks;
            enter(BASELINE,now);
        }
        break;
    case BASELINE:
        if(age>500U){tsp_fail(20,now);return;}
        if(!g_adc_debug.valid || g_adc_debug.blocks-p.baseline_block<2U)return;
        if(!g_adc_debug.millivolts || g_adc_debug.max_raw>=4095U){
            tsp_fail(20,now);
            return;
        }
        tsp_live_sample(now,(uint16_t)g_adc_debug.millivolts,temperature,1);
        if(p.state==FAULT)return;
        if(!mvp_tsp_switch_heat()){tsp_fail(21,now);return;}
        p.mosfet_heat=1;
        enter(HEAT,now);
        break;
    case HEAT:
        if(!g_adc_debug.valid){tsp_fail(20,now);return;}
        if(age<(uint32_t)p.active[HMI_REG_HEAT_S-HMI_REG_COMMAND]*1000U)return;
        if(!g_adc_debug.millivolts || g_adc_debug.max_raw>=4095U){
            tsp_fail(20,now);
            return;
        }
        tsp_live_sample(now,(uint16_t)g_adc_debug.millivolts,temperature,2);
        if(p.state==FAULT)return;
        if(!mvp_tsp_switch_capture()){tsp_fail(20,now);return;}
        p.switched=now;
        p.mosfet_heat=0;
        enter(CAPTURE,now);
        break;
    case CAPTURE:
        if(adc_tsp_status()==ADC_TSP_FAILED){tsp_fail(20,now);return;}
        if(adc_tsp_status()!=ADC_TSP_READY)return;
        for(unsigned i=0;i<MVP_TSP_SCAN_COUNT && p.count<BENCH_SESSION_SAMPLES;i++){
            uint16_t raw;
            if(!adc_tsp_raw(i,&raw,NULL) || raw==0U || raw>=4095U){
                tsp_fail(20,now);
                return;
            }
            const uint32_t delay_us=BENCH_TSP_FIRST_VF_DELAY_US+i*MVP_TSP_PERIOD_US;
            const uint16_t mv=(uint16_t)(((uint32_t)raw*BENCH_ADC_REFERENCE_MV+2047U)/4095U);
            sample(p.switched+delay_us/1000U,mv,temperature,0,1);
            /* Use the latest RS485 readings, not the microsecond Vf timestamp. */
            tsp_record_novus(&p.samples[p.count-1U],now);
        }
        finish(COMPLETE,now);
        break;
    default:
        tsp_fail(21,now);
        break;
    }
}
#endif

void procedure_step(uint32_t now)
{
    /* Bench plant model. Session progression never depends on a link or UI poll. */
    if(p.state==IDLE || p.state==FAULT)return;
#ifdef THERMA_PRODUCTION
    if(p.operation==TSP){
        tsp_real_step(now);
        return;
    }
    if(p.operation==K_CAL){
        k_real_step(now);
        return;
    }
#endif
    if(p.state!=REVIEW && p.simulated_fault){
        p.fault=p.simulated_fault;
        finish(FAILED,now);
        return;
    }
    uint32_t age=now-p.since;
    switch(p.state){
    case PREPARE:
        if(age<(p.operation==TSP?BENCH_RELAY_OFF_SETTLE_MS:BENCH_SIM_SETTLE_MS))return;
        if(p.operation==SENSOR){
#ifdef THERMA_PRODUCTION
            if(!sensor_offset(p.active[HMI_REG_SENSOR_CHANNEL-HMI_REG_COMMAND]-1U,(int16_t)p.active[HMI_REG_SENSOR_REFERENCE-HMI_REG_COMMAND],now,&p.candidate)){
                p.fault=19;
                finish(FAILED,now);
                break;
            }
#else
            p.candidate=(int16_t)p.active[HMI_REG_SENSOR_REFERENCE-HMI_REG_COMMAND]-BENCH_SIM_AMBIENT_TENTHS;
#endif
            enter(REVIEW,now);
        }else if(p.operation==TSP){
            p.selected_source=p.active[HMI_REG_SOURCE-HMI_REG_COMMAND];
            enter(SELECT_SOURCE,now);
        }else enter(STABILIZE,now);
        break;
    case SELECT_SOURCE:
        if(age<BENCH_SOURCE_SELECT_SETTLE_MS)return;
        p.relay_on=1; /* simulated command; MOSFET remains in measurement */
        enter(WAIT_RELAY,now);
        break;
    case WAIT_RELAY:
        if(age>=BENCH_RELAY_ON_SETTLE_MS)enter(BASELINE,now);
        break;
    case BASELINE:
        sample(now,600,BENCH_SIM_AMBIENT_TENTHS,BENCH_SIM_MEASURE_UA,1);
        if(p.state!=FAULT){p.mosfet_heat=1;enter(HEAT,now);}
        break;
    case HEAT:{
        /* The test plant ramps by 20 Â°C over the requested heating time. */
        uint32_t duration_ms=(uint32_t)p.active[HMI_REG_HEAT_S-HMI_REG_COMMAND]*1000U;
        uint32_t heating_ms=age<duration_ms?age:duration_ms;
        uint32_t temperature=BENCH_SIM_AMBIENT_TENTHS+200U*heating_ms/duration_ms;
        if(temperature>=(uint32_t)p.active_limit){
            p.fault=18;
            finish(FAILED,now);
            return;
        }
        if(age<duration_ms)return;
        sample(now,0,BENCH_SIM_AMBIENT_TENTHS+200,(uint32_t)p.active[HMI_REG_CURRENT_MA-HMI_REG_COMMAND]*1000U,2);
        p.switched=now;
        p.mosfet_heat=0;
        if(p.state!=FAULT)enter(SWITCH,now);
        break;
    }
    case SWITCH:
        /* Tick resolution in simulation. Hardware needs a timer-triggered ADC. */
        if(age>=(BENCH_TSP_FIRST_VF_DELAY_US+999U)/1000U)enter(CAPTURE,now);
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
        int16_t t=(int16_t)((int16_t)p.active[HMI_REG_CAL_MIN-HMI_REG_COMMAND]+p.point*p.active[HMI_REG_CAL_STEP-HMI_REG_COMMAND]);
        sample(now,(uint16_t)(650-t/5),t,BENCH_SIM_MEASURE_UA,1);
        if(p.state==FAULT)return;
        ++p.point;
        if(t==(int16_t)p.active[HMI_REG_CAL_MAX-HMI_REG_COMMAND])fit_calibration(now);
        else enter(STABILIZE,now);
        break;
    }
    default: break;
    }
}

void procedure_snapshot(uint16_t *r)
{
#ifdef THERMA_PRODUCTION
    archive_snapshot(r);
    lot_db_snapshot(r);
    const uint16_t target=(uint16_t)p.configured_limit;
    const unsigned points=lot_plan_points(target);
    r[HMI_REG_PARTNUMBER_ID]=configured_pn;
    r[HMI_REG_CAL_DUT_ID]=configured_dut;
    r[HMI_REG_CAL_PLAN_POINTS]=(uint16_t)points;
    r[HMI_REG_CAL_PLAN_FIRST]=lot_plan_temperature(target,0);
    r[HMI_REG_CAL_PLAN_TARGET]=points?target:0U;
    r[HMI_REG_LOT_CV_BP]=UINT16_MAX;
    if(lot_matches(&qualification,p.form[HMI_REG_LOT-HMI_REG_COMMAND],configured_pn,target)){
        double mean,cv;
        r[HMI_REG_LOT_TEST_READY]=lot_quality(&qualification,&mean,&cv);
        r[HMI_REG_LOT_CAL_COUNT]=(uint16_t)qualification.count;
        if(cv>=0){
            r[HMI_REG_LOT_MEAN_K]=(uint16_t)(int16_t)lround(mean);
            r[HMI_REG_LOT_CV_BP]=cv>=655.34?65534U:(uint16_t)lround(cv*100.0);
        }
    }
#endif
    memcpy(&r[HMI_REG_COMMAND],p.form,sizeof(p.form));
    r[HMI_REG_SEQUENCE]=p.seq;
    r[HMI_REG_REPLY]=p.reply;r[HMI_REG_STATE]=p.state;r[HMI_REG_OPERATION]=p.operation;r[HMI_REG_OUTCOME]=p.outcome;
    r[HMI_REG_FAULT]=p.fault;r[HMI_REG_SESSION]=p.session;r[HMI_REG_SAMPLE_COUNT]=p.count;r[HMI_REG_CAL_POINT]=p.point;
    r[HMI_REG_CANDIDATE]=(uint16_t)p.candidate;
#ifndef THERMA_PRODUCTION
    r[HMI_REG_SIMULATED]=1;
#else
    r[HMI_REG_SIMULATED]=0;
#endif
    r[HMI_REG_SAVED_LOT]=p.saved_lot;r[HMI_REG_SAVED_K]=(uint16_t)p.saved_k;
    if(p.selected<p.count){
        const sample_t *s=&p.samples[p.selected];
        r[HMI_REG_SAMPLE_TIME_LO]=(uint16_t)s->time_ms;r[HMI_REG_SAMPLE_TIME_HI]=(uint16_t)(s->time_ms>>16);
        r[HMI_REG_SAMPLE_VF]=s->vf_mv;r[HMI_REG_SAMPLE_TEMPERATURE]=(uint16_t)s->temp_tenths;
        r[HMI_REG_SAMPLE_CURRENT_LO]=(uint16_t)s->current_ua;r[HMI_REG_SAMPLE_CURRENT_HI]=(uint16_t)(s->current_ua>>16);
        r[HMI_REG_SAMPLE_PHASE]=s->phase;r[HMI_REG_SAMPLE_VALID]=1;
    }
    r[HMI_REG_SELECT_SAMPLE]=p.selected;r[HMI_REG_FAULT_INPUT]=p.simulated_fault;
    r[HMI_REG_FIT_R2]=p.fit_r2;r[HMI_REG_FIT_RESIDUAL]=p.fit_residual_uv;
    r[HMI_REG_DUT_LIMIT]=(uint16_t)p.configured_limit;
    r[HMI_REG_ACTIVE_LIMIT]=(uint16_t)p.active_limit;
    r[HMI_REG_ACTUATION]=(uint16_t)((p.relay_on?1U:0U)|(p.mosfet_heat?2U:0U)|(p.selected_source<<2));
    if(p.operation==TSP && p.count>=2){
        uint32_t elapsed=p.switched-p.started;
        r[HMI_REG_SWITCH_TIME_LO]=(uint16_t)elapsed;r[HMI_REG_SWITCH_TIME_HI]=(uint16_t)(elapsed>>16);
    }
}

int procedure_json(char *out,size_t capacity)
{
    int n=snprintf(out,capacity,
        "{\"simulated\":true,\"session\":%u,\"state\":%u,\"operation\":%u,"
        "\"outcome\":%u,\"fault\":%u,\"samples\":%u,\"k_candidate\":%d,"
        "\"seq\":%u,\"reply\":%u,\"switch_elapsed_ms\":%lu,"
        "\"power\":{\"requested_source\":%u,\"selected_source\":%u,"
        "\"requested_ma\":%u,\"relay_on\":%s,\"mosfet_heating\":%s,"
        "\"dut_limit_tenths\":%d,\"source1_step_ma\":%u,\"source1_max_ma\":%u}}",
        p.session,p.state,p.operation,p.outcome,p.fault,p.count,p.candidate,
        p.seq,p.reply,(unsigned long)(p.operation==TSP && p.count>=2?p.switched-p.started:0),
        p.operation==TSP?p.active[HMI_REG_SOURCE-HMI_REG_COMMAND]:0,p.selected_source,
        p.operation==TSP?p.active[HMI_REG_CURRENT_MA-HMI_REG_COMMAND]:0,p.relay_on?"true":"false",
        p.mosfet_heat?"true":"false",p.active_limit,
        BENCH_SIM_SOURCE1_STEP_MA,BENCH_SIM_SOURCE1_MAX_MA);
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
            p.session,p.active[HMI_REG_LOT-HMI_REG_COMMAND],p.operation,p.operation==TSP?(int16_t)p.active[HMI_REG_K-HMI_REG_COMMAND]:0,
            (unsigned long)s->time_ms,s->phase,s->vf_mv,
            s->temp_tenths,(unsigned long)s->current_ua);
        if(n<0 || (size_t)n>=remaining)return -1;
        length+=n;
    }
    return length;
}
