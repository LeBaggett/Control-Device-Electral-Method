"""Exercise the actual ADC card JavaScript with a small DOM/network fake."""
from pathlib import Path
import subprocess,tempfile,json,re
root=Path(__file__).resolve().parents[2]
html=(root/'Application/ui/index.html').read_text(encoding='utf-8')
script=next(s for s in re.findall(r'<script>(.*?)</script>',html,re.S) if 'function renderAdc' in s)
power=next(s for s in re.findall(r'<script>(.*?)</script>',html,re.S) if 'function displayPower' in s)
test=r'''
const assert=require('node:assert/strict'),vm=require('node:vm'),fs=require('node:fs');
const elements={};const intervals=[];
const ctx={Intl,Date,AbortController,console,
 el:id=>elements[id]||(elements[id]={textContent:'',className:''}),
 setInterval:f=>{intervals.push(f);return 1;},setTimeout:()=>1,clearTimeout:()=>{},
 fetch:()=>new Promise(()=>{})};
vm.createContext(ctx);vm.runInContext(fs.readFileSync(process.argv[2],'utf8'),ctx);
vm.runInContext(fs.readFileSync(process.argv[3],'utf8'),ctx);
const session={simulated:true,operation:1,state:3,outcome:1,samples:1,power:{
 requested_source:2,selected_source:2,requested_ma:758,relay_on:true,mosfet_heating:true,
 dut_limit_tenths:850,source1_step_ma:250,source1_max_ma:1750}};
const dac={unlocked:0}, current={enabled:true,samples_valid:true,mv:758,ua:null};
ctx.displayPower(session,dac,current);
assert.equal(elements.source1request.textContent,'—');
assert.equal(elements.source2request.textContent,'758 mA');
assert.equal(elements.currentvalue.textContent,'—');
assert.match(elements.currentmv.textContent,/758 mV/);
assert.match(elements.currentinfo.textContent,/indisponível/);
assert.match(elements.poweroutputs.textContent,/85 °C/);
assert.equal(elements.powermode.textContent,'Sessão simulada');
assert.equal(elements.sessioncsv.hidden,false);
ctx.displayPower({...session,power:{...session.power,requested_source:1}},dac,{...current,ua:758000,phase:null});
assert.equal(elements.source1request.textContent,'758 mA');
assert.equal(elements.source2request.textContent,'—');
assert.equal(elements.currentvalue.textContent,'0,758 A');
assert.match(elements.currentinfo.textContent,/sem fase física/);
ctx.displayPower(session,dac,{...current,ua:758000,saturated:true});
assert.equal(elements.currentvalue.textContent,'—');
ctx.displayPower(null,null,null);
assert.equal(elements.source2request.textContent,'—');
assert.equal(elements.currentvalue.textContent,'—');
assert.equal(elements.sessioncsv.hidden,true);
const good={valid:1,phase:7,error:0,init_status:0,reference_mv_nominal:3300,input_mv:593,min_raw:683,max_raw:750,mean_raw:736};
ctx.renderAdc(good);assert.equal(elements.adcvoltage.textContent,'0,593');
assert.equal(elements.adcstatus.textContent,'Dados recentes');assert.equal(elements.voltagecard.className,'voltage-card');
ctx.renderAdc({...good,input_mv:0,min_raw:0,max_raw:0,mean_raw:0});assert.equal(elements.adcvoltage.textContent,'0,000');
ctx.renderAdc({...good,valid:0});assert.equal(elements.adcvoltage.textContent,'—');assert.equal(elements.adcmin.textContent,'—');
ctx.renderAdc({...good,error:4});assert.equal(elements.adcvoltage.textContent,'—');
ctx.renderAdc({...good,input_mv:3300,max_raw:4095,min_raw:4095,mean_raw:4095});
assert.equal(elements.adcvoltage.textContent,'3,300');assert.equal(elements.adcstatus.textContent,'Média próxima ao limite');
ctx.renderAdc({...good,input_mv:1600,min_raw:0,max_raw:4095,mean_raw:1985});
assert.equal(elements.adcvoltage.textContent,'1,600');assert.equal(elements.adcstatus.textContent,'Dados recentes');
assert.ok(elements.adcrange.textContent.includes('picos, não a tensão média'));
assert.throws(()=>ctx.renderAdc({...good,input_mv:-1}));assert.throws(()=>ctx.renderAdc({...good,reference_mv_nominal:0}));
assert.throws(()=>ctx.renderAdc({...good,min_raw:13000}));
(async()=>{
 ctx.fetch=async()=>({ok:false,status:503});await ctx.pollAdc();assert.equal(elements.adcvoltage.textContent,'—');assert.equal(elements.adcstatus.textContent,'Sem comunicação');
 ctx.fetch=async()=>({ok:true,json:async()=>good});await ctx.pollAdc();assert.equal(elements.adcvoltage.textContent,'0,593');
 ctx.Date={now:()=>Date.now()+3000};intervals[0]();assert.equal(elements.adcvoltage.textContent,'—');assert.equal(elements.adcstatus.textContent,'Leitura desatualizada');
 console.log('PASS: actual voltage UI: units/locale, zero, clipping, invalid data, network loss, recovery and stale-value clearing');
})().catch(e=>{console.error(e);process.exitCode=1;});
'''
with tempfile.TemporaryDirectory() as td:
 p=Path(td);(p/'card.js').write_text(script,encoding='utf-8');(p/'test.js').write_text(test,encoding='utf-8')
 (p/'power.js').write_text(power,encoding='utf-8')
 subprocess.run(['node',str(p/'test.js'),str(p/'card.js'),str(p/'power.js')],check=True)
