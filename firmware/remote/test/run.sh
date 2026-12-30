#!/bin/sh
# Desk test of the remote's protocol code on the PC (no DinMeter): the main firmware's real display-list encoder
# (wrangler_air/dlist.h) against the remote's parser (wrangler_remote/proto.h), plus the STATE fields and the button timing.
cd "$(dirname "$0")" && T=$(mktemp -d) && cp ../../test/Arduino.h ../../wrangler_air/dlist.h ../wrangler_remote/proto.h stub/M5Unified.h test.cpp $T/ \
 && g++ -std=gnu++17 -I$T -include $T/Arduino.h $T/test.cpp -o $T/t && $T/t
