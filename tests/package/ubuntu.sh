#!/usr/bin/env bash
set -euo pipefail

# Run inside a fresh Ubuntu 24.04 container with the package directory mounted read-only.
cd "${1:?package directory required}"
archives=(formlight-folio-*-linux-x64.tar.gz)
test "${#archives[@]}" -eq 1
archive=$PWD/${archives[0]}
sha256sum --check "${archives[0]}.sha256"

work=$(mktemp -d)
cd "$work"
tar -xzf "$archive"
root=$work/${archives[0]%.tar.gz}
folio=$root/folio
version=${archives[0]#formlight-folio-}
test "$("$folio" --version)" = "Formlight Folio ${version%-linux-x64.tar.gz}"
test -s "$root/LICENSE"
test -s "$root/licenses/katex/OFL.txt"
test -s "$root/licenses/gcc-runtime/COPYING.RUNTIME"
libs=$(ldd "$folio")
printf '%s\n' "$libs"
if [[ $libs == *libstdc++* || $libs == *libgcc_s* || $libs == *'not found'* ]]; then exit 1; fi

"$folio" new site
cd site
"$folio" build --strict-links
test -s public/hello.html
test -s public/search-index.json
printf '+++\ndraft=true\n+++\nOnly in the development build\n' > content/draft.md

pid=
stop_server() {
    if [[ -n $pid ]]; then
        kill -TERM "$pid" 2>/dev/null || true
        wait "$pid" || true
        pid=
    fi
}
trap stop_server EXIT

request() (
    exec 3<> /dev/tcp/127.0.0.1/8080
    printf 'GET %s HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n' "$1" >&3
    cat <&3
)
start_server() {
    "$folio" "$1" --port 8080 > "$work/server.log" 2>&1 &
    pid=$!
    for ((i=0; i<100; ++i)); do
        if request / > /dev/null 2>&1; then return; fi
        if ! kill -0 "$pid" 2>/dev/null; then break; fi
        sleep 0.1
    done
    cat "$work/server.log" >&2
    return 1
}

start_server preview
request /hello.html > "$work/page"
grep -q '^HTTP/1.1 200' "$work/page"
stylesheet=$(find public/assets -name '*.css' -print -quit)
test -n "$stylesheet"
request "/${stylesheet#public/}" > "$work/style"
grep -q '^HTTP/1.1 200' "$work/style"
grep -iq '^Content-Type: text/css' "$work/style"
request /draft.html > "$work/page"
grep -q '^HTTP/1.1 404' "$work/page"
stop_server

start_server dev
request /draft.html > "$work/page"
grep -q '^HTTP/1.1 200' "$work/page"
grep -q 'Only in the development build' "$work/page"
grep -q '/__folio/events' "$work/page"
printf '\nSaved after startup\n' >> content/draft.md
for ((i=0; i<100; ++i)); do
    request /draft.html > "$work/page"
    if grep -q 'Saved after startup' "$work/page"; then break; fi
    sleep 0.1
done
grep -q 'Saved after startup' "$work/page"
printf 'Packaged preview, stylesheet, draft and watched rebuild passed.\n'
