#!/bin/bash
set -eu
cd "$(dirname "$0")"
origin=$(git config --local --get remote.origin.url 2>/dev/null || true)
case "$origin" in
  https://github.com/*) project=${origin#https://github.com/} ;;
  git@github.com:*) project=${origin#git@github.com:} ;;
  *) echo "Publish this folder with GitHub Desktop first, then run this file again."; exit 1 ;;
esac
project=${project%/}
project=${project%.git}
if [[ ! "$project" =~ ^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$ ]]; then
    echo "Could not read the GitHub repository address. Check the origin in GitHub Desktop."
    exit 1
fi
branch=$(git symbolic-ref --short HEAD)
repository="https://github.com/$project"
printf 'Scoop & Study\n\nGameplay video: %s/blob/%s/demo/gameplay.mp4\nGame on GitHub: %s\n' "$repository" "$branch" "$repository" > Scoop_and_Study_Submission.txt
echo "Ready to submit: $(pwd)/Scoop_and_Study_Submission.txt"
