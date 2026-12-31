#pragma once
#include <Arduino.h>

// The caller escapes the account name before inserting it into HTML.
String savingsRow(int id, bool ppk, const String& escapedName, const String& date,
                  double value, double gain, bool legacy = false) {
  String row = "<tr class='manual-row'><td><a class='account-name' href='#account-" + String(id)
    + "' data-account-id='" + String(id) + "' title='Manage account'>" + escapedName
    + "</a><span class='account-kind'>" + (legacy ? "Legacy" : ppk ? "PPK" : "Savings")
    + " · " + date + "</span></td><td class='tnowrap'>" + String(value, 2)
    + "</td><td class='tnowrap'>" + String(value - gain, 2)
    + "</td><td class='tnowrap " + (gain >= 0 ? String("pl-pos") : String("pl-neg"))
    + "'>" + (gain >= 0 ? String("+") : String()) + String(gain, 2)
    + "</td></tr>";
  return row;
}

static const char SAVINGS_DIALOG[] PROGMEM = R"HTML(
<dialog id="manualDialog" aria-labelledby="manualTitle">
<div class="settings-heading"><h3 id="manualTitle"></h3><button type="button" class="settings-close" id="manualClose" aria-label="Close">×</button></div>
<div id="manualContent">
<p id="manualBase" class="hint"></p>
<form id="manualActionForm">
<div id="manualActionPicker" hidden><label for="manualAction">Action</label><select class="inp" id="manualAction"></select></div>
<p id="manualDeleteNotice" class="hint" hidden>This removes the account and its saved history. Download a <a href="/api/savings-ppk" download="savings-ppk.json">JSON backup</a> first.</p>
<div id="manualIdentity" hidden>
<label for="manualKind">Account Type</label><select class="inp" id="manualKind" name="kind"><option value="savings">Savings</option><option value="ppk">PPK</option></select>
<div id="manualNameGroup"><label for="manualName">Name</label><input class="inp" id="manualName" name="name" maxlength="60" required></div>
</div>
<div id="manualOpening" hidden>
<p class="hint">New account: leave both amounts at zero. Existing account: enter its balance and total previous net contributions, including employer and government contributions for PPK.</p>
<label for="manualOpeningValue">Opening Balance PLN</label><input class="inp" id="manualOpeningValue" name="openingValue" type="number" min="0" step="0.01" required value="0">
<label for="manualCapital">Previous Net Contributions PLN</label><input class="inp" id="manualCapital" name="capital" type="number" min="0" step="0.01" required value="0">
</div>
<div id="manualSavings" hidden>
<label for="manualDeposit">Deposit PLN</label><input class="inp" id="manualDeposit" name="deposit" type="number" step="0.01" required value="0">
<p class="hint">Enter only this operation. Use a negative amount for a withdrawal.</p>
<label for="manualInterest">New Interest Credited PLN</label><input class="inp" id="manualInterest" name="interest" type="number" min="0" step="0.01" required value="0">
<p class="hint">Enter only newly credited net interest, not the cumulative total.</p>
</div>
<div id="manualPPK" hidden>
<label for="manualEmployee">Your Contribution PLN</label><input class="inp" id="manualEmployee" name="employee" type="number" min="0" step="0.01" required value="0">
<label for="manualEmployer">Employer Contribution PLN</label><input class="inp" id="manualEmployer" name="employer" type="number" min="0" step="0.01" required value="0">
<label for="manualState">Government Contribution PLN</label><input class="inp" id="manualState" name="state" type="number" min="0" step="0.01" required value="0">
<p class="hint">Enter only new contributions. Employer and government contributions increase capital, not investment profit.</p>
</div>
<div id="manualValuation" hidden>
<label for="manualValue">Current Account Value PLN</label><input class="inp" id="manualValue" name="value" type="number" min="0" step="0.01">
<p id="manualValuationHint" class="hint"></p>
</div>
<div id="manualDateGroup"><label for="manualDate">Operation / Valuation Date</label><input class="inp" id="manualDate" name="date" type="date" required><p class="hint">Future entries affect balances on the selected day. Same-day updates create one daily chart point.</p></div>
<div id="manualLedger" hidden>
<p class="hint">Older entries show the net change since the previous saved balance. The oldest entry is the starting balance.</p>
<div class="tbl-wrap"><table><thead><tr><th>Date</th><th>Entry</th><th>Cash Flow PLN</th><th>P&amp;L Change PLN</th><th>Balance PLN</th><th></th></tr></thead><tbody id="manualLedgerRows"></tbody></table></div>
<button type="button" class="addbtn" id="manualLedgerRetry" hidden>Retry</button>
</div>
<p id="manualPreview" class="meta" aria-live="polite"></p>
<p id="manualStatus" class="hint" role="status" aria-live="polite"></p>
</form></div>
<button type="submit" id="manualSubmit" form="manualActionForm">Save</button>
</dialog>
)HTML";

