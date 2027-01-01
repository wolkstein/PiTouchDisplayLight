# The fuzz targets for `tools/check.py fuzz`: libFuzzer with AddressSanitizer (leak detection included) and
# UndefinedBehaviorSanitizer. Never released.
# The sources come from the build stage of the app's Dockerfile, as for the sanitizer build. Every NAME.c here but
# common.c is a target and becomes /fuzz/NAME. Beside it NAME.dict: the words for the mutations, which are the
# texts in the app's source file NAME.c and in its parts NAME_*.c.
FROM debian:trixie-slim
RUN apt-get update \
 && apt-get install -y --no-install-recommends clang libclang-rt-19-dev llvm libcjson-dev libcurl4-openssl-dev tzdata \
 && rm -rf /var/lib/apt/lists/*
COPY --from=pi-touch-display-light:build /src/src /build/src
COPY *.c *.h json.dict /build/
WORKDIR /build
RUN mkdir /fuzz && for f in *.c; do \
      [ "$f" != common.c ] || continue; \
      clang -std=gnu11 -O1 -g -fno-omit-frame-pointer -Wall -Wno-unused-function \
        -fsanitize=fuzzer,address,undefined,float-cast-overflow -fno-sanitize-recover=all -I. -Isrc \
        "$f" common.c -o "/fuzz/${f%.c}" -lcjson -lm -lpthread || exit 1; \
      srcs="src/$f"; for p in src/"${f%.c}"_*.c; do [ ! -f "$p" ] || srcs="$srcs $p"; done; \
      { grep -q cJSON $srcs && cat json.dict; grep -ohE '"[A-Za-z0-9_:+/. -]+"' $srcs | sort -u; } > "/fuzz/${f%.c}.dict"; \
    done
ENV UBSAN_OPTIONS=print_stacktrace=1
