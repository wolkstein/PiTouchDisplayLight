# The test build for tools/test_touch.py: the app with the scripted finger, and valgrind. Never released.
# Built from the build stage of the app's Dockerfile, where LVGL is already compiled.
FROM pi-touch-display-light:build AS build
COPY finger.c /finger.c
RUN cmake -B build -DPTDL_FINGER=/finger.c && cmake --build build -j4

FROM alpine:3.22
# musl-dbg: without the symbols of the C library valgrind does not see malloc and free
RUN apk add --no-cache libdrm cjson tzdata libcurl ca-certificates valgrind musl-dbg
COPY --from=build /fonts /usr/share/pi-touch-display-light
COPY --from=build /src/build/pi-touch-display-light /usr/bin/pi-touch-display-light
