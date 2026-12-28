# Test container for tools/check.py: the app image plus libfaketime, which fixes the clock so that
# two renders of the same layout are byte-identical. Never released.
FROM pi-touch-display-light:dev
RUN apk add --no-cache libfaketime
