#!/bin/bash
# Copyright (c) 2024 Microsoft Corporation
# Copyright (c) 2026 Eclipse ThreadX contributors
#
# This program and the accompanying materials are made available under the
# terms of the MIT License which is available at
# https://opensource.org/licenses/MIT.
#
# SPDX-License-Identifier: MIT

# Portions of this file were generated with AI assistance.

set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."
. scripts/ci_apt.sh

# Retry the pip install, which has its own timeout, with a widening pause.
retry() {
    local attempt
    for attempt in 1 2 3; do
        if "$@"; then
            return 0
        fi
        echo "install.sh: '$*' failed or timed out on attempt ${attempt}" >&2
        sleep $((attempt * 10))
    done
    echo "install.sh: '$*' failed after 3 attempts" >&2
    return 1
}

ci_apt_update
# CMake is installed only when none is on PATH. A GitHub runner image carries a
# newer one in /usr/local/bin, which shadows the apt package.
packages=(gcc-14 g++-14 gcc-14-multilib g++-14-multilib ninja-build
    python3-venv git unifdef p7zip-full tofrodos gawk)
if ! command -v cmake > /dev/null; then
    packages+=(cmake)
fi
ci_apt_install "${packages[@]}"
python3 -m venv .venv-ci
retry timeout 180 .venv-ci/bin/python -m pip install --disable-pip-version-check \
    --timeout 30 --retries 2 'gcovr==8.6'
gcc-14 --version
gcov-14 --version
.venv-ci/bin/gcovr --version
