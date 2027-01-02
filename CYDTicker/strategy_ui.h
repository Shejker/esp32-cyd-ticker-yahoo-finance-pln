#pragma once
#include <Arduino.h>

static const char STRATEGY_HTML[] PROGMEM = R"HTML(
<section id="strategy-card" aria-labelledby="strategyTitle"><h3 id="strategyTitle">2027 Strategy</h3>
<p class="hint" id="strategy-status" role="status">Loading strategy…</p>
<button type="button" class="addbtn" id="strategy-retry" hidden>Retry</button>
<button type="button" class="addbtn" id="strategy-activate" hidden>Activate 2027 strategy</button>
<details id="strategy-restore" hidden><summary>Restore 2027 backup</summary>
<p class="hint">Restore Transactions and Savings &amp; PPK first. Then select the matching strategy backup.</p>
<label for="strategy-backup-file">2027 strategy JSON</label><input class="inp" id="strategy-backup-file" type="file" accept=".json,application/json">
<button type="button" class="addbtn" id="strategy-import">Restore strategy</button></details>
<div id="strategy-content" hidden>
<p class="meta" id="strategy-limits"></p><p class="hint" id="strategy-oki"></p>
<div class="tbl-wrap"><table><thead><tr><th>Account</th><th>Balance PLN</th><th>P&amp;L PLN</th></tr></thead><tbody id="strategy-balances"></tbody></table></div>
<details><summary>Monthly plan and January transfers</summary>
<div class="tbl-wrap"><table><thead><tr><th>Allocation</th><th>Monthly PLN</th></tr></thead><tbody id="strategy-plan"></tbody></table></div>
<div class="tbl-wrap strategy-ledger"><table><caption>January transfers · Toyota Bank</caption><thead><tr><th>Destination</th><th>Planned PLN</th><th>Recorded PLN</th><th>Status</th></tr></thead><tbody id="strategy-january"></tbody></table></div>
<p class="hint" id="strategy-january-note"></p>
<p class="hint">PPK is outside the budget. Gold and Toyota Bank have no monthly allocation.</p>
</details>
<details id="strategy-entry"><summary>Record completed operation</summary>
<form id="strategy-form">
<label for="strategy-kind">Operation</label><select class="inp" id="strategy-kind"></select>
<div class="field-pair">
<div id="strategy-source-group"><label for="strategy-source">From</label><select class="inp" id="strategy-source"></select></div>
<div id="strategy-destination-group"><label for="strategy-destination">To</label><select class="inp" id="strategy-destination"></select></div>
</div>
<div class="field-pair">
<div id="strategy-date-group"><label for="strategy-date" id="strategy-date-label">Posting date</label><input class="inp" type="date" id="strategy-date" required min="2027-01-01"></div>
<div id="strategy-amount-group"><label for="strategy-amount" id="strategy-amount-label">Amount PLN</label><input class="inp" type="number" id="strategy-amount" step="0.01" min="0" max="100000000" required></div>
</div>
<div id="strategy-bond-fields" hidden>
<label for="strategy-series">EDO issue (MMYY)</label><input class="inp" id="strategy-series" type="text" inputmode="numeric" pattern="[0-9]{4}" maxlength="4" placeholder="0137">
<div class="field-pair">
<div><label for="strategy-margin">Inflation margin (pp, optional)</label><input class="inp" id="strategy-margin" type="number" step="0.01" min="0" max="100"></div>
<div><label for="strategy-early-fee">Early redemption fee per bond (PLN, optional)</label><input class="inp" id="strategy-early-fee" type="number" step="0.01" min="0" max="100"></div>
</div>
<label for="strategy-maturity">Official maturity date (optional)</label><input class="inp" id="strategy-maturity" type="date">
</div>
<div id="strategy-bond-link" hidden><label for="strategy-lot">Purchase to update</label><select class="inp" id="strategy-lot"></select></div>
<div id="strategy-period-group" hidden><label for="strategy-period">Interest period (2–10)</label><input class="inp" type="number" min="2" max="10" step="1" id="strategy-period"></div>
<div id="strategy-rate-group" hidden><label for="strategy-rate">Published annual rate (%)</label><input class="inp" type="number" min="0" max="100" step="0.01" id="strategy-rate"></div>
<p class="hint" id="strategy-help"></p>
<button type="submit" id="strategy-submit">Save completed operation</button>
</form></details>
<details id="strategy-bonds" hidden><summary>EDO issues and accrued interest</summary>
<div class="tbl-wrap strategy-ledger"><table><thead><tr><th>Issue / purchase</th><th>Account</th><th>First year</th><th>Margin / fee per bond</th><th>Maturity</th><th>Principal PLN</th><th>Accrued PLN</th><th>Value PLN</th></tr></thead><tbody id="strategy-bond-rows"></tbody></table></div>
<p class="hint">Gross estimates use saved annual rates. Enter each published rate when available. For redemptions, enter the net proceeds from the statement, including any tax and fee. Dates marked estimated use the standard ten-year anniversary.</p>
</details>
<details id="strategy-history" hidden><summary>Completed operations</summary>
<div class="tbl-wrap strategy-ledger"><table><thead><tr><th>Date</th><th>Operation</th><th>From</th><th>To</th><th>Amount / rate</th></tr></thead><tbody id="strategy-history-rows"></tbody></table></div>
<button type="button" class="addbtn" id="strategy-undo">Undo last saved operation</button>
</details>
<p class="hint"><a href="/api/strategy-backup" download="strategy-2027.json">Download strategy backup</a></p>
</div></section>
)HTML";

