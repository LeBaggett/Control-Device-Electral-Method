#include "mvp_sources.h"
#include "pinout.h"

static const struct {uint16_t ma; uint8_t mask;} source1_table[] = MVP_SOURCE1_TABLE;

bool mvp_source1_mask(uint16_t milliamps, uint8_t *mask)
{
    for (unsigned i=0; i<sizeof(source1_table)/sizeof(source1_table[0]); ++i) {
        if (source1_table[i].ma==milliamps) {
            *mask=source1_table[i].mask;
            return true;
        }
    }
    return false;
}

#if MVP_SOURCES_GPIO_ENABLED
typedef struct {GPIO_TypeDef *port; uint16_t pin;} output_t;
static const output_t selectors[]={MVP_SOURCE1_SELECTOR, MVP_SOURCE2_SELECTOR};
static const output_t supply=MVP_SUPPLY_RELAY;
static const output_t bank[]=MVP_BANK_RELAYS;
static enum {OFF, OPENING, SELECTING, CLOSING, READY} state;
static unsigned requested;
static uint8_t mask;
static uint32_t since;

static void write(output_t output, bool high)
{
    HAL_GPIO_WritePin(output.port,output.pin,high?GPIO_PIN_SET:GPIO_PIN_RESET);
}

static void configure(output_t output,bool initial_high)
{
    write(output,initial_high);
    GPIO_InitTypeDef config={.Pin=output.pin,.Mode=GPIO_MODE_OUTPUT_PP,
                             .Pull=GPIO_NOPULL,.Speed=GPIO_SPEED_FREQ_LOW};
    HAL_GPIO_Init(output.port,&config);
}

static void set_bank(uint8_t bits)
{
    for (unsigned i=0;i<8U;i++)write(bank[i],(bits & (1U<<i))!=0);
}
#endif

void mvp_sources_init(void)
{
#if MVP_SOURCES_GPIO_ENABLED
    MVP_SOURCES_CLOCK_ENABLE();
    configure(supply,false);
    for(unsigned i=0;i<2U;i++)configure(selectors[i],true);
    for(unsigned i=0;i<8U;i++)configure(bank[i],false);
    state=OFF;
#endif
}

void mvp_sources_stop(void)
{
#if MVP_SOURCES_GPIO_ENABLED
    write(supply,false);
    write(selectors[0],true);
    write(selectors[1],true);
    state=OFF;
#endif
}

bool mvp_sources_ready(void)
{
#if MVP_SOURCES_GPIO_ENABLED
    return state==READY;
#else
    return false;
#endif
}

bool mvp_sources_begin(unsigned source,uint16_t milliamps,uint32_t now)
{
#if MVP_SOURCES_GPIO_ENABLED
    mvp_sources_stop();
    mask=0;
    if ((source==1U && !mvp_source1_mask(milliamps,&mask)) ||
        (source==2U && (!milliamps || milliamps>BENCH_SOURCE2_MAX_MA)) ||
        (source!=1U && source!=2U))return false;
    requested=source;
    since=now;
    state=OPENING;
    return true;
#else
    (void)source; (void)milliamps; (void)now;
    return false;
#endif
}

bool mvp_sources_step(uint32_t now,bool dac_ready)
{
#if MVP_SOURCES_GPIO_ENABLED
    if (requested==2U && state>=SELECTING && !dac_ready) {
        mvp_sources_stop();
        return false;
    }
    switch(state) {
    case OPENING:
        if (now-since<BENCH_RELAY_OFF_SETTLE_MS || (requested==2U && !dac_ready))break;
        set_bank(mask);
        write(selectors[requested-1U],false);
        since=now;
        state=SELECTING;
        break;
    case SELECTING:
        if (now-since<BENCH_SOURCE_SELECT_SETTLE_MS)break;
        write(supply,true);
        since=now;
        state=CLOSING;
        break;
    case CLOSING:
        if (now-since>=BENCH_RELAY_ON_SETTLE_MS)state=READY;
        break;
    default:
        break;
    }
    return state==READY;
#else
    (void)now; (void)dac_ready;
    return false;
#endif
}