static const char SAVINGS_SCRIPT[] PROGMEM = R"SCRIPT(
<script>
(function(){
'use strict';
var cfg=JSON.parse(document.getElementById('tracker-config').textContent),accounts=cfg.manual||[];
var el=function(id){return document.getElementById(id);},current=null,operation='',busy=false,savingsName='';
var money=new Intl.NumberFormat('pl-PL',{minimumFractionDigits:2,maximumFractionDigits:2});
var accountDate=new Intl.DateTimeFormat('en-CA',{timeZone:'Europe/Warsaw',year:'numeric',month:'2-digit',day:'2-digit'});
function dateToday(date=new Date()){var parts={};accountDate.formatToParts(date).forEach(function(p){parts[p.type]=p.value;});return parts.year+'-'+parts.month+'-'+parts.day;}
document.addEventListener('account-balances',function(event){
 for(const balance of event.detail){
  const account=accounts.find(a=>a.id===balance.id),link=document.querySelector('[data-account-id="'+balance.id+'"]');
  if(!account||!link)continue;
  account.value=balance.value;account.gain=balance.gain;
  const cells=link.closest('tr').cells;
  cells[1].textContent=balance.value.toFixed(2);
  cells[2].textContent=(balance.value-balance.gain).toFixed(2);
  cells[3].textContent=(balance.gain>=0?'+':'')+balance.gain.toFixed(2);
  cells[3].classList.toggle('pl-pos',balance.gain>=0);cells[3].classList.toggle('pl-neg',balance.gain<0);
  link.nextElementSibling.textContent=(account.legacy?'Legacy':account.kind==='ppk'?'PPK':'Savings')+' · '+(balance.ts?dateToday(new Date(balance.ts*1000)):'—');
 }
});
function showGroup(id,show){var group=el(id);group.hidden=!show;group.querySelectorAll('input,select').forEach(function(input){input.disabled=!show;});}
function syncName(){
 var automatic=operation==='create'&&el('manualKind').value==='ppk',input=el('manualName');
 if(automatic){if(!input.disabled)savingsName=input.value;input.value='PPK';}
 else if(operation==='create'&&input.disabled)input.value=savingsName;
 showGroup('manualNameGroup',(operation==='create'||operation==='edit')&&!automatic);
}
function number(id){var input=el(id);return input.value===''?0:input.valueAsNumber;}
var ledgerRequest=0;
var ledgerDate=new Intl.DateTimeFormat('en-GB',{timeZone:'Europe/Warsaw'});
async function loadLedger(){
 var request=++ledgerRequest,account=current,rows=el('manualLedgerRows');
 rows.replaceChildren();el('manualLedgerRetry').hidden=true;el('manualStatus').textContent='Loading history…';
 try{
  var result=await requestJson('/api/savings-entries?id='+account.id+'&version='+encodeURIComponent(account.version));
  if(request!==ledgerRequest||operation!=='history')return;
  if(!result.response.ok||!Array.isArray(result.data))throw new Error(result.data.error||'Could not load history.');
  var entries=result.data, labels=['Saved Daily Balance','Opening Balance','Deposit / Interest','PPK Contributions','PPK Contributions & Valuation','Valuation'];
  el('manualStatus').textContent=entries.length?'':'No saved entries.';
  const today=dateToday();
  for(var i=entries.length-1;i>=0;--i){
   var entry=entries[i],prev=entries[i-1],kind=entry[3],date=ledgerDate.format(new Date(entry[0]*1000));
   var flow=prev?(entry[1]-entry[2]-prev[1]+prev[2])/100:0,pnl=prev?(entry[2]-prev[2])/100:0;
   var row=rows.insertRow();
   var label=(labels[kind]||labels[0])+(dateToday(new Date(entry[0]*1000))>today?' · Scheduled':'');
   [date,label,prev?money.format(flow):'—',prev?money.format(pnl):'—',money.format(entry[1]/100)].forEach(function(value){row.insertCell().textContent=value;});
   var cell=row.insertCell();
   if(cfg.storageWritable!==false&&!account.legacy&&i>0&&(kind!==0||i===entries.length-1)){
    var button=document.createElement('button');button.type='button';button.className='dellink';button.textContent='×';button.dataset.entry=i;button.dataset.legacy=String(kind===0);
    button.setAttribute('aria-label','Remove '+labels[kind]+' from '+date);cell.appendChild(button);
   }
  }
 }catch(error){if(request===ledgerRequest&&operation==='history'){el('manualStatus').textContent=error.message;el('manualLedgerRetry').hidden=false;}}
}
el('manualLedgerRetry').onclick=loadLedger;
el('manualLedgerRows').onclick=function(event){
 var button=event.target.closest('button[data-entry]');
 if(!button||busy||!current)return;
 var prompt=button.dataset.legacy==='true'?'Reverse the entire saved day for ':'Remove this entry and recalculate balances for ';
 if(!confirm(prompt+current.name+'?'))return;
 send(new URLSearchParams({op:'remove-entry',id:current.id,version:current.version,entry:button.dataset.entry,format:'json'}),button);
};
function preview(){
 if(!el('manualDate').disabled&&el('manualDate').value>dateToday()){
  el('manualPreview').textContent='Scheduled for '+el('manualDate').value+'. The current balance stays as shown above.';return;
 }
 var value=current?current.value:0,gain=current?current.gain:0,capital=value-gain;
 if(operation==='valuation'&&current&&current.kind==='ppk'&&value===0&&gain===0){el('manualPreview').textContent='Record PPK contributions first using Contributions. Then update the valuation to calculate fund performance.';return;}
 if(operation==='create'){value=number('manualOpeningValue');capital=number('manualCapital');gain=value-capital;}
 else if(operation==='savings'){value+=number('manualDeposit')+number('manualInterest');gain+=number('manualInterest');capital=value-gain;}
 else if(operation==='ppk-deposit'){var deposit=number('manualEmployee')+number('manualEmployer')+number('manualState');capital+=deposit;value=el('manualValue').value!==''?number('manualValue'):value+deposit;gain=value-capital;}
 else if(operation==='valuation'){if(el('manualValue').value===''){el('manualPreview').textContent='Enter the account value to calculate profit automatically.';return;}value=number('manualValue');gain=value-capital;}
 el('manualPreview').textContent=[value,gain,capital].every(Number.isFinite)?'After saving: balance '+money.format(value)+' PLN · net contributions '+money.format(capital)+' PLN · profit/loss '+money.format(gain)+' PLN':'Check the amounts.';
}
function open(op,id,alreadyOpen){
 if(busy)return;++ledgerRequest;operation=op;current=accounts.find(function(a){return a.id===id;})||null;
 el('manualActionForm').reset();el('manualStatus').textContent='';el('manualDate').value=dateToday();
 el('manualContent').scrollTop=0;
 var title={create:'Add Savings / PPK',edit:'Account Name and Type',savings:'Deposit / Interest','ppk-deposit':'New PPK Contributions',valuation:current&&current.kind==='ppk'?'Update Valuation':'Update Balance',history:'History',delete:'Remove Account'};
 var actions=el('manualAction');actions.replaceChildren();
 if(current){[current.kind==='ppk'?'ppk-deposit':'savings','valuation','history','edit','delete'].forEach(function(action){actions.add(new Option(title[action],action));});actions.value=op;}
 showGroup('manualActionPicker',!!current&&!current.legacy);el('manualDeleteNotice').hidden=op!=='delete';el('manualSubmit').textContent=op==='delete'?'Remove account':'Save';
 el('manualTitle').textContent=title[op]+(current?' — '+current.name:'');
 el('manualBase').textContent=current?'Current balance: '+money.format(current.value)+' PLN · net contributions: '+money.format(current.value-current.gain)+' PLN · profit/loss: '+money.format(current.gain)+' PLN':'';
 showGroup('manualIdentity',op==='create'||op==='edit');showGroup('manualOpening',op==='create');showGroup('manualSavings',op==='savings');showGroup('manualPPK',op==='ppk-deposit');showGroup('manualValuation',op==='ppk-deposit'||op==='valuation');showGroup('manualDateGroup',op!=='edit'&&op!=='delete'&&op!=='history');
 el('manualValue').required=op==='valuation';el('manualValue').value='';
 el('manualValuationHint').textContent=op==='ppk-deposit'?'Optional: current balance from your PPK provider. Otherwise, the balance is the last valuation plus new contributions, with profit unchanged. Update the valuation to include fund performance.':'Enter the current account balance. Recorded net contributions are deducted to calculate profit or loss. Do not enter contributions again.';
 savingsName='';el('manualName').value=current?current.name:'';el('manualKind').value=current&&current.kind==='ppk'?'ppk':'savings';syncName();
 el('manualLedger').hidden=op!=='history';el('manualSubmit').hidden=op==='history';
 el('manualDialog').classList.toggle('show-ledger',op==='history');
 el('manualPreview').hidden=op==='edit'||op==='delete'||op==='history';preview();if(!alreadyOpen)el('manualDialog').showModal();
 if(op==='history')loadLedger();
}
document.getElementById('manualRows').addEventListener('click',function(event){var link=event.target.closest('[data-account-id]');if(!link)return;event.preventDefault();var id=Number(link.dataset.accountId),account=accounts.find(function(a){return a.id===id;});
 if(account)open(account.legacy?'history':account.kind==='ppk'?'ppk-deposit':'savings',id);
});
el('manualAction').onchange=function(){if(current)open(this.value,current.id,true);};
el('manualKind').onchange=syncName;
el('manualAdd').onclick=function(event){event.preventDefault();open('create',-1);};el('manualAdd').hidden=accounts.length>=4;
el('manualClose').onclick=function(){if(!busy)el('manualDialog').close();};
el('manualDialog').addEventListener('cancel',function(event){if(busy)event.preventDefault();});
el('manualActionForm').addEventListener('input',preview);
async function send(body,button){
 if(busy)return;busy=true;button.disabled=true;el('manualClose').disabled=true;
 var inputs=Array.from(el('manualActionForm').querySelectorAll('input:not(:disabled),select:not(:disabled)'));inputs.forEach(function(input){input.disabled=true;});
 el('manualStatus').textContent='Saving…';el('manualGlobalStatus').textContent='';
 try{var result=await requestJson('/manual-action',{method:'POST',body:body}),response=result.response,data=result.data;if(!response.ok||!data.ok)throw new Error(data.error||'Could not save.');location.reload();}
 catch(error){el('manualStatus').textContent=error.message+' If the device response was lost, refresh and check the balance before retrying.';el('manualGlobalStatus').textContent=el('manualStatus').textContent;}
 finally{busy=false;button.disabled=false;el('manualClose').disabled=false;inputs.forEach(function(input){input.disabled=false;});}
}
el('manualActionForm').addEventListener('submit',function(event){
 event.preventDefault();if(busy||operation==='history')return;var form=new FormData(this),body=new URLSearchParams();form.forEach(function(value,key){body.set(key,value);});body.set('op',operation);body.set('format','json');
 if(current){body.set('id',current.id);body.set('version',current.version);}
 if(operation==='delete'&&!confirm('Remove '+current.name+' and its history?'))return;
 if(operation==='create'){body.set('value',body.get('openingValue'));if(el('manualKind').value==='ppk')body.set('name','PPK');}
 if(operation==='create'&&el('manualKind').value==='ppk'&&number('manualOpeningValue')>0&&number('manualCapital')===0){el('manualStatus').textContent='For an existing PPK account, enter total previous contributions too.';return;}
 if(operation==='valuation'&&current.kind==='ppk'&&current.value===0&&current.gain===0&&number('manualValue')>0&&!(current.scheduled&&el('manualDate').value>dateToday())){el('manualStatus').textContent='Record PPK contributions first so they are not counted as profit.';return;}
 if(operation==='savings'&&number('manualDeposit')===0&&number('manualInterest')===0){el('manualStatus').textContent='Enter a deposit or new interest.';return;}
 if(operation==='ppk-deposit'&&number('manualEmployee')+number('manualEmployer')+number('manualState')===0){el('manualStatus').textContent='Enter new contributions. To update only the account value, use Update valuation.';return;}
 send(body,el('manualSubmit'));
});
})();
</script>
)SCRIPT";
