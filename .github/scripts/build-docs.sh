#!/usr/bin/env bash
set -euo pipefail

version=${FOLIO_VERSION:?}
if [[ ! $version =~ ^[0-9]+\.[0-9]+\.[0-9]+(-[0-9A-Za-z]+([.-][0-9A-Za-z]+)*)?$ ]]; then
    echo "Expected a release version without the v prefix." >&2
    exit 1
fi
base="${SITE_URL:?}"
# Pages may report HTTP for a custom domain served over HTTPS.
base="${base/#http:/https:}"
base="${base%/}/"
work=$(mktemp -d "${RUNNER_TEMP:-/tmp}/folio-docs.XXXXXXXX")
site="$work/site"
mkdir -p "$work/package"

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

python3 -B docs-site/prepare.py "$site"
"$folio" build --site "$site" --url "$base" --strict-links
for file in theme.schema.json theme_example.generated.toml; do
    cmp "examples/reference/$file" "$site/public/guides/$file"
done
cmp docs-site/themes/beacon/static/images/coast.svg "$site/public/assets/themes/beacon/images/coast.svg"
for pack in mist index; do
    cmp "examples/themes/$pack/preview.png" "$site/public/guides/$pack.png"
    grep -Fq "src=\"./$pack.png\"" "$site/public/guides/styles.html"
done

cd "$site/public"
guide=guides/writing-and-config.html
for file in index.html 404.html feed.xml sitemap.xml search-index.json "$guide" \
    guides/{theme,theme_reference.generated,styles,css-variables,theme-compiler,beacon,mist,index-pack,docs-site}.html; do
    if [[ ! -s $file ]]; then
        echo "Missing or empty documentation output: $file" >&2
        exit 1
    fi
done
path=$(python3 -c 'import sys; from urllib.parse import urlsplit; print(urlsplit(sys.argv[1]).path)' "$base")
grep -Fq 'href="./getting-started.html">快速入门</a>' index.html
grep -Fq '>使用指南</h2>' index.html
grep -Fq 'assets/themes/beacon/styles/beacon.' index.html
grep -Fq 'href="./theme_reference.generated.html"' guides/theme.html
grep -Fq 'href="./mist.html"' guides/styles.html
grep -Fq 'href="./index-pack.html"' guides/styles.html
grep -Fq '默认主题的样式变量' search-index.json
grep -Fq "property=\"og:url\" content=\"${base}\"" index.html
grep -Fq "rel=\"canonical\" href=\"${base}$guide\"" "$guide"
grep -Fq "href=\"${path}index.html\"" 404.html
grep -Fq "<link>${base}</link>" feed.xml
grep -Fq "<loc>${base}$guide</loc>" sitemap.xml

echo "Verified documentation in $PWD"
if [[ -n ${GITHUB_OUTPUT:-} ]]; then
    echo "path=$PWD" >> "$GITHUB_OUTPUT"
fi
