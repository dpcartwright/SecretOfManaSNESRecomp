#!/usr/bin/env bash
# Fetch the pinned external sources into external/ (git-ignored), from external.pins.
# Usage: tools/fetch-sources.sh [name...]   (default: snesrecomp secretofmana-decomp)
# Needs: bash, git, network access to the public URLs in external.pins. No ROM.
#
#   snesrecomp           the framework (recompiler + runtime) -> external/snesrecomp.
#                        port/snesrecomp is a committed link to it; port/tools/regen.sh
#                        and the build read the framework through that link.
#   secretofmana-decomp  the public Secret of Mana decompilation -> external/secretofmana-decomp.
#                        A REFERENCE only: nothing in the build reads it. The recompiler
#                        configuration in port/recomp/ (entry points and modes in
#                        symbols.toml, the notes in the bank cfgs and src/game_rtl.c) was
#                        derived from its config/ and asm/ trees, and the comments cite
#                        files there. Skip it with: tools/fetch-sources.sh snesrecomp
#
# Pins are full commit SHAs; a checkout already at the pin is left alone.
# patches/<name>/*.patch are then applied in file-name order, once: the series' hash is
# recorded in the clone's .git directory, and a re-run with the same series skips it.
# (Later patches touch the same lines as earlier ones, so a per-patch reverse check
# cannot tell an applied series from a broken one.) A patch that does not apply means
# the pin and the patches have drifted apart: the script stops.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
names=("$@"); [ ${#names[@]} -gt 0 ] || names=(snesrecomp secretofmana-decomp)
for n in "${names[@]}"; do
  spec=$(sed -n "s/^${n} = //p" external.pins)
  [ -n "$spec" ] || { echo "no pin for $n in external.pins" >&2; exit 1; }
  url=${spec%#*}; ref=${spec#*#}
  dir=external/$n
  if [ -d "$dir/.git" ] && [ "$(git -C "$dir" rev-parse HEAD)" = "$ref" ]; then
    echo "$n: at $ref"; continue
  fi
  [ -d "$dir/.git" ] || git clone -q --filter=blob:none --no-checkout "$url" "$dir"
  git -C "$dir" fetch -q origin "$ref" 2>/dev/null || git -C "$dir" fetch -q origin
  git -C "$dir" -c advice.detachedHead=false checkout -q "$ref"
  rm -f "$(git -C "$dir" rev-parse --absolute-git-dir)/applied-patches"
  git -C "$dir" submodule update -q --init --recursive
  echo "$n: checked out $(git -C "$dir" rev-parse HEAD)"
done
for n in "${names[@]}"; do
  patches=()
  for p in "$ROOT"/patches/"$n"/*.patch; do if [ -f "$p" ]; then patches+=("$p"); fi; done
  [ ${#patches[@]} -gt 0 ] || continue
  dir=external/$n
  stamp=$(cat "${patches[@]}" | git hash-object --stdin)
  mark="$(git -C "$dir" rev-parse --absolute-git-dir)/applied-patches"
  if [ -f "$mark" ] && [ "$(cat "$mark")" = "$stamp" ]; then
    echo "$n: ${#patches[@]} patch(es) already applied"; continue
  fi
  if ! git -C "$dir" diff --quiet HEAD; then
    echo "$n: $dir has local changes and no record of this patch series." >&2
    echo "  Discard them (git -C $dir checkout -- .) and re-run." >&2
    exit 1
  fi
  for p in "${patches[@]}"; do
    git -C "$dir" apply "$p" || {
      echo "$n: $(basename "$p") does not apply at the pinned commit (pin drift); stopping" >&2
      exit 1
    }
    echo "$n: applied $(basename "$p")"
  done
  echo "$stamp" > "$mark"
done
