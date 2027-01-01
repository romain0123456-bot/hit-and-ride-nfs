#!/bin/bash
# Puts the open pull requests together into one version to try, on a local branch "essai": nothing is pushed and no pull request is touched.
# reunion.patch holds what the merges cannot decide by themselves. Both files go away once the pull requests are merged.
#   tools/essai/reunir.sh        from a clean checkout of this branch
set -e
cd "$(dirname "$0")/../.."
[ -z "$(git status --porcelain --untracked-files=no)" ] || { echo "modified files here: nothing done"; exit 1; }
patch=$(mktemp); cp tools/essai/reunion.patch "$patch"
git checkout -q -B essai
while read -r branch commit what; do
    git cat-file -e "$commit^{commit}" 2>/dev/null || git fetch -q origin "$branch"
    git -c user.name=essai -c user.email=essai@localhost merge -q -X ours --no-edit "$commit" -m "essai: $what"; echo "+ $what"
done <<LIST
claude/project-thread-8gst9f 5bda61f09a32d6fb1ed5d6be5ff9b4d224545ca7 career
claude/project-thread-o11hep f3b2781ecbbc9c907cdcf003cf1d2641735d4504 bars
claude/project-thread-3yxufh 7ed14877a9301fdc8419d4d3040c750cd02017e4 castle hill
claude/project-thread-crgew2 663ff0fda709e6f93b815da0a11d302425cd16ad garages
claude/project-thread-9kjk28 dec7dd6229a3035c925368961575fec60a872c36 monuments
LIST
git apply --index "$patch"; git -c user.name=essai -c user.email=essai@localhost commit -qm "essai: what the merges could not decide"; rm -f "$patch"
echo "ready on the branch essai"
