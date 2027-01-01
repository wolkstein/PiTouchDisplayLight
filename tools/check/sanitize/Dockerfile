# The sanitizer build for `tools/check.py sanitize`: the app with the scripted finger, with AddressSanitizer
# (leak detection included) and UndefinedBehaviorSanitizer, LVGL instrumented too. Never released.
# Debian, not Alpine: the sanitizers' runtime needs glibc. The sources, LVGL and the fonts come from the build
# stage of the app's Dockerfile, so that their versions are named there only.
# Built with tools/check as its context.
FROM debian:trixie-slim
RUN apt-get update \
 && apt-get install -y --no-install-recommends build-essential cmake pkg-config libdrm-dev libcjson-dev \
    libcurl4-openssl-dev ca-certificates tzdata faketime \
 && rm -rf /var/lib/apt/lists/* \
 && mkdir -p /usr/lib/faketime \
 && ln -s /usr/lib/*-linux-gnu/faketime/libfaketime.so.1 /usr/lib/faketime/
COPY --from=pi-touch-display-light:build /fonts /usr/share/pi-touch-display-light
COPY --from=pi-touch-display-light:build /lvgl /lvgl
COPY --from=pi-touch-display-light:build /src/CMakeLists.txt /src/
COPY --from=pi-touch-display-light:build /src/src /src/src
COPY touch/finger.c /finger.c
RUN cmake -S /src -B /build -DPTDL_LVGL_DIR=/lvgl -DPTDL_FINGER=/finger.c \
    -DCMAKE_C_FLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all" \
    -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined" \
 && cmake --build /build -j"$(nproc)" \
 && cp /build/pi-touch-display-light /usr/bin/
# verify_asan_link_order=0: the renders preload libfaketime, which fixes the clock
ENV ASAN_OPTIONS=detect_leaks=1:verify_asan_link_order=0 UBSAN_OPTIONS=print_stacktrace=1
