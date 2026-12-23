#!/bin/sh
# Qualification evidence for one exact commit:
#   sh .github/ci/evidence.sh SHA
# prints the URL of the run that qualified SHA, or prints nothing.
#
# The evidence is the commit status `sultanc/qualification` in state success,
# which the Qualified job of ci.yml sets (and promote.yml copies onto a
# promotion merge commit with the same files): on the commit a full-tier run
# tested (`ref`), after its gate passed (every planned job of every host
# succeeded), when the caller asked for qualification (nightly.yml's weekly
# and dispatched runs, promote.yml, beta.yml). Only the full tier runs every
# route on every host with every module in both roots, so the status means
# all of them passed. A status lives on the commit, not on a branch, so
# it follows the commit through a fast-forward; a promotion merge commit has
# the qualified commit's files, and promote.yml copies the status onto it.
# Pull-request, push-to-main and daily nightly runs (the nightly tier, macOS
# in the Compiler root only) never set it.
#
# A commit without the status inherits the qualification of its own
# branch's previous commit, its first parent, when the files it changes from
# it are only ones a qualification does not test (exempt_paths below): the
# pinned components (.github/ci/components.toml), the documentation (docs/),
# the top-level Markdown files, LICENSE and .gitignore, and the files that
# only gate or package a release, which the full tier never runs: this
# script, release.py, and the workflows release, promote, beta, stable and
# security (every run, a push to main included, lints them with actionlint,
# the shell checker and a Python compile). Its compiler, standard library, tests,
# bootstraps, tools, examples and the CI that builds and tests them (ci.yml,
# plan.py, the host scripts, llvm.lock, the nightly and verify schedules)
# are then byte for byte that commit's, which its full tier tested. Only the
# first parent: a merge into stable (by promote.yml or a pull request) has
# the previous stable commit first, so a stable commit inherits along
# stable's own line, never from a beta or main commit that differs from it.
# Any parent with exactly the same files (a promotion merge, or a merge that
# changes nothing) passes its qualification on, as promote.yml already does:
# the bytes are the ones that parent's run tested. The walk never reads a
# branch head; it goes at most EVIDENCE_DEPTH (8) commits back and prints on
# stderr which commit's qualification it found. Any other changed file, a
# rename out of a tested path, or a change too large for the compare API to
# list ends the walk: that commit needs the full tier.
# The exception concerns only qualification: release.yml still builds every
# archive from the tagged commit, Supax and sultanc-analyzer at their pinned
# commits included, and installs and runs each one (install-check).
#
# Environment: REPO (owner/name), GH_TOKEN (contents and statuses: read),
# EVIDENCE_DEPTH (optional). An API error prints nothing: the caller then
# qualifies the commit instead of trusting evidence it could not read.
set -eu
sha=${1:?usage: evidence.sh SHA}
: "${REPO:?evidence.sh: REPO is not set}"
depth=${EVIDENCE_DEPTH:-8}

# The URL of SHA's own qualification, or nothing.
own() {
    # The combined status lists the latest status of each context.
    gh api "repos/$REPO/commits/$1/status" \
        --jq '.statuses[] | select(.context == "sultanc/qualification" and .state == "success") | .target_url' \
        2>/dev/null | head -n 1
}

# Succeeds when the file $1 lists at least one path and every path in it is
# one a qualification does not test. Anything else (a path under compiler/,
# library/, tests/, bootstrap/, bootstrap-wasm/, tools/, examples/, a CI
# file that builds or tests the compiler, build.sh, Supax.toml, Supax.lock,
# .gitattributes, or a path this list does not name yet) needs the full tier.
exempt_paths() {
    [ -s "$1" ] || return 1
    while IFS= read -r path; do
        case $path in
            .github/ci/components.toml | docs/* | LICENSE | .gitignore) ;;
            .github/ci/evidence.sh | .github/ci/release.py) ;;
            .github/workflows/release.yml | .github/workflows/promote.yml) ;;
            .github/workflows/beta.yml | .github/workflows/stable.yml) ;;
            .github/workflows/security.yml) ;;
            */*) return 1 ;;
            *.md) ;;
            *) return 1 ;;
        esac
    done < "$1"
}

url=$(own "$sha") || url=
if [ -n "$url" ]; then
    printf '%s\n' "$url"
    exit 0
fi

listing=$(mktemp)
trap 'rm -f "$listing"' EXIT
frontier=$sha
level=0
while [ -n "$frontier" ] && [ "$level" -lt "$depth" ]; do
    next=
    for commit in $frontier; do
        # The first line is the commit's tree, then its parents.
        facts=$(gh api "repos/$REPO/git/commits/$commit" --jq '.tree.sha, .parents[].sha' 2>/dev/null) || continue
        tree=$(printf '%s\n' "$facts" | head -n 1)
        first=$(printf '%s\n' "$facts" | sed -n 2p)
        for parent in $(printf '%s\n' "$facts" | tail -n +2); do
            parent_tree=$(gh api "repos/$REPO/git/commits/$parent" --jq .tree.sha 2>/dev/null) || continue
            why="the same files"
            if [ "$parent_tree" != "$tree" ]; then
                # Changed files: only along the branch's own line.
                [ "$parent" = "$first" ] || continue
                # Both names of a renamed file; a list the API cut short (it
                # lists at most 300 files) is never exempt.
                gh api "repos/$REPO/compare/$parent...$commit" \
                    --jq '(.files // []) | if length < 300 then .[] | .filename, (.previous_filename // empty) else "/listing-cut-short" end' \
                    > "$listing" 2>/dev/null || continue
                exempt_paths "$listing" || continue
                why="only $(sort -u "$listing" | tr '\n' ' ' | sed 's/ $//') changed"
            fi
            url=$(own "$parent") || url=
            if [ -n "$url" ]; then
                echo "evidence.sh: $sha inherits the qualification of $parent: every commit between them changes only files a qualification does not test (the last: $why)" >&2
                printf '%s\n' "$url"
                exit 0
            fi
            next="$next $parent"
        done
    done
    frontier=$next
    level=$((level + 1))
done
