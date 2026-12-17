#include "network_config.h"

static uint32_t word(const uint8_t octets[4])
{
    return (uint32_t)octets[0]<<24 | (uint32_t)octets[1]<<16 |
           (uint32_t)octets[2]<<8 | octets[3];
}

static bool unicast(const uint8_t octets[4])
{
    return octets[0]>0 && octets[0]<224 && octets[0]!=127;
}

static bool valid(const net_ipv4_t *config)
{
    const uint32_t ip=word(config->ip), mask=word(config->mask);
    const uint32_t gateway=word(config->gateway), host_mask=~mask;
    /* A contiguous prefix from /1 to /30 for the PC-to-device LAN. */
    if(!unicast(config->ip) || !mask || host_mask<3U ||
       (host_mask & (host_mask+1U)))return false;
    const uint32_t host=ip & host_mask;
    if(!host || host==host_mask)return false;
    if(!gateway)return true;
    if(!unicast(config->gateway) || gateway==ip || (gateway&mask)!=(ip&mask))return false;
    const uint32_t gateway_host=gateway & host_mask;
    return gateway_host && gateway_host!=host_mask;
}

static uint8_t octet(const net_ipv4_t *config,uint16_t index)
{
    if(index<4)return config->ip[index];
    if(index<8)return config->mask[index-4];
    return config->gateway[index-8];
}

void network_config_init(network_config_t *service)
{
    *service=(network_config_t){0};
    service->active=(net_ipv4_t){{192,168,7,2},{255,255,255,0},{0,0,0,0}};
    for(uint16_t i=0;i<12;i++)service->form[i]=octet(&service->active,i);
}

uint8_t network_config_write(network_config_t *service,uint16_t offset,
                             uint16_t value,bool equipment_idle)
{
    if(offset>=NET_FORM_FIRST && offset<NET_APPLY_SEQUENCE){
        if(value>255)return 3;
        if(service->waiting_reply)return 6;
        service->form[offset-NET_FORM_FIRST]=value;
        return 0;
    }
    if(offset!=NET_APPLY_SEQUENCE)return 2;
    if(value==service->sequence)return 0; /* Retry returns existing status. */
    if(service->waiting_reply)return 6;
    if(value!=(uint16_t)(service->sequence+1U))return 3;
    service->sequence=value;
    if(!equipment_idle){service->status=NET_BUSY;return 0;}
    net_ipv4_t requested;
    for(unsigned i=0;i<4;i++){
        requested.ip[i]=(uint8_t)service->form[i];
        requested.mask[i]=(uint8_t)service->form[4+i];
        requested.gateway[i]=(uint8_t)service->form[8+i];
    }
    if(!valid(&requested)){service->status=NET_INVALID;return 0;}
    service->pending=requested;
    service->waiting_reply=true;
    service->status=NET_PENDING;
    return 0;
}

bool network_config_read(const network_config_t *service,uint16_t offset,uint16_t *value)
{
    if(!value)return false;
    if(offset>=NET_FORM_FIRST && offset<NET_APPLY_SEQUENCE)
        *value=service->form[offset-NET_FORM_FIRST];
    else if(offset==NET_APPLY_SEQUENCE)*value=service->sequence;
    else if(offset==NET_APPLY_STATUS)*value=(uint16_t)service->status;
    else if(offset>=NET_ACTIVE_FIRST && offset<=NET_REGISTER_LAST)
        *value=octet(&service->active,offset-NET_ACTIVE_FIRST);
    else return false;
    return true;
}

void network_config_after_reply(network_config_t *service,bool equipment_idle,
                                network_apply_fn apply,void *context)
{
    if(!service->waiting_reply)return;
    service->waiting_reply=false;
    if(!equipment_idle){service->status=NET_BUSY;return;}
    if(!apply || !apply(&service->pending,context)){
        service->status=NET_APPLY_FAILED;
        return;
    }
    service->active=service->pending;
    service->status=NET_APPLIED;
}
