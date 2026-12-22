#!/bin/bash
# Installs and launches the test app on the iPhone Duo simulator. Usage: run-test.sh <home-dir> <rom>
D=DB16127F-E81C-4086-A705-52C3488A6062
xcrun simctl terminate $D com.noryan.shiptest 2>/dev/null
xcrun simctl install $D "$(dirname "$0")/build/test/Ship.app" || exit 1
SIMCTL_CHILD_NBSOH_HOME="$1" SIMCTL_CHILD_NBSOH_ROM="$2" xcrun simctl launch --console $D com.noryan.shiptest
