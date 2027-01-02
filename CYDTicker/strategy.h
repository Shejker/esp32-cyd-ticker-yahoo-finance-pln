#pragma once
#include "investment_math.h"
#include <vector>

namespace Strategy {
constexpr int year = 2027;
constexpr int64_t ikeLimit = 3009900, okiSavingsThreshold = 2500000, okiThreshold = 10000000;
constexpr int maxOperations = 256;
constexpr int64_t maxAmount = 10000000000LL;
constexpr const char* pzu = "ETFPZUW20M40.WA";
constexpr const char* beta = "ETFBS80TR.WA";

enum Account { Outside, Toyota, VW, IKE, OKI, EDO, OkiEDO, AccountCount };
enum Kind { Deposit, Withdrawal, Transfer, Interest, Fee, BondBuy, BondRate, BondRedeem, KindCount };
constexpr const char* names[] = {"Outside portfolio", "Toyota Bank", "Volkswagen Bank", "IKE / XTB cash",
  "OKI / XTB cash", "EDO / Pekao", "EDO / OKI Pekao"};
constexpr const char* kinds[] = {"Deposit", "Withdrawal", "Internal transfer", "Interest", "Fee", "EDO purchase", "EDO annual rate", "EDO redemption"};
struct Allocation { const char* name; Account account; const char* symbol; int64_t monthly; };
constexpr Allocation plan[] = {{"WEBN · IKE", IKE, "WEBN.DE", 200660}, {"ANAV · IKE", IKE, "ANAV.DE", 50165},
  {"PZU WIG20 TR + mWIG40 TR · OKI", OKI, pzu, 150000}, {"BETA sWIG80TR · OKI", OKI, beta, 75000},
  {"EDO · Pekao outside OKI", EDO, "", 200000}, {"BTC · Trezor", Outside, "BTC-USD", 50000},
  {"Volkswagen Bank", VW, "", 269675}};
struct Reconciliation { const char* symbol; int count; double oldQty; double oldCost; float qty; int64_t cost; };
struct BondTerms {
  time_t maturity = 0; // Zero means derive the standard ten-year anniversary.
  int16_t marginBps = -1, earlyFeeCents = -1; // Unknown in legacy records.
  bool recorded() const { return maturity != 0 || marginBps != -1 || earlyFeeCents != -1; }
};
struct Operation {
  time_t date = 0;
  int64_t cents = 0;
  uint16_t link = 0;    // One-based row number of the purchase for rates and redemption.
  uint16_t series = 0;  // MMYY from the EDO issue symbol.
  uint16_t rate = 0;    // Basis points, supplied for each interest period.
  uint8_t period = 0;
  Kind kind = Deposit;
  Account from = Outside, to = Outside;
  BondTerms terms{};
};
struct Book {
  bool active = false;
  time_t reconciled = 0;
  int64_t ikeOpening = 0;
  std::vector<Operation> operations;
};
struct Balance { int64_t value = 0, gain = 0; };
inline bool isBond(Account a) { return a == EDO || a == OkiEDO; }
inline bool isCash(Account a) { return a > Outside && a < EDO; }
inline Account tickerAccount(const char* symbol) {
  for (const auto& item : plan)
    if (*item.symbol && std::strcmp(symbol, item.symbol) == 0) return item.account;
  return Outside;
}
inline int quoteDisplayRank(const char* symbol) {
  const char* const order[] = {"WEBN.DE", "ANAV.DE", pzu, beta, "BTC-USD", "XAUT-USD"};
  for (int i = 0; i < 6; ++i) if (std::strcmp(symbol, order[i]) == 0) return i;
  return 6;
}
inline int calendarYear(time_t day) { tm date{}; localtime_r(&day, &date); return date.tm_year + 1900; }
inline time_t anniversary(time_t purchase, int years) {
  tm date{}; localtime_r(&purchase, &date); date.tm_year += years; date.tm_isdst = -1;
  // Use the last day of February when an annual period starts on leap day.
  if (date.tm_mon == 1 && date.tm_mday == 29) {
    const int y = date.tm_year + 1900;
    if (y % 4 || (y % 100 == 0 && y % 400)) date.tm_mday = 28;
  }
  return mktime(&date);
}
inline time_t bondMaturity(const Operation& buy) {
  return buy.terms.maturity ? buy.terms.maturity : anniversary(buy.date, 10);
}
inline bool validBondTerms(const Operation& buy) {
  const auto& terms = buy.terms;
  return terms.marginBps >= -1 && terms.marginBps <= 10000
    && terms.earlyFeeCents >= -1 && terms.earlyFeeCents <= 10000
    && (!terms.maturity || (terms.maturity > anniversary(buy.date, 9)
        && terms.maturity <= anniversary(buy.date, 10) + 7 * 86400));
}
inline int daysBetween(time_t a, time_t b) {
  tm first{}, last{}; localtime_r(&a, &first); localtime_r(&b, &last);
  first.tm_hour = last.tm_hour = 12; first.tm_min = last.tm_min = 0;
  first.tm_sec = last.tm_sec = 0; first.tm_isdst = last.tm_isdst = -1;
  return int(std::llround(std::difftime(mktime(&last), mktime(&first)) / 86400.0));
}

inline bool validOperation(const std::vector<Operation>& rows, size_t index) {
  const auto& op = rows[index];
  if (op.date <= 0 || calendarYear(op.date) < year || op.cents < 0 || op.cents > maxAmount
      || op.from >= AccountCount || op.to >= AccountCount || op.kind >= KindCount || op.from == op.to) return false;
  if (op.kind != BondBuy && op.terms.recorded()) return false;
  if (op.kind < BondBuy && (op.series || op.rate || op.period || op.link)) return false;
  if (op.kind == Deposit || op.kind == Interest)
    return op.from == Outside && isCash(op.to) && op.cents > 0;
  if (op.kind == Withdrawal || op.kind == Fee)
    return isCash(op.from) && op.to == Outside && op.cents > 0;
  if (op.kind == Transfer) return isCash(op.from) && isCash(op.to) && op.cents > 0;
  if (op.kind == BondBuy) {
    tm date{}; localtime_r(&op.date, &date);
    const int issue = (date.tm_mon + 1) * 100 + (date.tm_year + 10) % 100;
    return isBond(op.to) && (op.from == Outside || isCash(op.from)) && op.cents > 0
      && op.cents % 10000 == 0 && op.series == issue && op.rate <= 10000 && !op.link && !op.period && validBondTerms(op);
  }
  if (!op.link || op.link > index || op.series) return false;
  const auto& buy = rows[op.link - 1];
  if (buy.kind != BondBuy || op.from != buy.to || op.date < buy.date) return false;
  for (size_t i = op.link; i < index; ++i) {
    const auto& prior = rows[i];
    if (prior.link == op.link && (prior.kind == BondRedeem || (op.kind == BondRate && prior.period == op.period))) return false;
  }
  if (op.kind == BondRedeem) {
    if (op.rate || op.period || !(op.to == Outside || isCash(op.to))) return false;
    for (size_t i = op.link; i < index; ++i)
      if (rows[i].link == op.link && rows[i].kind == BondRate && rows[i].date > op.date) return false;
    return true;
  }
  return op.to == Outside && !op.cents && op.period >= 2 && op.period <= 10
    && op.rate <= 10000 && op.date == anniversary(buy.date, op.period - 1);
}

inline int64_t bondValue(const std::vector<Operation>& rows, size_t index, time_t day, bool* missingRate = nullptr) {
  const auto& buy = rows[index];
  int rates[10]; std::fill_n(rates, 10, -1); rates[0] = buy.rate;
  for (size_t i = index + 1; i < rows.size(); ++i) {
    const auto& op = rows[i];
    if (op.link != index + 1 || op.date > day) continue;
    if (op.kind == BondRedeem) return 0;
    if (op.kind == BondRate) rates[op.period - 1] = op.rate;
  }
  day = std::min(day, bondMaturity(buy));
  // Capitalize each completed annual period per 100 PLN bond, with rounding only on the resulting valuation.
  double perBond = 10000;
  for (int i = 0; i < 10; ++i) {
    const time_t start = anniversary(buy.date, i);
    if (day <= start) break;
    if (rates[i] < 0) { if (missingRate) *missingRate = true; break; }
    const time_t end = anniversary(buy.date, i + 1);
    const double fraction = day >= end ? 1.0 : double(daysBetween(start, day)) / daysBetween(start, end);
    perBond *= 1 + rates[i] * fraction / 10000.0;
    if (day < end) break;
  }
  return std::llround(perBond) * (buy.cents / 10000);
}

inline Balance balance(const Book& book, Account account, time_t day) {
  Balance result;
  if (!book.active) return result;
  if (account == IKE && book.reconciled && day >= book.reconciled) result.value = book.ikeOpening;
  for (size_t i = 0; i < book.operations.size(); ++i) {
    const auto& op = book.operations[i];
    if (op.date > day) continue;
    if (isBond(account)) {
      if (op.to == account && op.kind == BondBuy) {
        const auto value = bondValue(book.operations, i, day);
        result.value += value;
        if (value) result.gain += value - op.cents;
      }
      if (op.from == account && op.kind == BondRedeem) result.gain += op.cents - book.operations[op.link - 1].cents;
      continue;
    }
    if (op.to == account) result.value += op.cents;
    if (op.from == account) result.value -= op.cents;
    if (op.kind == Interest && op.to == account) result.gain += op.cents;
    if (op.kind == Fee && op.from == account) result.gain -= op.cents;
  }
  return result;
}

}
