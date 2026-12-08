#!/bin/sh
# Runs the native core tests (needs clang). Builds the link test first so the patcher test has an exe.
set -e
cd "$(dirname "$0")/.."
./build.sh linktest >/dev/null
clang -O1 -w -o /tmp/wm_test_core tests/test_core.c core/gearbox.c core/forcemodel.c core/devpolicy.c core/pepatch.c -include games/sa/patcher_cfg.h -lm
/tmp/wm_test_core
