#!/usr/bin/env bash
for t in git bison flex python3 make gcc g++ patch; do
    printf '%s: ' "$t"
    command -v "$t" || true
done
python3 - <<'PY'
try:
    import mako
    print('mako', mako.__version__)
except Exception as e:
    print('mako missing:', e)
PY
