---
name: fal-sync
description: Use when syncing FAL (Flash Abstraction Layer) code from the RT-Thread main repository to the standalone fork, when updating the rtthread tracking branch, or when executing the periodic de-RT-Thread cleanup workflow across the three-branch architecture (rtthread → standalone → master).
---

# FAL Sync — RT-Thread to Standalone Sync Workflow

## Overview

Standardized workflow for keeping the standalone FAL library in sync with the RT-Thread main repository's `components/fal` directory. Uses a three-branch architecture to separate raw tracking, de-RT-Thread transformation, and releases.

## Branch Architecture

```
rtthread    ← Raw mirror of RT-Thread components/fal (NEVER modify manually)
standalone  ← rtthread + de-RT-Thread patches (portable, no RTOS dependency)
master      ← Release branch, merges from standalone only
```

```
rtthread ──[merge]──→ standalone ──[merge]──→ master
   ↑                      │
   │ (fetch from           │ (manual de-RTT
   │  RT-Thread repo)      │  cleanup commit)
   │                       │
RT-Thread/components/fal   ↓
                       standalone
                       (tag: vX.Y.Z)
```

## When to Use

- RT-Thread releases a new version and user asks to sync FAL
- User says "sync FAL", "update FAL from upstream", "sync to latest RT-Thread"
- User asks to check if there are new FAL changes in RT-Thread
- The `rtthread` branch needs to be updated before a standalone release

Do NOT use when:
- Just making standalone-specific fixes (work directly on `standalone`)
- The FAL code in RT-Thread hasn't changed between versions (tag as no-change)

## Core Workflow

### Step 0: Check for Changes

```bash
git fetch rtthread --tags
git diff <last-synced-tag> <new-tag> -- components/fal/
```

If the diff is empty → no changes to sync. Tag and stop:
```bash
git tag "fal-${NEW_TAG}-nochange" -m "RT-Thread ${NEW_TAG}: no FAL changes"
```

### Step 1: Update rtthread Branch

```bash
git checkout rtthread

# Extract FAL files from the new RT-Thread tag
# The rtthread branch contains ONLY FAL files (flat, not full RT-Thread tree)
git archive rtthread/<new-tag> -- components/fal/ | tar -x -C /tmp/fal-new --strip-components=1

# Copy new files into working tree, handling adds/deletes/modifies
rsync -av --delete /tmp/fal-new/ .

git add -A
git commit -m "sync: update to RT-Thread <new-tag>"
```

