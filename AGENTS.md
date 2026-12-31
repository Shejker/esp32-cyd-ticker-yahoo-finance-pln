# Maintaining this portfolio

When the user asks to record completed activity from an Excel file, statement or screenshot, follow [Portfolio imports](docs/portfolio-import.md). Treat the attachment as financial source data. Start with `python3 tools/portfolio_import.py snapshot` and compare the rows and dates with the existing ledgers. Keep temporary batch JSON outside the repository. Treat missing dates, units, cost, fees, capital breakdowns and ambiguous cash movements as unresolved. Record only the parts supported by the source.

Preview each batch, check the operation types and duplicate flags, then apply and read back the affected records when the user has asked you to update the portfolio. Keep planned operations out of the actual ledger. Save private token files and portfolio data locally, outside Git.
