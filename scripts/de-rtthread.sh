#!/bin/bash
# ============================================================
# de-rtthread.sh — Strip RT-Thread dependencies from FAL code
# ============================================================
# Run this script AFTER merging rtthread branch into standalone.
# It automates the mechanical replacements. Manual review of
# the diff is still required before committing.
#
# Usage: bash scripts/de-rtthread.sh
# ============================================================
set -e

echo "=== FAL De-RT-Thread Cleanup ==="

# ---------- 1. Delete RT-Thread specific files ----------
echo "[1/10] Removing RT-Thread specific files..."
for pattern in 'src/*rtt*' 'src/*finsh*' 'src/*msh*' 'Kconfig' 'SConscript'; do
    for f in $pattern; do
        if [ -f "$f" ]; then
            echo "  rm $f"
            rm -f "$f"
        fi
    done
done

# ---------- 2. Replace includes ----------
echo "[2/10] Replacing RT-Thread includes..."
for f in inc/*.h src/*.c samples/porting/*.c; do
    [ -f "$f" ] || continue
    sed -i 's|#include <rtthread.h>|/* standalone: replaced rtthread.h */\n#include <stdint.h>\n#include <stddef.h>|g' "$f"
    sed -i 's|#include <rtdbg.h>|#include "fal_log.h"|g' "$f"
    sed -i 's|#include <rtdevice.h>|/* standalone: removed rtdevice.h */|g' "$f"
    sed -i 's|#include <rtconfig.h>|/* standalone: removed rtconfig.h */|g' "$f"
    sed -i 's|#include <finsh.h>|/* standalone: removed finsh.h */|g' "$f"
done

