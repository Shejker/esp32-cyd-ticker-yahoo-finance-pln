#include "MutationFixture.h"
#define TRACKER_PORTFOLIO_TOKEN "fake-test-token-not-a-device-credential"
#include "../CYDTicker/portfolio_import.h"

JsonDocument response() {
  JsonDocument doc;
  assert(!deserializeJson(doc, server.html));
  return doc;
}

JsonDocument request(const char* rows, uint32_t revision, const char* id, const char* token = nullptr) {
  JsonDocument doc;
  JsonDocument operations;
  assert(!deserializeJson(operations, rows));
  doc["operations"] = operations.as<JsonArrayConst>();
  doc["baseRevision"] = revision;
  doc["requestId"] = id;
  if (token) doc["token"] = token;
  String json;
  serializeJson(doc, json);
  server.args = {{"plain", json}};
  PortfolioImport::handle(token != nullptr, parseCalendarDate("2028-01-15"));
  return response();
}

int main() {
  setenv("TZ", "CET-1CEST,M3.5.0/2,M10.5.0/3", 1);
  tzset();
  assert(persistentStore.begin());
  strategyBook.active = true;
  tickerCount = 1;
  tickerData[0].sym = "WEBN.DE";
  assert(recordTickerTrade(0, parseCalendarDate("2026-04-04"), 1, 200));
  manualCount = 1;
  manualAssets[0].name = "PPK";
  manualAssets[0].ppk = true;
  assert(appendManualEntry(manualAssets[0], {parseCalendarDate("2026-12-01"), 100, 10, ManualOpening}));
  assert(savePrefs());
  const auto revision = persistentStore.revision();
  const char* rows = R"JSON([
    {"type":"ticker_add","symbol":"ETFBS80TR.WA"},
    {"type":"deposit","date":"2027-01-05","from":"outside","to":"oki_xtb","amountPLN":"500"},
    {"type":"trade","date":"2027-01-05","symbol":"ETFBS80TR.WA","account":"oki_xtb","quantity":"1.5","totalPLN":"100.01"},
    {"type":"deposit","date":"2027-01-05","from":"outside","to":"vw","amountPLN":"500"},
    {"type":"interest","date":"2027-01-05","from":"outside","to":"vw","amountPLN":"2.45"},
    {"type":"edo_purchase","date":"2027-01-05","from":"vw","to":"edo_oki","amountPLN":"100","series":137,"rateBps":600,"marginBps":200,"maturity":"2037-01-05","earlyFeePLN":"3.00"},
    {"type":"edo_rate","purchaseId":4,"period":2,"rateBps":500},
    {"type":"ppk_contribution","date":"2027-01-07","name":"PPK","employeePLN":"20","employerPLN":"15","statePLN":"0","valuePLN":"137.20"},
    {"type":"edo_purchase","date":"2027-01-05","from":"outside","to":"edo_pekao","amountPLN":"2000","series":137,"rateBps":600}
  ])JSON";
  const char* id = "test-portfolio-2027-01";
  assert(request(rows, revision, id)["ok"] == false && server.status == 401);
  PortfolioImport::state();
  assert(server.status == 401);
  server.requestHeaders["Authorization"] = "Bearer " TRACKER_PORTFOLIO_TOKEN;
  PortfolioImport::state();
  assert(response()["revision"] == revision && response()["tickers"][0]["quantity"] == "1");
  auto preview = request(rows, revision, id);
  assert(preview["ok"] && preview["status"] == "preview" && preview["changes"] == 9);
  assert(preview["results"][2]["account"] == "oki_xtb" && preview["results"][2]["totalCents"] == 10001);
  assert(persistentStore.revision() == revision && tickerCount == 1 && tickerData[0].lotCount == 1
    && strategyBook.operations.empty() && manualAssets[0].historyCount == 1 && nextLotId == 2);
  const String token = preview["token"].as<String>();

  const char* changed = R"([{"type":"ticker_add","symbol":"OTHER"}])";
  assert(!request(changed, revision, id, token.c_str())["ok"] && server.status == 409);
  assert(!request(rows, revision, id, "bad-token")["ok"] && server.status == 409);
  LittleFS.failRename = true;
  assert(!request(rows, revision, id, token.c_str())["ok"] && server.status == 503);
  assert(persistentStore.revision() == revision && tickerCount == 1 && strategyBook.operations.empty()
    && manualAssets[0].historyCount == 1 && nextLotId == 2 && !fetchPending);
  LittleFS.failRename = false;
  auto committed = request(rows, revision, id, token.c_str());
  assert(committed["ok"] && committed["status"] == "committed" && committed["revision"] == revision + 1);
  assert(tickerCount == 2 && tickerData[1].lotCount == 1 && tickerData[0].lotCount == 1 && fetchPending);
  assert(manualAssets[0].historyCount == 2 && manualAssets[0].valuePLN.cents == 13720 && manualAssets[0].gainPLN.cents == 1220);
  assert(strategyBook.operations.size() == 6 && strategyBook.operations[4].date == parseCalendarDate("2028-01-05"));
  assert(strategyBalanceAt(Strategy::OKI, parseCalendarDate("2027-01-06")).value == 39999);
  assert(strategyBalanceAt(Strategy::VW, parseCalendarDate("2027-01-06")).value == 40245);

  PortfolioImport::pending = {};
  assert(loadPersistentState());
  const auto& okiBond = strategyBook.operations[3];
  const auto& ordinaryBond = strategyBook.operations[5];
  assert(okiBond.to == Strategy::OkiEDO && okiBond.terms.marginBps == 200
    && okiBond.terms.earlyFeeCents == 300 && Strategy::bondMaturity(okiBond) == parseCalendarDate("2037-01-05"));
  assert(ordinaryBond.to == Strategy::EDO && !ordinaryBond.terms.recorded());
  const auto interestDay = parseCalendarDate("2028-01-05");
  assert(Strategy::balance(strategyBook, Strategy::OkiEDO, interestDay).value == 10600);
  assert(Strategy::balance(strategyBook, Strategy::EDO, interestDay).value == 212000);

  JsonDocument exported;
  writeStrategyBook(exported.to<JsonObject>(), strategyBook);
  assert(exported["operations"][3].size() == 10 && exported["operations"][5].size() == 9);
  Strategy::Book restored;
  assert(readStrategyBook(exported, restored));
  assert(restored.operations[3].terms.earlyFeeCents == 300 && !restored.operations[5].terms.recorded());
  exported["operations"][3][9][0] = parseCalendarDate("2027-01-06");
  Strategy::Book invalidMaturity;
  assert(!readStrategyBook(exported, invalidMaturity));

  assert(request(rows, revision, id, token.c_str())["status"] == "already_committed");
  assert(request(changed, revision + 1, id)["ok"] == false && server.status == 409);
  auto duplicates = request(rows, revision + 1, "test-duplicates-0001");
  assert(duplicates["ok"] && duplicates["changes"] == 0);
  assert(request(rows, revision + 1, "test-duplicates-0001", duplicates["token"].as<const char*>())["status"] == "no_changes");
  assert(persistentStore.revision() == revision + 1);

  const char* invalid = R"([
    {"type":"ticker_add","symbol":"TEMP"},
    {"type":"ppk_contribution","date":"2027-01-07","name":"PPK","employeePLN":"20","employerPLN":"15","statePLN":"0","valuePLN":"140"}
  ])";
  const auto rejected = request(invalid, revision + 1, "test-reject-invalid");
  assert(!rejected["ok"] && rejected["row"] == 2 && tickerCount == 2 && manualAssets[0].historyCount == 2);

  const char* planned = R"([{"type":"deposit","date":"2027-01-09","status":"planned","from":"outside","to":"vw","amountPLN":"100"}])";
  const char* future = R"([{"type":"trade","date":"2028-02-01","symbol":"WEBN.DE","quantity":"1","totalPLN":"100"}])";
  const char* overdrawn = R"([{"type":"transfer","date":"2027-01-10","from":"vw","to":"ike_xtb","amountPLN":"1000"}])";
  const char* wrongAccount = R"([{"type":"trade","date":"2027-01-05","symbol":"WEBN.DE","account":"oki_xtb","quantity":"1","totalPLN":"100"}])";
  for (const char* disallowed : {planned, future, overdrawn, wrongAccount})
    assert(!request(disallowed, revision + 1, "test-reject-invalid")["ok"] && server.status == 422);

  auto next = request(changed, revision + 1, "test-preview-expiry");
  assert(next["ok"]);
  clockMs += PortfolioImport::previewLifetime;
  assert(!request(changed, revision + 1, "test-preview-expiry", next["token"].as<const char*>())["ok"] && server.status == 409);
  next = request(changed, revision + 1, "test-preview-stale-1");
  assert(next["ok"] && savePrefs());
  assert(!request(changed, revision + 1, "test-preview-stale-1", next["token"].as<const char*>())["ok"] && server.status == 409);
  assert(tickerCount == 2 && manualAssets[0].historyCount == 2 && strategyBook.operations.size() == 6);
  // Net interest posted in 2026 can complete the archived bank history.
  auto& toyota = manualAssets[manualCount++];
  toyota.name = "Toyota Bank";
  assert(appendManualEntry(toyota, {parseCalendarDate("2026-12-01"), 52000, 10, ManualLegacy}));
  assert(savePrefs());
  const auto archivedRevision = persistentStore.revision();
  const char* net = R"([{"type":"savings","date":"2026-12-31","name":"Toyota Bank","depositPLN":"0","interestPLN":"15.30"}])";
  auto settlement = request(net, archivedRevision, "test-archive-interest");
  assert(settlement["ok"] && settlement["results"][0]["valueCents"] == 5201530 && settlement["results"][0]["gainCents"] == 2530);
  assert(toyota.historyCount == 1 && toyota.valuePLN.cents == 5200000);
  assert(request(net, archivedRevision, "test-archive-interest", settlement["token"].as<const char*>())["status"] == "committed");
  assert(toyota.historyCount == 2 && toyota.history[1].kind == ManualSavings && strategyBook.operations.size() == 6);
  assert(request(net, archivedRevision + 1, "test-archive-duplicate")["changes"] == 0);

  const char* postStrategy = R"([{"type":"savings","date":"2027-01-01","name":"Toyota Bank","depositPLN":"0","interestPLN":"1"}])";
  const char* archiveDeposit = R"([{"type":"savings","date":"2026-12-31","name":"Toyota Bank","depositPLN":"100","interestPLN":"0"}])";
  const char* archiveValuation = R"([{"type":"valuation","date":"2026-12-31","name":"Toyota Bank","valuePLN":"1200"}])";
  for (const char* disallowed : {postStrategy, archiveDeposit, archiveValuation})
    assert(!request(disallowed, archivedRevision + 1, "test-archive-rejected")["ok"] && server.status == 422);
  JanuaryToyotaPlan toyotaPlan;
  assert(januaryToyotaPlan(toyotaPlan) && toyotaPlan.opening == 5201530 && toyotaPlan.edo == 2500000
    && toyotaPlan.vw == 2700630 && toyotaPlan.fees == 900);
  assert(appendManualEntry(toyota, {parseCalendarDate("2027-01-02"), 51000, 25.30, ManualLegacy}));
  assert(januaryToyotaPlan(toyotaPlan) && toyotaPlan.opening == 5201530 && toyotaPlan.vw == 2700630);
  puts("PASS: authenticated import, shared market/PPK/strategy ledger, previews, deduplication, planned/future exclusion, stale/expired tokens, rollback and reboot retries.");
}
