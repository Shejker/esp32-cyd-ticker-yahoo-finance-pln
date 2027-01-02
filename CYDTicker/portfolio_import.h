#pragma once
#include <initializer_list>

#if !defined(TRACKER_PORTFOLIO_TOKEN) && __has_include("portfolio_api_secrets.h")
#include "portfolio_api_secrets.h"
#endif
#ifndef TRACKER_PORTFOLIO_TOKEN
#define TRACKER_PORTFOLIO_TOKEN ""
#endif

namespace PortfolioImport {
constexpr const char* accountKeys[] = {"outside", "toyota", "vw", "ike_xtb", "oki_xtb", "edo_pekao", "edo_oki"};
constexpr size_t maxBody = 4096, maxOperations = 12;
constexpr uint32_t previewLifetime = 5 * 60 * 1000;

struct Preview {
  String id, operations, token;
  uint32_t revision = 0, created = 0;
};
Preview pending;

void send(int status, const JsonDocument& doc) {
  String response;
  server.sendHeader("Cache-Control", "no-store");
  if (doc.overflowed() || serializeJson(doc, response) != measureJson(doc)) {
    server.send(503, "application/json", "{\"ok\":false,\"error\":\"Device is busy. Retry shortly.\"}");
    return;
  }
  server.send(status, "application/json", response);
}

void fail(int status, const char* message, size_t row = 0) {
  JsonDocument doc;
  doc["ok"] = false;
  doc["error"] = message;
  if (row) doc["row"] = row;
  send(status, doc);
}

bool authorize() {
  constexpr char expected[] = "Bearer " TRACKER_PORTFOLIO_TOKEN;
  if (sizeof(expected) - sizeof("Bearer ") < 32) {
    fail(503, "Configure the private portfolio API token on this device.");
    return false;
  }
  const String provided = server.header("Authorization");
  const size_t size = sizeof(expected) - 1;
  if (provided.length() == size) {
    unsigned differences = 0;
    for (size_t i = 0; i < size; ++i) differences |= expected[i] ^ provided[i];
    if (!differences) return true;
  }
  fail(401, "A valid portfolio API bearer token is required.");
  return false;
}

Strategy::Account parseAccount(JsonVariantConst input) {
  const char* key = input.as<const char*>();
  if (key) for (int i = 0; i < Strategy::AccountCount; ++i)
    if (!strcmp(key, accountKeys[i])) return Strategy::Account(i);
  return Strategy::AccountCount;
}

void state() {
  if (!authorize()) return;
  const time_t now = time(nullptr);
  const time_t cutoff = historyDayEnd(now);
  char today[11] = {};
  if (now >= NTP_SYNC_MIN_EPOCH) {
    tm local{};
    localtime_r(&now, &local);
    strftime(today, sizeof(today), "%F", &local);
  }
  JsonDocument doc;
  doc["ok"] = true;
  doc["today"] = String(today);
  doc["maxOperations"] = maxOperations;
  JsonArray tickers = doc["tickers"].to<JsonArray>();
  JsonArray manual = doc["manualAccounts"].to<JsonArray>();
  JsonArray accounts = doc["strategyAccounts"].to<JsonArray>();
  xSemaphoreTake(dataMutex, portMAX_DELAY);
  doc["revision"] = persistentStore.revision();
  doc["writable"] = persistentStore.writable();
  doc["strategyActive"] = strategyBook.active;
  doc["strategyOperations"] = strategyBook.operations.size();
  for (int i = 0; i < tickerCount; ++i) {
    const auto& ticker = tickerData[i];
    JsonObject row = tickers.add<JsonObject>();
    row["symbol"] = ticker.sym;
    row["account"] = accountKeys[Strategy::tickerAccount(ticker.sym.c_str())];
    char quantity[32];
    formatQuantity(ticker.holdings, quantity);
    row["quantity"] = String(quantity);
    row["trades"] = ticker.lotCount;
  }
  for (int i = 0; i < manualCount; ++i) {
    const auto& asset = manualAssets[i];
    const auto balance = displayedManualBalance(asset, cutoff);
    JsonObject row = manual.add<JsonObject>();
    row["id"] = i;
    row["name"] = asset.name;
    row["kind"] = asset.ppk ? "ppk" : "savings";
    row["archived"] = legacyToyota(asset.name);
    row["valueCents"] = balance.valuePLN.cents;
    row["gainCents"] = balance.gainPLN.cents;
    row["updatedAt"] = balance.ts;
    row["entries"] = asset.historyCount;
  }
  if (strategyBook.active) for (int i = Strategy::VW; i < Strategy::AccountCount; ++i) {
    auto balance = strategyBalanceAt(Strategy::Account(i), cutoff);
    JsonObject row = accounts.add<JsonObject>();
    row["key"] = accountKeys[i];
    row["name"] = Strategy::names[i];
    row["valueCents"] = balance.value;
  }
  xSemaphoreGive(dataMutex);
  JsonObject history = doc["history"].to<JsonObject>();
  history["trades"] = "/api/transactions";
  history["manual"] = "/api/savings-ppk";
  history["strategy"] = "/api/strategy";
  history["strategyBackup"] = "/api/strategy-backup";
  send(200, doc);
}

bool fields(JsonObjectConst row, std::initializer_list<const char*> keys) {
  for (JsonPairConst pair : row) {
    const char* key = pair.key().c_str();
    if (!strcmp(key, "type") || !strcmp(key, "date") || !strcmp(key, "status")) continue;
    if (std::none_of(keys.begin(), keys.end(), [key](const char* allowed) { return !strcmp(key, allowed); })) return false;
  }
  return true;
}

bool money(JsonObjectConst row, const char* key, Money& value, bool optional = false) {
  if (optional && !row[key].is<JsonVariantConst>()) { value = 0; return true; }
  return parseMoney(row[key].as<const char*>(), value);
}

bool duplicate(JsonObject result) {
  result["status"] = "already_recorded";
  return true;
}

bool market(JsonObjectConst row, time_t date, bool addTicker, JsonObject result, String& error) {
  String symbol = row["symbol"].as<const char*>();
  symbol.trim();
  symbol.toUpperCase();
  if (!validTickerSymbol(symbol)) return false;
  const int index = getIndexBySym(symbol);
  result["symbol"] = symbol;
  const auto account = Strategy::tickerAccount(symbol.c_str());
  result["account"] = accountKeys[account];
  if (addTicker) {
    if (!fields(row, {"symbol"}) || row["date"].is<JsonVariantConst>()) return false;
    if (index >= 0) return duplicate(result);
    if (tickerCount == MAX_TICKERS) { error = "Ticker list is full."; return false; }
    auto& ticker = tickerData[tickerCount++];
    ticker = TickerState{};
    ticker.sym = symbol; ticker.quote.sym = symbol; ticker.quote.currency = "PLN";
    return true;
  }
  if (!fields(row, {"symbol", "account", "quantity", "pricePLN", "totalPLN"})) return false;
  if (row["account"].is<JsonVariantConst>() && parseAccount(row["account"]) != account) {
    error = "This ticker is assigned to a different account in the tracker.";
    return false;
  }
  if (index < 0) { error = "Add this ticker before recording a trade."; return false; }
  float qty, price;
  if (!parseFiniteNumber(row["quantity"].as<const char*>(), qty) || qty == 0) return false;
  Money total;
  if (row["pricePLN"].is<JsonVariantConst>() == row["totalPLN"].is<JsonVariantConst>()) return false;
  if (row["totalPLN"].is<JsonVariantConst>()) {
    if (!money(row, "totalPLN", total) || total < 0) return false;
    price = double(total) / std::abs(qty);
    if (Money(double(std::abs(qty)) * price).cents != total.cents) {
      error = "Trade total cannot be represented to the grosz at this quantity.";
      return false;
    }
  } else {
    if (!parseFiniteNumber(row["pricePLN"].as<const char*>(), price) || price < 0) return false;
    total = Money(double(std::abs(qty)) * price);
    if (!std::isfinite(double(total))) return false;
  }
  result["totalCents"] = total.cents;
  const auto& ticker = tickerData[index];
  for (int i = 0; i < ticker.lotCount; ++i) {
    const auto& lot = ticker.lots[i];
    if (isSameLocalDay(lot.ts, date) && lot.qty == qty
        && Money(double(std::abs(qty)) * lot.pricePLN).cents == total.cents) {
      result["id"] = lot.id;
      return duplicate(result);
    }
  }
  if (!recordTickerTrade(index, date, qty, price)) {
    error = "Trade conflicts with available units or the transaction history limit.";
    return false;
  }
  result["id"] = nextLotId - 1;
  return true;
}

bool manualPosting(JsonObjectConst row, const String& type, time_t date, time_t cutoff, JsonObject result, String& error) {
  String name = row["name"].as<const char*>();
  name.trim();
  if (name.isEmpty() || name.length() > 60 || reservedStrategyAccount(name)) return false;
  const bool archived = legacyToyota(name);
  if (archived && (type != "savings" || Strategy::calendarYear(date) >= Strategy::year)) {
    error = "Only pre-strategy net interest can be added to archived Toyota history.";
    return false;
  }
  int index = 0;
  while (index < manualCount && manualAssets[index].name != name) ++index;
  if (type == "open_manual") {
    const String kind = row["kind"].as<const char*>();
    Money value, capital;
    if (!fields(row, {"name", "kind", "valuePLN", "capitalPLN"}) || (kind != "ppk" && kind != "savings")
        || !money(row, "valuePLN", value) || value < 0 || !money(row, "capitalPLN", capital) || capital < 0
        || (kind == "ppk" && value > 0 && capital == 0)) return false;
    const auto gain = Money::fromCents(value.cents - capital.cents);
    if (index < manualCount) {
      const auto& asset = manualAssets[index];
      if (asset.ppk == (kind == "ppk") && asset.historyCount && asset.history[0].kind == ManualOpening
          && isSameLocalDay(asset.history[0].ts, date) && asset.history[0].valuePLN.cents == value.cents
          && asset.history[0].gainPLN.cents == gain.cents) return duplicate(result);
      error = "A manual account with this name already exists.";
      return false;
    }
    if (manualCount >= MAX_MANUAL_ASSETS) { error = "The manual-account list is full."; return false; }
    auto& asset = manualAssets[manualCount];
    asset = ManualAsset{};
    asset.name = name;
    asset.ppk = kind == "ppk";
    if (!appendManualEntry(asset, {date, value, gain, ManualOpening})) return false;
    ++manualCount;
    result["valueCents"] = value.cents;
    return true;
  }
  if (index == manualCount) { error = "Manual account not found. Use its name from the portfolio API."; return false; }
  auto& asset = manualAssets[index];
  ManualPosting posting;
  if (type == "ppk_contribution") {
    const bool valued = row["valuePLN"].is<JsonVariantConst>();
    posting.kind = valued ? ManualContributionValued : ManualContribution;
    if (!fields(row, {"name", "employeePLN", "employerPLN", "statePLN", "valuePLN"})
        || !money(row, "employeePLN", posting.employee) || !money(row, "employerPLN", posting.employer)
        || !money(row, "statePLN", posting.state) || (valued && !money(row, "valuePLN", posting.reported))) return false;
    if (!asset.ppk || posting.employee < 0 || posting.employer < 0 || posting.state < 0) return false;
  } else if (type == "savings") {
    posting.kind = ManualSavings;
    if (!fields(row, {"name", "depositPLN", "interestPLN"}) || !money(row, "depositPLN", posting.deposit)
        || !money(row, "interestPLN", posting.interest) || asset.ppk || posting.interest < 0) return false;
    if (archived && (posting.deposit != 0 || posting.interest <= 0)) {
      error = "Archived Toyota history requires positive net interest and zero deposit.";
      return false;
    }
  } else {
    if (!fields(row, {"name", "valuePLN"}) || !money(row, "valuePLN", posting.reported)) return false;
  }
  const int64_t ppkCapital = posting.employee.cents + posting.employer.cents + posting.state.cents;
  for (int i = 1; i < asset.historyCount; ++i) {
    const auto& previous = asset.history[i - 1];
    const auto& entry = asset.history[i];
    if (!isSameLocalDay(entry.ts, date)) continue;
    const bool priorContribution = entry.kind == ManualContribution || entry.kind == ManualContributionValued;
    const bool newContribution = posting.kind == ManualContribution || posting.kind == ManualContributionValued;
    const int64_t valueChange = entry.valuePLN.cents - previous.valuePLN.cents;
    const int64_t gainChange = entry.gainPLN.cents - previous.gainPLN.cents;
    if (archived && entry.kind == ManualLegacy && valueChange == gainChange
        && gainChange == posting.interest.cents) return duplicate(result);
    if (entry.kind != posting.kind && !(priorContribution && newContribution)) continue;
    switch (entry.kind) {
      case ManualSavings:
        if (gainChange == posting.interest.cents && valueChange - gainChange == posting.deposit.cents) return duplicate(result);
        break;
      case ManualContributionValued:
      case ManualContribution:
        if (valueChange - gainChange != ppkCapital) break;
        if (posting.kind != ManualContributionValued || entry.valuePLN.cents == posting.reported.cents)
          return duplicate(result);
        error = "This contribution appears to be recorded. Verify it and import the new value separately.";
        return false;
      case ManualValuation:
        if (entry.valuePLN.cents == posting.reported.cents && manualBalanceAt(asset, date).valuePLN.cents == posting.reported.cents)
          return duplicate(result);
        break;
      default: break;
    }
  }
  const char* details = nullptr;
  if (!recordManualPosting(asset, date, cutoff, posting, details)) {
    if (details) error = details;
    return false;
  }
  const auto balance = manualBalanceAt(asset, date);
  result["valueCents"] = balance.valuePLN.cents;
  result["gainCents"] = balance.gainPLN.cents;
  return true;
}

bool strategyPosting(JsonObjectConst row, const String& type, time_t date, time_t cutoff, JsonObject result, String& error) {
  const char* types[] = {"deposit", "withdrawal", "transfer", "interest", "fee", "edo_purchase", "edo_rate", "edo_redeem"};
  int kind = 0;
  while (kind < Strategy::KindCount && type != types[kind]) ++kind;
  if (kind == Strategy::KindCount) { error = "Unknown operation type."; return false; }
  if (!strategyBook.active) { error = "Activate the strategy before importing strategy operations."; return false; }
  Strategy::Operation op;
  op.kind = Strategy::Kind(kind);
  op.date = date;
  if (op.kind < Strategy::BondBuy) {
    Money amount;
    if (!fields(row, {"from", "to", "amountPLN"}) || !money(row, "amountPLN", amount)) return false;
    op.cents = amount.cents;
    op.from = parseAccount(row["from"]);
    op.to = parseAccount(row["to"]);
  } else if (op.kind == Strategy::BondBuy) {
    Money amount;
    if (!fields(row, {"from", "to", "amountPLN", "series", "rateBps", "maturity", "marginBps", "earlyFeePLN"}) || !money(row, "amountPLN", amount)
        || !row["series"].is<uint16_t>() || !row["rateBps"].is<uint16_t>()) return false;
    op.cents = amount.cents;
    op.from = parseAccount(row["from"]);
    op.to = parseAccount(row["to"]);
    op.series = row["series"].as<uint16_t>();
    op.rate = row["rateBps"].as<uint16_t>();
    if (row["maturity"].is<JsonVariantConst>()) {
      op.terms.maturity = parseCalendarDate(row["maturity"].as<const char*>());
      if (!op.terms.maturity) return false;
    }
    if (row["marginBps"].is<JsonVariantConst>()) {
      if (!row["marginBps"].is<uint16_t>() || row["marginBps"].as<uint16_t>() > 10000) return false;
      op.terms.marginBps = row["marginBps"].as<int16_t>();
    }
    if (row["earlyFeePLN"].is<JsonVariantConst>()) {
      Money fee;
      if (!money(row, "earlyFeePLN", fee) || fee.cents < 0 || fee.cents > 10000) return false;
      op.terms.earlyFeeCents = static_cast<int16_t>(fee.cents);
    }
    if (!Strategy::validBondTerms(op)) return false;
  } else {
    if (!row["purchaseId"].is<uint16_t>()) return false;
    op.link = row["purchaseId"].as<uint16_t>();
    const auto& rows = strategyBook.operations;
    if (!op.link || op.link > rows.size() || rows[op.link - 1].kind != Strategy::BondBuy) return false;
    op.from = rows[op.link - 1].to;
    if (op.kind == Strategy::BondRate) {
      if (!fields(row, {"purchaseId", "period", "rateBps"}) || row["date"].is<JsonVariantConst>()
          || !row["period"].is<uint8_t>() || !row["rateBps"].is<uint16_t>()) return false;
      op.rate = row["rateBps"].as<uint16_t>();
      op.period = row["period"].as<uint8_t>();
      setBondRateDate(op);
    } else {
      Money amount;
      if (!fields(row, {"purchaseId", "to", "amountPLN"}) || !money(row, "amountPLN", amount)) return false;
      op.to = parseAccount(row["to"]);
      op.cents = amount.cents;
    }
  }
  const auto& operations = strategyBook.operations;
  for (size_t i = 0; i < operations.size(); ++i) {
    const auto& prior = operations[i];
    if (isSameLocalDay(prior.date, op.date) && prior.kind == op.kind && prior.from == op.from && prior.to == op.to
        && prior.cents == op.cents && prior.link == op.link && prior.series == op.series
        && prior.rate == op.rate && prior.period == op.period) {
      if ((op.terms.maturity && op.terms.maturity != prior.terms.maturity)
          || (op.terms.marginBps >= 0 && op.terms.marginBps != prior.terms.marginBps)
          || (op.terms.earlyFeeCents >= 0 && op.terms.earlyFeeCents != prior.terms.earlyFeeCents)) {
        error = "This EDO purchase is already recorded with different issue terms.";
        return false;
      }
      result["id"] = i + 1;
      return duplicate(result);
    }
  }
  if (!recordStrategyOperation(op, cutoff, error)) return false;
  result["id"] = operations.size();
  result["dateEpoch"] = op.date;
  return true;
}

bool record(JsonObjectConst row, time_t cutoff, JsonObject result, String& error) {
  const String type = row["type"].as<const char*>();
  if (row.isNull() || type.isEmpty()) return false;
  if (row["status"].is<JsonVariantConst>() && String(row["status"].as<const char*>()) != "executed") {
    error = "Only executed operations can be imported.";
    return false;
  }
  const time_t date = parseCalendarDate(row["date"].as<const char*>());
  if (type != "ticker_add" && type != "edo_rate" && (date <= 0 || date > cutoff)) {
    error = "Use an actual operation date on or before today.";
    return false;
  }
  if (type == "ticker_add" || type == "trade") return market(row, date, type == "ticker_add", result, error);
  if (type == "open_manual" || type == "ppk_contribution" || type == "valuation" || type == "savings")
    return manualPosting(row, type, date, cutoff, result, error);
  return strategyPosting(row, type, date, cutoff, result, error);
}

void handle(bool commit, time_t now) {
  if (!authorize()) return;
  if (now < NTP_SYNC_MIN_EPOCH) { fail(503, "Waiting for the device clock."); return; }
  const String body = server.arg("plain");
  JsonDocument input;
  if (body.length() > maxBody) { fail(413, "Maximum request size is 4096 bytes."); return; }
  if (deserializeJson(input, body.c_str(), body.length(), DeserializationOption::NestingLimit(4))) {
    fail(400, "A JSON request body is required."); return;
  }
  const String id = input["requestId"].as<const char*>();
  const JsonArrayConst rows = input["operations"].as<JsonArrayConst>();
  if (!validRequestId(id) || !input["baseRevision"].is<uint32_t>() || !rows.size() || rows.size() > maxOperations
      || input.size() != (commit ? 4 : 3) || (commit && !input["token"].is<const char*>())) {
    fail(400, "Provide requestId, baseRevision, 1–12 operations and, for commit, the preview token.");
    return;
  }
  const uint32_t revision = input["baseRevision"].as<uint32_t>();
  String operations;
  if (serializeJson(rows, operations) != measureJson(rows)) { fail(503, "Device is busy. Retry shortly."); return; }
  constexpr char scope[] = "portfolio-import-v1";
  const auto seed = crcBytes(~0U, reinterpret_cast<const uint8_t*>(scope), sizeof(scope));
  const uint32_t hash = ~crcBytes(seed, reinterpret_cast<const uint8_t*>(operations.c_str()), operations.length());
  JsonDocument response;
  response["ok"] = true;
  response["revision"] = persistentStore.revision();
  for (int i = 0; i < receiptCount; ++i) if (receipts[i].id == id) {
    if (receipts[i].hash != hash) { fail(409, "This request ID already belongs to a different batch."); return; }
    response["status"] = "already_committed";
    send(200, response);
    return;
  }
  if (revision != persistentStore.revision()) { fail(409, "Portfolio changed. Reload the state and preview again."); return; }
  if (!persistentStore.writable()) { fail(503, "Portfolio storage is unavailable."); return; }
  if (commit && (pending.id != id || pending.revision != revision || pending.operations != operations
      || pending.token != input["token"].as<const char*>() || uint32_t(millis() - pending.created) >= previewLifetime)) {
    fail(409, "The preview expired or the batch changed. Preview the same operations again.");
    return;
  }

  MutationGuard mutation;
  JsonArray results = response["results"].to<JsonArray>();
  int count = 0;
  bool newTicker = false;
  String error;
  size_t rowNumber = 0;
  const time_t cutoff = historyDayEnd(now);
  xSemaphoreTake(dataMutex, portMAX_DELAY);
  mutation.captureStrategy();
  for (JsonObjectConst row : rows) {
    ++rowNumber;
    JsonObject result = results.add<JsonObject>();
    result["row"] = rowNumber;
    result["type"] = row["type"];
    result["status"] = "ready";
    error = "Check the fields, amounts and accounts for this operation.";
    if (!record(row, cutoff, result, error)) break;
    error = "";
    if (result["status"] == "ready") {
      ++count;
      if (result["type"] == "ticker_add") newTicker = true;
      if (commit) result["status"] = "recorded";
    }
  }
  const bool lowMemory = response.overflowed();
  if (!commit || !error.isEmpty() || lowMemory) mutation.restoreLocked();
  else if (count) rememberReceipt(id, hash);
  xSemaphoreGive(dataMutex);
  if (lowMemory) { fail(503, "Device is busy. Retry shortly."); return; }
  if (!error.isEmpty()) { fail(422, error.c_str(), rowNumber); return; }

  response["changes"] = count;
  if (!commit) {
    char token[33];
    const uint32_t a = esp_random(), b = esp_random(), c = esp_random(), d = esp_random();
    snprintf(token, sizeof(token), "%08lx%08lx%08lx%08lx",
      (unsigned long)a, (unsigned long)b, (unsigned long)c, (unsigned long)d);
    pending = {id, std::move(operations), String(token), revision, uint32_t(millis())};
    response["token"] = pending.token;
    response["status"] = "preview";
  } else {
    bool ok = true;
    if (count && !mutation.commit(ok, error)) { fail(503, error.c_str()); return; }
    pending = {};
    if (newTicker) fetchPending = true;
    response["status"] = count ? "committed" : "no_changes";
    response["revision"] = persistentStore.revision();
  }
  send(200, response);
}
}

inline void registerPortfolioImport() {
  const char* headers[] = {"Authorization"};
  server.collectHeaders(headers, 1);
  server.on("/api/v1/portfolio", HTTP_GET, PortfolioImport::state);
  server.on("/api/v1/import/preview", HTTP_POST, [] { PortfolioImport::handle(false, time(nullptr)); });
  server.on("/api/v1/import/commit", HTTP_POST, [] { PortfolioImport::handle(true, time(nullptr)); });
}
