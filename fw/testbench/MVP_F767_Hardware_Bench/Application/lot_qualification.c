#include "lot_qualification.h"
#include <math.h>

#ifdef THERMA_PRODUCTION

unsigned lot_plan_points(uint16_t target)
{
    if(target<MVP_K_SEED_TEMP_TENTHS+MVP_K_MIN_SPACING_TENTHS ||
       target>BENCH_DUT_MAX_LIMIT_TENTHS)return 0;
    return 1U+(target-MVP_K_SEED_TEMP_TENTHS)/MVP_K_MIN_SPACING_TENTHS;
}

uint16_t lot_plan_temperature(uint16_t target,unsigned point)
{
    const unsigned count=lot_plan_points(target);
    if(!count || point>=count)return 0;
    return (uint16_t)(MVP_K_SEED_TEMP_TENTHS+
        (uint32_t)(target-MVP_K_SEED_TEMP_TENTHS)*point/(count-1U));
}

bool lot_matches(const lot_qualification_t *q,uint16_t lot,uint16_t pn,uint16_t target)
{
    return q->lot==lot && q->partnumber==pn && q->target==target;
}

bool lot_accept(lot_qualification_t *q,uint16_t lot,uint16_t pn,uint16_t target,
                uint16_t dut,double k)
{
    if(!lot || !pn || !dut || !lot_plan_points(target) || !isfinite(k) ||
       k> -1.0 || k< -32768.0)return false;
    if(!lot_matches(q,lot,pn,target)){
        *q=(lot_qualification_t){.lot=lot,.partnumber=pn,.target=target};
    }
    if(q->count>=MVP_K_REQUIRED_DUTS)return false;
    for(unsigned i=0;i<q->count;i++)if(q->dut[i]==dut)return false;
    q->dut[q->count]=dut;
    q->k[q->count++]=k;
    return true;
}

bool lot_quality(const lot_qualification_t *q,double *mean,double *cv)
{
    *mean=0;
    *cv=-1;
    if(q->count<2U)return false;
    for(unsigned i=0;i<q->count;i++)*mean+=q->k[i];
    *mean/=q->count;
    double variance=0;
    for(unsigned i=0;i<q->count;i++){
        const double delta=q->k[i]-*mean;
        variance+=delta*delta;
    }
    *cv=100.0*sqrt(variance/(q->count-1U))/fabs(*mean);
    return q->count==MVP_K_REQUIRED_DUTS && *cv<MVP_K_MAX_CV_PERCENT;
}
#endif
