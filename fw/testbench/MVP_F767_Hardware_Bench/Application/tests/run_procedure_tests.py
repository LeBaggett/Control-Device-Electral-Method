from pathlib import Path
import subprocess
import tempfile

app = Path(__file__).resolve().parents[1]
harness = r"""
#include "procedure.h"
#include "hmi_service.h"
#include <assert.h>
#include <string.h>

static uint16_t reg[HMI_REGISTER_COUNT];
static uint16_t read_word(unsigned offset)
{
    memset(reg,0,sizeof(reg));
    procedure_snapshot(reg);
    return reg[offset];
}

static void send(unsigned cmd,unsigned seq,uint32_t now)
{
    assert(procedure_write(64,cmd,now)==0);
    assert(procedure_write(75,seq,now)==0);
}

static void run(uint32_t first,uint32_t last)
{
    for(uint32_t now=first;now<=last;now+=10)procedure_step(now);
}

int main(void)
{
    procedure_init();
    send(1,1,0);
    assert(read_word(76)==3 && read_word(77)==0);
    procedure_write(65,23,0);
    procedure_write(66,1,0);
    procedure_write(67,750,0);
    procedure_write(68,1,0);
    procedure_write(69,(uint16_t)-500,0);
    assert(procedure_write(102,600,0)==0);
    send(1,2,10);
    assert(read_word(76)==1 && read_word(81)==1);
    assert(procedure_write(102,300,15)==0 && read_word(103)==600);
    send(2,2,20); /* duplicate sequence cannot stop the run */
    assert(read_word(79)==1);
    run(20,4600); /* entire procedure with no IHM or Ethernet callbacks */
    assert(read_word(79)==2 && read_word(82)==32);
    assert((read_word(104)&3U)==0);
    procedure_write(96,1,4600);
    assert(read_word(94)==2 && read_word(95)==1);
    char csv[2560];
    assert(procedure_csv(csv,sizeof(csv))>0 && strstr(csv,"23,")!=NULL);

    assert(procedure_write(102,600,4700)==0);
    send(1,3,4700);
    procedure_write(97,3,4710);
    procedure_step(4710);
    assert(read_word(77)==9 && read_word(80)==3);
    send(8,4,4720);
    assert(read_word(76)==2);
    procedure_write(97,0,4730);
    send(8,5,4740);
    assert(read_word(77)==0);
    send(1,6,4800);
    send(2,7,4810);
    assert(read_word(79)==3);

    procedure_write(70,250,5000);
    procedure_write(71,450,5000);
    procedure_write(72,100,5000);
    send(3,8,5000);
    run(5010,5800);
    assert(read_word(77)==8 && read_word(82)==3);
    assert((int16_t)read_word(84)==-500);
    send(4,9,5900);
    assert(read_word(79)==5 && read_word(86)==23);
    procedure_write(69,0,5900);
    send(1,10,6000);
    assert(read_word(76)==1);
    send(2,11,6010);

    procedure_write(73,2,6100);
    procedure_write(74,262,6100);
    send(6,12,6100);
    run(6110,6400);
    assert(read_word(77)==8 && (int16_t)read_word(84)==12);
    send(7,13,6410);
    assert(read_word(79)==5);
    assert(procedure_write(102,300,6500)==0);
    send(1,14,6500);
    run(6510,7200);
    assert(read_word(77)==9 && read_word(80)==18 && (read_word(104)&3U)==0);
    return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    test = Path(tmp) / "procedure_test.c"
    binary = test.with_suffix(".exe")
    test.write_text(harness)
    subprocess.run(["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                    "-I", str(app), str(test), str(app / "procedure.c"),
                    "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("PASS: autonomous session, duplicate sequence, stop, faults, K review, sensor offset and CSV")
