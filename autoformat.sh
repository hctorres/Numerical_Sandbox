#!/bin/bash

###############################################################################
# Usage:
#   autoformat.sh
#
# Formats every C++ source file under src/ in place with clang-format, using the
# repo's .clang-format config. Resolves NSB_ROOT from the environment, falling
# back to the enclosing git worktree so the script runs from a fresh checkout
# without exporting anything.
#
# Requires clang-format on PATH (provided by the active Spack environment).
###############################################################################

set -e  # Exit immediately if a command exits with a non-zero status
set -u  # Treat expanding empty variables as an error

# Resolve NSB_ROOT: an explicit env var always wins; otherwise fall back to the
# top of the git worktree containing this script, so the script is runnable from
# a fresh checkout without exporting anything.
if [[ -z "${NSB_ROOT:-}" ]]; then
    if NSB_ROOT="$(git -C "$(dirname "$0")" rev-parse --show-toplevel 2>/dev/null)"; then
        export NSB_ROOT
    else
        echo "Error: NSB_ROOT environment variable is not set and this script is not inside a git worktree. It should point to where you cloned the numerical sandbox repository." >&2
        exit 1
    fi
fi

if [[ ! -d "$NSB_ROOT" ]]; then
    echo "Error: NSB_ROOT environment variable does not point to a valid directory. It should point to where you cloned the numerical sandbox repository." >&2
    exit 1
fi

# clang-format ships with the Spack/LLVM toolchain; activating the env puts it on
# PATH. Fail early with an actionable message rather than a confusing pipe error.
if ! command -v clang-format >/dev/null 2>&1; then
    echo "Error: clang-format not found on PATH. The Spack environment should provide it (e.g. 'spack env activate numerical_sandbox')." >&2
    exit 1
fi

# Format every C++ translation unit, header, and module under src/. The extension
# group is parenthesized so -exec applies to all of it (find's -o binds looser than
# the implicit -a). The -exec ... {} + form batches the matches into as few
# clang-format calls as possible, passes paths straight through argv (so spaces and
# newlines are safe), skips the call when nothing matches, and propagates a
# clang-format failure as the script's exit status.
find "${NSB_ROOT}/src" -type f \
    \( -iname '*.h' -o -iname '*.hpp' -o -iname '*.cc' -o -iname '*.cpp' -o -iname '*.cppm' \) \
    -exec clang-format -style=file:"${NSB_ROOT}/.clang-format" -i --verbose {} +
