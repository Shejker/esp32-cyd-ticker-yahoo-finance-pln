#include "../CYDTicker/web_ui.h"
#include "../CYDTicker/portfolio_ui.h"
#include <iostream>
#include <cstring>
#include <cassert>

int main(int argc,char** argv) {
  bool light=argc>2&&std::strcmp(argv[2],"light")==0;
  WebServer server;
  if(argc>1&&std::strcmp(argv[1],"history")==0){
    server.sendContent(String("<!DOCTYPE html><html data-theme='")+(light?"light":"dark")+"'>");
    server.sendContent_P(PORTFOLIO_HEAD);
    server.sendContent_P(FORM_STYLE);
    server.sendContent_P("</head><body>");
    server.sendContent_P(PORTFOLIO_HTML);
    server.sendContent("<script type='application/json' id='portfolio-config'>{\"positions\":[{\"name\":\"BTC-USD\",\"kind\":\"ticker\"},{\"name\":\"PPK\",\"kind\":\"manual\"},{\"name\":\"Toyota Bank\",\"kind\":\"manual\"}],\"cashFlows\":[[1767787200,10000]]}</script>");
    server.sendContent_P(REQUEST_SCRIPT);
    server.sendContent_P(PORTFOLIO_SCRIPT);
  }else{
    TrackerPage page{};page.dark=!light;page.portfolio=true;page.anyRealPL=true;
    page.rows="<tr data-symbol='BTC-USD'><td>BTC-USD</td><td data-label='Price'>200000 PLN</td><td data-label='Change 1D'>+2%</td><td data-label='Value'>15000</td><td data-label='P&amp;L 1D'>300</td></tr><tr data-symbol='AAPL'><td>AAPL</td><td data-label='Price'>—</td><td data-label='Change 1D'>—</td><td data-label='Value'>—</td><td data-label='P&amp;L 1D'>—</td></tr>";
    page.holdings="<tr data-symbol='BTC-USD'><td>BTC-USD</td><td data-label='Qty'>0.0750</td><td data-label='Avg Cost'>133333</td><td data-label='P&amp;L'>5000</td><td data-label='Alert High'><input class='inp' form='cfgform' name='ahi_BTC-USD' type='number' value='0'></td><td data-label='Alert Low'><input class='inp' form='cfgform' name='alo_BTC-USD' type='number' value='0'></td></tr><tr data-symbol='AAPL'><td>AAPL</td><td data-label='Qty'>0</td><td data-label='Avg Cost'>—</td><td data-label='P&amp;L'>—</td><td data-label='Alert High'><input class='inp' type='number' value='0'></td><td data-label='Alert Low'><input class='inp' type='number' value='0'></td></tr>";
    page.manualRows=savingsRow(0,false,"Toyota Bank","2026-10-02",76171.42,1262.77);
    page.manualRows+=savingsRow(1,true,"PPK","2026-10-02",0,0);
    page.tickerOptions="<option value='BTC-USD'>BTC-USD</option><option value='AAPL'>AAPL</option>";
    page.configJson=R"JSON({"tickers":["BTC-USD","AAPL"],"lotCounts":{"BTC-USD":1,"AAPL":0},"range":"1d","revision":0,"manual":[{"id":0,"name":"Toyota Bank","kind":"savings","value":76171.42,"gain":1262.77,"version":"toyota-v1"},{"id":1,"name":"PPK","kind":"ppk","value":0,"gain":0,"version":"ppk-v1"}]})JSON";
    page.totalValue=101171.42;page.periodPL=300;page.holdingPL=7762.77;
    page.refreshSec=60;page.brightness=200;page.minRefresh=10;page.nightFrom=0;page.nightTo=8;
    page.chartRange="1d";page.periodLabel="1D";
    bool stress=argc>1&&std::strcmp(argv[1],"tracker-stress")==0;
    sendRootHtml(server,page,[&](){
      for(int i=0;i<(stress?60:1);++i)
        server.sendContent("<tr><td>BTC-USD</td><td>07.01.2026</td><td data-label='Qty'>0.075</td><td data-label='PLN/unit'>133333</td><td data-label='Total PLN'>10000</td><td><button class='editlink' data-sym='BTC-USD' data-date='2026-01-07' data-qty='0.075' data-price='133333' data-lot='0' onclick='editLot(this)'>Edit</button><button class='dellink' data-sym='BTC-USD' data-lot='0' onclick='deleteLot(this)'>Delete</button></td></tr>");
    });
    assert(server.finished);
    assert(server.flashChunks>=10); // CSS, startup check, controls and scripts stream from flash.
    if(stress)assert(server.largestStringChunk<3500); // No full CSS or transaction buffer.
  }
  std::cout<<server.html;
}
