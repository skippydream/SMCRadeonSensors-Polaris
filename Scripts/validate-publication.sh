#!/bin/bash

set -euo pipefail

script_dir="$(cd "$(dirname "$0")" && pwd)"
repo_root="$(cd "$script_dir/.." && pwd)"
cd "$repo_root"

failures=0
pass() { printf 'PASS: %s\n' "$1"; }
fail() { printf 'FAIL: %s\n' "$1" >&2; failures=$((failures + 1)); }

for file in LICENSE NOTICE README.md Changelog.md Documentation/UPSTREAM.md \
    SMCRadeonSensors.xcodeproj/project.pbxproj SMCRadeonSensors/Info.plist; do
    if [[ -f "$file" ]]; then pass "required file $file"; else fail "missing required file $file"; fi
done

project=SMCRadeonSensors.xcodeproj/project.pbxproj
for setting in CURRENT_PROJECT_VERSION MARKETING_VERSION MODULE_VERSION; do
    count="$(/usr/bin/grep -Ec "${setting} = 2\\.5\\.3b1;" "$project" || true)"
    if [[ "$count" -eq 3 ]]; then pass "$setting is consistently 2.5.3b1"; else fail "$setting expected three 2.5.3b1 definitions, found $count"; fi
done

# The whole point of this kext: Polaris telemetry must never touch GPU registers (see README).
if /usr/bin/grep -ERn 'rmmio|mapDeviceMemory|readReg32|writeReg32|SMC_IND_|SendMessageToSMC|Vega20' SMCRadeonSensors \
    | /usr/bin/grep -Evq ':[0-9]+:[[:space:]]*//'; then
    fail 'GPU register (MMIO/SMU) or Vega20 code found in sources'
else
    pass 'no GPU register (MMIO/SMU) or Vega20 code in sources'
fi

for key in Temperature PerformanceStatistics IOAccelerator; do
    if /usr/bin/grep -q -- "$key" SMCRadeonSensors/SMCRSCard.cpp; then pass "SMCRSCard reads $key"; else fail "SMCRSCard does not reference $key"; fi
done

license_hash="$(/usr/bin/shasum -a 256 LICENSE | /usr/bin/awk '{print $1}')"
if [[ "$license_hash" == 'c34f0e65f0ff98d295abb4707963169ee0f434d55daf99e94895a8adca8ec092' ]]; then
    pass 'upstream TSNPL 1.5 license is byte-identical'
else
    fail "unexpected LICENSE SHA-256: $license_hash"
fi

if git submodule status --recursive | /usr/bin/grep -Eq '^[+-U]'; then
    fail 'submodule checkout is missing, modified, or conflicted'
else
    pass 'submodules are initialized at recorded commits'
fi

if git diff --check; then pass 'git diff --check passed'; else fail 'git diff --check failed'; fi

if [[ "$failures" -ne 0 ]]; then
    printf '\nValidation failed with %d issue(s).\n' "$failures" >&2
    exit 1
fi
printf '\nValidation passed. This is static validation, not hardware validation.\n'
