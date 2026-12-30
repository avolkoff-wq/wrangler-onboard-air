#!/bin/sh
# Desk test of the remote's protocol code on the PC (no DinMeter): the main firmware's real display-list encoder
# (wrangler_air/dlist.h) against the remote's parser (wrangler_remote/proto.h, common/fx.h), plus the STATE fields, the
# button timing and the card glide (fx.h Tweener). The headers keep their relative includes: $T/a/dlist.h, $T/a/b/proto.h,
# $T/common/fx.h.
cd "$(dirname "$0")" && T=$(mktemp -d) && mkdir -p $T/a/b $T/common \
 && cp ../../test/Arduino.h stub/M5Unified.h test.cpp $T/a/b/ && cp ../../wrangler_air/dlist.h $T/a/ && cp ../wrangler_remote/proto.h $T/a/b/ \
 && cp ../../common/fx.h $T/common/ \
 && g++ -std=gnu++17 -I$T/a/b -I$T/a -include $T/a/b/Arduino.h $T/a/b/test.cpp -o $T/t && $T/t
