#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")/.."

if [[ ${1:-} == --host ]]; then
    git submodule update --init --recursive

    # A linked worktree may keep the submodule's Git directory outside the bind mount.
    if [[ $(git -C Lama rev-parse --absolute-git-dir) != "$PWD/"* ]]; then
        git init --quiet --bare build/lama/version.git
        git -C build/lama/version.git fetch --quiet --no-tags --depth=1 "$PWD/Lama" HEAD
        git -C build/lama/version.git update-ref --no-deref HEAD FETCH_HEAD
    fi
    exit 0
fi

make -k tooling lama
