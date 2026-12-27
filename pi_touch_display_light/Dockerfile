# Pi Touch Display Light: native DRM/KMS client for Home Assistant OS
FROM alpine:3.22 AS build
RUN apk add --no-cache build-base cmake git pkgconf linux-headers libdrm-dev cjson-dev
ARG LVGL_TAG=v9.6.1
RUN git clone --depth 1 --branch ${LVGL_TAG} https://github.com/lvgl/lvgl.git /lvgl
WORKDIR /src
COPY CMakeLists.txt ./
COPY src ./src
RUN cmake -B build -DCMAKE_BUILD_TYPE=MinSizeRel -DPTDL_LVGL_DIR=/lvgl -DPTDL_LVGL_TAG=${LVGL_TAG} \
 && cmake --build build -j2 \
 && strip build/pi-touch-display-light

FROM alpine:3.22
RUN apk add --no-cache libdrm cjson
COPY --from=build /src/build/pi-touch-display-light /usr/bin/pi-touch-display-light
CMD ["/usr/bin/pi-touch-display-light"]
