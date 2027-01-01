# The fuzz targets for `tools/check.py fuzz`: libFuzzer with AddressSanitizer (leak detection included) and
# UndefinedBehaviorSanitizer. Never released.
# The sources come from the build stage of the app's Dockerfile, as for the sanitizer build. Every NAME.c here but
# common.c is a target and becomes /fuzz/NAME. Beside it NAME.dict: the words for the mutations, which are the
# texts in the app's source file.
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
      { grep -q cJSON "src/$f" && cat json.dict; grep -ohE '"[A-Za-z0-9_:+/. -]+"' "src/$f" | sort -u; } > "/fuzz/${f%.c}.dict"; \
    done
ENV UBSAN_OPTIONS=print_stacktrace=1
