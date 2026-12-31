#pragma once
#include <Arduino.h>
#include "browser_requests.h"
#include "form_style.h"
#include <WebServer.h>
#include "tracker_script.h"
#include "savings_ui.h"
#include "backup_ui.h"
#include "strategy_ui.h"

struct TrackerPage {
  bool dark, portfolio, anyMissing, anyRealPL;
  String rows, holdings;
  String manualRows, tickerOptions, configJson;
  double totalValue, periodPL, holdingPL;
  int refreshSec, brightness, minRefresh;
  bool nightMode;
  int nightFrom, nightTo;
  String chartRange, periodLabel;
};

#define FAVICON_LINK "<link rel='icon' type='image/svg+xml' href='/favicon.svg'>"

static const char TRACKER_CSS[] PROGMEM = R"CSS(
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:'SF Mono','Fira Mono',monospace;background:var(--bg);color:var(--text);padding:20px var(--ui-page-gutter) 32px;max-width:900px;margin:0 auto}
.page-heading{margin:0 0 16px}.page-heading p{font-size:10px;letter-spacing:2px;text-transform:uppercase;color:var(--muted);margin-bottom:5px}h1{font-size:22px;font-weight:700}h3{font-size:10px;letter-spacing:3px;text-transform:uppercase;color:var(--muted);margin-bottom:10px}
.card{background:var(--card);border:1px solid var(--border);border-radius:10px;padding:var(--ui-panel-padding);margin-bottom:var(--ui-panel-gap)}
label{display:block;font-size:var(--ui-label-size);line-height:1.35;color:var(--muted);margin:8px 0 4px}
.inp{display:block;width:100%;min-width:0;max-width:100%;height:var(--ui-control-height);padding:0 8px;background:var(--input);border:1px solid var(--input-border);border-radius:6px;color:var(--text);font-family:inherit;font-size:var(--ui-field-size);font-weight:400;line-height:1.25;text-align:left;outline:none}
.inp:focus{border-color:#0af}
input[type=number].inp{-webkit-appearance:textfield;appearance:textfield}
input[type=number].inp::-webkit-inner-spin-button,input[type=number].inp::-webkit-outer-spin-button{-webkit-appearance:none;margin:0}
input[type=date].inp{-webkit-appearance:none;appearance:none}
input[type=date].inp::-webkit-date-and-time-value{min-width:0;margin:0;text-align:left}
input[type=date].inp::-webkit-datetime-edit{padding:0}
input[type=file].inp{line-height:calc(var(--ui-control-height) - 2px);padding:0 4px;overflow:hidden}
input[type=file].inp::file-selector-button{height:calc(var(--ui-control-height) - 8px);padding:0 6px;margin-right:6px;font:inherit;color:inherit;background:transparent;border:1px solid var(--input-border);border-radius:4px}
select.inp{appearance:none;padding-right:24px;background-image:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'%3E%3Cpath d='m3 6 5 5 5-5' fill='none' stroke='%237c8394' stroke-width='1.5' stroke-linecap='round' stroke-linejoin='round'/%3E%3C/svg%3E");background-position:right 7px center;background-size:12px;background-repeat:no-repeat}
#manualLedger table,#livePrices table{white-space:nowrap}#manualLedger td{padding:7px 4px}#liveStatus:empty{display:none}
input[type=checkbox]{width:16px;height:16px;accent-color:#0080ff}
.hint{font-size:var(--ui-help-size);color:var(--hint);margin-top:4px;line-height:1.5}.hint2{font-size:var(--ui-help-size);color:var(--hint);opacity:.8}
.backup-note{margin-top:8px}.backup-link{display:inline;font:inherit;line-height:inherit;vertical-align:baseline;white-space:nowrap}.backup-link:hover{text-decoration:underline}.backup-link:focus-visible{outline:1px solid #0af;outline-offset:3px}
.backup-controls{margin-top:16px;padding-top:12px;border-top:1px solid var(--border)}.backup-controls .hint{color:inherit;opacity:.8;overflow-wrap:anywhere}.backup-downloads{font-size:var(--ui-help-size);line-height:1.6}.backup-controls summary{margin-top:8px;font-size:var(--ui-action-size);color:var(--link);cursor:pointer}.backup-controls summary:hover{text-decoration:underline}.backup-controls summary[aria-disabled=true]{opacity:.6}.restore-fields{display:grid;grid-template-columns:minmax(120px,.8fr) minmax(0,1.2fr);gap:10px}.restore-fields>div{min-width:0}.backup-controls .row label{line-height:1.5}.backup-controls input[type=checkbox]{flex-shrink:0}#restoreSummary{margin-top:10px}#restoreStatus{margin-top:8px;line-height:1.5}#restoreStatus:empty{display:none}@media(max-width:480px){.restore-fields{grid-template-columns:minmax(0,1fr);gap:0}}
.row{display:flex;align-items:center;gap:8px;margin-top:10px}.row label{margin:0}
.backup-controls .restore-confirm{display:flex;align-items:flex-start;gap:8px;margin:12px 0 10px;font-size:var(--ui-label-size);line-height:1.6;color:inherit;cursor:pointer}.restore-confirm input[type=checkbox]{flex:0 0 16px;margin:1px 0 0}.restore-confirm span{min-width:0;opacity:.9;overflow-wrap:anywhere}#restoreApply:disabled{opacity:.45;cursor:not-allowed}
button{margin-top:10px;width:100%;min-height:var(--ui-control-height);padding:0 10px;background:#0080ff;color:#fff;border:none;border-radius:6px;font-size:var(--ui-action-size);line-height:1.25;font-weight:600;font-family:inherit;cursor:pointer}button:hover{background:#0062cc}
.rm{margin:0;width:26px;padding:0;background:var(--remove-bg);color:var(--remove);border:1px solid var(--remove);border-radius:5px;flex-shrink:0}.rm:hover{background:var(--remove);color:#fff}
.addbtn{margin-top:6px;width:auto;padding:0 10px;background:transparent;color:var(--link);border:1px solid #0af;border-radius:5px}.addbtn:hover{background:#0af;color:#000}
.trow{display:flex;gap:6px;margin-bottom:5px;align-items:center}.trow .inp{flex:1;width:auto;min-width:0}.tidx{font-size:10px;color:var(--muted);min-width:12px;text-align:right}
.rg{display:flex;flex-wrap:wrap;gap:6px;margin-top:8px}
:is(#manualDialog,#settingsDialog)[open]{display:flex;flex-direction:column;overflow:hidden}
:is(#manualDialog,#settingsDialog) .settings-heading,#manualSubmit{flex-shrink:0}#manualSubmit{align-self:flex-start}
#manualContent,.settings-content{min-height:0;overflow-y:auto;padding:2px 3px;margin:0 -3px}
.rb{margin:0;width:auto;padding:0 8px;font-weight:600;background:transparent;color:var(--muted);border:1px solid var(--border);border-radius:5px}.rb:hover{border-color:#0af;color:#0af}.ra{background:#0080ff!important;color:#fff!important;border-color:#0080ff!important}
.tbl-wrap{overflow-x:auto;-webkit-overflow-scrolling:touch;max-width:100%}
table{border-collapse:collapse;font-size:11px;width:100%}
th{font-size:9px;letter-spacing:2px;text-transform:uppercase;color:var(--muted);text-align:left;padding:7px 6px;border-bottom:1px solid var(--border);white-space:nowrap}td{text-align:left;padding:7px 6px;border-bottom:1px solid var(--border)}
.tnowrap{white-space:nowrap}.chg{font-size:10px;white-space:nowrap}.dellink{color:var(--remove);text-decoration:none;font-size:13px;padding:2px 6px}.editlink{color:var(--link);text-decoration:none;font-size:13px;padding:2px 6px}
.meta{font-size:11px;color:var(--muted);margin-top:6px}.meta strong{color:var(--text)}
.pl-pos{color:#00cc44;font-weight:bold}.pl-neg{color:#ff4444;font-weight:bold}
.field-pair{display:flex;gap:12px}.field-pair>div{flex:1;min-width:0}
.txform{display:grid;grid-template-columns:minmax(0,1.3fr) repeat(2,minmax(0,1fr)) minmax(0,1.25fr);gap:8px;margin-top:8px}.txform>*{min-width:0}
@media(max-width:780px){.txform{grid-template-columns:repeat(2,minmax(0,1fr))}}
.tx-actions{display:flex;flex-wrap:wrap;gap:8px;margin-top:8px}.tx-actions button{margin:0;width:auto}
#fetchStatus:not(:empty){display:block;margin-top:6px}
.pricerow{display:flex;gap:6px}.pricerow .inp{flex:1 1 0;min-width:0}
.fetchbtn{flex:0 0 auto;margin:0;width:auto;padding:0 8px;white-space:nowrap;background:transparent;color:var(--link);border:1px solid #0af;border-radius:6px}.fetchbtn:hover{background:#0af;color:#000}
.rmtext{flex:0 0 auto;margin:0;width:auto;padding:0 8px;white-space:nowrap;background:transparent;color:var(--remove);border:1px solid var(--remove);border-radius:6px}.rmtext:hover{background:var(--remove);color:#fff}
.trow-group{border-top:1px solid var(--border);padding-top:8px;margin-top:8px}.trow-group:first-child{border-top:none;padding-top:0;margin-top:0}
a{color:var(--link);text-decoration:none}[hidden]{display:none!important}.editlink,.dellink{width:auto;min-height:0;margin:0;background:none;border:none;font-weight:normal}.editlink:hover,.dellink:hover{background:none}.editlink:disabled,.dellink:disabled{opacity:.5}
.settings-button{margin:0 0 0 auto;width:36px;padding:0;font-size:22px;background:transparent;color:var(--link);border:1px solid var(--border);border-radius:6px}.settings-button:hover{background:transparent;border-color:#0af}dialog{margin:auto;width:calc(100% - 2 * var(--ui-page-gutter));max-width:460px;max-height:90vh;max-height:90dvh;overflow:auto;padding:20px;background:var(--card);color:var(--text);border:1px solid var(--border);border-radius:10px}dialog::backdrop{background:#0009}.settings-heading{display:flex;justify-content:space-between;align-items:center;margin-bottom:18px}.settings-heading h3{margin:0}.settings-close{width:auto;margin:0;padding:4px 8px;background:transparent;color:inherit;font-size:18px}.settings-close:hover{background:transparent;color:#0af}
.account-name{display:inline-block;max-width:100%;overflow-wrap:anywhere;border-radius:3px;color:inherit;font-weight:bold}.account-name:hover{color:#0af}.account-name:focus-visible{outline:1px solid #0af;outline-offset:2px}.account-add{display:inline-block;margin-top:10px;font-size:var(--ui-action-size)}.account-kind{display:block;font-size:9px;opacity:.6;margin-top:3px}#manualPreview{margin-top:14px;line-height:1.7;color:inherit;font-size:12px}#manualStatus{color:#e6a23c}#manualTitle{letter-spacing:1px;line-height:1.6;color:inherit}#manualDialog .hint{color:inherit;opacity:.7}
#manualAccounts th,#manualAccounts td{padding:8px 6px;vertical-align:top;line-height:1.4}#manualAccounts th:first-child,#manualAccounts td:first-child{padding-left:4px}#manualAccounts th:last-child,#manualAccounts td:last-child{padding-right:0}#manualAccounts th:nth-child(n+2),#manualAccounts td:nth-child(n+2){font-variant-numeric:tabular-nums}.account-kind{white-space:nowrap}
@media(max-width:600px){#manualAccounts table,#manualAccounts tbody{display:block}#manualAccounts thead{display:none}#manualAccounts .manual-row{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));border-bottom:1px solid var(--border);padding-bottom:8px;margin-bottom:8px}#manualAccounts td{display:block;border:0;padding:5px 2px}#manualAccounts td:first-child{grid-column:1/-1}#manualAccounts td:nth-child(2)::before{content:'Balance'}#manualAccounts td:nth-child(3)::before{content:'Net contributions'}#manualAccounts td:nth-child(4)::before{content:'Profit / loss'}#manualAccounts td:nth-child(n+2):nth-child(-n+4)::before{display:block;font-size:9px;opacity:.6;margin-bottom:3px}}
#manualDialog.show-ledger{max-width:660px}@media(max-width:600px){#manualLedger table,#manualLedger tbody{display:block}#manualLedger thead{display:none}#manualLedger tr{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));border-bottom:1px solid var(--border);padding:7px 0}#manualLedger td{display:block;border:0;padding:4px 2px;white-space:normal}#manualLedger td:first-child{grid-row:1;grid-column:1}#manualLedger td:nth-child(2){grid-row:2;grid-column:1/-1;font-weight:bold}#manualLedger td:nth-child(n+3):nth-child(-n+5){grid-row:3}#manualLedger td:last-child{grid-row:1;grid-column:3;justify-self:end;padding:0}#manualLedger td:nth-child(3)::before{content:'Cash Flow'}#manualLedger td:nth-child(4)::before{content:'P&L Change'}#manualLedger td:nth-child(5)::before{content:'Balance'}#manualLedger td:nth-child(n+3):nth-child(-n+5)::before{display:block;font-size:9px;opacity:.7;margin-bottom:3px}}
@media(max-width:480px){
  dialog{padding:16px}
  .pricerow{display:grid;gap:6px}
  .pricerow .fetchbtn{justify-self:end}
  .rg{display:grid;grid-template-columns:repeat(9,minmax(0,1fr));gap:3px}
  .rg .rb{padding:0;min-width:0}
  #livePrices table{font-size:10px}
  #livePrices th{font-size:8px;letter-spacing:0;white-space:normal}
  #livePrices :is(th,td){padding:6px 2px}
  #livePrices td{white-space:nowrap;vertical-align:top}
  #livePrices td:first-child a{white-space:normal;overflow-wrap:anywhere}
  #livePrices td .hint2{display:block;font-size:9px;margin-top:2px}
  :is(#transactions,#holdings) :is(table,tbody){display:block}
  :is(#transactions,#holdings) thead{position:absolute;width:1px;height:1px;overflow:hidden;clip-path:inset(50%)}
  :is(#transactions,#holdings) tbody tr{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:6px 8px;padding:8px 0;border-bottom:1px solid var(--border)}
  :is(#transactions,#holdings) td{min-width:0;padding:0;border:0;white-space:normal;overflow-wrap:anywhere}
  :is(#transactions,#holdings) td[data-label]::before{content:attr(data-label);display:block;font-size:9px;color:var(--muted);font-weight:400;margin-bottom:2px}
  #transactions td:nth-child(n+3):nth-child(-n+5){grid-row:2}
  #transactions td:nth-child(6){grid-row:1;grid-column:3;justify-self:end}
  #transactions td[colspan]{grid-column:1/-1}
  #transactions [data-scheduled-date]{display:block}
  #holdings tbody tr{grid-template-columns:repeat(6,minmax(0,1fr))}
  #holdings td:first-child{grid-column:1/-1}
  #holdings td:nth-child(n+2):nth-child(-n+4){grid-column:span 2}
  #holdings td:nth-child(n+5){grid-column:span 3}
  .strategy-ledger :is(table,tbody){display:block}
  .strategy-ledger thead{position:absolute;width:1px;height:1px;overflow:hidden;clip-path:inset(50%)}
  .strategy-ledger tbody tr{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px;padding:9px 0;border-bottom:1px solid var(--border)}
  .strategy-ledger td{padding:0;border:0;overflow-wrap:anywhere}
  .strategy-ledger td:first-child{grid-column:1/-1;font-weight:600}
  .strategy-ledger td:not(:first-child)::before{content:attr(data-label);display:block;font-size:var(--ui-label-size);color:var(--muted);margin-bottom:3px}
  #strategy-form .field-pair{flex-direction:column;gap:0}
}
@media(max-width:360px){
  .tracker-toolbar{display:grid;grid-template-columns:1fr 1fr}
  .tracker-toolbar a{justify-content:center}
  #operationOpen{grid-column:1/-1}
  .tx-actions{gap:6px}
  .tx-actions button{padding-inline:7px}
}
#strategy-card details{margin:12px 0;border-top:1px solid var(--border);padding-top:4px}
#strategy-card summary{cursor:pointer;font-size:var(--ui-action-size);line-height:1.35;padding:9px 0}
#strategy-card .tbl-wrap{margin-top:8px}#strategy-card .tbl-wrap+.tbl-wrap{margin-top:14px}
#strategy-card caption{display:block;text-align:left;color:var(--muted);font-size:var(--ui-label-size);padding:4px 0 7px}
@media(min-width:481px){#strategy-card caption{display:table-caption}}#strategy-card [role=status]:empty{display:none}
.tracker-toolbar{display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin:0 0 var(--ui-panel-gap)}.tracker-toolbar button,.tracker-toolbar a{margin:0;width:auto;padding:0 10px;font-size:var(--ui-action-size);border-radius:6px}.tracker-toolbar a{min-height:var(--ui-control-height);display:inline-flex;align-items:center;border:1px solid var(--border)}
.text-button{font:inherit;color:var(--link);background:none;margin:0;padding:0;width:auto;min-height:0}.text-button:hover{background:none;text-decoration:underline}
#operationDialog .operation-choice{display:block;width:100%;margin:7px 0 0;padding:10px 12px;text-align:left;background:var(--input);color:var(--text);border:1px solid var(--input-border);font-size:var(--ui-action-size)}
#operationDialog .operation-choice:hover,#operationDialog .operation-choice:focus-visible{border-color:#0af}.operation-choice small{display:block;margin-top:3px;color:var(--muted);font-size:var(--ui-help-size);font-weight:400}
#settingsDialog .settings-section{border-bottom:1px solid var(--border);padding:0 0 14px;margin:0 0 14px}.settings-section h3{margin-bottom:6px}#strategy-card{border-top:1px solid var(--border);margin-top:16px;padding-top:16px}
#strategy-balances td{font-variant-numeric:tabular-nums}#transactionHistory{margin-top:18px}#transactionHistory summary{cursor:pointer;font-size:var(--ui-action-size);margin-bottom:8px}
.txform label{margin:0 0 4px}#operations-help{margin-top:10px}
#strategy-form{max-width:520px}:is(#manualSubmit,#strategy-submit,[data-tracker-save]){width:auto}
)CSS";

static const char TRACKER_STARTUP[] PROGMEM = R"HTML(
<script>
document.addEventListener('DOMContentLoaded',function(){
  const url=new URL(location.href),key='trackerRetry';
  if(document.documentElement.dataset.trackerReady==='true'){
    if(url.searchParams.has(key)){url.searchParams.delete(key);history.replaceState(null,'',url);}
    return;
  }
  const message=document.createElement('p');
  message.setAttribute('role','status');
  message.textContent='The tracker did not finish loading. ';
  const link=document.createElement('a');link.href='/';link.textContent='Reload Tracker';
  message.append(link);document.body.prepend(message);
  if(url.pathname==='/'&&!url.searchParams.has(key)){
    url.searchParams.set(key,'1');
    setTimeout(function(){location.replace(url);},750);
  }
});
</script>
)HTML";
String buildRedirectPage(bool dark, const char* emoji, const char* message, const char* destination = "/") {
  const char* rbg = dark ? "#0a0a0f" : "#f0f0f5";
  const char* rfg = dark ? "#00cc44" : "#1a1a2e";
  return String(F("<!DOCTYPE html><html><head><meta charset='UTF-8'>"))
    + F("<meta http-equiv='refresh' content='2;url=") + destination + F("'>" FAVICON_LINK "<style>")
    + "body{font-family:'SF Mono',monospace;background:" + rbg + ";color:" + rfg
    + F(";padding:40px;text-align:center;display:flex;align-items:center;")
    + F("justify-content:center;height:100vh;margin:0;flex-direction:column}")
    + F("h1{font-size:48px;margin-bottom:16px}p{font-size:20px;opacity:0.8}")
    + F("</style></head><body>")
    + "<h1>" + emoji + "</h1><p>" + message + "</p>"
    + F("<p style='position:fixed;bottom:24px;left:0;right:0;font-size:13px;opacity:0.4;text-align:center'>Redirecting...</p>")
    + F("</body></html>");
}

template<class SendTransactions>
void sendRootHtml(WebServer& server, const TrackerPage& page, SendTransactions sendTransactions) {
  const bool dark = page.dark, portfolio = page.portfolio, anyMissing = page.anyMissing, anyRealPl = page.anyRealPL;
  const String& rows = page.rows;
  const String& holdRows = page.holdings;
  const String& tickerOptions = page.tickerOptions;
  const String& chartRange = page.chartRange;
  const String& rangeLabel = page.periodLabel;
  const double totalVal = page.totalValue, totalPL = page.periodPL, totalRealPL = page.holdingPL;
  const int refreshSec = page.refreshSec, brightness = page.brightness, minRefresh = page.minRefresh, defaultRefresh = 60;
  const bool nightMode = page.nightMode;
  const int nightFrom = page.nightFrom, nightTo = page.nightTo;
  server.sendHeader("Cache-Control", "no-cache");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");

  const char* bg = dark ? "#0a0a0f" : "#f0f0f5";
  const char* card = dark ? "#13131a" : "#ffffff";
  const char* bord = dark ? "#222230" : "#d0d0e0";
  const char* text = dark ? "#c8ccd4" : "#1a1a2e";
  const char* muted = dark ? "#9292a2" : "#5c5c6e";
  const char* inp = dark ? "#1c1c28" : "#f8f8ff";
  const char* ibord = dark ? "#2a2a40" : "#b0b0cc";
  const char* hint = dark ? "#9999a8" : "#606073";
  const char* rmbg = dark ? "#2a0a0a" : "#fee2e2";
  const char* rmclr = dark ? "#ff6666" : "#b91c1c";

  server.sendContent_P("<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'><meta charset='UTF-8'><title>Portfolio Tracker</title>" FAVICON_LINK "<style>");
  String theme = String(":root{color-scheme:") + (dark ? "dark" : "light")
    + ";--link:" + (dark ? "#0af" : "#005fb8") + ";--bg:" + bg + ";--card:" + card + ";--border:" + bord
    + ";--text:" + text + ";--muted:" + muted + ";--input:" + inp + ";--input-border:" + ibord
    + ";--hint:" + hint + ";--remove-bg:" + rmbg + ";--remove:" + rmclr + "}";
  if (!theme.isEmpty()) server.sendContent(theme);
  server.sendContent_P(TRACKER_CSS);
  server.sendContent_P("</style>");
  server.sendContent_P(FORM_STYLE);
  server.sendContent_P("</head><body>");
  server.sendContent_P(TRACKER_STARTUP);
  auto sendMarkup = [&](const String& fragment) {
    if (!fragment.isEmpty()) server.sendContent(fragment);
    else server.sendContent_P("<span hidden data-incomplete></span>");
  };
  String h;

  h = F("<nav class='page-tabs' aria-label='Pages'><a href='/' aria-current='page'>Tracker</a><a href='/portfolio'>Charts</a><button type='button' class='settings-button' id='settingsOpen' aria-label='Settings' title='Settings'>&#9881;&#65038;</button></nav><header class='page-heading'><p>ESP32 &middot; CYD</p><h1>Portfolio Tracker</h1></header><div class='tracker-toolbar'><button type='button' id='operationOpen' disabled>Record operation</button><a href='#transactions'>Transactions</a><a href='#accounts'>Accounts</a></div><div class='card' id='livePrices'><h3>Live Prices</h3><div class='tbl-wrap'>");
  h += F("<table><thead><tr><th>Symbol</th><th>Price (PLN)</th><th>Change (");
  h += rangeLabel;
  h += F(")</th><th>Value (PLN)</th><th>P&amp;L (");
  h += rangeLabel;
  h += F(")</th></tr></thead><tbody>");
  sendMarkup(h);
  if (!rows.isEmpty()) server.sendContent(rows);
  server.sendContent_P("</tbody></table></div>");

  if (portfolio) {
    h = String("<div class='meta' id='liveTotals'") + (totalVal <= 0 && !anyMissing ? " hidden" : "") + " >Portfolio (PLN): <strong id='liveTotalValue'>";
    h += anyMissing ? String("&mdash;") : String(totalVal, 2);
    h += F("</strong> &nbsp; P&amp;L (");
    h += rangeLabel;
    h += F("): <span id='livePeriodPL' class='");
    h += (totalPL >= 0 ? "pl-pos" : "pl-neg");
    h += F("'>");
    h += (!anyMissing && totalPL >= 0 ? "+" : "");
    h += anyMissing ? String("&mdash;") : String(totalPL, 2);
    h += F("</span>");
    h += "<div id='liveMissing' style='color:#e6a23c'" + String(anyMissing ? "" : " hidden") + ">Some holdings are missing a quote or PLN exchange rate.</div>";
    h += F("<br><span class='hint2'>Paper gain/loss from price movement over the selected period. For your real cost-basis P&amp;L (what you actually paid), see Holdings &amp; Alerts below.</span></div>");
    sendMarkup(h);
  }

  h = F("<p id='liveStatus' class='meta' role='status'></p><div class='meta'><a id='forceLiveRefresh' href='/refresh'>Force Refresh</a> &nbsp;|&nbsp; <button type='button' class='text-button' id='manageTickers'>Manage tickers</button> &nbsp;|&nbsp; <a href='/api/quotes' target='_blank' rel='noopener'>JSON API</a></div></div><form id='cfgform' method='POST' action='/save'><input type='hidden' name='confirmremove' id='confirmRemove' value='0'><dialog id='settingsDialog' aria-labelledby='settingsTitle'><div class='settings-heading'><h3 id='settingsTitle'>Settings</h3><button type='button' class='settings-close' id='settingsClose' aria-label='Close settings'>&#10005;</button></div><div class='settings-content'><section class='settings-section' id='tickerSettings'><h3>Tickers</h3><p class='hint'>Up to 8 symbols. The CYD shows every ticker on the Quotes screen.</p><div id='tl'></div><button type='button' class='addbtn' id='tickerAdd' onclick='addT()'>+ Add Ticker</button><input type='hidden' name='tickers' id='th'></section>");
  h += F("<section class='settings-section'><h3>Quote Period</h3><p class='hint'>Applies to price change, sparklines and market P&amp;L.</p><div class='rg' id='rg'></div><input type='hidden' name='range' id='ri' value='");
  h += chartRange;
  h += F("'></section>");
  
  h += F("<h3>Display</h3><label>Refresh Interval (seconds)</label><input class='inp' type='number' name='refresh' min='");
  h += String(minRefresh);
  h += F("' max='3600' value='");
  h += refreshSec;
  h += F("'><div class='hint'>Min ");
  h += String(minRefresh);
  h += F("s &nbsp;&middot;&nbsp; Default ");
  h += defaultRefresh;
  h += F("s</div><label>Backlight (10-255)</label><input class='inp' type='number' name='bright' min='10' max='255' value='");
  h += String(brightness);
  h += F("'>");
  sendMarkup(h);

  h = F("<div class='row'><input type='checkbox' name='darkmode' id='dm' value='1'");
  if (dark) h += " checked";
  h += F("><label for='dm'>Dark Mode</label></div><div class='row'><input type='checkbox' name='portfolio' id='pm' value='1'");
  if (portfolio) h += " checked";
  h += F("><label for='pm'>Portfolio Mode (Value &amp; P&amp;L &amp; Sort)</label></div><div class='row'><input type='checkbox' name='nighten' id='nm' value='1'");
  if (nightMode) h += " checked";
  h += F("><label for='nm'>Night Mode</label></div>");
  sendMarkup(h);

  h = F("<div class='field-pair'><div><label>From (hour 0-23)</label><input class='inp' type='number' name='nightfr' min='0' max='23' value='");
  h += String(nightFrom);
  h += F("'></div><div><label>To (hour 0-23)</label><input class='inp' type='number' name='nightto' min='0' max='23' value='");
  h += String(nightTo);
  h += F("'></div></div><div class='hint'>e.g. 0 &rarr; 8 (midnight wrap supported)</div><button type='submit' data-tracker-save disabled>Save &amp; Apply</button>");
  sendMarkup(h);
  server.sendContent_P(BACKUP_CONTROLS);
  h = F("</div></dialog></form>");
  sendMarkup(h);

  server.sendContent_P("<dialog id='operationDialog' aria-labelledby='operationTitle'><div class='settings-heading'><h3 id='operationTitle'>Record operation</h3><button type='button' class='settings-close' id='operationClose' aria-label='Close operation picker'>&#10005;</button></div><button type='button' class='operation-choice' id='operationTrade'>Buy / sell a ticker<small>ETF, Bitcoin, gold or another listed position</small></button><div id='operationAccounts'></div><button type='button' class='operation-choice' id='operationCash' hidden>Cash movement<small>Deposit, withdrawal, transfer, interest or fee</small></button><button type='button' class='operation-choice' id='operationBonds' hidden>EDO bonds<small>Purchase, interest rate or redemption</small></button></dialog>");

  server.sendContent_P("<section class='card' id='transactions'><h3>Transactions (Cost Basis)</h3><div id='txRows'></div><input type='hidden' id='txLotIdx' value=''><input type='hidden' id='txLotOrigSym' value=''><div class='tx-actions'><button type='button' id='txSubmitBtn' onclick='submitTx()'>+ Add Transaction</button><button type='button' class='addbtn' id='txAddBtn' onclick='addTxRow()'>+ Add Another</button><button type='button' id='txCancelBtn' class='fetchbtn' hidden onclick='cancelEdit()'>Cancel</button></div><span class='hint2' id='fetchStatus' role='status'></span>");
  h = F("<template id='txRowTpl'><div class='trow-group' data-idx='__IDX__'><div class='txform'><div><label for='txSym__IDX__'>Ticker</label><select class='inp' id='txSym__IDX__'>");
  h += tickerOptions;
  h += F("</select></div><div><label for='txDate__IDX__'>Trade date</label><input class='inp' type='date' id='txDate__IDX__' required></div><div><label for='txQty__IDX__'>Quantity</label><input class='inp' type='number' id='txQty__IDX__' step='any' placeholder='+ / -' required></div><div><label for='txPrice__IDX__'>Unit price (PLN)</label><div class='pricerow'><input class='inp' type='number' id='txPrice__IDX__' step='any' min='0' required><button type='button' class='fetchbtn' id='txFetch__IDX__' onclick='fetchHistPrice(__IDX__)'>&#8635; Fetch</button></div></div></div><div class='row' style='justify-content:space-between;margin-top:4px'><span class='hint2' id='txRowStatus__IDX__'></span><button type='button' class='rmtext' id='txRmBtn__IDX__' onclick='removeTxRow(__IDX__)'>&#10005; Remove</button></div></div></template>");
  sendMarkup(h);
  server.sendContent_P("<p class='hint' id='operations-help'>Use a negative quantity for a sale. Fetch looks up the closing price in PLN. Record IKE and OKI funding under Cash movement.</p><details id='transactionHistory' open><summary>Transaction history</summary><div class='tbl-wrap'><table><thead><tr><th>Symbol</th><th>Date</th><th>Qty</th><th>Price PLN/Unit</th><th>Total PLN</th><th></th></tr></thead><tbody>");
  sendTransactions();
  server.sendContent_P("</tbody></table></div></details><div class='hint backup-note'>Keep a copy of your transactions outside the device. <a class='backup-link' href='/api/transactions' download='transactions.json' aria-label='Download Transactions Backup'>Download Backup</a></div></section>");

  server.sendContent_P("<section class='card' id='accounts' aria-labelledby='accountsTitle'><h3 id='accountsTitle'>Accounts</h3><section id='manualAccounts' aria-labelledby='manualAccountsTitle'><h3 id='manualAccountsTitle'>Savings &amp; PPK</h3><div class='hint'>Select an account to see its date and history.</div><div class='tbl-wrap'><table><thead><tr><th>Name</th><th>Balance PLN</th><th>Net Contributions PLN</th><th>Profit / Loss PLN</th></tr></thead><tbody id='manualRows'>");
  if (!page.manualRows.isEmpty()) server.sendContent(page.manualRows);
  server.sendContent_P("</tbody></table></div><a href='#add-savings' class='account-add' id='manualAdd'>+ Add Savings / PPK</a><p class='hint' id='manualGlobalStatus' role='status'></p><div class='hint backup-note'>PPK net contributions include payments from every source. <a class='backup-link' href='/api/savings-ppk' download='savings-ppk.json' aria-label='Download Savings &amp; PPK Backup'>Download Backup</a></div></section>");
  server.sendContent_P(STRATEGY_HTML);
  server.sendContent_P("</section>");
  server.sendContent_P(SAVINGS_DIALOG);

  h = F("<div class='card' id='holdings'><h3>Holdings &amp; Alerts</h3><div class='tbl-wrap'><table><thead><tr><th>Symbol</th><th>Qty (calc.)</th><th>Avg Cost (PLN)</th><th>P&amp;L (PLN)</th><th>Alert High</th><th>Alert Low</th></tr></thead><tbody id='holdingRows'>");
  sendMarkup(h);
  if (!holdRows.isEmpty()) server.sendContent(holdRows);
  server.sendContent_P("</tbody></table></div>");

  {
    h = String("<div class='meta' id='holdingTotals'") + (anyRealPl ? "" : " hidden") + ">Total P&amp;L (all holdings): <span id='holdingTotalPL' class='";
    h += (totalRealPL >= 0 ? "pl-pos" : "pl-neg");
    h += F("'>");
    h += anyMissing ? String("&mdash;") : String(totalRealPL >= 0 ? "+" : "") + String(totalRealPL, 2);
    h += F(" PLN</span></div>");
    sendMarkup(h);
  }

  h = F("<div class='hint'>Alert threshold in PLN, 0 = disabled. Qty, avg cost &amp; P&amp;L are calculated from your Transactions above, not editable here. P&amp;L here is real cost-basis (what you actually paid vs current value) and does not change with Chart Period.</div></div><button type='submit' form='cfgform' data-tracker-save disabled>&#9654; Save &amp; Apply</button><div style='height:28px'></div>");
  sendMarkup(h);

  server.sendContent_P("<script type='application/json' id='tracker-config'>");
  sendMarkup(page.configJson);
  server.sendContent_P("</script>");
  // A failed flash-to-String allocation sends an empty chunk and ends the page.
  // Stream flash assets directly, without a large temporary RAM allocation.
  server.sendContent_P(REQUEST_SCRIPT);
  server.sendContent_P(SAVINGS_SCRIPT);
  server.sendContent_P(TRACKER_SCRIPT);
  server.sendContent_P(RESTORE_SCRIPT);
  server.sendContent_P(STRATEGY_SCRIPT);
  server.sendContent_P("</body></html>");
  server.sendContent("");
}
