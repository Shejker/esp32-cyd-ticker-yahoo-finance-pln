#!/usr/bin/env python3
"""Read or update the ESP32 portfolio on its local network."""

import argparse
import hashlib
import http.client
import json
import re
import sys
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

DEFAULT_TOKEN_FILE = Path(__file__).resolve().parents[1] / "CYDTicker/portfolio_api_secrets.h"


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


class Portfolio:
    def __init__(self, base_url, token_file):
        url = urllib.parse.urlsplit(base_url)
        if url.scheme not in ("http", "https") or not url.netloc or url.username or url.password or url.path.rstrip("/") or url.query or url.fragment:
            raise ValueError("--url must be the tracker origin.")
        secret = token_file.read_text(encoding="utf-8").strip()
        match = re.search(r'^\s*#define\s+TRACKER_PORTFOLIO_TOKEN\s+"([A-Za-z0-9_-]+)"\s*$', secret, re.MULTILINE)
        self.token = match.group(1) if match else secret
        if not re.fullmatch(r"[A-Za-z0-9_-]{32,}", self.token):
            raise ValueError("Invalid portfolio API token file.")
        self.base_url = base_url.rstrip("/")
        self.opener = urllib.request.build_opener(urllib.request.ProxyHandler({}), NoRedirect())

    def request(self, path, payload=None):
        headers = {"Accept": "application/json"}
        if path.startswith("/api/v1/"):
            headers["Authorization"] = "Bearer " + self.token
        data = None
        if payload is not None:
            data = encode(payload)
            if len(data) > 4096:
                raise ValueError("Batch exceeds the 4096-byte limit. Split it into smaller batches.")
            headers["Content-Type"] = "application/json"
        request = urllib.request.Request(self.base_url + path, data=data, headers=headers)
        try:
            with self.opener.open(request, timeout=20) as response:
                return json.load(response)
        except urllib.error.HTTPError as error:
            try:
                reply = json.load(error)
            except ValueError:
                raise ValueError(f"{path} returned HTTP {error.code}.") from None
            row = f" Row {reply['row']}." if "row" in reply else ""
            raise ValueError(f"{path} returned HTTP {error.code}.{row} {reply.get('error', '')}") from None

    def state(self):
        return self.request("/api/v1/portfolio")

    def snapshot(self):
        state = self.state()
        sources = {
            "trades": "/api/transactions",
            "manual": "/api/savings-ppk",
            "strategy": "/api/strategy",
            "strategyBackup": "/api/strategy-backup",
        }
        if not state["strategyActive"]:
            del sources["strategyBackup"]
        history = {key: self.request(path) for key, path in sources.items()}
        if state["revision"] != self.state()["revision"]:
            raise ValueError("Portfolio changed while reading. Run snapshot again.")
        return {"portfolio": state, "history": history}


def encode(value):
    return json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False).encode("utf-8")


def batch(path, state):
    operations = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(operations, list) or not 1 <= len(operations) <= state["maxOperations"]:
        raise ValueError(f"Provide a JSON list of 1–{state['maxOperations']} operations.")
    request_id = "import-" + hashlib.sha256(encode(operations)).hexdigest()[:48]
    return {"requestId": request_id, "baseRevision": state["revision"], "operations": operations}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--url", default="http://portfolio-tracker.local")
    parser.add_argument("--token-file", type=Path, default=DEFAULT_TOKEN_FILE)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("state", help="Read tickers, accounts, balances and the current revision")
    commands.add_parser("snapshot", help="Read state and existing transaction/account histories")
    for action, description in (
        ("preview", "Validate a JSON batch without saving"),
        ("apply", "Validate and save a previously reviewed JSON batch"),
    ):
        commands.add_parser(action, help=description).add_argument("file", type=Path)
    args = parser.parse_args()
    try:
        tracker = Portfolio(args.url, args.token_file)
        if args.command == "state":
            result = tracker.state()
        elif args.command == "snapshot":
            result = tracker.snapshot()
        else:
            payload = batch(args.file, tracker.state())
            preview = tracker.request("/api/v1/import/preview", payload)
            result = {"operations": payload["operations"], "preview": {key: value for key, value in preview.items() if key != "token"}}
            if args.command == "apply" and preview["status"] == "preview" and preview["changes"]:
                payload["token"] = preview["token"]
                try:
                    result["commit"] = tracker.request("/api/v1/import/commit", payload)
                except (TimeoutError, urllib.error.URLError, http.client.RemoteDisconnected):
                    result["commit"] = tracker.request("/api/v1/import/commit", payload)
        print(json.dumps(result, indent=2, ensure_ascii=False))
    except (OSError, ValueError, http.client.HTTPException) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
