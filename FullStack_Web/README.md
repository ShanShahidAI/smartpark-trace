# SmartPark TRACE — Web application

Independent Flask HTTP adapter, C++ DSA engine and HTML/CSS/JavaScript frontend. SQLite supports local history and reporting.

## Windows
Run `setup_windows.bat` then `run_smartpark.bat` from this directory, and open http://127.0.0.1:5000.

## Linux/macOS (local development)
```bash
cd FullStack_Web
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
mkdir -p build data
bash compile_bridge.sh
python server/app.py
```

The server expects the native bridge at `build/smartpark_bridge` (or `build/smartpark_bridge.exe` on Windows). Override with `SMARTPARK_CPP_BRIDGE` when appropriate. Set `SMARTPARK_DATA_DIR` to a writable directory if necessary.

## Tests
From repository root, run `python Testing/run_ccp_tests.py --bridge FullStack_Web/build/smartpark_bridge` (append .exe on Windows). The optional browser smoke test requires Playwright and Chromium.

## Hosting
A serverless host needs a compatible native bridge and an appropriate strategy for writable state and persistence; this local setup does not establish production compatibility. Runtime state and secrets must not be committed.

## C++ source layout
See [backend module guide](backend/README.md).
