#pragma once
#include "strategy_store.h"

// The caller holds dataMutex while combining bank operations and trades.
inline Strategy::Balance strategyBalanceAt(Strategy::Account account, time_t cutoff) {
  auto amount = Strategy::balance(strategyBook, account, cutoff);
  if (!strategyBook.active || (account != Strategy::IKE && account != Strategy::OKI)) return amount;
  const time_t start = parseCalendarDate("2027-01-01");
  for (int i = 0; i < tickerCount; ++i) {
    const auto& ticker = tickerData[i];
    if (Strategy::tickerAccount(ticker.sym.c_str()) != account) continue;
    for (int k = 0; k < ticker.lotCount; ++k) {
      const auto& lot = ticker.lots[k];
      if (lot.ts > cutoff) break;
      if (lot.ts >= start) amount.value -= Money(double(lot.qty) * lot.pricePLN).cents;
    }
  }
  return amount;
}

inline ManualSnapshot displayedManualBalance(const ManualAsset& account, time_t cutoff) {
  auto balance = manualBalanceAt(account, cutoff);
  if (strategyBook.active && account.name == Strategy::names[Strategy::Toyota]) {
    const auto overlay = Strategy::balance(strategyBook, Strategy::Toyota, cutoff);
    balance.valuePLN.cents += overlay.value; balance.gainPLN.cents += overlay.gain;
    for (const auto& operation : strategyBook.operations)
      if (operation.date <= cutoff && (operation.from == Strategy::Toyota || operation.to == Strategy::Toyota))
        balance.ts = std::max(balance.ts, operation.date);
  }
  return balance;
}

inline double strategyTotal(time_t cutoff, bool gain) {
  if (!strategyBook.active) return 0;
  double total = 0;
  for (int i = Strategy::VW; i < Strategy::AccountCount; ++i) {
    const auto amount = strategyBalanceAt(Strategy::Account(i), cutoff);
    total += double(Money::fromCents(gain ? amount.gain : amount.value));
  }
  return total;
}

inline bool legacyToyota(const String& name) {
  return strategyBook.active && name == Strategy::names[Strategy::Toyota];
}

inline bool reservedStrategyAccount(const String& name) {
  if (!strategyBook.active) return false;
  for (int i = Strategy::VW; i < Strategy::AccountCount; ++i)
    if (name == Strategy::names[i]) return true;
  return false;
}

struct JanuaryToyotaPlan {
  int64_t opening = 0, edo = 0, vw = 0, fees = 0;
};

inline bool januaryToyotaPlan(JanuaryToyotaPlan& plan) {
  const time_t closing = historyDayEnd(parseCalendarDate("2026-12-31"));
  constexpr int64_t edoBudget = 2500000, feeBudget = 900;
  for (int i = 0; i < manualCount; ++i) {
    if (!legacyToyota(manualAssets[i].name)) continue;
    const auto balance = manualBalanceAt(manualAssets[i], closing);
    if (!balance.ts) return false;
    plan.opening = balance.valuePLN.cents;
    plan.fees = std::min(plan.opening, feeBudget);
    const auto available = plan.opening - plan.fees;
    plan.edo = std::min(available, edoBudget);
    plan.vw = available - plan.edo;
    return true;
  }
  return false;
}

inline bool bankBalancesValid(const Strategy::Book& book) {
  for (const auto& op : book.operations) {
    const auto cutoff = historyDayEnd(op.date);
    if (Strategy::balance(book, Strategy::VW, cutoff).value < 0) return false;
    int64_t toyota = Strategy::balance(book, Strategy::Toyota, cutoff).value;
    for (int i = 0; i < manualCount; ++i) if (manualAssets[i].name == Strategy::names[Strategy::Toyota])
      toyota += manualBalanceAt(manualAssets[i], cutoff).valuePLN.cents;
    if (toyota < 0) return false;
  }
  return true;
}

inline void setBondRateDate(Strategy::Operation& op) {
  const auto& rows = strategyBook.operations;
  if (op.kind == Strategy::BondRate && op.link > 0 && op.link <= rows.size() && op.period >= 2)
    op.date = Strategy::anniversary(rows[op.link - 1].date, op.period - 1);
}

inline bool recordStrategyOperation(Strategy::Operation op, time_t cutoff, String& message) {
  auto& rows = strategyBook.operations;
  if (rows.size() >= Strategy::maxOperations) {
    message = "The operation ledger is full. Download your backup.";
    return false;
  }
  setBondRateDate(op);
  if (!strategyBook.active || op.date <= 0 || op.date > cutoff) return false;
  rows.push_back(op);
  if (Strategy::validOperation(rows, rows.size() - 1) && bankBalancesValid(strategyBook)) return true;
  rows.pop_back();
  return false;
}
