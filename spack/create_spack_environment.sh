#!/bin/bash

###############################################################################
# Usage:
#   create_spack_environment.sh [--env_name <name>] [--yaml_file <path>] [--debug]
#
# Defaults:
#   --env_name   numerical_sandbox
#   --yaml_file  $NSB_ROOT/spack/spack.yaml
#
# Flags:
#   --debug      Verbose tracing; remove the env first to start fresh; print
#                the resolved config; run a forced fresh install; emit a
#                build-graph DOT (and SVG, if `dot` is available).
#
# Examples:
#   bash create_spack_environment.sh
#   bash create_spack_environment.sh --env_name numerical_sandbox_mdspan \
#                                    --yaml_file $NSB_ROOT/spack/spack_mdspan.yaml
###############################################################################

set -e  # Exit immediately if a command exits with a non-zero status
set -u  # Treat expanding empty variables as an error

###############################################################################
# Error Checking Pre-requisites
###############################################################################

# Resolve NSB_ROOT: an explicit env var always wins; otherwise fall back to the
# top of the git worktree containing this script (which lives in spack/, so
# --show-toplevel walks up to the repo root), so the script is runnable from a
# fresh checkout without exporting anything.
if [[ -z "${NSB_ROOT:-}" ]]; then
    if NSB_ROOT="$(git -C "$(dirname "$0")" rev-parse --show-toplevel 2>/dev/null)"; then
        export NSB_ROOT
    else
        echo "Error: NSB_ROOT environment variable is not set and this script is not inside a git worktree. It should point to where you cloned the numerical_sandbox repository." >&2
        exit 1
    fi
fi
if [[ ! -d "$NSB_ROOT" ]]; then
    echo "Error: NSB_ROOT environment variable does not point to a valid directory. It should point to where you cloned the numerical_sandbox repository." >&2
    exit 1
fi

if ! command -v spack &> /dev/null; then
    echo "Error: spack command not found. You need to have spack installed and in your path before running this script." >&2
    exit 1
fi

###############################################################################
# Argument Parsing
###############################################################################

spack_environment_name="numerical_sandbox"
spack_environment_config_file="$NSB_ROOT/spack/spack.yaml"
debug=0

while [[ $# -gt 0 ]]; do
    case "$1" in
        --env_name)
            if [[ $# -lt 2 ]]; then
                echo "Error: --env_name requires a value." >&2
                exit 1
            fi
            spack_environment_name="$2"
            shift 2
            ;;
        --yaml_file)
            if [[ $# -lt 2 ]]; then
                echo "Error: --yaml_file requires a value." >&2
                exit 1
            fi
            spack_environment_config_file="$2"
            shift 2
            ;;
        --debug)
            debug=1
            shift
            ;;
        -h|--help)
            grep '^# ' "$0" | head -20
            exit 0
            ;;
        *)
            echo "Error: unknown argument: $1" >&2
            echo "Usage: $0 [--env_name <name>] [--yaml_file <path>] [--debug]" >&2
            exit 1
            ;;
    esac
done

if [[ "$debug" == "1" ]]; then
    set -x  # Print each command before executing it
fi

if [[ ! -f "$spack_environment_config_file" ]]; then
    echo "Error: spack environment config file does not exist: $spack_environment_config_file" >&2
    exit 1
fi

echo "Spack environment name: $spack_environment_name"
echo "Spack environment config file: $spack_environment_config_file"

###############################################################################
# Spack Environment Setup
###############################################################################

if [[ "$debug" == "1" ]]; then
    # Remove the existing environment if it already exists so we can start fresh.
    if spack env list | grep --word-regexp --quiet "$spack_environment_name"; then
        spack env rm --force "$spack_environment_name"
    fi
fi

spack env activate --create --envfile "$spack_environment_config_file" "$spack_environment_name"

if [[ "$debug" == "1" ]]; then
    echo "Final spack configuration for this environment:"
    cat "$(spack config edit --print-file)"

    spack install --fresh --force

    echo "Number of spack packages in the environment is: $(spack find --format '{name}' | wc -l)"

    graph_file=~/spack_environment_${spack_environment_name}_build_graph.dot
    echo "Generating spack environment build graph in DOT format at: $graph_file"
    spack graph --dot --color > "$graph_file"
    if command -v dot &> /dev/null; then
        dot -O -Tsvg "$graph_file"
    fi
else
    spack install
fi
