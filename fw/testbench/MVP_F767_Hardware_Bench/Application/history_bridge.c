#include "history_bridge.h"

#ifdef THERMA_PRODUCTION
#include "hmi_register_map.h"
#include <stdbool.h>
#include <string.h>

enum { HISTORY_CAPACITY=8192, CHUNK_CAPACITY=64, WAIT_MS=15000,
       RESULT_TTL_MS=2000, CHUNK=1, LAST=2, MISSING=3, ERROR=4 };
static struct {
    uint8_t data[HISTORY_CAPACITY];
    uint32_t id, updated;
    uint16_t token, length, last_offset, last_bytes, last_code;
    unsigned kind, state;
} job;

static void expire(uint32_t now)
{
    if(job.state==HISTORY_PENDING && now-job.updated>=WAIT_MS){
        job.state=HISTORY_FAILED;
        job.updated=now;
    }
}

void history_snapshot(uint16_t *r,uint32_t now)
{
    expire(now);
    r[HMI_REG_HISTORY_TOKEN]=job.token;
    r[HMI_REG_HISTORY_KIND]=(uint16_t)job.kind;
    r[HMI_REG_HISTORY_ID_LO]=(uint16_t)job.id;
    r[HMI_REG_HISTORY_ID_HI]=(uint16_t)(job.id>>16);
    r[HMI_REG_HISTORY_RECEIVED]=job.length;
    r[HMI_REG_HISTORY_STATE]=(uint16_t)job.state;
}

static uint16_t word(const uint8_t *bytes)
{
    return (uint16_t)((uint16_t)bytes[0]<<8)|bytes[1];
}

uint8_t history_submit(const uint8_t *words,size_t count,uint32_t now)
{
    expire(now);
    if(count<4U || count>36U)return 3;
    const uint16_t token=word(words), offset=word(words+2);
    const uint16_t bytes=word(words+4), code=word(words+6);
    const uint8_t *data=words+8;
    if(!token || token!=job.token)return 3;
    if(bytes>CHUNK_CAPACITY || count!=4U+(bytes+1U)/2U ||
       code<CHUNK || code>ERROR || (uint32_t)offset+bytes>HISTORY_CAPACITY)
        return 3;
    /* A repeated FC16 request may mean the RTU acknowledgement was lost. */
    if(job.last_code && token==job.token && offset==job.last_offset &&
       bytes==job.last_bytes && code==job.last_code &&
       memcmp(job.data+offset,data,bytes)==0)return 0;
    if(job.state!=HISTORY_PENDING || offset!=job.length)return 3;
    if(code<=LAST && !bytes)return 3;
    if(code>MISSING-1U && (bytes || offset))return 3;
    memcpy(job.data+offset,data,bytes);
    job.length=(uint16_t)(offset+bytes);
    job.last_offset=offset;
    job.last_bytes=bytes;
    job.last_code=code;
    job.updated=now;
    if(code==LAST)job.state=HISTORY_READY;
    else if(code==MISSING)job.state=HISTORY_MISSING;
    else if(code==ERROR)job.state=HISTORY_FAILED;
    return 0;
}

unsigned history_request(unsigned kind,uint32_t id,uint32_t now,
                         const uint8_t **data,size_t *length)
{
    expire(now);
    if(job.state==HISTORY_PENDING && (job.kind!=kind || job.id!=id))
        return HISTORY_BUSY;
    if(job.state==HISTORY_IDLE || job.kind!=kind || job.id!=id ||
       (job.state!=HISTORY_PENDING && now-job.updated>=RESULT_TTL_MS)){
        if(++job.token==0U)++job.token;
        job.kind=kind;
        job.id=id;
        job.state=HISTORY_PENDING;
        job.updated=now;
        job.length=0;
        job.last_code=0;
    }
    if(job.state==HISTORY_READY){
        *data=job.data;
        *length=job.length;
    }
    return job.state;
}
#endif
