#!/usr/bin/env bash
set -euo pipefail

version=${FOLIO_VERSION:?}
if [[ ! $version =~ ^[0-9]+\.[0-9]+\.[0-9]+(-[0-9A-Za-z]+([.-][0-9A-Za-z]+)*)?$ ]]; then
    echo "Expected a release version without the v prefix." >&2
    exit 1
fi
base="${SITE_URL:?}"
base="${base%/}/"
work=$(mktemp -d "${RUNNER_TEMP:-/tmp}/folio-docs.XXXXXXXX")
site="$work/site"
mkdir -p "$work/package" "$site"

# Always use the published binary, even when building a fork or a pull request.
archive="formlight-folio-$version-linux-x64.tar.gz"
release="https://github.com/Rukkhadevata123/formlight-folio/releases/download/v$version"
(
    cd "$work"
    for file in "$archive" "$archive.sha256"; do
        curl -fsSL --retry 3 "$release/$file" -o "$file"
    done
    sha256sum --check "$archive.sha256"
    tar -xzf "$archive" --strip-components=1 -C package
)
folio="$work/package/folio"
test "$("$folio" --version)" = "Formlight Folio $version"

cp -R -- docs/content docs/static docs/folio.toml docs/theme.toml "$site/"
"$folio" build --site "$site" --url "$base" --strict-links

cd "$site/public"
guide=guides/writing-and-config.html
for file in index.html 404.html feed.xml sitemap.xml search-index.json "$guide"; do
    if [[ ! -s $file ]]; then
        echo "Missing or empty documentation output: $file" >&2
        exit 1
    fi
done
path=$(python3 -c 'import sys; from urllib.parse import urlsplit; print(urlsplit(sys.argv[1]).path)' "$base")
grep -Fq "rel=\"canonical\" href=\"${base}$guide\"" "$guide"
grep -Fq "href=\"${path}index.html\"" 404.html
grep -Fq "<link>${base}</link>" feed.xml
grep -Fq "<loc>${base}$guide</loc>" sitemap.xml

echo "Verified documentation in $PWD"
if [[ -n ${GITHUB_OUTPUT:-} ]]; then
    echo "path=$PWD" >> "$GITHUB_OUTPUT"
fi
