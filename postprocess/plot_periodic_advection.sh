#!/bin/bash

###############################################################################
# Postprocess the 1_periodic_advection example.
#
# Activates the postprocessing spack environment, locates the HDF5 file the
# example writes, and hands it to plot_simulation.py. Any argument this script
# does not recognize is forwarded to plot_simulation.py, so its whole flag set
# (--info, --save, --step, --slice, --field, ...) is available here.
#
# Usage:
#   plot_periodic_advection.sh [--env_name <name>] [--build_dir <path>]
#                              [--file <path>] [plot_simulation.py args...]
#
# Defaults:
#   --env_name   numerical_sandbox_postprocess
#   --build_dir  ~/nsb_build   (build_and_run.sh runs the examples in
#                              <build_dir>/src/examples, so that is where the
#                              output file lands)
#   --file       <build_dir>/src/examples/periodic_advection.h5, falling back
#                to ./periodic_advection.h5
#
# Examples:
#   bash plot_periodic_advection.sh
#   bash plot_periodic_advection.sh --info
#   bash plot_periodic_advection.sh --save advection.gif
#   bash plot_periodic_advection.sh --step last --no-periodic
#   bash plot_periodic_advection.sh --build_dir ~/nsb_build_main --save u.gif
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

###############################################################################
# Argument Parsing
#
# Unrecognized arguments are collected rather than rejected: they belong to
# plot_simulation.py, which is the thing being wrapped.
###############################################################################

spack_environment_name="numerical_sandbox_postprocess"
build_dir="$HOME/nsb_build"
hdf5_file=""
plot_args=()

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
        --build_dir)
            if [[ $# -lt 2 ]]; then
                echo "Error: --build_dir requires a value." >&2
                exit 1
            fi
            build_dir="$2"
            shift 2
            ;;
        --file)
            if [[ $# -lt 2 ]]; then
                echo "Error: --file requires a value." >&2
                exit 1
            fi
            hdf5_file="$2"
            shift 2
            ;;
        -h|--help)
            # The banner block, delimited rather than counted so that editing it
            # cannot silently start spilling the comments below it.
            sed -n '/^###/,/^$/{p; /^$/q}' "$0"
            echo "Every other flag goes to plot_simulation.py; run that with --help for those."
            exit 0
            ;;
        *)
            plot_args+=("$1")
            shift
            ;;
    esac
done

###############################################################################
# Locate the output file
#
# The examples run inside the build tree, so that is the first place to look;
# a hand-run example leaves the file in the working directory instead.
###############################################################################

if [[ -n "$hdf5_file" ]]; then
    if [[ ! -f "$hdf5_file" ]]; then
        echo "Error: --file '$hdf5_file' does not exist." >&2
        exit 1
    fi
else
    candidates=("$build_dir/src/examples/periodic_advection.h5"
                "./periodic_advection.h5")
    for candidate in "${candidates[@]}"; do
        if [[ -f "$candidate" ]]; then
            hdf5_file="$candidate"
            break
        fi
    done
    if [[ -z "$hdf5_file" ]]; then
        echo "Error: no periodic_advection.h5 found. Looked in:" >&2
        for candidate in "${candidates[@]}"; do
            echo "  $candidate" >&2
        done
        echo "Run the example first (bash \$NSB_ROOT/local_build_and_run.sh), point at it with --file, or select its build tree with --build_dir." >&2
        exit 1
    fi
fi

# Naming the file and its age makes a stale plot obvious, which is the failure
# mode when this is run repeatedly against a build tree.
echo "Plotting: $hdf5_file (written $(date -r "$hdf5_file" '+%Y-%m-%d %H:%M:%S'))"

###############################################################################
# Activate the spack environment
###############################################################################

if ! command -v spack &> /dev/null; then
    echo "Error: spack command not found. You need to have spack installed and in your path before running this script." >&2
    exit 1
fi

if spack env list | grep --word-regexp --quiet "$spack_environment_name"; then
    spack env activate "$spack_environment_name"
else
    echo "Error: spack environment '$spack_environment_name' not found. Create it with:" >&2
    echo "  bash \$NSB_ROOT/spack/create_spack_environment.sh --env_name $spack_environment_name --yaml_file spack/spack_postprocess.yaml" >&2
    exit 1
fi

if ! command -v python &> /dev/null; then
    echo "Error: python not found after activating '$spack_environment_name'. The environment should provide it." >&2
    exit 1
fi

###############################################################################
# Plot
###############################################################################

python "$NSB_ROOT/postprocess/plot_simulation.py" "$hdf5_file" "${plot_args[@]}"
