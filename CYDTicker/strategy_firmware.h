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
