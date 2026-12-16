# Expense Tracker Web App (C++ / Drogon)

Drogon 1.9 / C++17 expense tracker web application with a JSON API. Store logic is a pure header
(`src/ExpenseStore.h`, thread-safe, integer cents, no Drogon dependency)
with its own test.

## Build and run
```sh
cmake -B build -DCMAKE_PREFIX_PATH=/path/to/drogon-install
cmake --build build
./build/store_test && ./build/web_ui_test               # unit test
./build/expense_tracker_api 8091 # http://127.0.0.1:8091
```

## Web UI
Open `http://127.0.0.1:<port>/` in a browser: an HTML page (embedded in
`src/WebUi.h`, inline CSS/JS, no external assets) served by Drogon at
`GET /`. From the page you can add/delete expenses, filter by category/month, per-category summary. The page calls the JSON endpoints
below with `fetch()`, so the API is unchanged and still usable directly.

## Endpoints
- `GET /` web UI (HTML)
- `GET /healthz`
- `POST /expenses` `{"title":"Groceries","category":"food","amountCents":125000,"date":"2026-12-10"}` -> 201
- `GET /expenses?category=food&month=2026-12`
- `GET /summary?month=2026-12` total + per-category cents
- `GET|DELETE /expenses/{id}`

## Honest limits
Starter-grade: in-memory (expenses lost on restart), no auth, single user,
binds 127.0.0.1 only. Not production.
