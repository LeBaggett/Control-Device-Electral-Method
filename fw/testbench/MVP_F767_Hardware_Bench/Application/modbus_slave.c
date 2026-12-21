#include "hmi_register_map.h"
#include "history_bridge.h"
#include "procedure.h"
#include "modbus_slave.h"
#include "modbus_read.h"
#include <string.h>
static size_t finish(uint8_t *reply,size_t length){
 uint16_t crc=mb_crc16(reply,length);reply[length]=(uint8_t)crc;reply[length+1]=(uint8_t)(crc>>8);return length+2;
}
size_t mb_slave_handle(const uint8_t *q,size_t n,uint8_t address,const uint16_t *regs,
 size_t count,mb_write_word_t writer,uint32_t now,uint8_t *reply,size_t capacity,slave_result_t *result){
 if(!result)return 0;
 *result=SLAVE_IGNORED;
 if(!q || !n || !address || address>247 || q[0]!=address)return 0;
 if(n<4){*result=SLAVE_BAD_FRAME;return 0;}
 if(q[1]&0x80U)return 0;
 if(q[1]!=6U && q[1]!=16U)return mb_slave_read(q,n,address,regs,count,reply,capacity,result);
 if(mb_crc16(q,n-2)!=((uint16_t)q[n-2]|((uint16_t)q[n-1]<<8))){*result=SLAVE_CRC_ERROR;return 0;}
 if(!reply || capacity<8U){*result=SLAVE_BAD_FRAME;return 0;}
 uint8_t exception=0;uint16_t offset=0,value=0;
 if(q[1]==6U){
  if(n!=8){*result=SLAVE_BAD_FRAME;return 0;}
  offset=((uint16_t)q[2]<<8)|q[3];value=((uint16_t)q[4]<<8)|q[5];
 }else{
  /* FC16 is accepted only for ONE word. No partial multi-register writes. */
  if(n<9){*result=SLAVE_BAD_FRAME;return 0;}
  uint16_t quantity=((uint16_t)q[4]<<8)|q[5];
#ifdef THERMA_PRODUCTION
  offset=((uint16_t)q[2]<<8)|q[3];
  if(offset==HMI_REG_HISTORY_REPLY || offset==HMI_REG_LOT_DB_LOT){
   const uint16_t maximum=offset==HMI_REG_HISTORY_REPLY?36U:
       HMI_REG_LOT_DB_END-HMI_REG_LOT_DB_LOT;
   if(quantity<4U || quantity>maximum || offset+quantity>count ||
      q[6]!=2U*quantity || n!=9U+2U*quantity)
    exception=3;
   else if(offset==HMI_REG_HISTORY_REPLY)exception=history_submit(q+7,quantity,now);
   else exception=procedure_lot_db_load(q+7,quantity);
   if(exception){
    reply[0]=address;reply[1]=0x90U;reply[2]=exception;
    *result=SLAVE_EXCEPTION;return finish(reply,3);
   }
   memcpy(reply,q,6);*result=SLAVE_OK;return finish(reply,6);
  }
#endif
  if(quantity!=1U || q[6]!=2U || n!=11U)exception=3;
  else{offset=((uint16_t)q[2]<<8)|q[3];value=((uint16_t)q[7]<<8)|q[8];}
 }
 if(!exception){
  if(offset>=count || (offset!=HMI_REG_SOURCE2_REQUEST_MA && offset!=HMI_REG_SOURCE2_ENABLE &&
     !(offset>=HMI_REG_COMMAND && offset<=HMI_REG_SEQUENCE) && offset!=HMI_REG_SELECT_SAMPLE && offset!=HMI_REG_FAULT_INPUT && offset!=HMI_REG_DUT_LIMIT
#ifdef THERMA_PRODUCTION
     && offset!=HMI_REG_ARCHIVE_INDEX && offset!=HMI_REG_ARCHIVE_ACK
     && offset!=HMI_REG_PARTNUMBER_ID && offset!=HMI_REG_CAL_DUT_ID
#endif
     ))exception=2;
  else if(!writer)exception=1;
  else exception=writer(offset,value,now);
 }
 if(exception){reply[0]=address;reply[1]=(uint8_t)(q[1]|0x80U);reply[2]=exception;*result=SLAVE_EXCEPTION;return finish(reply,3);}
 memcpy(reply,q,6);*result=SLAVE_OK;return finish(reply,6);
}
size_t mb_slave_read(const uint8_t *q,size_t n,uint8_t address,const uint16_t *regs,
 size_t count,uint8_t *reply,size_t capacity,slave_result_t *result){
 if(!result)return 0;
 *result=SLAVE_IGNORED;
 if(!q || !n || address==0 || address>247 || q[0]!=address)return 0;
 /* Broadcasts/wrong addresses are silent. Never answer an exception/response
  * echoed by automatic transceivers, avoiding reply loops. */
 if(n<4){*result=SLAVE_BAD_FRAME;return 0;}
 if(q[1]&0x80U)return 0;
 if(mb_crc16(q,n-2)!=((uint16_t)q[n-2]|((uint16_t)q[n-1]<<8))){*result=SLAVE_CRC_ERROR;return 0;}
 if(!reply || capacity<5 || !regs){*result=SLAVE_BAD_FRAME;return 0;}
 unsigned exception=0;
 if(q[1]!=3 && q[1]!=4)exception=1; /* Read-only bench. */
 else{
  if(n!=8){*result=SLAVE_BAD_FRAME;return 0;}
  uint16_t first=((uint16_t)q[2]<<8)|q[3],quantity=((uint16_t)q[4]<<8)|q[5];
  if(quantity==0 || quantity>64)exception=3;
  else if(first>=count || quantity>count-first)exception=2;
  else if(capacity<5U+2U*quantity){*result=SLAVE_BAD_FRAME;return 0;}
  else{
   reply[0]=address;reply[1]=q[1];reply[2]=(uint8_t)(quantity*2U);
   for(unsigned i=0;i<quantity;i++){uint16_t value=regs[first+i];reply[3+2*i]=(uint8_t)(value>>8);reply[4+2*i]=(uint8_t)value;}
   *result=SLAVE_OK;return finish(reply,3U+2U*quantity);
  }
 }
 reply[0]=address;reply[1]=(uint8_t)(q[1]|0x80U);reply[2]=(uint8_t)exception;
 *result=SLAVE_EXCEPTION;return finish(reply,3);
}
