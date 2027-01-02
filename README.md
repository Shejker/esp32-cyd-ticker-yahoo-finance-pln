# ESP32 CYD Portfolio Tracker

Live prices and portfolio tracking in PLN on the 2.8-inch ESP32 Cheap Yellow Display (ESP32-2432S028). The touchscreen shows quotes and sparklines. The browser panel manages transactions, Savings & PPK, portfolio charts and backups.

Fork of [MaWe88/esp32-cyd-ticker](https://github.com/MaWe88/esp32-cyd-ticker).

![ESP32 CYD running the portfolio tracker](https://cdn.shopify.com/s/files/1/0870/0021/9940/files/20260617_130153.jpg?v=1781667798)

- [Install with Arduino IDE](#install-with-arduino-ide)
- [Back up and restore your portfolio](#back-up-and-restore-your-portfolio)
- [Update over Wi-Fi](#update-over-wi-fi)
- [Use the web panel](#web-ui)
- [API](#api) · [Tests and maintenance](#validation-and-maintenance)

## What it does

- Tracks up to eight stocks, ETFs, crypto, commodities or FX symbols from Yahoo Finance and converts prices to PLN.
- Calculates average-cost P&L from dated trades, shows portfolio history, and compares holdings with benchmarks.
- Records deposits, interest, PPK contributions and valuations. Future entries take effect on their scheduled date.
- Includes configurable price alerts, dark and light themes, night dimming, JSON backups and password-protected Wi-Fi firmware updates.

## CYD touchscreen

The **Quotes** grid shows all configured tickers. With six symbols it uses two columns and three rows. Ticker tiles show the current price and price movement. The 2027 strategy puts WEBN and ANAV in the IKE row, PZU and BETA in the OKI row, and BTC and gold in the bottom row. IKE and OKI appear as bold badges next to the symbols. The positions keep this order when their values change. Tap a ticker to view its price chart.

Tap **Balances** in the top bar to see Volkswagen Bank, PPK, EDO in Pekao and EDO in OKI. The tiles use the available cash balance, the last saved PPK valuation and the estimated EDO valuations. Tap **Quotes** to return to the market grid. The CYD opens on Quotes after startup.

## Install with Arduino IDE

### Prepare the build

1. Use an **ESP32-2432S028 with 4 MB flash** and a USB data cable. In Boards Manager, install **esp32 by Espressif Systems 4.0.0**.
2. Install **TFT_eSPI 2.5.43**, **XPT2046_Touchscreen**, **ArduinoJson 7** and **WiFiManager** from Library Manager.
3. Copy the repo's [User_Setup.h](User_Setup.h) into the installed TFT_eSPI library directory. This selects the CYD pins and supplies the SPI host name expected by TFT_eSPI with ESP32 core 4.0.0. Repeat after reinstalling TFT_eSPI.
4. To enable OTA, copy [ota_secrets.example.h](CYDTicker/ota_secrets.example.h) to `CYDTicker/ota_secrets.h` and set `TRACKER_OTA_PASSWORD` to a unique random password. The minimum is 9 characters. Use 16 or more for new passwords. The file is ignored by Git. An empty or missing password leaves OTA disabled.
5. Open [CYDTicker.ino](CYDTicker/CYDTicker.ino). Select **ESP32 Dev Module**, **4 MB flash** and **Partition Scheme → Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)**. Run **Verify**.

The sketch's [partitions.csv](CYDTicker/partitions.csv) defines the actual layout, with two 1.75 MiB application slots and 384 KiB for LittleFS. The IDE may report the stock menu preset's limit. The compiled application must fit within **1,835,008 bytes**.

### First USB upload

1. **Moving from Huge APP?** Download and check both backups before proceeding. The new partition layout moves LittleFS. Enable **Erase All Flash Before Sketch Upload** for this one-time migration so the new filesystem starts clean. This clears on-device data and Wi-Fi credentials. For a new blank device or an update with the same partition layout, leave erasing **Disabled**.
2. Select the current USB serial port and click **Upload**. On macOS, the port typically starts with `/dev/cu.usbserial-`. If upload fails at high speed, try **115200**.
3. After upload, set **Erase All Flash Before Sketch Upload → Disabled** for future uploads. If the device needs Wi-Fi setup, join **PortfolioTracker-Setup** and open `http://192.168.4.1/`.
4. Open the IP shown on the CYD. If you migrated from Huge APP, restore both backups and re-enter the display settings, alerts and watchlist entries without transactions.

## Back up and restore your portfolio

1. In **Tracker → Settings → Backups**, download **Transactions** (`transactions.json`) and **Savings & PPK** (`savings-ppk.json`). Check both files and keep them off the device and out of Git. Record your display settings, alerts and tickers without transactions separately before a full erase.
2. To restore, open **Restore Backup** and select the category and its JSON file. Click **Preview Backup**, check the accounts or transaction count, confirm the replacement and click **Restore Backup**. Repeat for the other category.

Each restore replaces the selected category. Transactions restore the trade ledger and add missing symbols up to the eight-ticker limit. Savings & PPK restores the accounts and their retained history. See [restore behavior and validation](#restore-validation) for details.

## Update over Wi-Fi

1. Connect the CYD and your computer to the same trusted local network. Keep the same board and partition settings and retain your local OTA password file.
2. In Arduino IDE, select **Tools → Port → Network Ports → portfolio-tracker**. The device may be listed by IP. To check discovery without uploading, look for a network port in `arduino-cli board list` or run `dns-sd -L portfolio-tracker _arduino._tcp local.` on macOS and stop it with Ctrl+C.
3. Click **Upload** and enter the OTA password currently on the device. Wait for the upload and restart, then verify the tracker opens and your data is present. If you change the password in the sketch, use the old password for that upload and the new password for the next one.

OTA writes the application to the inactive slot and keeps LittleFS and Wi-Fi settings in place. If Wi-Fi is unavailable, use USB with the same partition layout and **Erase All Flash → Disabled**. [ESP32 OTA documentation](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/ota.html)

The web panel is available at the device's IP or at `http://portfolio-tracker.local/` where mDNS is available. If you connect through WireGuard, use the device's LAN IP or a DNS name configured for the VPN. The web panel has no authentication or HTTPS. Keep it and OTA on a trusted network.

## Web UI

Open the displayed IP in your browser. Amounts are configured in PLN. A quote with missing FX is shown in its native currency; it is never counted as PLN.

**Tracker** shows live prices, transactions, account balances and alerts. Use **Record operation** to open the form for a trade, a saved manual account such as PPK, a cash movement or an EDO operation. **Accounts** jumps to the combined balances and strategy section. **Manage tickers** opens the symbol list and quote period in Settings. The gear also opens display settings and backups. Open **Charts** for portfolio history.

**Live prices table** — price, % change, portfolio value, and P&L per ticker for the selected chart period (both % change and P&L move together when you change the period). Each symbol links to its Yahoo Finance page.
**Force Refresh** — manually trigger a data fetch  
**JSON API** — `/api/quotes` raw data for automation

The tracker shows two P&L figures.

| | Where | Meaning |
|---|---|---|
| **Period P&L** | Live Prices table, device grid & footer | Paper gain/loss from price movement over the selected Chart Period. Changes when you change the period. |
| **Holdings P&L** | Holdings & Alerts / Total P&L | Unrealized market profit/loss vs. your remaining purchase cost (average-cost method), plus reported manual P&L. Independent of Chart Period. History additionally includes realized gains from recorded sales. |

Manual-investment interest/P&L is added to the **Holdings P&L** summary, but is intentionally excluded from Yahoo's period P&L because it has no market price series.

**Transactions (cost basis)** — the source of truth for Holdings & real P&L:

- Transactions are displayed newest first across all tickers, sorted by date only. Up to 60 latest transactions are shown overall, not eight per ticker. Display sorting preserves each transaction's original edit/delete ID and does not reorder saved ledgers
- Log each buy (positive qty) or sell (negative qty) with its real date and price in PLN
- Future-dated transactions appear as **Scheduled** and enter holdings and charts on their date in Warsaw time. Enter the PLN unit price manually for a future date
- **+ Add Another** stages several transactions at once — fill in as many rows as you need, then save them all together instead of one save cycle per entry
- **Fetch** button auto-fills the price field with that date's closing price, converted using the exchange rate from the *same day* (not today's rate)
- Changing the ticker, date or manually entered price during a fetch discards the old response. Transaction IDs are stable across sorting, edits and deletions
- Saves have persisted request IDs and a state revision: retrying an unchanged request after a lost response does not duplicate a purchase or delete another transaction. Requests from stale pages are rejected; refresh before changing an uncertain transaction
- Every row shows Total PLN (qty × price) so you can see what was actually spent or received
- &#9998; edits a transaction in place; &#10005; deletes it (both update Holdings & real P&L immediately)
- **Transactions JSON (backup)** link (`/api/transactions`) always reflects the current history — save it externally so a device reflash or chip erase doesn't lose your data

**Savings & PPK** — for PPK, a Toyota Bank savings account, or any PLN position whose value is known only when you enter it:

- The table shows balance, net contributions and cumulative profit/loss; these are calculated, not monthly amounts to type manually
- Select an account's name to open its dialog, then choose an **Action**. The table has no action buttons; **+ Add Savings / PPK** is a text link
- When adding an account, choose **PPK** to name it **PPK** automatically; no Name field needs to be filled. **Savings** accounts still require a name
- **Deposit / interest** (savings): enter only this operation's deposit and newly credited net interest. A negative deposit records a withdrawal. Deposits affect capital, interest affects profit
- **Contributions** (PPK): enter only the new employee, employer and government contributions. Optionally include the institution's current valuation. Without it, the recorded balance is the last valuation plus contributions and the last known profit remains unchanged — this is not a live market valuation
- **Update valuation** (PPK) / **Update balance**: enter the actual account balance. Profit/loss is calculated as balance minus recorded net contributions. PPK contributions from employer/government are capital, not fund performance
- For a new account, start at zero. For an existing account with history, provide opening balance and total prior net contributions once. Imported Toyota balances, profit and history already provide this opening basis; existing named PPK accounts are recognized automatically
- Example: an existing PPK balance of **1194.93 PLN** with employee contributions of **669.42 PLN** and employer contributions of **502.07 PLN** is entered as **Opening balance: 1194.93**, **Previous net contributions: 1171.49**. If there were no other contributions, the resulting investment profit is **23.44 PLN**. Use the balance's actual valuation date
- These are not Yahoo tickers and do not receive automatic quotes, percentage moves, or price alerts
- A saved valuation is kept in that asset's history. The manual-series chart uses a step line, so it never pretends that interest accrued smoothly every day
- Choose **History** in the account dialog to see changes and remove eligible entries. Future entries appear as **Scheduled** and affect balances on the selected day. A newer posted operation can be inserted before scheduled entries. Older posted operations keep their chronological order. Same-day operations update one daily chart point
- **Account name and type** renames or changes the type while keeping history. **Remove account** requires confirmation and removes its history. An entirely zero-valued placeholder may start on its first actual contribution date
- A stale-page/version check prevents a successful deposit from being applied again after a lost response; refresh and inspect the account before retrying an uncertain save
- Balances, contributions and interest use integer grosze, including saved history. Inputs smaller than one grosz are rejected; market quantities retain their full float precision, including scientific notation for tiny crypto holdings
- Calculated P&L appears in Total P&L and Charts. Use **Download Backup** to export the account history.
- Account charts are available only in the **Charts** tab. Choose **Single position**, then the account under **Savings & PPK**. Account history loads before unrelated Yahoo requests; failed tickers do not block a selected account's chart or totals. An account must be saved before it appears on charts

**Charts** — open the separate tab for three views: **Total Portfolio** (every position in its own color; no extra dashed line), **Compare Positions** (toggle individual lines), and **Single Position** (choose BTC, a ticker, PPK, Toyota Bank, or another saved position). Totals remain in the summary cards. Select 1M / 3M / 6M / YTD / 1Y / ALL and point at either chart to inspect a date. YTD starts on January 1 of the latest valuation's calendar year (for example, January 1, 2026 through today); 1Y is the trailing 365 days, not the calendar year. The layout adapts to mobile screens and the tracker's light/dark theme. The position picker displays its selected checkmark on the right and supports arrow keys, Home/End, Enter and Escape.

**Tickers vs. Benchmarks** — a separate table in Charts compares **My Tickers** with [iShares Core S&P 500 UCITS ETF (SXR8.DE)](https://www.ishares.com/uk/individual/en/products/253743/ishares-core-sp-500-ucits-etf) and [Vanguard FTSE All-World UCITS ETF (VWCE.DE)](https://www.vanguard.co.uk/professional/product/etf/equity/9679/ftse-all-world-ucits-etf-usd-accumulating). Both are accumulating share classes, so the ETF share price includes reinvested fund distributions.

Both benchmark symbols are fixed in the firmware/UI and load automatically; do not add them to your holdings. ETF and PLN FX history are fetched independently. A fresh last-traded price is used for the current endpoint when Yahoo leaves the latest candle empty. Short empty-candle gaps use bounded carry-forward; long gaps remain unavailable.

- Includes all recorded ticker positions, including BTC and gold; excludes Savings and PPK. The 1M / 3M / 6M / YTD / 1Y / ALL controls beside the table and above the charts are synchronized. Position selection does not exclude tickers from the benchmark comparison
- **ALL** compares from the first recorded purchase. Shorter periods start both ETFs with your tickers' market value at the beginning of the selected range, including positions acquired earlier. Each ETF then receives the same dated PLN purchase amounts and sale withdrawals during that period, using ETF prices and same-date PLN FX rates. Transactions on the opening day are already included in the opening balance and are not applied twice. Same-day cash flows are netted before calculating fractional ETF units
- **Value** is the remaining position value. **Period P&L** = ending value − opening value − period purchases + sale withdrawals. **Period Return** = period P&L / (opening value + period purchases); neither annualized nor time-weighted. With ALL, opening value is zero and Return uses total purchases, preserving the lifetime comparison. **Portfolio Lead** = your tickers' period P&L minus the ETF's period P&L; positive means your tickers outperformed
- Quotes use the common latest sampled valuation day; ticker endpoints may include their latest live quote while ETF endpoints use available historical closes. This is a daily approximation, not a synchronized intraday comparison. Histories spanning more than two years use weekly closes and show an approximation notice
- Fractional ETF units are allowed. No extra commissions or taxes are assumed; any fees already included in recorded transaction prices remain in the cash flows. Cash dividends on your own tickers and unrecorded corporate actions are not tracked
- Missing ETF/FX prices, incomplete ticker history, or a hypothetical ETF balance too small to fund a recorded sale withdrawal show unavailable results, never invented zero returns. ETF errors can be retried separately and do not block existing position charts

The value chart includes deposits and withdrawals. The P&L chart shows cumulative profit; it includes realized gains from recorded ticker sales and unrealized gains on remaining units, and uses the cumulative P&L entered for manual investments. Summary cards show current value, cumulative P&L, the change in P&L over the visible period, and net cash contributions. History P&L can differ from the tracker's holdings P&L, which shows only unrealized market P&L plus manual P&L. Trading fees are included only if incorporated into the recorded PLN unit price; cash dividends are not tracked automatically; P&L is an amount, not a time-weighted or annualized return.

Market history uses historical closes and historical PLN exchange rates, with the quantity held on each date. A shared timeline includes up to 180 evenly spaced samples plus the exact transaction and manual-valuation days. Histories longer than two years use weekly closes. Manual histories stay constant between entered valuations. Today's market endpoint uses the latest valid quote. Data loads one position at a time with a progress indicator; failed positions can be retried, and missing historical prices create gaps instead of artificial zero values. Imported Toyota history remains saved; the one-time import form and endpoint have been removed.

**Settings:**

| Setting | Description |
|---|---|
| Tickers | Add/remove individual ticker fields dynamically, up to 8 |
| Chart Period | 1D / 5D / 1M / 3M / 6M / YTD / 1Y / 3Y / MAX — changes % change, sparkline, and Live Prices' Period P&L (real P&L in Holdings & Alerts is unaffected) |
| Refresh interval | Fetch frequency in seconds (min 10s) |
| Backlight | Brightness 10–255 |
| Dark mode | Toggle dark/light theme |
| Portfolio mode | Enable holdings tracking, P&L, and sort by value |
| Night mode | Auto-dim to brightness 25 between configurable hours (e.g. 00:00 → 08:00, midnight wrap supported). Equal hours disable dimming. |
| Holdings & Alerts | Quantity, average cost, unrealized P&L and editable alert thresholds on the original tracker page |

## 2027 strategy

In **Tracker → Accounts → 2027 Strategy**, activate the plan after verifying the 2026 exports. This adds the PLN Yahoo listings `ETFPZUW20M40.WA` and `ETFBS80TR.WA`, and keeps Toyota Bank visible as a legacy account. A build with a local `CYDTicker/portfolio_opening.h` can apply the 30 December reconciliation during activation. It checks the source holdings first, then adds a dated quantity and cost-basis checkpoint. The original trade rows, dates and Toyota/PPK history remain in their ledgers. The local opening file is ignored by Git.

Use **Record operation → Cash movement** for funding and transfers. Record IKE/OKI funding separately from the ETF trades. Buys and sales from January 2027 debit or credit the matching XTB cash balance. IKE usage counts deposits and internal transfers into IKE against the 30,099 PLN 2027 limit. Withdrawals do not replenish that limit. All Volkswagen Bank cash is available. To fund a bond purchase from Toyota, choose Toyota as its source and EDO / OKI Pekao as its destination. Record the VW transfer and any fees separately. The January plan remains pending until corresponding operations are saved. PPK continues in its existing account and remains outside the 9,955 PLN monthly budget.

Regular EDO at Pekao receives the PLN 2,000 monthly allocation outside OKI. EDO in Pekao OKI is a separate position with a single planned PLN 25,000 purchase funded from Toyota. An executed purchase records its issue, date, nominal amount and first-year rate. The inflation margin, official maturity date and early redemption fee per bond can also be saved from the issue terms. Older backups retain their original records and use the standard ten-year maturity estimate. Add the published rate for each new annual period. The gross valuation compounds the saved rates and prorates the current period by calendar days. With a missing rate, it holds the last supported valuation and flags the issue. For redemption, record the net proceeds for the selected purchase. The tracker estimates OKI averages from the tracked ETF quotes and EDO valuations against the 100,000 PLN combined and 25,000 PLN savings thresholds.

Charts has a calendar-year selector, a monthly 2027 plan and actual funding table, and a Modified Dietz ROI for the selected positions and period. Dated capital changes are weighted by how long that money was invested. Transfers between positions cancel in the full portfolio. For an individual position, they represent capital entering or leaving that position. The ticker benchmark table continues to compare the same recorded buys and sales against S&P 500 and All-World. A full-page progress indicator locks chart controls during quote, position and benchmark loading. After a reload, the same browser tab resumes the unfinished load within five minutes. The device reuses matching history requests that are still pending. Errors unlock the page and can be retried. A dashed marker and a break in the P&L line identify a holdings or cost-basis reconciliation. The original points and the reconciled valuation remain visible. For physical gold recorded with estimated purchase costs, earlier P&L uses those original estimates.

After activation download **Strategy Backup** from the strategy card along with Transactions and Savings & PPK. After an erase, restore Transactions and Savings & PPK first, then import the strategy JSON. It includes the opening checkpoints and completed operations.

## Chart Periods

Chart Period affects the % change figure, the sparkline, and the Period P&L shown in Live Prices / the device grid & footer. It does **not** affect real P&L (Holdings & Alerts), which always comes from your actual Transactions.

| Period | % change / Period P&L baseline | Sparkline interval |
|---|---|---|
| 1D | Previous close (Yahoo `chartPreviousClose`) | 15 min |
| 5D | First data point in series | 30 min |
| 1M / 3M / 6M / YTD | First data point in series | 1 day |
| 1Y / 3Y | First data point in series | 1 week |
| MAX | First data point in series | 1 month |

Sparklines are subsampled to fit the display regardless of period length.

After boot, live prices start as soon as Wi-Fi and the device clock are ready. Live refreshes take priority over queued history/benchmark network requests; an already-running request finishes before yielding. Each ticker is redrawn when its quote arrives, with its PLN rate fetched immediately when needed (one attempt per currency per cycle). Working cached quotes/rates survive a failed refresh; unavailable positions still keep portfolio totals unavailable. Yahoo TLS handshakes use a 10-second timeout, TCP connects 5 seconds, and JSON bodies a 20-second total read budget in addition to the per-read timeout. Serial output at 115200 baud reports each quote/FX duration and the total refresh duration. These are separate stages, not a guaranteed ten-second limit for the entire refresh. The original display layout is unchanged.

## Price Alerts

Set alert thresholds (PLN) per ticker in **Holdings & Alerts**. When a price crosses a threshold, the RGB LED flashes yellow three times. The alert dot is visible on each grid cell:

- **Filled yellow dot** — alert currently triggered
- **Outlined yellow dot** — alert set but not yet triggered

All thresholds are evaluated in PLN after currency conversion.

## Ticker Symbols

Standard Yahoo Finance format:

| Type | Examples |
|---|---|
| US stocks | `AAPL`, `MSFT`, `NVDA` |
| European stocks | `ANAV.DE`, `WEBN.DE`, `ASML.AS` |
| Crypto | `BTC-USD`, `ETH-USD` |
| Commodities | `GC=F` (Gold), `CL=F` (Oil) |
| Forex | `EURPLN=X`, `USDPLN=X` |

## API

For authenticated updates from screenshots, statements or spreadsheets, see [Portfolio imports](docs/portfolio-import.md). The API previews batches and records confirmed operations in the same ledgers used by Tracker.

| Endpoint | Method | Description |
|---|---|---|
| `/api/quotes` | GET | All ticker data as JSON — `sym`, `pricePLN`, `pct`, `range`, `nativePrice`, `nativeCurrency`, `heldQty`, `costBasisPLN`, `plPLN`, `lots[]` (`ts`, `qty`, `pricePLN`), `valid`, `quoteValid`, `fxValid`. Unavailable PLN values are `null`, not native-currency amounts |
| `/api/transactions` | GET | Full transaction history as JSON (`symbol`, `date`, `qty`, `pricePLN`, `totalPLN`) — download to keep a backup outside the device |
| `/api/savings-ppk` | GET | Savings & PPK JSON download with all retained valuations (`name`, `valuePLN`, `gainPLN`, `history[]`) |
| `/api/savings-entries` | GET | Account history for the selected `id` and `version` |
| `/api/manual-investments` | GET | Legacy alias for `/api/savings-ppk`; retained for existing bookmarks/API clients |
| `/api/restore-preview` | POST | Multipart upload of exactly one JSON backup (max 64 KiB); query parameters `kind=transactions` or `kind=savings-ppk` and current `base` revision. Streams to a temporary file, validates it, and returns counts, names and a preview token without changing financial data. |
| `/api/restore` | POST | Confirm a validated preview using `restoreKind`, `restoreToken`, `base`, unique `rid`, `confirm=replace` and `format=json`. Replaces only that category; verified A/B persistence and unchanged retry IDs protect failed/lost-response writes. Preview expires after 10 minutes. |
| `/manual-action` | POST | Account changes, including contributions, valuations and removal of eligible entries. Existing accounts require `id` and `version`; browser sends `format=json`. |
| `/api/histprice` | GET | Closing price (PLN) for a ticker on/near a given date; params `lt` (symbol), `ld` (date) |
| `/api/history-job` | GET | Poll an asynchronous history request using `id`. History/price requests initially return HTTP 202 with `job`; poll until HTTP 200 or an error. The browser handles this automatically |
| `/portfolio` | GET | Interactive portfolio explorer: totals, comparisons, and individual positions |
| `/api/portfolio-position` | GET | Position/benchmark history; params `kind` (`ticker`, `manual`, `strategy` or `benchmark`) and `name`. Returns `ok`, `start`, `weekly`, and `points`. Market points are `[timestamp, valuePLN, cumulativeGainPLN, priceAsOf, fxAsOf]`; manual points retain the first three fields. With an active strategy, non-benchmark points also carry net invested capital in the sixth field. Source timestamps are Unix seconds, or `0` when inapplicable/unavailable; missing values are `null`. A failed request includes `error` with the symbol/FX pair and HTTP/JSON failure. |
| `/refresh` | GET | Triggers an immediate data fetch |
| `/favicon.svg` | GET | Device favicon |

## Storage and upgrade compatibility

Financial data and settings are saved as two CRC-verified LittleFS snapshots. After restart the firmware loads the newest valid snapshot, with the older one as a fallback. Failed writes leave the previous saved state intact.

Legacy NVS records can be imported if they are still on the device. An unmountable filesystem is left intact unless the partition is verified blank. If the tracker opens in read-only recovery, download available backups before changing flash settings or attempting recovery.

## Validation and maintenance

- `firmware_update.h`, `partitions.csv`: ArduinoOTA setup and the 4 MB flash layout
- `CYDTicker.ino`: device/network/storage integration
- `investment_math.h`: shared cost-basis calculation, strict date/numeric validation and manual-history rules
- `web_ui.h`, `tracker_script.h`: tracker presentation and browser interactions
- `savings_ui.h`: savings/PPK summaries and operation dialogs with calculated previews
- `portfolio_ui.h`: history charts and position comparisons
- `persistent_store.h`: verified A/B snapshots, safe filesystem initialization and recovery
- `http_body_reader.h`: bounded chunked-HTTP decoding for streaming JSON
- `browser_requests.h`: browser request deadlines and asynchronous history polling
- `backup_ui.h`, `backup_restore.h`, `backup_json_reader.h`: settings-only restore controls, bounded file upload, exact numeric-token parsing, validated preview and atomic category replacement

The legacy NVS namespace and keys remain available as an untouched upgrade backup. The former daily aggregate snapshot recorder is no longer used: history is reconstructed from transactions and valuations, without periodic flash writes. Snapshots are written only for explicit user changes. Existing imported Toyota valuations are retained.

History is fetched by a separate worker so Yahoo requests do not block the HTTP panel or touchscreen. Concurrent Yahoo connections are serialized to limit TLS memory use. Responses are parsed as streams, including HTTP chunk framing, rather than buffered in full. A small TLS read buffer waits for delayed packets until the configured timeout; temporary gaps are not treated as the end of the JSON response. Historical FX bars have a bounded two-entry, five-minute cache shared by ticker and benchmark requests.

Live quote/FX timestamps must be no older than seven days. Historical daily prices are carried forward for at most seven days (weekends/holidays), weekly closes for at most fourteen days after the completed bar becomes available. Empty candles do not reset a known price or renew its timestamp. Longer gaps and periods before the first usable quote remain unavailable. Chart tooltips label carried quotes as “Price from …” and “FX from …”, using their original source dates. Missing/stale prices are never converted into a flat ninety-day market series.

Run host tests (Node.js plus a C++17 compiler):

```sh
node tests/run-tests.cjs
```

The test runner checks the installed WiFiManager source when available. The [WiFiManager 2.0.17 patch](patches/wifimanager-2.0.17-heap-debug.patch) corrects heap diagnostics. Reapply it to that version if a library reinstall replaces it. Use `WIFIMANAGER_SOURCE` to point the tests to an alternative copy.

For interaction tests, make Playwright available to Node and run `node tests/run-tests.cjs --ui`. Set `PLAYWRIGHT_MODULE` to its module path if installed outside this project, and optionally `CHROME_BINARY` to an installed Chrome executable. Browser tests use mock data, not a live ESP32 or Yahoo connection; they check both pages, mobile layout, chart calculations and transaction retry behavior.

Historical-fetch, mutation, storage and history-job tests compile the actual firmware implementation with the real ArduinoJson library and host fixtures. They cover lost responses, stale transactions, failed persistence/rename, CRC recovery, restart round-trips, maximum history, cent-exact arithmetic, tiny quantities, chunked streaming, delayed TLS packets, transport disconnects/timeouts, bounded historical gaps and FX-cache reuse. Set `ARDUINOJSON_INCLUDE` to its `src` folder if it is not installed in `Documents/Arduino/libraries/ArduinoJson/src`; these additional tests are skipped when the library is unavailable.

Invalid dates/numbers, duplicate positions and overselling are rejected before saving. Editing or deleting a purchase is rejected if it would invalidate a later sale, including a scheduled one. Removing a ticker with saved transactions requires explicit confirmation. Partial transaction-save failures retain unsaved rows and do not retry successful ones.

Limits: eight market positions, four manual positions, 60 transactions per ticker and 60 dated valuations per manual position. Manual history keeps the newest 60 valuations; export a backup before its oldest entry ages out. History is sampled, not a tick-by-tick record. Corporate actions and cash dividends are not automatically accounted for; check affected positions against broker statements.

### Restore validation

Restoration replaces the entire selected category, never appends duplicates. Transaction restoration keeps the current watchlist and alerts, adds missing symbols (up to eight total), sorts each ledger chronologically while preserving same-day order, and validates that sales are covered. If current and restored symbols exceed eight, remove unused watchlist symbols before previewing. Savings & PPK restoration replaces only those accounts and their retained valuation history; transactions and display/WiFi settings are untouched. An empty array clears the selected category only, after explicit confirmation.

The server validates required fields, types, strict monetary precision, dates, chronology, limits and consistency between account balances and the last valuations. Legacy Savings & PPK exports without `kind` infer PPK from the account name. Uploads use a fixed temporary file and row-by-row JSON parsing, not a full upload copy in RAM. Truncated, oversized, interrupted or corrupt uploads cannot commit. Tokens expire after ten minutes and are invalidated by newer uploads; stale previews are rejected after another financial/settings change. Failed persistence restores the previous state. If a restore response is lost, **Retry Restore** repeats the same request ID, not a new operation; you can also refresh and inspect the data. Temporary previews do not survive a device restart.

---

## License

MIT — free to use, modify, and distribute.

Original project by [MaWe88](https://github.com/MaWe88/esp32-cyd-ticker).  
Fork and modifications by Doman.
