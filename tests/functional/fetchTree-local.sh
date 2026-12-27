#!/usr/bin/env bash

source common.sh

requireGit

repo="$TEST_ROOT/repo"
createGitRepo "$repo"
echo hello > "$repo/hello"
git -C "$repo" add hello
git -C "$repo" commit -m initial

pathTree="(builtins.fetchTree { type = \"path\"; path = \"$repo\"; })"
gitTree="(builtins.fetchTree { type = \"git\"; url = \"file://$repo\"; })"
allowLocal=(--option pure-eval-allow-local-paths true)

for tree in "$pathTree" "$gitTree"; do
    expectStderr 1 nix eval --expr "$tree.narHash" | grepQuiet "doesn't fetch unlocked input"
done

nix eval "${allowLocal[@]}" --expr "assert $pathTree.narHash == \"$(nix hash path "$repo")\"; true"
nix eval "${allowLocal[@]}" --expr "assert $gitTree.rev == \"$(git -C "$repo" rev-parse HEAD)\"; true"

expectStderr 1 nix eval "${allowLocal[@]}" --expr \
    '(builtins.fetchTree { type = "git"; url = "https://example.invalid/repo"; }).rev' \
    | grepQuiet "doesn't fetch unlocked input"
expectStderr 1 nix eval "${allowLocal[@]}" --expr "(builtins.fetchGit \"file://$repo\").rev" \
    | grepQuiet "doesn't fetch unlocked input"

nix eval "${allowLocal[@]}" --expr '
  assert !(builtins ? currentSystem) && !(builtins ? currentTime);
  assert builtins.getEnv "IMPURE_VAR1" == "";
  true'