static const char STRATEGY_SCRIPT[] PROGMEM = R"JS(
<script>
(function(){
'use strict';
const el=id=>document.getElementById('strategy-'+id), cash=[1,2,3,4], bonds=[5,6];
const legacyInSavings=(JSON.parse(document.getElementById('tracker-config').textContent).manual||[]).some(account=>account.legacy);
const money=new Intl.NumberFormat('pl-PL',{minimumFractionDigits:2,maximumFractionDigits:2});
const warsaw=new Intl.DateTimeFormat('sv-SE',{timeZone:'Europe/Warsaw'});
const pln=cents=>money.format(cents/100), date=stamp=>warsaw.format(stamp*1000);
const accountLabel=i=>i===5?model.accounts[i]+' · outside OKI':model.accounts[i];
let model,busy=false,retry;
function table(id,rows){
 const body=el(id),head=body.closest('table').tHead.rows[0].cells;
 body.replaceChildren();
 for(const values of rows){
  const row=body.insertRow();
  values.forEach((value,i)=>{const cell=row.insertCell();cell.textContent=value;cell.dataset.label=head[i].textContent;});
 }
}
function options(id,values,labels){const select=el(id),previous=select.value;
 select.replaceChildren(...values.map((value,i)=>new Option(labels[i],value)));
 if(values.some(value=>String(value)===previous))select.value=previous;
}
function show(id,input,visible,required){el(id).hidden=!visible;el(input).disabled=!visible;el(input).required=visible&&required;}
function accountOptions(id,values){options(id,values,values.map(accountLabel));}
function fields(){
 const kind=Number(el('kind').value), from=[[],cash,cash,[],cash,[0,...cash],[],[]][kind], to=[cash,[],cash,cash,[],bonds,[],[0,...cash]][kind];
 accountOptions('source',from);accountOptions('destination',to);
 if(kind===2&&el('source').value===el('destination').value)el('destination').selectedIndex=1;
 show('source-group','source',!!from.length,true);show('destination-group','destination',!!to.length,true);
 show('date-group','date',kind!==6,true);show('amount-group','amount',kind!==6,true);
 el('amount').step=kind===5?'100':'0.01';el('amount').min=kind===7?'0':kind===5?'100':'0.01';
 show('bond-fields','series',kind===5,true);show('rate-group','rate',kind===5||kind===6,true);
 show('period-group','period',kind===6,true);show('bond-link','lot',kind>=6,true);
 el('amount-label').textContent=kind===7?'Net proceeds PLN':'Amount PLN';
 el('help').textContent=kind===5?'Enter the nominal amount at PLN 100 per bond. For the January OKI purchase funded by Toyota, select Toyota Bank as the source.':kind===6?'The interest period begins on the purchase anniversary.':kind===7?'Record redemption of the full selected purchase.':'Record money that has already moved. Enter trades in Transactions.';
 el('submit').disabled=busy||!model.writable||(kind>=6&&!el('lot').options.length);
}
function render(){
 el('activate').hidden=model.active||!model.writable;
 el('activate').textContent=model.openingAvailable?'Activate strategy and reconcile 2026 balances':'Activate 2027 strategy';
 el('content').hidden=!model.active;el('restore').hidden=model.active||!model.writable;
 el('content').dispatchEvent(new CustomEvent('strategy-available',{bubbles:true,detail:model.active&&model.writable}));
 el('status').textContent=model.active?(model.opening?'Opening balances reconciled on '+date(model.opening)+'.':''):'Activation adds both Warsaw ETFs and the 2027 accounts.';
 if(!model.active)return;
 const rows=model.operations||[], issues=model.bonds||[];
 el('limits').textContent='IKE 2027 deposits: '+pln(model.ikeDeposits)+' / '+pln(model.ikeLimit)+' PLN. '+(model.ikeDeposits>model.ikeLimit?'Over by ':'Remaining ')+pln(Math.abs(model.ikeLimit-model.ikeDeposits))+' PLN.';
 el('oki').textContent='OKI current tracked assets: '+(model.okiTrackedAssets==null?'unavailable':pln(model.okiTrackedAssets)+' PLN')+' · Savings: '+pln(model.okiSavings)+' PLN. Annual-average thresholds: '+pln(model.okiThreshold)+' / '+pln(model.okiSavingsThreshold)+' PLN. See Charts for the estimated averages.';
 table('balances',model.balances.filter(([i])=>i!==1||!legacyInSavings).map(([i,balance,gain])=>[accountLabel(i)+(i===1?' · Legacy':i===2?' · Fully available':''),pln(balance),pln(gain)]));
 table('plan',[...model.plan.map(([name,amount])=>[name,pln(amount)]),['Total new money',pln(model.plan.reduce((total,row)=>total+row[1],0))]]);
 const january=rows.filter(row=>date(row[0]).startsWith('2027-01')&&row[2]===1);
 const transferPlan=model.januaryToyota;
 const destinations=[['EDO / OKI Pekao','edo',r=>r[1]===5&&r[3]===6],
  ['Volkswagen Bank','vw',r=>r[1]===2&&r[3]===2],['Transfer fees','fees',r=>r[1]===4]];
 table('january',destinations.map(([label,key,match])=>{
  const actual=january.filter(match).reduce((sum,r)=>sum+r[4],0), planned=transferPlan?.[key];
  const status=planned==null?'Awaiting opening balance':actual?(actual===planned?'Completed':'Amount differs'):planned?'Planned':'—';
  return [label,planned==null?'—':pln(planned),pln(actual),status];
 }));
 el('january-note').textContent=transferPlan?
  'Based on the 2026 closing balance. Confirm availability for the one-time Pekao OKI purchase. The monthly EDO allocation goes to Pekao outside OKI.':
  'A dated 2026 Toyota closing balance is needed to calculate the transfer plan.';
 options('kind',model.kinds.map((_,i)=>i),model.kinds);
 const open=issues.filter(issue=>issue[1]>0);
 const issueLabel=buy=>'EDO'+String(buy[6]).padStart(4,'0')+' · '+date(buy[0]);
 options('lot',open.map(issue=>issue[0]),open.map(issue=>issueLabel(rows[issue[0]-1])+' · '+accountLabel(rows[issue[0]-1][3])));
 el('bonds').hidden=!issues.length;
 table('bond-rows',issues.map(([id,value,missing,maturity])=>{
  const buy=rows[id-1], terms=buy[9]||[0,-1,-1];
  const margin=terms[1]<0?'—':pln(terms[1])+' pp';
  const fee=terms[2]<0?'—':pln(terms[2])+' PLN';
  const end=maturity?date(maturity)+(terms[0]?'':' · estimated'):'—';
  return [issueLabel(buy),accountLabel(buy[3]),pln(buy[7])+'%',margin+' / '+fee,end,pln(buy[4]),
   value?pln(value-buy[4]):'—',value?pln(value)+(missing?' · Rate missing':''):'Redeemed'];
 }));
 el('history').hidden=!rows.length;el('undo').disabled=!model.writable;
 table('history-rows',rows.slice().reverse().map(row=>[date(row[0]),model.kinds[row[1]],accountLabel(row[2]),accountLabel(row[3]),row[1]===6?pln(row[7])+'%':pln(row[4])]));
 el('date').max=model.today;el('date').value=model.today;
 fields();
}
async function load(){
 el('retry').hidden=true;
 try{const response=await requestJson('/api/strategy');if(!response.response.ok)throw new Error(response.data.error);model=response.data;render();}
 catch(error){el('status').textContent='Strategy data unavailable. '+error.message;el('retry').hidden=false;}
}
async function save(operation){
 if(busy)return;
 const payload=JSON.stringify(operation);
 if(!retry||retry.payload!==payload)retry={payload,rid:transactionRequestId(),base:model.revision,format:'json'};
 busy=true;el('status').textContent='Saving…';el('activate').disabled=true;fieldsIfActive();
 try{
  const response=await requestJson('/strategy-action',{method:'POST',body:new URLSearchParams(retry)});
  if(!response.response.ok||!response.data.ok)throw new Error(response.data.error);
  retry=null;location.reload();
 }catch(error){el('status').textContent=error.message+' If the response was lost, retry the same operation or reload to check the ledger.';
  busy=false;el('activate').disabled=false;fieldsIfActive();}
}
function fieldsIfActive(){if(model.active)fields();}
document.addEventListener('record-strategy-operation',event=>{
 if(!model?.active||!model.writable||busy)return;
 const entry=el('entry');
 if(!entry.open||!el('amount').value){
  const bonds=event.detail==='bonds';el('kind').value=bonds?'5':'0';fields();
  el('destination').value=bonds?'5':'2';
 }
 entry.open=true;el('kind').focus();
});
el('retry').onclick=load;
el('import').onclick=async()=>{
 const file=el('backup-file').files[0];
 try{
  if(!file||file.size>16000)throw new Error('Choose a strategy backup under 16 KB.');
  const backup=JSON.parse(await file.text());
  if(backup.version!==1||!backup.book)throw new Error('Invalid strategy backup.');
  save({action:'restore',backup});
 }catch(error){el('status').textContent=error.message;}
};
el('kind').onchange=fields;
el('activate').onclick=()=>save({action:'activate',reconcile:!!model.openingAvailable});
el('undo').onclick=()=>{if(confirm('Undo the last saved strategy operation?'))save({action:'undo',id:model.operations.length});};
el('date').onchange=()=>{
 if(el('date').value.startsWith('2027-01')&&Number(el('kind').value)===5&&el('series').value===''){
  el('series').value='0137';el('rate').value='5.35';
 }
};
el('form').onsubmit=event=>{
 event.preventDefault();const kind=Number(el('kind').value), linked=kind>=6?Number(el('lot').value):0;
 const from=linked?model.operations[linked-1][3]:Number(el('source').value);
 const operation=[el('date').value,kind,from,Number(el('destination').value),
  kind===6?0:Math.round(el('amount').valueAsNumber*100),linked,kind===5?Number(el('series').value):0,
  kind===5||kind===6?Math.round(el('rate').valueAsNumber*100):0,kind===6?Number(el('period').value):0];
 if(kind===5){
  const optional=id=>el(id).value===''?-1:Math.round(el(id).valueAsNumber*100);
  const maturity=el('maturity').value, margin=optional('margin'), fee=optional('early-fee');
  if(maturity||margin>=0||fee>=0)operation.push([maturity,margin,fee]);
 }
 save({action:'record',operation});
};
load();
})();
</script>
)JS";
