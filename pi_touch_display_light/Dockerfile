# Pi Touch Display Light: native DRM/KMS client for Home Assistant OS
FROM alpine:3.22 AS build
RUN apk add --no-cache build-base cmake git pkgconf linux-headers libdrm-dev cjson-dev curl-dev
# Fonts: DejaVu Sans for text, Material Design Icons (Apache 2.0) for symbols
ARG MDI_VERSION=7.4.47
RUN apk add --no-cache font-dejavu curl \
 && mkdir -p /fonts \
 && cp /usr/share/fonts/dejavu/DejaVuSans.ttf /usr/share/fonts/dejavu/DejaVuSans-Bold.ttf /fonts/ \
 && curl -fsSL -o /fonts/materialdesignicons.ttf https://cdn.jsdelivr.net/npm/@mdi/font@${MDI_VERSION}/fonts/materialdesignicons-webfont.ttf \
 && echo "61e8aba5a4e981fe22cf7c8e8bcdbea00476e75c62c37f01bf7ee33361d68428  /fonts/materialdesignicons.ttf" | sha256sum -c -
ARG LVGL_TAG=v9.6.1
RUN git clone --depth 1 --branch ${LVGL_TAG} https://github.com/lvgl/lvgl.git /lvgl
WORKDIR /src
COPY CMakeLists.txt ./
COPY src ./src
RUN cmake -B build -DCMAKE_BUILD_TYPE=MinSizeRel -DPTDL_LVGL_DIR=/lvgl -DPTDL_LVGL_TAG=${LVGL_TAG} \
 && cmake --build build -j2 \
 && strip build/pi-touch-display-light

FROM alpine:3.22
RUN apk add --no-cache libdrm cjson tzdata libcurl ca-certificates
COPY --from=build /fonts /usr/share/pi-touch-display-light
COPY web/editor.html /usr/share/pi-touch-display-light/editor.html
COPY --from=build /src/build/pi-touch-display-light /usr/bin/pi-touch-display-light
CMD ["/usr/bin/pi-touch-display-light"]
