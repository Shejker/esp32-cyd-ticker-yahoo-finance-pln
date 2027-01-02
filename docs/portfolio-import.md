# Portfolio imports

Use the import API to record completed investment activity from a statement, spreadsheet or screenshot. The ESP32 receives structured JSON. The person or assistant doing the import reads the source, checks it against the ledger and maps the confirmed rows to the operation types below.

## Setup

Copy [portfolio_api_secrets.example.h](../CYDTicker/portfolio_api_secrets.example.h) to `CYDTicker/portfolio_api_secrets.h`. Set `TRACKER_PORTFOLIO_TOKEN` to an independent URL-safe random token of at least 32 characters and flash the firmware. Keep the token file private. The local header is ignored by Git. Use the API on a trusted LAN or over a private VPN. The ESP32 serves HTTP.

From the repository directory, use Python 3 to read the current state and reconcile the source with the three existing ledgers.

```sh
python3 tools/portfolio_import.py state
python3 tools/portfolio_import.py snapshot
python3 tools/portfolio_import.py preview /path/to/operations.json
python3 tools/portfolio_import.py apply /path/to/operations.json
```

The `snapshot` output includes private financial data. The helper uses `portfolio-tracker.local` by default. To use the LAN IP, pass `--url http://192.168.1.50` before the command. `--token-file` accepts the private header or a file containing only the token.

## Preparing an import

Read the confirmed trade date, symbol, quantity and unit price or total in PLN. For a closing balance with no transaction detail, compare it against the tracker and report differences. Use the valuation operation for a verified PPK report when its contributions are already recorded. If the source covers both sides of the same transfer, record it once. Keep cash funding and the corresponding trade as separate operations. Verify whether fees already form part of a trade's cost or proceeds before recording a separate fee. Keep planned transfers out of the import.

Put operations in chronological order, keeping dependent operations in source order. The API accepts up to 12 in a batch and up to 4096 bytes per request. Include `date` as `YYYY-MM-DD` on all rows except `ticker_add` and `edo_rate`. Decimal amounts and quantities are strings with a dot decimal separator and no currency symbol. Positive quantity is a purchase, negative quantity a sale. PLN amounts use up to two meaningful decimal places. The optional `status` field accepts `executed`.

| Type | Additional fields | Use |
| --- | --- | --- |
| `ticker_add` | `symbol` | Add a Yahoo Finance symbol to the watchlist. Verify new symbols before import. |
| `trade` | `symbol`, `quantity`, exactly one of `pricePLN` or `totalPLN`, optional `account` | Record a purchase or sale. Supply the total for the whole trade as a nonnegative amount. Set `account` when the source identifies IKE or OKI. |
| `deposit`, `withdrawal`, `transfer`, `interest`, `fee` | `from`, `to`, `amountPLN` | Record cash funding, withdrawal, movement between cash accounts, interest or a fee. |
| `edo_purchase` | `from`, `to`, `amountPLN`, integer `series`, integer `rateBps`, optional `marginBps`, `maturity` and `earlyFeePLN` | Buy bonds. Enter the official maturity date as `YYYY-MM-DD` and the early redemption fee per bond in PLN. For EDO0127 use series `127`, and for 5.75% use `575`. |
| `edo_rate` | `purchaseId`, integer `period` (2–10), integer `rateBps` | Set the actual annual rate, effective on the purchase anniversary. |
| `edo_redeem` | `purchaseId`, `to`, `amountPLN` | Redeem the whole bond lot for its actual proceeds. |
| `ppk_contribution` | `name`, `employeePLN`, `employerPLN`, `statePLN`, optional `valuePLN` | Record contributions and optionally the reported balance after them. Use zero for a confirmed absent source. |
| `valuation` | `name`, `valuePLN` | Set a manual account valuation. Existing contributions stay as recorded. |
| `open_manual` | `name`, `kind` (`ppk` or `savings`), `valuePLN`, `capitalPLN` | Open a manual account with documented value and contributed capital. |
| `savings` | `name`, `depositPLN`, `interestPLN` | Update a manual savings account. Use the cash operations for Volkswagen Bank. |

Strategy account keys are `outside`, `toyota`, `vw`, `ike_xtb`, `oki_xtb`, `edo_pekao` and `edo_oki`. Volkswagen Bank, Toyota and the two XTB accounts are cash accounts. Deposits and interest come from `outside`, while withdrawals and fees go to `outside`. Transfers connect two cash accounts. For the 2027 strategy, use `edo_oki` for the one-time PLN 25,000 purchase from Toyota once Pekao confirms availability. Use `edo_pekao` for the PLN 2,000 monthly purchases outside OKI. Follow the actual broker statement for the source and account. Save each year's published rate separately. The inflation margin documents the issue terms. Actual net redemption proceeds include any applicable fees and tax. Use the purchase row's `id` from the API results or the one-based row in the strategy backup as `purchaseId`. `edo_rate` derives its date from the purchase. Cash and EDO strategy operations use the 2027 ledger. WEBN.DE and ANAV.DE trades affect IKE cash from 2027. ETFPZUW20M40.WA and ETFBS80TR.WA trades affect OKI cash from 2027. Other tickers currently use `outside`. Toyota's existing manual history remains archived. To close its pre-strategy history with documented net interest, use `savings` with `name: "Toyota Bank"`, a pre-2027 posting date, `depositPLN: "0"` and `interestPLN` equal to gross interest minus the posted tax. Compare the preview balance with the statement. Toyota movements from 2027 belong to the strategy ledger.

Example file with fictional activity:

```json
[
  {"type":"deposit","date":"2027-01-05","from":"outside","to":"oki_xtb","amountPLN":"750.00"},
  {"type":"trade","date":"2027-01-05","symbol":"ETFBS80TR.WA","account":"oki_xtb","quantity":"4","totalPLN":"500.00"},
  {"type":"interest","date":"2027-01-05","from":"outside","to":"vw","amountPLN":"8.11"},
  {"type":"ppk_contribution","date":"2027-01-05","name":"PPK","employeePLN":"40.00","employerPLN":"30.00","statePLN":"0"}
]
```

A batch highlights exact same-day matches as `already_recorded`. For two legitimately identical trades or cash movements, verify the original entries and use Tracker to add the separately confirmed transaction. A PPK contribution already saved with the same date and total should be followed by a separate valuation when the new source reports a different value. Use Tracker for corrections to existing rows.

## HTTP contract

The three versioned endpoints require `Authorization: Bearer <token>`. Requests use `Content-Type: application/json`.

| Route | Request and result |
| --- | --- |
| `GET /api/v1/portfolio` | Returns the revision, local date, available ticker and account names, quantities and balances in grosze, and ledger links. |
| `POST /api/v1/import/preview` | Send `requestId` (16–64 letters, digits or hyphens), `baseRevision` from the state and `operations`. Returns per-row effects and a token valid for five minutes. The preview leaves the ledger and revision unchanged. |
| `POST /api/v1/import/commit` | Send the same payload plus the preview's `token`. All new operations are saved together. Repeat the same request to recover from a lost reply. The tracker remembers the most recent 32 write receipts across restarts. |

A `409` indicates a stale revision, expired preview, changed batch or reused request ID. Reload and compare the ledger again before applying a fresh preview. A `422` identifies the first invalid row. After a successful commit, read the state and compare the affected ledger entries and balances with the source.
