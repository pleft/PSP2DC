#!/bin/sh
# The kos-ports port (dreamcast/kos-ports/libpsp2dc) fetches the release its
# Makefile pins (GIT_TAG) and builds from that, not from the sources beside
# it. This checks that every file the port names is in that release: a file
# added to the port before the release that has it stops the port's build.
#   scripts/check-port.sh
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PORT="$ROOT/dreamcast/kos-ports/libpsp2dc"
cd "$ROOT"
TAG="$(sed -n 's/^GIT_TAG *= *//p' "$PORT/Makefile")"
[ -n "$TAG" ] || { echo "check-port: no GIT_TAG in the port's Makefile" >&2; exit 1; }
git rev-parse -q --verify "refs/tags/$TAG" >/dev/null 2>&1 || git fetch -q --depth 1 origin tag "$TAG" || true
git rev-parse -q --verify "refs/tags/$TAG" >/dev/null 2>&1 || { echo "check-port: no tag $TAG here or on origin" >&2; exit 1; }
HDRS="$(sed -n 's/^INSTALLED_HDRS *= *//p' "$PORT/Makefile")"
SRCS="$(sed -n 's/^OBJS *= *//p' "$PORT/files/KOSMakefile.mk" | tr ' ' '\n' | sed 's/\.o$/.c/')"
[ -n "$HDRS" ] && [ -n "$SRCS" ] || { echo "check-port: no INSTALLED_HDRS or OBJS found" >&2; exit 1; }
bad=0
for f in $HDRS $SRCS; do
    git cat-file -e "$TAG:$f" 2>/dev/null || { echo "check-port: $f is not in $TAG, which the port fetches" >&2; bad=1; }
done
[ $bad -eq 0 ] && echo "check-port: ok ($TAG has every file the port names)"
exit $bad
