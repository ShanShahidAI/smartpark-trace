#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build data
${CXX:-g++} -std=c++17 -O2 \
  -Ibackend/trees -Ibackend/linear -Ibackend/algorithms -Ibackend/parking -Ibackend/billing -Ibackend/analytics -Ibackend/ccp -Ibackend/bridge \
  backend/trees/*.cpp backend/linear/*.cpp backend/algorithms/*.cpp backend/parking/*.cpp backend/billing/*.cpp backend/bridge/*.cpp \
  -o build/smartpark_bridge
