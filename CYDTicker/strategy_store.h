#pragma once
#include <ArduinoJson.h>
#include "strategy.h"

inline bool readPositionOpening(JsonVariantConst input, PositionOpening& opening) {
  if (input.isNull()) return true;
  JsonArrayConst row = input.as<JsonArrayConst>();
  if (row.size() != 3 || !row[0].is<time_t>() || !row[1].is<float>() || !row[2].is<int64_t>()) return false;
  opening = {row[0].as<time_t>(), row[1].as<float>(), row[2].as<int64_t>()};
  return opening.date > 0 && std::isfinite(opening.qty) && opening.qty > 0
    && opening.cents >= 0 && opening.cents <= Money::MAX_CENTS;
}
inline void writePositionOpening(JsonArray row, const PositionOpening& opening) {
  char qty[32]; formatQuantity(opening.qty, qty);
  row.add(opening.date); row.add(serialized(String(qty))); row.add(opening.cents);
}
inline void writeStrategyOperation(JsonArray row, const Strategy::Operation& op) {
  row.add(op.date); row.add(op.kind); row.add(op.from); row.add(op.to); row.add(op.cents);
  row.add(op.link); row.add(op.series); row.add(op.rate); row.add(op.period);
  if (op.terms.recorded()) {
    auto terms = row.add<JsonArray>();
    terms.add(op.terms.maturity); terms.add(op.terms.marginBps); terms.add(op.terms.earlyFeeCents);
  }
}
inline bool readStrategyOperation(JsonArrayConst row, Strategy::Operation& op) {
  if ((row.size() != 9 && row.size() != 10) || !row[0].is<time_t>() || !row[1].is<uint8_t>() || !row[2].is<uint8_t>()
      || !row[3].is<uint8_t>() || !row[4].is<int64_t>() || !row[5].is<uint16_t>()
      || !row[6].is<uint16_t>() || !row[7].is<uint16_t>() || !row[8].is<uint8_t>()) return false;
  op = {row[0].as<time_t>(), row[4].as<int64_t>(), row[5].as<uint16_t>(), row[6].as<uint16_t>(), row[7].as<uint16_t>(),
    row[8].as<uint8_t>(), Strategy::Kind(row[1].as<uint8_t>()), Strategy::Account(row[2].as<uint8_t>()), Strategy::Account(row[3].as<uint8_t>())};
  if (row.size() == 10) {
    const auto terms = row[9].as<JsonArrayConst>();
    if (op.kind != Strategy::BondBuy || terms.size() != 3 || !terms[0].is<time_t>()
        || !terms[1].is<int16_t>() || !terms[2].is<int16_t>()) return false;
    op.terms = {terms[0].as<time_t>(), terms[1].as<int16_t>(), terms[2].as<int16_t>()};
  }
  return true;
}
inline bool readStrategyBook(JsonVariantConst input, Strategy::Book& book) {
  if (input.isNull()) return true;
  if (!input["opening"].is<time_t>() || !input["ikeCents"].is<int64_t>() || !input["operations"].is<JsonArrayConst>()
      || input["operations"].size() > Strategy::maxOperations) return false;
  book.active = true; book.reconciled = input["opening"].as<time_t>(); book.ikeOpening = input["ikeCents"].as<int64_t>();
  if (book.reconciled < 0 || book.ikeOpening < -Strategy::maxAmount || book.ikeOpening > Strategy::maxAmount) return false;
  for (JsonArrayConst row : input["operations"].as<JsonArrayConst>()) {
    Strategy::Operation op;
    if (!readStrategyOperation(row, op)) return false;
    book.operations.push_back(op);
    if (!Strategy::validOperation(book.operations, book.operations.size() - 1)) return false;
  }
  return true;
}
inline void writeStrategyBook(JsonObject out, const Strategy::Book& book) {
  out["opening"] = book.reconciled; out["ikeCents"] = book.ikeOpening;
  JsonArray operations = out["operations"].to<JsonArray>();
  for (const auto& operation : book.operations) writeStrategyOperation(operations.add<JsonArray>(), operation);
}