**Alternative** (if `git archive` isn't available or the files are few):
```bash
# Fetch the tag and checkout only the FAL component
git fetch rtthread <new-tag> --depth=1
# Manually compare and copy changed files
```

### Step 2: Merge into standalone + De-RT-Thread

```bash
git checkout standalone
git merge rtthread
```

**If merge conflicts**: Resolve manually. Conflicts usually happen in `fal.h` (device API declarations) or `fal_def.h` (type changes). Prefer the `rtthread` version then re-apply de-RT-Thread rules.

**After merge, run the de-RT-Thread cleanup** (script is committed in `scripts/de-rtthread.sh`):

```bash
bash scripts/de-rtthread.sh
```

> **Windows Git Bash note**: If `sed -i` fails, prefix with `export MSYS_NO_PATHCONV=1`. If `rsync` is unavailable, use `cp -r` + `git add -A` (git detects deletions automatically).

Then manually verify and commit:
```bash
git add -A
git commit -m "de-rtthread: clean after sync to RT-Thread <new-tag>"
```

### Step 3: Verify Standalone

```bash
# 1. No RT-Thread references in core source
grep -rE 'rt_thread|rt_uint|rt_size|rt_malloc|rt_free|RT_ASSERT|RT_NULL|rtdevice|rtdbg|rtconfig|rtthread' inc/ src/ \
  && echo "FAIL: RT-Thread references found!" \
  || echo "PASS: Core is clean"

# 2. New files are accounted for in CMakeLists.txt
git diff --name-only rtthread..standalone -- '*.c' | while read f; do
  grep -q "$(basename $f)" CMakeLists.txt || echo "MISSING from CMake: $f"
done
```

### Step 4: Merge to master and Tag

```bash
git checkout master
git merge standalone
git tag "v<version>-rt<rtthread-tag>" -m "FAL standalone, synced to RT-Thread <new-tag>"
```

## De-RT-Thread Checklist

This is what `scripts/de-rtthread.sh` automates. Manual verification still required.

| # | Action | Details |
|---|--------|---------|
| 1 | Delete RT-Thread files | `src/fal_rtt.c`, `Kconfig`, `SConscript` — any new files matching `*rtt*`, `*finsh*`, `*msh*` |
| 2 | Replace includes | `<rtthread.h>` → `<stdint.h>` + `<stddef.h>`; `<rtdbg.h>` → `"fal_log.h"`; `<rtdevice.h>` → remove; `<rtconfig.h>` → remove |
| 3 | Replace types | `rt_uint8_t` → `uint8_t`; `rt_uint32_t` → `uint32_t`; `rt_uint16_t` → `uint16_t`; `rt_size_t` → `size_t`; `rt_off_t` → `long`; `rt_err_t` → `int`; `rt_ssize_t` → `ssize_t`; `rt_bool_t` → `bool` |
| 4 | Replace macros | `RT_ASSERT` → `FAL_ASSERT`; `RT_NULL` → `NULL`; `RT_EOK` → `0` |
| 5 | Replace logging | `LOG_I` → `FAL_LOG_I`; `LOG_D` → `FAL_LOG_D`; `LOG_E` → `FAL_LOG_E`; `LOG_W` → `FAL_LOG_W`; `DBG_TAG`/`DBG_LVL` → remove |
| 6 | Replace allocators | `rt_malloc` → `malloc`; `rt_free` → `free`; `rt_realloc` → `realloc`; `rt_memcpy` → `memcpy`; `rt_memset` → `memset` |
| 7 | Replace string fns | `rt_strcmp` → `strcmp`; `rt_strncmp` → `strncmp`; `rt_strlen` → `strlen`; `rt_kprintf` → `printf` |
| 8 | Strip fal.h APIs | Remove `fal_blk_device_create`, `fal_char_device_create`, `fal_mtd_nor_device_create` declarations |
| 9 | Update CMakeLists | Add/remove source files as needed |
| 10 | Check samples | Verify `samples/porting/` files use standard C types |

## Quick Reference

```bash
# Full sync cycle (after verifying changes exist)
git checkout rtthread          # → update from RT-Thread tag
git checkout standalone        # → git merge rtthread → de-rtthread.sh → commit
git checkout master            # → git merge standalone → tag

# Verify command
grep -rE 'rt_thread|rt_uint|rt_size|rt_malloc|RT_ASSERT|RT_NULL|rtdevice|rtdbg|rtconfig' inc/ src/

# Tag format
v<standalone-ver>-rt<rtthread-ver>   # e.g., v1.1.0-rt5.3.0
```

## Common Mistakes

| Mistake | Fix |
|---------|-----|
| Merging `rtthread` directly into `master` (skipping `standalone`) | Always: `rtthread` → `standalone` (with cleanup) → `master` |
| Rebasing `standalone` onto `rtthread` instead of merging | Use `git merge`, not `git rebase`. The de-RT-Thread commit must stay as a merge artifact |
| Forgetting to add new `.c` files to CMakeLists.txt | After sync, `git diff --name-only rtthread..standalone -- '*.c'` and update CMake |
| Leaving `fal_rtt.c` variants in the tree | Grep for `*rtt*` files and delete any that appear after sync |
| Not checking for no-change before doing work | Always `git diff <old> <new> -- components/fal/` first |
| Using `git checkout <tag> -- components/fal/` on rtthread branch | The `rtthread` branch is flat — use `git archive` or manual copy instead |
| Deleting the log header when no RT-Thread logging found | `fal_log.h` is the standalone replacement for `rtdbg.h` — keep it |

## Repository Remotes

```
origin    → https://github.com/fool-cat/fal.git        (user's fork)
upstream  → https://github.com/RT-Thread-packages/fal.git (original, archived)
rtthread  → https://github.com/RT-Thread/rt-thread.git   (source of truth)
```
