#!/usr/bin/env bash
# Publish only explicitly selected, reviewed versions. No tag or release overwrite.
set -euo pipefail
release=$(realpath "${1:?Pass a verified firmware release directory}")
repo=xberenguer/blackjack-trainer-blood
test "${GITHUB_REPOSITORY:?}" = "$repo"
test "${GITHUB_REF:?}" = refs/heads/main
test "$(git rev-parse HEAD)" = "${GITHUB_SHA:?}"
test "$(gh api "repos/$repo/commits/main" --jq .sha)" = "$GITHUB_SHA"
python3 -B tools/firmware_release.py --verify "$release"
tag=$(python3 -c 'import json; print(json.load(open("release.lock.json"))["private_build"]["version"])')
tag="v$tag"
gh api "repos/$repo/commits/$GITHUB_SHA/check-runs?per_page=100" | python3 -c '
import json, os, sys
checks = json.load(sys.stdin)
if checks["total_count"] > 100:
    raise SystemExit("Too many check runs for release review")
for job in ("native", "firmware", "deploy"):
    runs = [r for r in checks["check_runs"] if r["name"] == job and r["app"]["slug"] == "github-actions"]
    latest = max(runs, key=lambda r: r["id"], default={})
    if latest.get("head_sha") != os.environ["GITHUB_SHA"] or latest.get("conclusion") != "success":
        raise SystemExit("Required successful check missing for " + job)
'
refs=$(gh api "repos/$repo/git/matching-refs/tags/$tag" --jq '.[].ref')
if grep -Fxq "refs/tags/$tag" <<< "$refs"; then
    echo "The selected version already has a tag. Refusing to overwrite it." >&2
    exit 1
fi
notes=$(mktemp)
python3 - "$tag" "$notes" <<'PY'
from pathlib import Path
import sys
tag, out=sys.argv[1:]
text=Path('CHANGELOG.md').read_text().split('## '+tag+' · ')
if len(text)!=2: raise SystemExit('Add a unique release notes entry')
body=text[1].split('\n## ',1)[0].strip()
base='https://github.com/xberenguer/blackjack-trainer-blood/blob/'+tag+'/'
for prefix in ('docs/', 'release.lock.json', 'NOTICE.md', 'README.md'):
    body=body.replace(']('+prefix,']('+base+prefix)
Path(out).write_text(body+'\n\n[Install on supported hardware](https://xn--sg8hhb.ws/flasher/?project=blackjack-blood) · [Play in your browser](https://xberenguer.github.io/blackjack-trainer-blood/) · [Validation and limits]('+base+'docs/Validation.md)\n')
PY
gh release create "$tag" --repo "$repo" --target "$GITHUB_SHA" \
  --title "Blackjack Trainer in Blood $tag" --notes-file "$notes" "$release"/*
