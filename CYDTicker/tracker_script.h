#pragma once
#include <Arduino.h>

static const char TRACKER_SCRIPT[] PROGMEM = R"SCRIPT(
<script>
'use strict';
var config=JSON.parse(document.getElementById('tracker-config').textContent);
var T=config.tickers.slice(),txSeq=0,savingTransactions=false;
var el=function(id){return document.getElementById(id);};
var editVersion='';
if(config.storageWritable===false)el('manualGlobalStatus').textContent='Storage is unavailable. This is a read-only recovery view; download both JSON backups before changing the filesystem or partitions.';
else if(config.storageRecovered)el('manualGlobalStatus').textContent='A damaged storage snapshot was detected. The last valid backup was loaded; verify your latest transactions and account updates before saving again.';
el('settingsOpen').onclick=function(){el('settingsDialog').showModal();};
el('manageTickers').onclick=function(){
  el('settingsDialog').showModal();
  el('tl').querySelector('input')?.focus();
};
(function operationPicker(){
  const dialog=el('operationDialog'),openButton=el('operationOpen');
  openButton.onclick=()=>dialog.showModal();
  el('operationClose').onclick=()=>dialog.close();
  el('operationTrade').onclick=()=>{dialog.close();el('txRows').querySelector('select')?.focus();};
  const accounts=(config.manual||[]).filter(account=>!account.legacy);
  function accountAction(title,detail,action){
    const button=document.createElement('button'), caption=document.createElement('small');
    button.className='operation-choice';button.type='button';button.textContent=title;caption.textContent=detail;
    button.append(caption);button.onclick=()=>{dialog.close();action();};el('operationAccounts').append(button);
  }
  accounts.forEach(account=>accountAction(account.name,account.kind==='ppk'?'Contributions and valuation':'Deposit, interest or balance',
    ()=>el('manualRows').querySelector('[data-account-id="'+account.id+'"]').click()));
  if(!accounts.length&&(config.manual||[]).length<4)accountAction('Add savings / PPK','Open a manual account',()=>el('manualAdd').click());
  document.addEventListener('strategy-available',event=>{el('operationCash').hidden=el('operationBonds').hidden=!event.detail;});
  function recordStrategy(kind){dialog.close();document.dispatchEvent(new CustomEvent('record-strategy-operation',{detail:kind}));}
  el('operationCash').onclick=()=>recordStrategy('cash');el('operationBonds').onclick=()=>recordStrategy('bonds');
})();
el('settingsClose').onclick=function(){el('settingsDialog').close();};
(function livePrices(){
  const status=el('liveStatus'),button=el('forceLiveRefresh');
  const priceRows=new Map(Array.from(el('livePrices').querySelectorAll('tr[data-symbol]'),row=>[row.dataset.symbol,row]));
  const holdingRows=new Map(Array.from(el('holdingRows').rows,row=>[row.dataset.symbol,row]));
  let timer,active,leaving=false,failures=0,forcing=false;
  const number=value=>Number.isFinite(value)?value.toFixed(2):'—';
  function signed(cell,value,suffix=''){
    cell.classList.toggle('pl-pos',Number.isFinite(value)&&value>=0);
    cell.classList.toggle('pl-neg',Number.isFinite(value)&&value<0);
    cell.style.color='';
    cell.textContent=(Number.isFinite(value)&&value>=0?'+':'')+number(value)+(Number.isFinite(value)?suffix:'');
  }
  function schedule(delay){
    clearTimeout(timer);
    if(!leaving&&!document.hidden)timer=setTimeout(refresh,delay);
  }
  async function refresh(){
    if(active||leaving||document.hidden)return;
    const controller=new AbortController();active=controller;
    let delay=5000;
    try{
      const {response,data}=await requestJson('/api/live-prices',{signal:controller.signal});
      if(!response.ok||!Array.isArray(data.rows))throw new Error('Prices unavailable');
      if(data.range!==config.range||Number(data.revision)!==Number(config.revision)){
        status.textContent='Saved data changed. Reload the tracker to see the latest totals.';
        delay=30000;return;
      }
      for(const quote of data.rows){
        const row=priceRows.get(quote.symbol),holding=holdingRows.get(quote.symbol);
        if(row){
          row.cells[1].textContent=(quote.currency||'')+number(quote.price);
          if(quote.cached){
            const qualifier=document.createElement('span');
            qualifier.className='hint2';qualifier.textContent=' (cached)';row.cells[1].appendChild(qualifier);
          }
          signed(row.cells[2],quote.pct,'%');
          if(Number.isFinite(quote.pct)&&quote.pct!==0)row.cells[2].prepend(quote.pct>0?'▲ ':'▼ ');
          row.cells[3].textContent=number(quote.value);signed(row.cells[4],quote.periodPL);
        }
        if(holding){
          if(Number.isFinite(quote.qty))holding.cells[1].textContent=quote.qty.toFixed(quote.symbol==='BTC-USD'?8:4);
          if('qty' in quote)holding.cells[2].textContent=number(quote.averageCost);
          signed(holding.cells[3],quote.holdingPL);
        }
      }
      if(Array.isArray(data.accounts))document.dispatchEvent(new CustomEvent('account-balances',{detail:data.accounts}));
      if(Number.isFinite(data.dayEnd)){
        const today=manualToday(new Date(data.dayEnd*1000));
        document.querySelectorAll('[data-scheduled-date]').forEach(label=>{if(label.dataset.scheduledDate<=today)label.remove();});
      }
      if(el('liveTotals')){
        el('liveTotals').hidden=!data.missing&&data.totalValue<=0;
        el('liveMissing').hidden=!data.missing||data.refreshing;
        el('liveTotalValue').textContent=number(data.missing?null:data.totalValue);
        signed(el('livePeriodPL'),data.missing?null:data.periodPL);
      }
      el('holdingTotals').hidden=!data.haveHoldingPL;
      signed(el('holdingTotalPL'),data.missing?null:data.holdingPL,' PLN');
      status.textContent=data.refreshing?'Updating quotes…':data.incomplete?'Some quotes or exchange rates are unavailable. The tracker will check again.':'';
      failures=0;delay=data.refreshing?2000:15000;
    }catch(error){
      if(!controller.signal.aborted){
        status.textContent='Could not refresh prices. Retrying…';
        delay=Math.min(30000,2000*Math.pow(2,++failures));
      }
    }finally{active=null;schedule(controller.signal.aborted?0:delay);}
  }
  function resume(){leaving=false;schedule(0);}
  function pause(){clearTimeout(timer);if(active)active.abort();}
  window.addEventListener('pagehide',function(){leaving=true;pause();});
  window.addEventListener('pageshow',resume);
  document.addEventListener('visibilitychange',function(){if(document.hidden)pause();else resume();});
  button.onclick=async function(event){
    if(event.ctrlKey||event.metaKey||event.shiftKey||event.altKey)return;
    event.preventDefault();if(forcing)return;forcing=true;
    status.textContent='Requesting a quote refresh…';
    try{const result=await requestJson('/refresh?format=json');if(!result.response.ok)throw new Error();schedule(0);}
    catch(error){status.textContent='Could not start a refresh. Try again.';}
    finally{forcing=false;}
  };
  schedule(0);
})();
function renderTickers(){
  el('tl').replaceChildren();
  T.forEach(function(t,i){
    var row=document.createElement('div');row.className='trow';
    var number=document.createElement('span');number.className='tidx';number.textContent=i+1;
    var input=document.createElement('input');input.className='inp';input.value=t;input.placeholder='e.g. AAPL';input.setAttribute('aria-label','Ticker '+(i+1));
    const managed=(config.managedTickers||[]).includes(t);
    if(managed){input.readOnly=true;input.title='Managed by the 2027 strategy';}
    input.oninput=function(){T[i]=this.value.toUpperCase();this.value=T[i];};
    var remove=document.createElement('button');remove.type='button';remove.className='rm';remove.textContent='×';remove.setAttribute('aria-label','Remove ticker '+t);
    remove.hidden=managed;remove.onclick=function(){T.splice(i,1);renderTickers();};row.append(number,input,remove);el('tl').appendChild(row);
  });
  el('tickerAdd').disabled=T.length>=8;
}
function addT(){if(T.length>=8)return;T.push('');renderTickers();el('tl').lastElementChild.querySelector('input').focus();}
el('cfgform').addEventListener('submit',function(event){
  var names=T.map(function(t){return t.trim().toUpperCase();}).filter(Boolean);
  var removed=config.tickers.filter(function(t){return names.indexOf(t)<0&&config.lotCounts[t]>0;});
  if(removed.length&&!confirm('Removing '+removed.join(', ')+' also deletes its transactions from the device. Download a backup first. Continue?')){event.preventDefault();return;}
  el('confirmRemove').value=removed.length?'1':'0';el('th').value=names.join(',');
});renderTickers();
var ranges=[['1d','1D'],['5d','5D'],['1mo','1M'],['3mo','3M'],['6mo','6M'],['ytd','YTD'],['1y','1Y'],['3y','3Y'],['max','MAX']];
ranges.forEach(function(r){var b=document.createElement('button');b.type='button';b.className='rb'+(r[0]===config.range?' ra':'');b.textContent=r[1];b.setAttribute('aria-pressed',String(r[0]===config.range));b.onclick=function(){el('ri').value=r[0];el('rg').querySelectorAll('button').forEach(function(other){var active=other===b;other.classList.toggle('ra',active);other.setAttribute('aria-pressed',String(active));});};el('rg').appendChild(b);});
function manualToday(date=new Date()){var parts={};new Intl.DateTimeFormat('en-CA',{timeZone:'Europe/Warsaw',year:'numeric',month:'2-digit',day:'2-digit'}).formatToParts(date).forEach(function(p){parts[p.type]=p.value;});return parts.year+'-'+parts.month+'-'+parts.day;}
function addTxRow(focus){
  var idx=txSeq++,wrap=document.createElement('div');wrap.innerHTML=el('txRowTpl').innerHTML.split('__IDX__').join(idx);var group=wrap.firstElementChild;
  el('txRows').appendChild(group);
  el('txDate'+idx).addEventListener('change',function(){
    el('txRowStatus'+idx).textContent=this.value>manualToday()?'Scheduled. Enter the price manually.':'';
  });
  updateRemoveButtons();if(focus!==false)el('txSym'+idx).focus();return idx;
}
function removeTxRow(idx){if(savingTransactions)return;var row=document.querySelector('.trow-group[data-idx="'+idx+'"]');if(row)row.remove();if(!el('txRows').children.length)addTxRow(false);updateRemoveButtons();}
function updateRemoveButtons(){var groups=el('txRows').querySelectorAll('.trow-group');groups.forEach(function(g){el('txRmBtn'+g.dataset.idx).hidden=groups.length<=1;});}
async function fetchHistPrice(idx){
  var date=el('txDate'+idx),status=el('txRowStatus'+idx),button=el('txFetch'+idx);if(!date.value||!date.reportValidity()){status.textContent='Pick a valid date first.';return;}
  if(date.value>manualToday()){status.textContent='Scheduled. Enter the price manually.';return;}
  var symbol=el('txSym'+idx).value,day=date.value,price=el('txPrice'+idx),originalPrice=price.value;
  status.textContent='Fetching…';button.disabled=true;
  try{var result=await requestJson('/api/histprice?lt='+encodeURIComponent(symbol)+'&ld='+encodeURIComponent(day)),response=result.response,data=result.data;if(!response.ok||!data.ok||!Number.isFinite(data.pricePLN))throw new Error();if(!price.isConnected||savingTransactions)return;if(el('txSym'+idx).value!==symbol||date.value!==day||price.value!==originalPrice){status.textContent='Inputs changed; old quote was discarded. Fetch again if needed.';return;}price.value=data.pricePLN.toFixed(4);status.textContent='Loaded closing price. Check it against your broker statement.';}
  catch(error){if(status.isConnected)status.textContent='No historical quote. Enter the price manually.';}finally{if(button.isConnected)button.disabled=savingTransactions;}
}
function setSaving(busy){savingTransactions=busy;el('transactions').querySelectorAll('button,input,select').forEach(function(input){input.disabled=busy;});}
async function submitTx(){
  if(savingTransactions)return;var editing=el('txLotIdx').value!=='',rows=[],invalid=false,status=el('fetchStatus');
  el('txRows').querySelectorAll('.trow-group').forEach(function(group){
    var idx=group.dataset.idx,date=el('txDate'+idx),qty=el('txQty'+idx),price=el('txPrice'+idx);
    if(!date.value&&!qty.value&&!price.value)return;
    if(![date,qty,price].every(function(input){return input.reportValidity();})||Number(qty.value)===0){invalid=true;return;}
    rows.push({group:group,idx:idx,sym:el('txSym'+idx).value,date:date.value,qty:qty.value,price:price.value});
  });
  if(invalid){status.textContent='Fill in all fields. Quantity must not be zero.';return;}
  if(!rows.length){status.textContent='Add at least one transaction.';return;}
  setSaving(true);var saved=0,failed=0;
  for(var row of rows){
    var body=new URLSearchParams({lt:row.sym,ld:row.date,lq:row.qty,lp:row.price,format:'json'});
    if(editing){body.set('lk',el('txLotIdx').value);body.set('lo',el('txLotOrigSym').value);body.set('lv',editVersion);}
    var signature=body.toString();
    if(row.group.dataset.uncertain==='true'&&signature!==row.group.dataset.signature){failed++;el('txRowStatus'+row.idx).textContent='The previous response was lost. Refresh and check saved transactions before changing this row.';continue;}
    if(signature!==row.group.dataset.signature){row.group.dataset.signature=signature;row.group.dataset.requestId=transactionRequestId();}
    body.set('rid',row.group.dataset.requestId);body.set('base',config.revision||0);
    var uncertain=true;
    try{var result=await requestJson(editing?'/editlot':'/addlot',{method:'POST',body:body}),response=result.response,data=result.data;uncertain=false;if(!response.ok||!data.ok)throw new Error(data.error||'Could not save');config.revision=data.revision===undefined?config.revision:data.revision;saved++;if(!editing)row.group.remove();}
    catch(error){failed++;row.group.dataset.uncertain=String(uncertain);el('txRowStatus'+row.idx).textContent=error.message+(uncertain?' Response uncertain: retry unchanged or refresh and check the transaction list.':'');if(uncertain)break;}
  }
  setSaving(false);
  if(failed){if(!el('txRows').children.length)addTxRow(false);updateRemoveButtons();status.textContent=el('txRows').querySelector('[data-uncertain="true"]')?'A response was lost. Remaining rows may already be saved. Retry unchanged, or refresh and check before editing.':saved+' saved, '+failed+' failed. Only unsaved rows remain; correct them before retrying. Existing totals update after reloading.';}
  else{status.textContent=saved+' saved. Reloading…';location.assign('/');}
}
function editLot(button){
  if(savingTransactions)return;var row=button.dataset;el('txRows').replaceChildren();var idx=addTxRow(false);
  editVersion=row.version||'';
  el('txSym'+idx).value=row.sym;el('txDate'+idx).value=row.date;el('txQty'+idx).value=row.qty;el('txPrice'+idx).value=row.price;
  el('txLotIdx').value=row.lot;el('txLotOrigSym').value=row.sym;el('txAddBtn').hidden=true;el('txSubmitBtn').textContent='Update Transaction';el('txCancelBtn').hidden=false;el('fetchStatus').textContent='Editing a saved transaction.';el('txRows').scrollIntoView({behavior:'smooth',block:'center'});
}
function cancelEdit(){if(savingTransactions)return;el('txLotIdx').value='';el('txLotOrigSym').value='';el('txRows').replaceChildren();addTxRow(false);el('txAddBtn').hidden=false;el('txSubmitBtn').textContent='+ Add Transaction';el('txCancelBtn').hidden=true;el('fetchStatus').textContent='';}
async function deleteLot(button){
  if(savingTransactions||!confirm('Delete this transaction?'))return;setSaving(true);button.dataset.requestId=button.dataset.requestId||transactionRequestId();
  try{var result=await requestJson('/dellot',{method:'POST',body:new URLSearchParams({lt:button.dataset.sym,lk:button.dataset.lot,lv:button.dataset.version||'',rid:button.dataset.requestId,base:config.revision||0,format:'json'})}),response=result.response,data=result.data;if(!response.ok||!data.ok)throw new Error(data.error||'Could not delete');location.reload();}
  catch(error){el('fetchStatus').textContent=error.message+' Refresh and check the list if the response was lost.';setSaving(false);}
}
addTxRow(false);
const trackerReady=!document.querySelector('[data-incomplete]')
  && document.querySelectorAll('#livePrices tr[data-symbol]').length===config.tickers.length
  && document.querySelectorAll('#holdingRows tr[data-symbol]').length===config.tickers.length
  && document.querySelectorAll('#manualRows [data-account-id]').length===(config.manual||[]).length;
if(trackerReady){
  document.querySelectorAll('[data-tracker-save]').forEach(function(button){button.disabled=false;});
  el('operationOpen').disabled=config.storageWritable===false;
  document.documentElement.dataset.trackerReady='true';
}
</script>
)SCRIPT";
