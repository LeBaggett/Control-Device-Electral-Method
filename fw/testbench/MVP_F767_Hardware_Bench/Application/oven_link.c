#include "oven_link.h"
#if defined(THERMA_PRODUCTION) || defined(THERMA_BENCH_IO)
#include "bench_config.h"
#include "modbus_read.h"
#include <string.h>

enum { SET_TARGET=0, READ_STATE=2, ACK_CAPTURE=6, CANCEL_TARGET=7 };
enum { NO_TX, TARGET_TX, POLL_TX, ACK_TX, CANCEL_TX };
static unsigned state, tx;
static uint16_t token,target;
static int16_t pv;
static bool target_sent,cancel_pending,ack_sent;
static uint8_t request[13];
static size_t request_size;
#ifdef THERMA_BENCH_IO
static bool bench_valid;
static uint16_t bench_state,bench_target;

bool oven_bench_read(int16_t *temperature,uint16_t *mode,uint16_t *setpoint)
{
    *temperature=pv;
    *mode=bench_state;
    *setpoint=bench_target;
    return bench_valid;
}
#endif

bool oven_request(uint16_t next)
{
    if(cancel_pending || tx!=NO_TX || (state!=OVEN_IDLE && state!=OVEN_CONFIRMED))
        return false;
    if(++token==0U)++token;
    target=next;
    target_sent=false;
    ack_sent=false;
    state=OVEN_WAIT;
    return true;
}

bool oven_confirm(void)
{
    if(state!=OVEN_STABLE || tx!=NO_TX)return false;
    state=OVEN_CONFIRMING;
    return true;
}

void oven_cancel(void)
{
    if(state!=OVEN_IDLE && state!=OVEN_CONFIRMED)cancel_pending=true;
    state=OVEN_IDLE;
}

unsigned oven_status(int16_t *temperature)
{
    if(temperature)*temperature=pv;
    return state;
}

static void store(uint8_t *out,uint16_t value)
{
    out[0]=(uint8_t)(value>>8);
    out[1]=(uint8_t)value;
}

/* Called only when the shared bus can send. Transaction ownership is held
 * until oven_reply or oven_transport_error, including cancellation. */
size_t oven_frame(uint8_t *out)
{
    if(tx!=NO_TX)return 0;
    request[0]=MVP_OVEN_RS485_ADDRESS;
    if(cancel_pending || (state==OVEN_CONFIRMING && !ack_sent)){
        tx=cancel_pending?CANCEL_TX:ACK_TX;
        request[1]=6;
        store(request+2,cancel_pending?CANCEL_TARGET:ACK_CAPTURE);
        store(request+4,token);
        request_size=8;
    }else if(state==OVEN_WAIT && !target_sent){
        tx=TARGET_TX;
        request[1]=16;
        store(request+2,SET_TARGET);
        store(request+4,2);
        request[6]=4;
        store(request+7,target);
        store(request+9,token);
        request_size=13;
    }else if(state==OVEN_WAIT || state==OVEN_STABLE || state==OVEN_CONFIRMING){
        tx=POLL_TX;
        (void)mb_read_request(request,MVP_OVEN_RS485_ADDRESS,READ_STATE,4);
        request_size=8;
#ifdef THERMA_BENCH_IO
    }else if(state==OVEN_IDLE){
        tx=POLL_TX;
        (void)mb_read_request(request,MVP_OVEN_RS485_ADDRESS,READ_STATE,4);
        request_size=8;
#endif
    }else return 0;
    const uint16_t crc=mb_crc16(request,request_size-2U);
    request[request_size-2U]=(uint8_t)crc;
    request[request_size-1U]=(uint8_t)(crc>>8);
    memcpy(out,request,request_size);
    return request_size;
}

void oven_transport_error(void)
{
#ifdef THERMA_BENCH_IO
    bench_valid=false;
#endif
    if(tx==CANCEL_TX)cancel_pending=false;
    else if(state!=OVEN_IDLE)state=OVEN_ERROR;
    tx=NO_TX;
}

void oven_reply(const uint8_t *frame,size_t length)
{
    if(tx==POLL_TX){
        uint16_t words[4];
        uint8_t exception;
        if(mb_read_response(frame,length,MVP_OVEN_RS485_ADDRESS,4,words,&exception)!=MB_OK){
            oven_transport_error();
            return;
        }
#ifdef THERMA_BENCH_IO
        if(state==OVEN_IDLE && !cancel_pending){
            if(words[0]>4U){oven_transport_error();return;}
            pv=mb_signed_word(words[1]);
            bench_state=words[0];
            bench_target=words[3];
            bench_valid=true;
            tx=NO_TX;
            return;
        }
#endif
        if(words[2]!=token || words[3]!=target || words[0]<1U || words[0]==3U || words[0]>4U){
            oven_transport_error();
            return;
        }
        pv=mb_signed_word(words[1]);
        if(state==OVEN_CONFIRMING){
            if(words[0]==4U)state=OVEN_CONFIRMED;
        }else if(state!=OVEN_IDLE){
            if(words[0]==4U){oven_transport_error();return;}
            state=words[0]==2U?OVEN_STABLE:OVEN_WAIT;
        }
    }else{
        if(tx==NO_TX || length!=8U || memcmp(frame,request,6)!=0 ||
           mb_crc16(frame,6)!=((uint16_t)frame[6]|(uint16_t)frame[7]<<8)){
            oven_transport_error();
            return;
        }
        if(tx==TARGET_TX)target_sent=true;
        if(tx==ACK_TX && state!=OVEN_IDLE)ack_sent=true;
        if(tx==CANCEL_TX)cancel_pending=false;
    }
    tx=NO_TX;
}
#endif
