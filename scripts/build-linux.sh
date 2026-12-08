#!/bin/sh
set -eu
cmake --preset release
cmake --build --preset release
ctest --test-dir build/release --output-on-failure
