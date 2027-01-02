#pragma once
#include <Arduino.h>
#include "browser_requests.h"
#include "form_style.h"

// Browser draws charts locally; the ESP32 streams one position at a time.
static const char PORTFOLIO_HEAD[] PROGMEM = R"PORTFOLIO(
<head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Portfolio Explorer</title><link rel="icon" href="/favicon.svg">
<style>
:root{color-scheme:dark;--bg:#0a0a0f;--panel:#13131a;--border:#222230;--text:#c8ccd4;--muted:#888;--grid:#2b3040;--accent:#0080ff;--positive:#00cc44;--negative:#ff4444}
html[data-theme=light]{color-scheme:light;--bg:#f0f0f5;--panel:#fff;--border:#d0d0e0;--text:#1a1a2e;--muted:#777;--grid:#dce0e8;--accent:#0080ff;--positive:#008833;--negative:#d32f2f}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font-family:'SF Mono','Fira Mono',monospace}
main{max-width:900px;margin:auto;padding:20px var(--ui-page-gutter) 32px}a{color:#0af;text-decoration:none}html[data-theme=light] a:not([aria-current=page]){color:#005fb8}
header{margin:0 0 var(--ui-panel-gap)}h1{font-size:22px;margin:0 0 8px}p{color:var(--muted);line-height:1.55;font-size:12px;margin:6px 0}
.eyebrow{font-size:10px;font-weight:700;text-transform:uppercase;letter-spacing:2px;color:var(--muted)}.toolbar,.card,.stat{border:1px solid var(--border);background:var(--panel);border-radius:10px}
.toolbar{padding:var(--ui-panel-padding);display:flex;flex-wrap:wrap;align-items:center;gap:12px;justify-content:space-between}
.tabs,.periods{display:flex;flex-wrap:wrap;gap:6px}button,select{min-height:var(--ui-control-height);font:inherit;font-size:var(--ui-action-size);line-height:1.25;border-radius:6px;border:1px solid var(--border);background:transparent;color:var(--text);padding:0 10px;cursor:pointer}button.active{background:var(--accent);color:var(--bg);border-color:var(--accent)}button:hover{border-color:var(--accent)}button:focus-visible,select:focus-visible{outline:2px solid var(--accent);outline-offset:3px}select{height:var(--ui-control-height);font-size:var(--ui-field-size);background:var(--panel);min-width:150px;max-width:100%}.controls{display:flex;flex-wrap:wrap;align-items:center;gap:8px;min-width:0}
#single-wrap[hidden]{display:none}.status{font-size:12px;margin:12px 2px;color:var(--muted);line-height:1.55}.status:has(#status:empty):has(#retry[hidden]){display:none}.warning{color:var(--negative)}#retry{padding:4px 8px;margin-left:8px}
.position-picker{position:relative}#position{min-width:150px;display:flex;justify-content:space-between;gap:18px;align-items:center;background:var(--panel)}#position::after{content:'';flex:0 0 14px;height:14px;background:center/contain no-repeat url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'%3E%3Cpath d='m3 6 5 5 5-5' fill='none' stroke='%237c8394' stroke-width='1.5' stroke-linecap='round' stroke-linejoin='round'/%3E%3C/svg%3E")}#position-list{position:absolute;top:calc(100% + 6px);left:0;min-width:100%;width:max-content;max-width:calc(100vw - 40px);max-height:320px;overflow:auto;z-index:3;background:var(--panel);border:1px solid var(--border);border-radius:8px;padding:5px;box-shadow:0 8px 24px #0004}#position-list[hidden]{display:none}.position-group-label{font-size:10px;color:var(--muted);padding:9px 8px 5px}.position-option{display:flex;align-items:center;text-align:left;gap:18px;width:100%;border:0;border-radius:4px;padding:8px}.position-option:hover,.position-option:focus-visible{background:var(--border)}.position-check{margin-left:auto;visibility:hidden}.position-option[aria-selected=true] .position-check{visibility:visible}#benchmark-status{font-size:11px}#benchmark-retry{padding:4px 8px;margin-top:8px}#benchmark-table td small{display:block;font-size:var(--ui-help-size);color:var(--muted);margin-top:4px}
.stats{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px;margin:16px 0}.stat{padding:var(--ui-panel-padding)}.stat strong{font-size:22px;display:block;margin:9px 0 5px;overflow-wrap:anywhere;font-variant-numeric:tabular-nums;letter-spacing:-.5px}.stat small{font-size:var(--ui-help-size);line-height:1.45;color:var(--muted)}.positive{color:var(--positive)}.negative{color:var(--negative)}
.card{padding:var(--ui-panel-padding);margin-top:var(--ui-panel-gap)}.chart-head{display:flex;justify-content:space-between;align-items:start;gap:10px}.chart-head>div:first-child{min-width:0;overflow-wrap:anywhere}h2{font-size:17px;letter-spacing:-.3px;margin:0 0 5px}.badge{font-size:11px;padding:5px 9px;border-radius:6px;border:1px solid var(--border);white-space:nowrap;color:var(--muted)}
.legend:empty{display:none}.legend{display:flex;flex-wrap:wrap;gap:7px;margin:16px 0 8px}.legend button{padding:0 8px;display:flex;align-items:center;gap:7px}.legend button.off{opacity:.45}.swatch{height:9px;width:9px;border-radius:50%;display:inline-block}.chart{position:relative;height:310px;margin-top:12px}canvas{width:100%;height:100%;display:block;touch-action:pan-y}
.tooltip{position:absolute;pointer-events:none;display:none;top:10px;right:12px;background:var(--panel);border:1px solid var(--border);box-shadow:0 8px 30px #0003;border-radius:9px;padding:10px;font-size:11px;max-width:min(260px,calc(100% - 24px));z-index:1}.tooltip-row{display:flex;justify-content:space-between;gap:16px;margin-top:5px}.tooltip time{color:var(--muted)}.empty{padding:80px 16px;text-align:center;color:var(--muted)}
.table-wrap{overflow-x:auto}table{border-collapse:collapse;width:100%;font-size:12px;font-variant-numeric:tabular-nums}th,td{padding:12px 8px;border-bottom:1px solid var(--border);text-align:left;white-space:nowrap}th{font-size:10px;color:var(--muted);font-weight:600}td button{min-height:0;border:0;padding:0;font-weight:600;display:flex;align-items:center;text-align:left;gap:8px}
@media(max-width:480px){
  .table-wrap :is(table,tbody){display:block}
  .table-wrap thead{position:absolute;width:1px;height:1px;overflow:hidden;clip-path:inset(50%)}
  .table-wrap tbody tr{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:7px 10px;padding:8px 0;border-bottom:1px solid var(--border)}
  .table-wrap td{border:0;padding:0;white-space:normal;overflow-wrap:anywhere;min-width:0}
  .table-wrap td:first-child{grid-column:1/-1}
  .table-wrap td[data-label]::before{content:attr(data-label);display:block;font-size:10px;color:var(--muted);margin-bottom:3px}
}
.note{margin-top:18px;font-size:var(--ui-help-size)}.subtitle{font-size:var(--ui-help-size)}
summary{font-size:var(--ui-action-size);line-height:1.35;cursor:pointer}.basis-note{font-size:var(--ui-help-size);border-left:2px dashed var(--muted);padding-left:8px}
.price-age{display:block;font-size:10px;font-weight:normal;color:var(--muted);margin-top:3px;line-height:1.4}
#benchmark-card .chart-head{flex-wrap:wrap;align-items:center}#benchmark-card .chart-head>div:first-child{flex:1 1 300px}#benchmark-card .periods{flex:0 0 auto}
@media(max-width:820px){.stats{grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}.stat strong{font-size:clamp(13px,3.8vw,22px)}}
@media(max-width:600px){
  .stat strong{font-size:clamp(13px,3.8vw,18px)}
  .chart{height:280px}
  .toolbar{gap:10px}
  .toolbar .tabs,.toolbar .controls,.periods{width:100%;display:grid}
  .toolbar .tabs{grid-template-columns:repeat(3,minmax(0,1fr))}
  .toolbar .tabs button{padding:4px 5px}
  .toolbar .controls{grid-template-columns:minmax(0,1fr)}
  .toolbar :is(select,#position){width:100%;min-width:0}
  #position-list{max-width:100%}
  .position-option{overflow-wrap:anywhere}
  .periods{grid-template-columns:repeat(6,minmax(0,1fr))}
  .periods button{padding-inline:4px}
  #benchmark-card .periods{flex:1 0 100%}
}
body:has(#charts-loading:not([hidden])){overflow:hidden;overscroll-behavior:none}
#charts-loading[hidden],#spinner[hidden]{display:none}
#charts-loading{position:fixed;inset:0;display:grid;place-items:center;z-index:10;padding:16px;background:var(--bg);background:color-mix(in srgb,var(--bg) 88%,transparent);text-align:center;outline:none}
.loading-panel{width:min(100%,360px);padding:26px 20px;background:var(--panel);border:1px solid var(--border);border-radius:10px}
.loading-panel h2{margin:14px 0 6px}.loading-panel p{margin:6px 0 0}.loading-panel a{display:inline-block;margin-top:12px}.loading-panel a[hidden]{display:none}
.loading-wheel{display:block;width:40px;height:40px;margin:auto;border:3px solid var(--border);border-top-color:var(--accent);border-right-color:var(--accent);border-radius:50%;animation:loading-turn .8s linear infinite}
@keyframes loading-turn{to{transform:rotate(360deg)}}@media(prefers-reduced-motion:reduce){.loading-wheel{animation:none}}
#chart-year{min-width:0}
</style>
)PORTFOLIO";

static const char PORTFOLIO_HTML[] PROGMEM = R"PORTFOLIO(
<div id="charts-loading" role="dialog" aria-modal="true" aria-labelledby="load-title" tabindex="-1">
<div class="loading-panel">
<span id="spinner" class="loading-wheel" aria-hidden="true"></span><h2 id="load-title">Loading charts</h2>
<p id="load-stage" role="status">Connecting to the ESP32. This can take a moment.</p>
<a id="load-reload" href="/portfolio" hidden>Reload Charts</a>
<noscript><p>Charts requires JavaScript.</p><a href="/">Tracker</a></noscript>
</div></div>
<script>
document.addEventListener('DOMContentLoaded',function(){
 if(document.documentElement.dataset.chartsReady==='true')return;
 document.getElementById('spinner').hidden=true;
 document.getElementById('load-title').textContent='Charts could not start';
 document.getElementById('load-stage').textContent='The page did not finish loading.';
 document.getElementById('load-reload').hidden=false;
});
</script>
<main id="charts-content" inert aria-busy="true">
<nav class="page-tabs" aria-label="Pages"><a href="/">Tracker</a><a href="/portfolio" aria-current="page">Charts</a></nav>
<header><h1>Portfolio Charts</h1><p>Select a position or compare your portfolio. Values and profit are shown separately in PLN.</p></header>
<div class="toolbar">
<div class="tabs" aria-label="View"><button data-mode="total" class="active" aria-pressed="true">Total Portfolio</button><button data-mode="compare" aria-pressed="false">Compare Positions</button><button data-mode="single" aria-pressed="false">Single Position</button></div>
<div class="controls"><div id="single-wrap" class="position-picker" hidden><button id="position" type="button" aria-label="Position" aria-haspopup="listbox" aria-expanded="false" aria-controls="position-list">Select Position</button><div id="position-list" role="listbox" aria-label="Position" hidden></div></div>
<select id="chart-year" aria-label="Calendar year"><option value="all">All years</option></select><div class="periods" aria-label="Period"><button data-range="30">1M</button><button data-range="90">3M</button><button data-range="180">6M</button><button data-range="ytd" title="January 1 to the latest valuation">YTD</button><button data-range="365">1Y</button><button data-range="all" class="active" aria-pressed="true">ALL</button></div></div>
</div>
<div class="status" role="status" aria-live="polite"><span id="status">Loading saved positions…</span><button id="retry" hidden>Retry failed positions</button></div>
<div class="stats">
<div class="stat"><div class="eyebrow">Current Value</div><strong id="value">—</strong><small id="scope">All positions</small></div>
<div class="stat"><div class="eyebrow">Cumulative P&amp;L</div><strong id="gain">—</strong><small>Profit from recorded transactions</small></div>
<div class="stat"><div class="eyebrow">P&amp;L Change</div><strong id="change">—</strong><small id="period-label">Over the visible period</small><small id="period-roi" hidden></small></div>
<div class="stat"><div class="eyebrow">Net Cash Contributed</div><strong id="capital">—</strong><small>Contributions minus withdrawals</small></div>
</div>
<section class="card"><div class="chart-head"><div><h2 id="value-title">Portfolio Value</h2><p class="subtitle" id="value-description">Deposits and withdrawals change this balance.</p></div><span class="badge">PLN</span></div><div id="legend" class="legend"></div><div class="chart"><canvas id="value-chart" role="img" aria-label="History of position values in PLN"></canvas><div class="tooltip" id="value-tip"></div></div></section>
<section class="card"><div class="chart-head"><div><h2 id="gain-title">Profit &amp; Loss</h2><p class="subtitle" id="gain-description">Cumulative profit, including realized sales and saved account valuations.</p></div><span class="badge">PLN · P&amp;L</span></div><p class="basis-note" id="basis-note" hidden></p><div class="chart"><canvas id="gain-chart" role="img" aria-label="History of position profit and loss in PLN"></canvas><div class="tooltip" id="gain-tip"></div></div></section>
<section class="card" id="funding-card" hidden><details open><summary>2027 contributions · plan vs. actual</summary>
<div class="table-wrap"><table><thead><tr><th>Month</th><th>Plan · PLN</th><th>Actual · PLN</th><th>Difference · PLN</th></tr></thead><tbody id="funding-rows"></tbody></table></div>
<p class="hint">Actual shows gross new deposits, externally funded EDO purchases and BTC purchases. Internal transfers, PPK, interest and fees are outside this budget.</p>
<p class="hint" id="oki-average"></p></details></section>
<section class="card" id="benchmark-card"><div class="chart-head"><div><h2>Tickers vs. Benchmarks</h2><p class="subtitle">Your tickers only, including crypto and gold. Savings and PPK are excluded.</p></div><div class="periods" aria-label="Benchmark Period"><button type="button" data-range="30">1M</button><button type="button" data-range="90">3M</button><button type="button" data-range="180">6M</button><button type="button" data-range="ytd" title="January 1 to the latest valuation">YTD</button><button type="button" data-range="365">1Y</button><button type="button" data-range="all" class="active" aria-pressed="true">ALL</button></div></div><p id="benchmark-period"></p><div class="table-wrap"><table id="benchmark-table"><thead><tr><th>Portfolio / ETF</th><th>Value · PLN</th><th id="benchmark-gain-heading">P&amp;L · PLN</th><th id="benchmark-return-heading">Return · %</th><th>Portfolio Lead · PLN</th></tr></thead><tbody id="benchmarks"></tbody></table></div><p id="benchmark-status" role="status" aria-live="polite">Loading benchmark prices…</p><button id="benchmark-retry" hidden>Retry Benchmarks</button><p class="note">Uses the same period as the charts. For shorter periods, each ETF starts with your tickers' opening value and follows the same purchases and sale withdrawals. ALL starts with the first recorded purchase. P&amp;L excludes added capital; Return = period P&amp;L / (opening value + purchases), not an annualized or time-weighted return. Fractional ETF units and PLN exchange rates are used; period boundaries use available samples. No extra fees or taxes are assumed; cash dividends on your tickers are excluded. Positive Portfolio Lead means your tickers did better.</p></section>
<section class="card"><div class="chart-head"><div><h2>Position Breakdown</h2><p class="subtitle">Select a name to inspect it. Values below use the latest available date.</p></div></div><div class="table-wrap"><table><thead><tr><th>Position</th><th>Value · PLN</th><th>P&amp;L · PLN</th><th>Net Cash · PLN</th><th>History From</th></tr></thead><tbody id="breakdown"></tbody></table></div></section>
<p class="note">Market history uses recorded buy/sell quantities, closing prices and historical PLN exchange rates. P&amp;L includes realized gains from recorded sales and unrealized gains on remaining holdings. Fees count only if included in your PLN unit price; cash dividends are not tracked automatically. Manual valuations stay constant until your next entry; missing market data appears as a gap.</p>
<p id="details" class="note"></p>
</main>
)PORTFOLIO";

static const char PORTFOLIO_SCRIPT[] PROGMEM = R"PORTFOLIO(
<script>
(function(){
'use strict';
var config=JSON.parse(document.getElementById('portfolio-config').textContent);
var palette=['#45b6fe','#a78bfa','#f8b84e','#4dd6a1','#f778a1','#57d5da','#e2d06b','#abdc72','#fb9062','#91a1f8','#d789df','#66c5a2'];
var colorOrder=config.positions.map(function(p){return p.kind+'|'+p.name;}).sort();
var positions=config.positions.map(function(p,i){p.id=i;p.color=palette[colorOrder.indexOf(p.kind+'|'+p.name)%palette.length];p.data=null;p.error='';p.hidden=false;return p;});
var state={mode:'total',range:'all',year:'all',single:positions.length?positions[0].id:0};
var query=new URLSearchParams(location.search),requested=positions.find(function(p){return p.name===query.get('name')&&p.kind===query.get('kind');});
if(requested){state.mode='single';state.single=requested.id;}
var charts={};var el=function(id){return document.getElementById(id);};
var benchmarks=[{name:'S&P 500',symbol:'SXR8.DE',data:null,error:''},{name:'FTSE All-World',symbol:'VWCE.DE',data:null,error:''}];
var money=new Intl.NumberFormat('pl-PL',{minimumFractionDigits:2,maximumFractionDigits:2});
var shortMoney=new Intl.NumberFormat('en',{notation:'compact',maximumFractionDigits:1});
var dateFmt=new Intl.DateTimeFormat('en-GB',{timeZone:'UTC',day:'2-digit',month:'short',year:'2-digit'});
var warsaw=new Intl.DateTimeFormat('en-CA',{timeZone:'Europe/Warsaw',year:'numeric',month:'2-digit',day:'2-digit'});
function day(ts){var d=warsaw.formatToParts(new Date(ts*1000)),parts={};d.forEach(function(p){parts[p.type]=p.value;});return Date.UTC(Number(parts.year),Number(parts.month)-1,Number(parts.day));}
function fmt(n){return n===null||!Number.isFinite(n)?'—':money.format(n);}
function signed(n){return n===null||!Number.isFinite(n)?'—':(n>0?'+':'')+fmt(n);}
function finite(n){return typeof n==='number'&&Number.isFinite(n);}
var quoteError='',loading=false;
var cashFlows=(config.cashFlows||[]).map(function(f){return [day(f[0]),f[1]];}).sort(function(a,b){return a[0]-b[0];});
// Benchmark math: pure functions also exercised by the native test runner.
function benchmarkCash(flows,until){
 var invested=0,withdrawn=0;flows.forEach(function(f){if(f[0]>until)return;if(!finite(f[1]))throw new Error('Invalid transaction amount.');if(f[1]>0)invested+=f[1];else withdrawn-=f[1];});
 return {invested:invested,withdrawn:withdrawn,net:invested-withdrawn};
}
function simulateBenchmark(flows,points,until){
 var cash=benchmarkCash(flows,until),daily=new Map(),units=0;
 flows.forEach(function(f){if(f[0]<=until)daily.set(f[0],(daily.get(f[0])||0)+f[1]);});
 Array.from(daily.entries()).sort(function(a,b){return a[0]-b[0];}).forEach(function(f){
  if(f[1]===0)return;var q=at(points,f[0]);if(!q||!finite(q[1])||q[1]<=0)throw new Error('Missing ETF or FX price for a transaction date.');
  units+=f[1]/q[1];if(units < -1e-8)throw new Error('ETF value cannot cover a recorded sale withdrawal.');units=Math.max(0,units);
 });
 var last=at(points,until);if(units>0&&(!last||!finite(last[1])||last[1]<=0))throw new Error('Missing current ETF or FX price.');
 var value=units>0?units*last[1]:0,gain=value-cash.net;
 return {value:value,gain:gain,returnPct:cash.invested>0?gain/cash.invested*100:null};
}
function periodCash(flows,from,until){return benchmarkCash(flows.filter(function(f){return f[0]>from;}),until);}
function simulateBenchmarkPeriod(flows,points,from,until,opening){
 if(!finite(opening)||opening<0||until<from)throw new Error('Invalid opening portfolio value or period.');
 var cash=periodCash(flows,from,until),periodFlows=flows.filter(function(f){return f[0]>from&&f[0]<=until;}),seed=[];
 if(opening>0)seed.push([from,opening]);
 var result=simulateBenchmark(seed.concat(periodFlows),points,until),capital=opening+cash.invested;
 return {value:result.value,gain:result.value-opening-cash.net,returnPct:capital>0?(result.value-opening-cash.net)/capital*100:null};
}
// Benchmark math end.
function tickerTotalsAt(tickers,t){
 var value=0,gain=0;
 for(var i=0;i<tickers.length;i++){
  var p=tickers[i];if(!p.data)return null;
  if(p.data.start&&day(p.data.start)>t)continue;
  var q=at(p.data.points,t);if(!q||!finite(q[1])||!finite(q[2]))return null;
  value+=q[1];gain+=q[2];
 }
 return {value:value,gain:gain};
}
function gainClass(node,n){node.classList.remove('positive','negative');if(finite(n))node.classList.add(n>=0?'positive':'negative');}
function selected(){return positions.filter(function(p){return state.mode==='single'?p.id===state.single:state.mode==='total'||!p.hidden;});}
function lastPoint(p){return p.data&&p.data.points.length?p.data.points[p.data.points.length-1]:null;}
function activeSeries(){
 return selected().filter(function(p){return p.data;}).map(function(p){return {name:p.name,color:p.color,step:p.kind==='manual'||(p.kind==='strategy'&&p.account!==5&&p.account!==6),points:p.data.points,start:p.data.start?day(p.data.start):Infinity,reconciliation:p.data.reconciliation};});
}
function totalSeries(){
 var chosen=selected();if(!chosen.length||chosen.some(function(p){return !p.data;}))return null;
 var times=Array.from(new Set(chosen.flatMap(function(p){return p.data.points.map(function(q){return q[0];});}))).sort(function(a,b){return a-b;});
 var cursors=chosen.map(function(){return -1;});
 var points=times.map(function(t){var value=0,gain=0,capital=0,capitalKnown=true,valid=true,priceDate=0,fxDate=0;chosen.forEach(function(p,i){while(cursors[i]+1<p.data.points.length&&p.data.points[cursors[i]+1][0]<=t)cursors[i]++;var q=cursors[i]>=0?p.data.points[cursors[i]]:null;if(q){if(finite(q[5]))capital+=q[5];else capitalKnown=false;if(!finite(q[1])||!finite(q[2]))valid=false;else{value+=q[1];gain+=q[2];if(q[3]>0)priceDate=priceDate?Math.min(priceDate,q[3]):q[3];if(q[4]>0)fxDate=fxDate?Math.min(fxDate,q[4]):q[4];}}});return [t,valid?value:null,valid?gain:null,priceDate,fxDate,capitalKnown?capital:null];});
 return {name:state.mode==='single'?chosen[0].name:state.mode==='compare'?'Selected total':'Total portfolio',color:state.mode==='single'?chosen[0].color:getComputedStyle(document.documentElement).getPropertyValue('--text').trim(),step:chosen.every(function(p){return p.kind!=='ticker';}),points:points,start:Math.min.apply(null,chosen.map(function(p){return p.data.start?day(p.data.start):Infinity;})),total:state.mode!=='single'};
}
function rangeStart(until,range){
 // Timeline dates are Warsaw calendar days encoded as UTC midnight.
 return range==='ytd'?Date.UTC(new Date(until).getUTCFullYear(),0,1):until-Number(range)*86400000;
}
function timeWindow(series){
 var points=series.flatMap(function(s){return s.points;}),now=day(Date.now()/1000);
 var last=points.length?Math.max.apply(null,points.map(function(p){return p[0];})):now;
 var yearStart=state.year==='all'?-Infinity:Date.UTC(Number(state.year),0,1);
 if(state.year!=='all')last=Math.min(last,Date.UTC(Number(state.year),11,31));
 var start=state.range==='all'?Math.min.apply(null,series.map(function(s){return s.start;})):rangeStart(last,state.range);
 if(!Number.isFinite(start))start=last;
 return {from:Math.min(last,Math.max(start,yearStart)),to:last,yearStart:yearStart,empty:last<yearStart};
}
function at(points,t){var last=null;for(var i=0;i<points.length&&points[i][0]<=t;i++)last=points[i];return last;}
function periodROI(points,from,to){
 if(!points.length||from>to)return null;
 var first=at(points,from),last=at(points,to);
 if(!last||!finite(last[1])||(first&&(!finite(first[1])||!finite(first[5]))))return null;
 var baseline=first?first[1]:0, capital=first?first[5]:0, weighted=0, net=0, span=to-from;
 for(var p of points){
  if(p[0]<=from||p[0]>to)continue;
  if(!finite(p[5]))return null;
  var flow=p[5]-capital;capital=p[5];net+=flow;
  weighted+=flow*(span>0?(to-p[0])/span:0);
 }
 return baseline+weighted>0.005?(last[1]-baseline-net)/(baseline+weighted)*100:null;
}
function renderSummary(total,window){
 var last=total&&!window.empty?at(total.points,window.to):null;
 el('value').textContent=last&&finite(last[1])?fmt(last[1])+' PLN':'—';el('gain').textContent=last&&finite(last[2])?signed(last[2])+' PLN':'—';gainClass(el('gain'),last?last[2]:null);
 el('capital').textContent=last&&finite(last[1])&&finite(last[2])?fmt(last[1]-last[2])+' PLN':'—';
 var opening=window.from===window.yearStart||(state.range==='all'&&state.year==='all')?window.from-86400000:window.from;
 var first=total?at(total.points,opening):null;
 if(!first&&total&&total.points.length)first=total.points[0];
 var change=first&&last&&finite(first[2])&&finite(last[2])?last[2]-first[2]:null;
 el('change').textContent=finite(change)?signed(change)+' PLN':'—';gainClass(el('change'),change);
 el('scope').textContent=state.mode==='single'?(selected()[0]?selected()[0].name:'No position'):state.mode==='compare'?'Selected positions':'All positions';
 el('period-label').textContent=window.empty?'No valuations in '+state.year:dateFmt.format(new Date(window.from))+' — '+dateFmt.format(new Date(window.to));
 var roi=total&&config.strategy&&!window.empty?periodROI(total.points,opening,window.to):null;
 el('period-roi').hidden=!config.strategy;el('period-roi').textContent=' · Modified Dietz ROI: '+(finite(roi)?signed(roi)+'%':'—');
}
function renderLegend(){
 el('legend').replaceChildren();
 positions.forEach(function(p){if(state.mode==='single'&&p.id!==state.single)return;var b=document.createElement('button');b.type='button';b.className=p.hidden&&state.mode==='compare'?'off':'';b.setAttribute('aria-pressed',String(!(p.hidden&&state.mode==='compare')));var dot=document.createElement('span');dot.className='swatch';dot.style.background=p.color;b.appendChild(dot);b.appendChild(document.createTextNode(p.name+(p.legacy?' · Legacy':'')));b.onclick=function(){if(state.mode==='compare'){p.hidden=!p.hidden;render();}else{state.mode='single';state.single=p.id;render();}};el('legend').appendChild(b);});
}
function renderTable(until){
 el('breakdown').replaceChildren();
 positions.forEach(function(p){var q=p.data?at(p.data.points,until):null,tr=document.createElement('tr'),name=document.createElement('td'),b=document.createElement('button'),dot=document.createElement('span');dot.className='swatch';dot.style.background=p.color;b.appendChild(dot);b.appendChild(document.createTextNode(p.name+(p.legacy?' · Legacy':'')));b.onclick=function(){state.mode='single';state.single=p.id;render();window.scrollTo({top:0,behavior:'smooth'});};name.appendChild(b);tr.appendChild(name);
 [q?fmt(q[1]):'—',q?signed(q[2]):'—',q&&finite(q[1])&&finite(q[2])?fmt(q[1]-q[2]):'—',p.data&&p.data.start?dateFmt.format(new Date(day(p.data.start))):'—'].forEach(function(v,i){var td=document.createElement('td');td.dataset.label=['Value · PLN','P&L · PLN','Net Cash · PLN','History From'][i];td.textContent=v;if(i===1&&q)gainClass(td,q[2]);tr.appendChild(td);});el('breakdown').appendChild(tr);});
}
function renderBenchmarks(){
 var tickers=positions.filter(function(p){return p.kind==='ticker';}),ends=[];
 tickers.forEach(function(p){var q=lastPoint(p);if(q)ends.push(q[0]);});
 benchmarks.forEach(function(b){if(b.data&&b.data.points.length)ends.push(b.data.points[b.data.points.length-1][0]);});
 var until=ends.length?Math.min.apply(null,ends):day(Date.now()/1000);
 if(state.year!=='all')until=Math.min(until,Date.UTC(Number(state.year),11,31));
 var cash=benchmarkCash(cashFlows,until);
 el('benchmarks').replaceChildren();
 if(state.year!=='all'&&until<Date.UTC(Number(state.year),0,1)){el('benchmark-period').textContent='';el('benchmark-status').textContent='No valuations in '+state.year+'.';el('benchmark-retry').hidden=true;return;}
 if(!tickers.length||!cash.invested){el('benchmark-period').textContent='';el('benchmark-status').textContent='Record ticker purchases in the tracker to compare performance.';el('benchmark-retry').hidden=true;return;}
 var from=state.range==='all'?cashFlows[0][0]:Math.max(cashFlows[0][0],rangeStart(until,state.range)),limited=from>cashFlows[0][0];
 if(state.year!=='all'){from=Math.max(from,Date.UTC(Number(state.year),0,1)-86400000);limited=from>cashFlows[0][0];}
 var opening=limited?tickerTotalsAt(tickers,from):{value:0,gain:0},period=limited?periodCash(cashFlows,from,until):cash;
 el('benchmark-period').textContent=dateFmt.format(new Date(from))+' — '+dateFmt.format(new Date(until))+(limited?' · Opening value: '+(opening?fmt(opening.value):'—')+' PLN · Purchases: ':' · Total purchases: ')+fmt(period.invested)+' PLN';
 el('benchmark-gain-heading').textContent=limited?'Period P&L · PLN':'P&L · PLN';el('benchmark-return-heading').textContent=limited?'Period Return · %':'Return · %';
 var end=tickerTotalsAt(tickers,until),portfolio=null,errors=[];
 if(end&&opening){var capital=opening.value+period.invested,gain=end.value-opening.value-period.net;portfolio={value:end.value,gain:gain,returnPct:capital>0?gain/capital*100:null};}
 else errors.push('Ticker history incomplete at a period boundary; portfolio result is unavailable.');
 var rows=[{name:'My Tickers',symbol:'Savings & PPK excluded',result:portfolio}];
 benchmarks.forEach(function(b){var result=null;b.failed=false;if(b.data&&opening){try{result=limited?simulateBenchmarkPeriod(cashFlows,b.data.points,from,until,opening.value):simulateBenchmark(cashFlows,b.data.points,until);}catch(error){b.failed=true;errors.push(b.name+': '+error.message);}}else if(b.error)errors.push(b.name+': '+b.error);rows.push({name:b.name,symbol:b.symbol,result:result});});
 rows.forEach(function(row,i){var tr=document.createElement('tr'),label=document.createElement('td'),name=document.createElement('strong'),symbol=document.createElement('small');name.textContent=row.name;symbol.textContent=row.symbol;label.append(name,symbol);tr.appendChild(label);var r=row.result,lead=i>0&&r&&portfolio?portfolio.gain-r.gain:null;
  [r?fmt(r.value):'—',r?signed(r.gain):'—',r&&finite(r.returnPct)?signed(r.returnPct)+'%':'—',finite(lead)?signed(lead):'—'].forEach(function(value,k){var cell=document.createElement('td');cell.dataset.label=['Value · PLN','P&L · PLN','Return · %','Portfolio Lead · PLN'][k];cell.textContent=value;if(k===1&&r)gainClass(cell,r.gain);if(k===2&&r)gainClass(cell,r.returnPct);if(k===3)gainClass(cell,lead);tr.appendChild(cell);});el('benchmarks').appendChild(tr);
 });
 var weekly=benchmarks.some(function(b){return b.data&&b.data.weekly;});
 el('benchmark-status').textContent=errors.length?errors.join(' '):benchmarks.some(function(b){return !b.data;})?'Waiting for benchmark prices…':'Same cash flows compared in PLN.';
 if(weekly)el('benchmark-status').textContent+=' Older benchmark prices use weekly closes; transaction-date estimates are approximate.';
 el('benchmark-status').classList.toggle('warning',!!errors.length);el('benchmark-retry').hidden=!benchmarks.some(function(b){return b.error||b.failed;});
}
function closePicker(focus){el('position-list').hidden=true;el('position').setAttribute('aria-expanded','false');if(focus)el('position').focus();}
function openPicker(){el('position-list').hidden=false;el('position').setAttribute('aria-expanded','true');var option=el('position-list').querySelector('[aria-selected=true]')||el('position-list').querySelector('[role=option]');if(option)option.focus();}
function renderPicker(){
 var chosen=positions.find(function(p){return p.id===state.single;});el('position').textContent=chosen?chosen.name:'Select Position';
 el('position-list').querySelectorAll('[role=option]').forEach(function(option){option.setAttribute('aria-selected',String(Number(option.dataset.position)===state.single));});
 if(state.mode!=='single')closePicker(false);
}
function renderFunding(){
 var show=config.strategy&&(state.year==='all'||Number(state.year)===config.strategyYear);
 el('funding-card').hidden=!show;if(!show)return;
 var body=el('funding-rows'),plan=config.plan.reduce(function(total,row){return total+row[2];},0),actual=Array(12).fill(0);
 for(var record of config.contributions||[]){
  var d=new Date(day(record[0]));
  if(d.getUTCFullYear()===config.strategyYear&&[0,2,3,4,5].includes(record[1]))actual[d.getUTCMonth()]+=record[2];
 }
 body.replaceChildren();
 function add(label,target,value){var row=body.insertRow();[label,fmt(target/100),fmt(value/100),signed((value-target)/100)].forEach(function(text,index){var td=row.insertCell();td.textContent=text;td.dataset.label=['Month','Plan · PLN','Actual · PLN','Difference · PLN'][index];});}
 var monthFmt=new Intl.DateTimeFormat('en',{month:'long',timeZone:'UTC'});
 actual.forEach(function(value,m){add(monthFmt.format(Date.UTC(config.strategyYear,m,1)),plan,value);});
 add('Annual total',12*plan,actual.reduce(function(a,b){return a+b;},0));
 var start=Date.UTC(config.strategyYear,0,1),until=Math.min(day(Date.now()/1000),Date.UTC(config.strategyYear,11,31));
 var tracked=positions.filter(function(p){return p.account===6||p.account===4;}),savings=tracked.find(function(p){return p.account===6;});
 var count=0,total=0,saved=0,complete=savings&&tracked.every(function(p){return p.data&&!p.error;});
 if(complete)for(var d=start;d<=until;d+=86400000){
  var values=tracked.map(function(p){
   var point=at(p.data.points,d),value=point?point[1]:0;
   return p.account===4&&p.kind==='strategy'&&finite(value)?Math.max(0,value):value;
  });
  if(values.some(function(value){return !finite(value);})) {complete=false;break;}
  total+=values.reduce(function(balance,value){return balance+value;},0);saved+=values[tracked.indexOf(savings)];count++;
 }
 el('oki-average').textContent='OKI estimated daily averages · '+(complete&&count?'tracked assets '+fmt(total/count)+' / '+fmt(config.okiThreshold/100)+' PLN, savings '+fmt(saved/count)+' / '+fmt(config.okiSavingsThreshold/100)+' PLN.':'awaiting valuations for '+config.strategyYear+'.')+' Uses EDO within OKI, recorded PLN cash and sampled ETF values. Use the statements from all your OKI providers for the statutory average and tax.';
}
function render(){
 if(loading)return;
 el('single-wrap').hidden=state.mode!=='single';renderPicker();
 document.querySelectorAll('[data-mode]').forEach(function(b){var a=b.dataset.mode===state.mode;b.classList.toggle('active',a);b.setAttribute('aria-pressed',String(a));});
 document.querySelectorAll('[data-range]').forEach(function(b){var a=b.dataset.range===state.range;b.classList.toggle('active',a);b.setAttribute('aria-pressed',String(a));});
 var series=activeSeries(),total=totalSeries();
 var window=timeWindow(series);renderSummary(total,window);renderLegend();renderTable(window.empty?0:window.to);renderFunding();
 el('value-title').textContent=state.mode==='single'?(selected()[0]?selected()[0].name:'Position')+' · Value':state.mode==='compare'?'Compare Position Values':'Portfolio & Position Values';
 el('gain-title').textContent=state.mode==='single'?(selected()[0]?selected()[0].name:'Position')+' · Profit & Loss':'Profit & Loss by Position';
 var single=state.mode==='single'?selected()[0]:null;
 el('value-description').textContent=single?.name==='XAUT-USD'?'Held ounces × XAUT price converted to PLN. Purchases increase the number of ounces.':single?.kind==='ticker'?'The market price in PLN multiplied by the number of units held.':'Deposits and withdrawals change this balance.';
 el('gain-description').textContent=single?.kind==='ticker'?'Cumulative P&L from held and sold units.':single?'Cumulative P&L from saved account values.':'Cumulative profit, including realized sales and saved account valuations.';
 if(window.empty)series=[];
 var notes=series.filter(function(s){return s.reconciliation&&day(s.reconciliation.date)>=window.from&&day(s.reconciliation.date)<=window.to;});
 var note=el('basis-note');note.hidden=!notes.length;
 if(notes.length===1&&single){
  var correction=notes[0].reconciliation;
  note.textContent=dateFmt.format(new Date(day(correction.date)))+' · Cost basis reconciled from '+fmt(correction.beforePLN)+' to '+fmt(correction.afterPLN)+' PLN.'
   +(single.name==='XAUT-USD'?' Earlier P&L uses recorded estimates of the gold purchase costs.':'');
 }else note.textContent='Dashed markers show where recorded quantities or purchase costs were reconciled.';
 draw('value-chart','value-tip',series,window,1);draw('gain-chart','gain-tip',series,window,2);
 el('details').textContent=positions.some(function(p){return p.data&&p.data.weekly;})?'Older market histories use weekly closes. The displayed amount of P&L is not an annualized or time-weighted return.':'The displayed amount of P&L is not an annualized or time-weighted return.';
 renderLoadStatus();
 renderBenchmarks();
}
function draw(id,tipId,series,window,metric){
 var canvas=el(id),rect=canvas.getBoundingClientRect(),dpr=windowDeviceRatio(),w=rect.width,h=rect.height;
 canvas.width=Math.round(w*dpr);canvas.height=Math.round(h*dpr);var ctx=canvas.getContext('2d');ctx.scale(dpr,dpr);
 var styles=getComputedStyle(document.documentElement),text=styles.getPropertyValue('--muted'),grid=styles.getPropertyValue('--grid');
 var left=w<450?55:78,right=14,top=14,bottom=32,cw=w-left-right,ch=h-top-bottom;
 var filtered=series.map(function(s){var points=s.points.filter(function(p){return p[0]>=window.from&&p[0]<=window.to&&p[0]>=s.start;});var previous=at(s.points,window.from);if(previous&&window.from>=s.start&&(!points.length||points[0][0]>window.from))points.unshift([window.from].concat(previous.slice(1)));return Object.assign({},s,{visible:points});});
 var values=filtered.flatMap(function(s){return s.visible.map(function(p){return p[metric];}).filter(finite);});
 var font=getComputedStyle(canvas);ctx.font=font.getPropertyValue('--ui-help-size').trim()+' '+font.fontFamily;ctx.fillStyle=text;
 if(!values.length){ctx.textAlign='center';ctx.fillText('No data for the selected positions and period.',w/2,h/2);charts[id]=null;return;}
 var lo=Math.min.apply(null,values),hi=Math.max.apply(null,values);
 if(metric===2){lo=Math.min(0,lo);hi=Math.max(0,hi);}var pad=Math.max(1,(hi-lo)*.08);lo-=pad;hi+=pad;
 var x=function(t){return left+(t-window.from)/Math.max(86400000,window.to-window.from)*cw;},y=function(v){return top+(hi-v)/(hi-lo)*ch;};
 ctx.textAlign='right';for(var i=0;i<=4;i++){var yy=top+i*ch/4,v=hi-i*(hi-lo)/4;ctx.strokeStyle=grid;ctx.lineWidth=1;ctx.beginPath();ctx.moveTo(left,yy);ctx.lineTo(w-right,yy);ctx.stroke();ctx.fillStyle=text;ctx.fillText(shortMoney.format(v),left-9,yy+4);}
 ctx.textAlign='left';ctx.fillText(dateFmt.format(new Date(window.from)),left,h-6);ctx.textAlign='right';ctx.fillText(dateFmt.format(new Date(window.to)),w-right,h-6);
 if(metric===2){
  var markers=new Set(filtered.filter(function(s){return s.reconciliation;}).map(function(s){return day(s.reconciliation.date);}));
  ctx.strokeStyle=text;ctx.lineWidth=1;ctx.setLineDash([4,4]);
  markers.forEach(function(t){if(t<window.from||t>window.to)return;ctx.beginPath();ctx.moveTo(x(t),top);ctx.lineTo(x(t),top+ch);ctx.stroke();});
  ctx.setLineDash([]);
 }
 filtered.forEach(function(s){
 ctx.strokeStyle=s.color;ctx.fillStyle=s.color;ctx.lineWidth=2;ctx.beginPath();var previous=null;
 var adjusted=metric===2&&s.reconciliation?day(s.reconciliation.date):Infinity;
 s.visible.forEach(function(p){
  if(!finite(p[metric])){previous=null;return;}
  var xx=x(p[0]),yy=y(p[metric]);
  if(!previous||previous[0]<adjusted&&p[0]>=adjusted)ctx.moveTo(xx,yy);
  else{if(s.step)ctx.lineTo(xx,y(previous[metric]));ctx.lineTo(xx,yy);}
  previous=p;
 });ctx.stroke();
 // Mark both sides of a reconciliation when a segment contains one point.
 var valid=s.visible.filter(function(p){return finite(p[metric]);}),endpoint=valid.at(-1);
 if(endpoint){
  var before=endpoint[0]>=adjusted?valid.filter(function(p){return p[0]<adjusted;}).at(-1):null;
  (before?[before,endpoint]:[endpoint]).forEach(function(p){ctx.beginPath();ctx.arc(x(p[0]),y(p[metric]),3.4,0,Math.PI*2);ctx.fill();});
 }
 });
 charts[id]={series:filtered,window:window,x:x,y:y,metric:metric,left:left,cw:cw,tipId:tipId};
}
function windowDeviceRatio(){return Math.min(2,window.devicePixelRatio||1);}
function priceAge(point,t,total){
 var notes=[];if(!finite(point[1]))return '';
 if(point[3]>0&&day(point[3])<t)notes.push((total?'Oldest price from ':'Price from ')+dateFmt.format(new Date(day(point[3]))));
 if(point[4]>0&&day(point[4])<t)notes.push((total?'Oldest FX from ':'FX from ')+dateFmt.format(new Date(day(point[4]))));
 return notes.join(' · ');
}
function pointer(id,event){
 var c=charts[id];if(!c)return;var canvas=el(id),rect=canvas.getBoundingClientRect(),px=Math.max(c.left,Math.min(c.left+c.cw,event.clientX-rect.left));
 var t=c.window.from+(px-c.left)/c.cw*(c.window.to-c.window.from),times=c.series.flatMap(function(s){return s.visible.map(function(p){return p[0];});});if(!times.length)return;
 var nearest=times.reduce(function(a,b){return Math.abs(b-t)<Math.abs(a-t)?b:a;});var tip=el(c.tipId);tip.replaceChildren();var date=document.createElement('time');date.textContent=dateFmt.format(new Date(nearest));tip.appendChild(date);
 c.series.forEach(function(s){var p=at(s.points,nearest);if(!p||nearest<s.start)return;var row=document.createElement('div');row.className='tooltip-row';var label=document.createElement('span');label.style.color=s.color;label.textContent=s.name;var age=priceAge(p,nearest,s.total);if(c.metric===2&&s.reconciliation&&day(s.reconciliation.date)===nearest)age=(age?age+' · ':'')+'Cost basis reconciled';if(age){var detail=document.createElement('small');detail.className='price-age';detail.textContent=age;label.appendChild(detail);}var val=document.createElement('strong');val.textContent=(c.metric===2?signed(p[c.metric]):fmt(p[c.metric]))+' PLN';row.append(label,val);tip.appendChild(row);});tip.style.display='block';
}
['value-chart','gain-chart'].forEach(function(id){
 el(id).addEventListener('pointermove',function(e){pointer(id,e);});
 el(id).addEventListener('click',function(e){pointer(id,e);});
 el(id).addEventListener('pointerleave',function(e){if(e.pointerType!=='touch'&&charts[id])el(charts[id].tipId).style.display='none';});
});
document.querySelectorAll('[data-mode]').forEach(function(b){b.onclick=function(){state.mode=b.dataset.mode;render();};});
document.querySelectorAll('[data-range]').forEach(function(b){b.onclick=function(){state.range=b.dataset.range;render();};});
var groups={};positions.forEach(function(p){if(!groups[p.kind]){var group=document.createElement('div'),label=document.createElement('div');group.className='position-group';group.dataset.kind=p.kind;group.setAttribute('role','group');group.setAttribute('aria-label',p.kind==='strategy'?'Strategy accounts':p.kind==='manual'?'Savings & PPK':'Tickers');label.className='position-group-label';label.textContent=group.getAttribute('aria-label');group.appendChild(label);el('position-list').appendChild(group);groups[p.kind]=group;}var o=document.createElement('button'),name=document.createElement('span'),check=document.createElement('span');o.type='button';o.className='position-option';o.setAttribute('role','option');o.setAttribute('aria-selected',String(p.id===state.single));o.tabIndex=-1;o.dataset.position=p.id;name.textContent=p.name;check.className='position-check';check.setAttribute('aria-hidden','true');check.textContent='✓';o.append(name,check);o.onclick=function(){state.single=p.id;closePicker(true);render();};groups[p.kind].appendChild(o);});
el('position').onclick=function(){if(el('position-list').hidden)openPicker();else closePicker(false);};
el('position').onkeydown=function(event){if(event.key==='ArrowDown'||event.key==='ArrowUp'){event.preventDefault();openPicker();}};
el('position-list').onkeydown=function(event){var options=Array.from(this.querySelectorAll('[role=option]')),index=options.indexOf(document.activeElement);if(event.key==='Escape'){event.preventDefault();closePicker(true);}else if(['ArrowDown','ArrowUp','Home','End'].includes(event.key)){event.preventDefault();var next=event.key==='Home'?0:event.key==='End'?options.length-1:(index+(event.key==='ArrowDown'?1:-1)+options.length)%options.length;if(options[next])options[next].focus();}else if(event.key==='Tab')closePicker(false);};
document.addEventListener('click',function(event){if(!el('single-wrap').contains(event.target))closePicker(false);});
var resizeTimer;window.addEventListener('resize',function(){clearTimeout(resizeTimer);resizeTimer=setTimeout(render,100);});
function renderLoadStatus(){
 var failed=positions.filter(function(p){return p.error;}),selectedFailed=selected().filter(function(p){return p.error;});
 el('status').textContent=selectedFailed.length?'Could not load '+selectedFailed.map(function(p){return p.name+' ('+p.error+')';}).join('; ')+'. Totals remain unavailable until all selected positions load.':failed.length?'Selected history loaded. Some other positions failed; you can retry them.':positions.length?'History loaded · '+positions.length+' positions. Select a line label or a position name to explore.':'Add a transaction or a savings/PPK valuation in the tracker to start.';
 el('status').classList.toggle('warning',!!selectedFailed.length||!!quoteError);if(quoteError)el('status').textContent+=' '+quoteError;el('retry').hidden=!failed.length&&!quoteError;
}
function updateYears(){
 var select=el('chart-year'),years=new Set(config.strategy?[2026,config.strategyYear]:[]);
 positions.forEach(function(p){if(!p.data||!p.data.start)return;var first=new Date(day(p.data.start)).getUTCFullYear(),end=new Date(p.data.points.at(-1)?.[0]||day(Date.now()/1000)).getUTCFullYear();for(var y=first;y<=end;y++)years.add(y);});
 var values=Array.from(years).sort(function(a,b){return b-a;});
 select.replaceChildren(new Option('All years','all'),...values.map(function(y){return new Option(String(y),String(y));}));select.value=state.year;
}
el('chart-year').onchange=function(){state.year=this.value;state.range='all';render();};
function normalizePoints(data){var byDay=new Map();data.points.forEach(function(q){byDay.set(day(q[0]),[day(q[0]),q[1],q[2],q[3]||0,q[4]||0,finite(q[5])?q[5]:null]);});data.points=Array.from(byDay.values()).sort(function(a,b){return a[0]-b[0];});return data;}
// Keep only the current, unfinished load in this tab. The revision and market
// day prevent a reload from combining histories from different saved states.
var historyController=new AbortController(),focusBeforeLoading=null;
var progressKey='cyd-charts-progress';
var progressScope=finite(config.revision)&&finite(config.dayEnd)?'basis-1:'+config.revision+':'+config.dayEnd:null;
var progressLifetime=5*60*1000;
function readProgress(){
 if(!progressScope)return null;
 try{
  var saved=JSON.parse(sessionStorage.getItem(progressKey));
  if(saved&&saved.scope===progressScope&&saved.started>Date.now()-progressLifetime&&saved.data)return saved;
 }catch(error){}
 return null;
}
var progress=readProgress();
function rememberProgress(){
 if(!progressScope)return;
 try{sessionStorage.setItem(progressKey,JSON.stringify(progress));}catch(error){}
}
function finishProgress(){
 progress=null;
 try{sessionStorage.removeItem(progressKey);}catch(error){}
}
function historyKey(kind,name){return kind+':'+name;}
function restoreHistory(item,kind,name){
 var saved=progress?.data[historyKey(kind,name)];
 if(saved&&Array.isArray(saved.points))item.data=saved;
}
positions.forEach(function(p){restoreHistory(p,p.kind,p.name);});
benchmarks.forEach(function(b){restoreHistory(b,'benchmark',b.symbol);});
function beginProgress(){
 if(progress)return;
 progress={scope:progressScope,started:Date.now(),quotes:0,data:{}};
 positions.forEach(function(p){if(p.data&&!p.error)progress.data[historyKey(p.kind,p.name)]=p.data;});
 benchmarks.forEach(function(b){if(b.data&&!b.error&&!b.failed)progress.data[historyKey('benchmark',b.symbol)]=b.data;});
 rememberProgress();
}
window.addEventListener('pagehide',function(){historyController.abort();});
window.addEventListener('pageshow',function(event){
 if(!event.persisted||!historyController.signal.aborted)return;
 historyController=new AbortController();
 if(!loading)load();
});
function setLoading(active){
 if(active&&!el('charts-loading').contains(document.activeElement))focusBeforeLoading=document.activeElement;
 el('charts-content').inert=active;
 el('charts-content').setAttribute('aria-busy',String(active));
 el('charts-loading').hidden=!active;
 if(active)el('charts-loading').focus({preventScroll:true});
 else if(focusBeforeLoading?.isConnected&&!focusBeforeLoading.hidden){
  focusBeforeLoading.focus({preventScroll:true});
 }
}
function loadingStage(message){el('load-stage').textContent=message;}
async function fetchPosition(item,kind,name,signal){
 try{
  var result=await requestJson('/api/portfolio-position?kind='+encodeURIComponent(kind)+'&name='+encodeURIComponent(name),{signal:signal});
  if(!result.response.ok||!result.data.ok)throw new Error(result.data.error||'Historical data unavailable (HTTP '+result.response.status+')');
  if(signal.aborted)return;
  item.data=normalizePoints(result.data);item.error='';
  progress.data[historyKey(kind,name)]=item.data;rememberProgress();
 }catch(error){if(!signal.aborted){item.data=null;item.error=error.message;}}
}
async function loadBenchmarks(signal){
 if(!cashFlows.length)return;
 for(var i=0;i<benchmarks.length&&!signal.aborted;i++){
  var b=benchmarks[i];if(b.data&&!b.error&&!b.failed)continue;
  loadingStage('Loading '+b.name+' benchmark · '+(i+1)+' / '+benchmarks.length);
  await fetchPosition(b,'benchmark',b.symbol,signal);
 }
}
async function refreshQuotes(signal){
 if(progress.quotes===2||signal.aborted)return;
 quoteError='';loadingStage('Refreshing market quotes…');
 try{
  if(progress.quotes===0){
   var start=await requestJson('/refresh?format=json',{signal:signal});
   if(!start.response.ok)throw new Error('Could not start quote refresh.');
   progress.quotes=1;rememberProgress();
  }
  var deadline=Date.now()+90000;
  while(!signal.aborted){
   if(Date.now()>deadline)throw new Error('Quote refresh timed out.');
   var result=await requestJson('/api/live-prices',{signal:signal});
   if(!result.response.ok)throw new Error(result.data.error||'Live quotes are unavailable.');
   if(!result.data.refreshing){
    var failed=(result.data.rows||[]).filter(function(row){return row.price==null||row.cached||row.currency;});
    if(failed.length)throw new Error('Quotes unavailable or cached: '+failed.map(function(row){return row.symbol;}).join(', ')+'.');
    progress.quotes=2;rememberProgress();break;
   }
   await new Promise(function(resolve){setTimeout(resolve,1000);});
  }
 }catch(error){if(!signal.aborted){quoteError=error.message;progress.quotes=0;rememberProgress();}}
}
async function loadPositions(signal){
 // Saved accounts are read before any Yahoo requests. This also keeps their
 // responses from competing for heap space with the live quote TLS connection.
 var rank=function(p){return p.kind==='ticker'?2:state.mode==='single'&&p.id===state.single?0:1;};
 var order=positions.slice().sort(function(a,b){return rank(a)-rank(b)||a.id-b.id;});
 var refreshed=false;
 for(var i=0;i<order.length&&!signal.aborted;i++){
  var p=order[i];if(p.data&&!p.error)continue;
  if(p.kind==='ticker'&&config.strategy&&!refreshed){await refreshQuotes(signal);refreshed=true;}
  if(signal.aborted)break;
  loadingStage('Loading '+p.name+' · '+(i+1)+' / '+positions.length);
  await fetchPosition(p,p.kind,p.name,signal);
 }
 if(config.strategy&&!refreshed&&!signal.aborted)await refreshQuotes(signal);
}
async function load(benchmarksOnly=false){
 var signal=historyController.signal;
 if(loading||signal.aborted)return;
 loading=true;beginProgress();setLoading(true);
 try{
  if(!benchmarksOnly)await loadPositions(signal);
  if(!signal.aborted)await loadBenchmarks(signal);
 }finally{
  loading=false;
  if(!signal.aborted){finishProgress();setLoading(false);updateYears();render();}
  else if(signal!==historyController.signal)load(benchmarksOnly);
 }
}
el('retry').onclick=function(){load();};el('benchmark-retry').onclick=function(){load(true);};
document.documentElement.dataset.chartsReady='true';load();
})();
</script></body></html>
)PORTFOLIO";
