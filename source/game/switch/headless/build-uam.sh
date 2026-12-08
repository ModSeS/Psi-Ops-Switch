#!/usr/bin/env bash
set -e
source /etc/profile.d/devkit-env.sh
export DEVKITA64=$DEVKITPRO/devkitA64
export PATH=$DEVKITA64/bin:$PATH
cd "$(dirname "$0")/../../.."
exec ./game/switch/deko3d/build-uam.sh
