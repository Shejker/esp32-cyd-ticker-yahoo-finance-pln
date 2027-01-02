#pragma once

#if __has_include("portfolio_opening.h")
#include "portfolio_opening.h"
#endif

inline void strategyJson(const JsonDocument& doc) {
  String json;
  if (doc.overflowed() || !serializeJson(doc, json)) {
    server.send(503, "application/json", "{\"error\":\"Device is busy. Retry shortly.\"}");
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void handleStrategy() {
  JsonDocument doc;
  const time_t cutoff = historyDayEnd(time(nullptr));
  tm date{}; localtime_r(&cutoff, &date);
  char today[11]; strftime(today, sizeof(today), "%Y-%m-%d", &date);
  doc["today"] = today;
  doc["revision"] = persistentStore.revision();
  doc["writable"] = persistentStore.writable();
  doc["ikeLimit"] = Strategy::ikeLimit;
  doc["okiSavingsThreshold"] = Strategy::okiSavingsThreshold;
  doc["okiThreshold"] = Strategy::okiThreshold;
  for (const auto* name : Strategy::names) doc["accounts"].add(name);
  for (const auto* label : Strategy::kinds) doc["kinds"].add(label);
  for (const auto& allocation : Strategy::plan) {
    JsonArray row = doc["plan"].add<JsonArray>();
    row.add(allocation.name); row.add(allocation.monthly);
  }
  xSemaphoreTake(dataMutex, portMAX_DELAY);
  doc["active"] = strategyBook.active;
#ifdef CYD_PORTFOLIO_OPENING
  doc["openingAvailable"] = true;
#endif
  if (strategyBook.active) {
    doc["opening"] = strategyBook.reconciled;
    for (int i = Strategy::Toyota; i < Strategy::AccountCount; ++i) {
      auto balance = strategyBalanceAt(Strategy::Account(i), cutoff);
      if (i == Strategy::Toyota) {
        for (int j = 0; j < manualCount; ++j) if (manualAssets[j].name == Strategy::names[i]) {
          const auto base = manualBalanceAt(manualAssets[j], cutoff);
          balance.value += base.valuePLN.cents; balance.gain += base.gainPLN.cents;
        }
      }
      JsonArray row = doc["balances"].add<JsonArray>();
      row.add(i); row.add(balance.value); row.add(balance.gain);
    }
    JanuaryToyotaPlan toyota;
    if (januaryToyotaPlan(toyota)) {
      JsonObject plan = doc["januaryToyota"].to<JsonObject>();
      plan["opening"] = toyota.opening;
      plan["edo"] = toyota.edo;
      plan["vw"] = toyota.vw;
      plan["fees"] = toyota.fees;
    }
    int64_t ikeDeposits = 0;
    for (size_t i = 0; i < strategyBook.operations.size(); ++i) {
      const auto& op = strategyBook.operations[i];
      writeStrategyOperation(doc["operations"].add<JsonArray>(), op);
      if (op.to == Strategy::IKE && (op.kind == Strategy::Deposit || op.kind == Strategy::Transfer)
          && Strategy::calendarYear(op.date) == Strategy::year) ikeDeposits += op.cents;
      if (op.kind == Strategy::BondBuy) {
        bool missing = false;
        const auto value = Strategy::bondValue(strategyBook.operations, i, cutoff, &missing);
        JsonArray bond = doc["bonds"].add<JsonArray>();
        bond.add(i + 1); bond.add(value); bond.add(missing); bond.add(Strategy::bondMaturity(op));
      }
    }
    doc["ikeDeposits"] = ikeDeposits;
    double okiMarketValue = 0;
    bool okiQuoted = true;
    for (int i = 0; i < tickerCount; ++i) {
      const auto& ticker = tickerData[i];
      if (Strategy::tickerAccount(ticker.sym.c_str()) != Strategy::OKI || ticker.holdings <= 0) continue;
      double value, cost, gain;
      if (computePLFor(ticker, value, cost, gain)) okiMarketValue += value;
      else okiQuoted = false;
    }
    const auto edo = strategyBalanceAt(Strategy::OkiEDO, cutoff);
    doc["okiSavings"] = edo.value;
    const auto cash = strategyBalanceAt(Strategy::OKI, cutoff);
    if (okiQuoted) doc["okiTrackedAssets"] = Money(okiMarketValue).cents + edo.value + std::max<int64_t>(0, cash.value);
  }
  xSemaphoreGive(dataMutex);
  strategyJson(doc);
}

void handleStrategyBackup() {
  JsonDocument doc;
  xSemaphoreTake(dataMutex, portMAX_DELAY);
  if (strategyBook.active) {
    doc["version"] = 1;
    writeStrategyBook(doc["book"].to<JsonObject>(), strategyBook);
    JsonObject openings = doc["openings"].to<JsonObject>();
    for (int i = 0; i < tickerCount; ++i) if (tickerData[i].opening.date)
      writePositionOpening(openings[tickerData[i].sym].to<JsonArray>(), tickerData[i].opening);
  }
  xSemaphoreGive(dataMutex);
  if (doc["version"].isNull()) { server.send(404, "application/json", "{\"error\":\"No strategy ledger to back up.\"}"); return; }
  server.sendHeader("Content-Disposition", "attachment; filename=\"strategy-2027.json\"");
  strategyJson(doc);
}

inline bool activateStrategy(bool reconcile, String& message) {
  if (strategyBook.active) { message = "The strategy is already active."; return false; }
  int missing = 0;
  for (const char* symbol : {Strategy::pzu, Strategy::beta}) if (getIndexBySym(symbol) < 0) ++missing;
  if (tickerCount + missing > MAX_TICKERS) {
    message = "Leave room for both Polish ETFs in Settings (up to 8 tickers)."; return false;
  }
#ifdef CYD_PORTFOLIO_OPENING
  const time_t day = parseCalendarDate(portfolioOpeningDate);
  if (reconcile) {
    if (day > historyDayEnd(time(nullptr))) { message = "The reconciliation date is in the future."; return false; }
    for (const auto& item : portfolioOpeningPositions) {
      const int i = getIndexBySym(item.symbol);
      if (i < 0) { message = "Missing history for " + String(item.symbol) + "."; return false; }
      auto& ticker = tickerData[i];
      int count = 0;
      while (count < ticker.lotCount && ticker.lots[count].ts <= historyDayEnd(day)) ++count;
      float qty; double cost, realized;
      calculateLedger(ticker.lots, count, historyDayEnd(day), qty, cost, realized);
      const PositionOpening opening{day, item.qty, item.cost};
      if (ticker.opening.date || count != item.count || std::abs(qty - item.oldQty) > std::abs(item.oldQty) * 0.0000005
          || std::abs(cost - item.oldCost) > 0.02 || !validLotSequence(ticker.lots, ticker.lotCount, opening)) {
        message = "Saved history differs from the reconciliation source for " + String(item.symbol) + "."; return false;
      }
    }
    bool toyota = false;
    for (int i = 0; i < manualCount; ++i) if (manualAssets[i].name == Strategy::names[Strategy::Toyota]) {
      const auto base = manualBalanceAt(manualAssets[i], historyDayEnd(day));
      toyota = base.valuePLN.cents == portfolioOpeningToyota && base.gainPLN.cents == portfolioOpeningToyotaGain;
    }
    if (!toyota) { message = "Toyota Bank history differs from the reconciliation source."; return false; }
    for (const auto& item : portfolioOpeningPositions) {
      auto& ticker = tickerData[getIndexBySym(item.symbol)];
      ticker.opening = {day, item.qty, item.cost}; refreshHoldings(ticker);
    }
    strategyBook.reconciled = day; strategyBook.ikeOpening = portfolioOpeningIke;
  }
#else
  if (reconcile) { message = "No local opening balances are available in this build."; return false; }
#endif
  for (const char* symbol : {Strategy::pzu, Strategy::beta}) {
    if (getIndexBySym(symbol) >= 0) continue;
    auto& ticker = tickerData[tickerCount++]; ticker = TickerState{};
    ticker.sym = symbol; ticker.quote.sym = symbol; ticker.quote.currency = "PLN";
  }
  strategyBook.active = true;
  return true;
}

inline bool restoreStrategy(JsonVariantConst input, time_t cutoff, String& message) {
  Strategy::Book incoming;
  JsonObjectConst openings = input["openings"].as<JsonObjectConst>();
  if (input["version"] != 1 || openings.isNull() || !readStrategyBook(input["book"], incoming)
      || !incoming.active || incoming.reconciled > cutoff || !bankBalancesValid(incoming)) {
    message = "Invalid strategy backup. Restore the transaction and savings histories first."; return false;
  }
  for (const auto& op : incoming.operations) if (op.date > cutoff) {
    message = "The strategy backup contains a future operation."; return false;
  }
  PositionOpening checkpoints[MAX_TICKERS]{};
  for (JsonPairConst entry : openings) {
    const int i = getIndexBySym(String(entry.key().c_str()));
    if (i < 0 || !readPositionOpening(entry.value(), checkpoints[i]) || !checkpoints[i].date
        || checkpoints[i].date != incoming.reconciled || !tickerData[i].lotCount
        || !validLotSequence(tickerData[i].lots, tickerData[i].lotCount, checkpoints[i])) {
      message = "The strategy backup requires its matching transactions backup."; return false;
    }
  }
  if (!activateStrategy(false, message)) return false;
  strategyBook = std::move(incoming);
  for (int i = 0; i < tickerCount; ++i) if (checkpoints[i].date) {
    tickerData[i].opening = checkpoints[i]; refreshHoldings(tickerData[i]);
  }
  return true;
}

void handleStrategyAction() {
  if (!beginTransactionRequest("strategy")) return;
  if (!persistentStore.writable()) { sendMutationResult(false, "Storage is unavailable."); return; }
  const String payload = server.arg("payload");
  JsonDocument input;
  if (payload.length() > 24576 || deserializeJson(input, payload.c_str(), payload.length(), DeserializationOption::NestingLimit(6))) {
    sendMutationResult(false, "Invalid operation."); return;
  }
  const time_t now = time(nullptr);
  if (now < NTP_SYNC_MIN_EPOCH) { sendMutationResult(false, "Waiting for the device clock."); return; }
  MutationGuard mutation;
  String message = "Check the date, amount and accounts. Only completed operations can be saved.";
  xSemaphoreTake(dataMutex, portMAX_DELAY);
  mutation.captureStrategy();
  const String action = input["action"].as<String>();
  bool ok = false;
  if (action == "activate") {
    ok = activateStrategy(input["reconcile"] | false, message);
  } else if (action == "restore" && !strategyBook.active) {
    ok = restoreStrategy(input["backup"], historyDayEnd(now), message);
  } else if (strategyBook.active && action == "record") {
    Strategy::Operation op;
    JsonArray fields = input["operation"].as<JsonArray>();
    if (fields.size() == 9 || fields.size() == 10) {
      const auto date = parseDateYMD(fields[0].as<String>());
      auto terms = fields[9].as<JsonArray>();
      const String maturityText = terms[0].as<const char*>();
      const auto maturity = parseDateYMD(maturityText);
      if (maturityText.isEmpty() || maturity) {
        fields[0] = date;
        if (!terms.isNull()) terms[0] = maturity;
        if (readStrategyOperation(fields, op)) ok = recordStrategyOperation(op, historyDayEnd(now), message);
      }
    }
  } else if (strategyBook.active && action == "undo") {
    if (input["id"].is<size_t>() && input["id"].as<size_t>() == strategyBook.operations.size() && !strategyBook.operations.empty()) {
      auto op = strategyBook.operations.back(); strategyBook.operations.pop_back();
      ok = bankBalancesValid(strategyBook);
      if (!ok) strategyBook.operations.push_back(op);
    }
  }
  if (ok) rememberTransaction("strategy");
  xSemaphoreGive(dataMutex);
  if (mutation.commit(ok, message) && (action == "activate" || action == "restore")) fetchPending = true;
  sendMutationResult(ok, message);
}