# ---------- 3. Replace rt_ types with stdint ----------
echo "[3/10] Replacing rt_ types with stdint..."
for f in inc/*.h src/*.c samples/porting/*.c; do
    [ -f "$f" ] || continue
    sed -i 's/\brt_uint8_t\b/uint8_t/g' "$f"
    sed -i 's/\brt_uint32_t\b/uint32_t/g' "$f"
    sed -i 's/\brt_uint16_t\b/uint16_t/g' "$f"
    sed -i 's/\brt_size_t\b/size_t/g' "$f"
    sed -i 's/\brt_off_t\b/long/g' "$f"
    sed -i 's/\brt_err_t\b/int/g' "$f"
    sed -i 's/\brt_ssize_t\b/ssize_t/g' "$f"
    sed -i 's/\brt_bool_t\b/bool/g' "$f"
    sed -i 's/\brt_tick_get()\b/0/g' "$f"
done

# ---------- 4. Replace macros ----------
echo "[4/10] Replacing RT-Thread macros..."
for f in inc/*.h src/*.c samples/porting/*.c; do
    [ -f "$f" ] || continue
    sed -i 's/\bRT_ASSERT\b/FAL_ASSERT/g' "$f"
    sed -i 's/\bRT_NULL\b/NULL/g' "$f"
    sed -i 's/\bRT_EOK\b/0/g' "$f"
    sed -i 's/\bRT_ERROR\b/-1/g' "$f"
    sed -i 's/\bRT_DEVICE_FLAG_RDWR\b/0/g' "$f"
    sed -i 's/\bRT_DEVICE_FLAG_STANDALONE\b/0/g' "$f"
done

# ---------- 5. Replace logging macros ----------
echo "[5/10] Replacing RT-Thread logging macros..."
for f in inc/*.h src/*.c samples/porting/*.c; do
    [ -f "$f" ] || continue
    sed -i 's/\bLOG_I\b/FAL_LOG_I/g' "$f"
    sed -i 's/\bLOG_D\b/FAL_LOG_D/g' "$f"
    sed -i 's/\bLOG_E\b/FAL_LOG_E/g' "$f"
    sed -i 's/\bLOG_W\b/FAL_LOG_W/g' "$f"
    # Remove DBG_TAG and DBG_LVL definitions
    sed -i '/^#define DBG_TAG/d' "$f"
    sed -i '/^#define DBG_LVL/d' "$f"
    sed -i '/^#define DBG_/d' "$f"
done

# ---------- 6. Replace memory allocators ----------
echo "[6/10] Replacing RT-Thread allocators..."
for f in inc/*.h src/*.c samples/porting/*.c; do
    [ -f "$f" ] || continue
    sed -i 's/\brt_malloc\b/malloc/g' "$f"
    sed -i 's/\brt_free\b/free/g' "$f"
    sed -i 's/\brt_realloc\b/realloc/g' "$f"
    sed -i 's/\brt_calloc\b/calloc/g' "$f"
    sed -i 's/\brt_memcpy\b/memcpy/g' "$f"
    sed -i 's/\brt_memset\b/memset/g' "$f"
    sed -i 's/\brt_memcmp\b/memcmp/g' "$f"
done

# ---------- 7. Replace string functions ----------
echo "[7/10] Replacing RT-Thread string functions..."
for f in inc/*.h src/*.c samples/porting/*.c; do
    [ -f "$f" ] || continue
    sed -i 's/\brt_strcmp\b/strcmp/g' "$f"
    sed -i 's/\brt_strncmp\b/strncmp/g' "$f"
    sed -i 's/\brt_strlen\b/strlen/g' "$f"
    sed -i 's/\brt_strcpy\b/strcpy/g' "$f"
    sed -i 's/\brt_strncpy\b/strncpy/g' "$f"
    sed -i 's/\brt_kprintf\b/printf/g' "$f"
    sed -i 's/\brt_sprintf\b/sprintf/g' "$f"
    sed -i 's/\brt_snprintf\b/snprintf/g' "$f"
done

# ---------- 8. Remove RT-Thread device API declarations from fal.h ----------
echo "[8/10] Stripping RT-Thread device APIs from fal.h..."
if [ -f inc/fal.h ]; then
    # Remove the entire "API provided to RT-Thread" section
    # From "/* =============== API provided to RT-Thread =============== */"
    # to the end of the file (before #ifdef __cplusplus closing)
    sed -i '/\/\* =============== API provided to RT-Thread =============== \*\//,/^#endif \/\* _FAL_H_ \*\//{
        /^#ifdef __cplusplus/b
        /^}$/b
        /^#endif \/\* _FAL_H_ \*\//b
        d
    }' inc/fal.h
fi

# ---------- 9. Add missing #include <assert.h> if FAL_ASSERT used ----------
echo "[9/10] Ensuring assert.h is included where needed..."
for f in src/*.c samples/porting/*.c; do
    [ -f "$f" ] || continue
    if grep -q 'FAL_ASSERT\|assert(' "$f" 2>/dev/null; then
        if ! grep -q '#include <assert.h>' "$f" 2>/dev/null; then
            sed -i '1s/^/#include <assert.h>\n/' "$f"
        fi
    fi
done

# ---------- 10. Add missing #include <stdlib.h> if malloc/free used ----------
echo "[10/10] Ensuring stdlib.h is included where needed..."
for f in src/*.c samples/porting/*.c; do
    [ -f "$f" ] || continue
    if grep -q '\bmalloc\b\|\bfree\b\|\brealloc\b' "$f" 2>/dev/null; then
        if ! grep -q '#include <stdlib.h>' "$f" 2>/dev/null; then
            sed -i '1s/^/#include <stdlib.h>\n/' "$f"
        fi
    fi
done

echo ""
echo "=== De-RT-Thread complete! ==="
echo "NEXT: Manually review the diff with:  git diff"
echo "      Then verify with:  grep -rE 'rt_thread|rt_uint|rt_size|rt_malloc|RT_ASSERT|rtdevice|rtdbg' inc/ src/"
echo "      If clean, commit:  git add -A && git commit -m 'de-rtthread: clean after sync'"
