#!/usr/bin/env python3
"""Plot or animate any Numerical-Sandbox HDF5 output file.

Works off whatever the file actually contains rather than off a particular
case: the spatial dimension, the field names and the written steps are all
discovered by ``simulation_output.SimulationOutput``. The plot kind follows
from the dimension left after any requested slices:

    0D  ->  value versus time (a probe at one point; always static)
    1D  ->  a line versus the remaining axis, animated over the steps
    2D  ->  a heatmap over the remaining two axes, animated over the steps

Slicing is what makes this dimension-generic: a 3D run becomes a plane, a plane
becomes a line cut, and a line becomes a probe, all through the same flag.

Examples::

    # what is in the file
    python plot_simulation.py periodic_advection.h5 --info

    # animate every field; a periodic axis closes its own seam, because the
    # file records each axis's topology
    python plot_simulation.py periodic_advection.h5

    # write a GIF headlessly (no MPLBACKEND needed)
    python plot_simulation.py periodic_advection.h5 --save u.gif

    # one frame at the last written step
    python plot_simulation.py periodic_advection.h5 --step last

    # a 3D run: the z mid-plane, animated
    python plot_simulation.py run3d.h5 --slice z=mid

    # a line cut through a 2D run, then a probe on it
    python plot_simulation.py run2d.h5 --slice y=mid
    python plot_simulation.py run2d.h5 --slice y=mid --slice-at x=3.14
"""

from __future__ import annotations

import argparse
import os
import sys
from dataclasses import dataclass

import numpy as np

import matplotlib
import matplotlib.animation
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation

from simulation_output import (  # noqa: E402
    OutputFormatError,
    SimulationOutput,
    TimeStep,
    close_periodic_axis,
)

# Writers matplotlib can use, by output extension. mp4/webm need ffmpeg, which
# is not in the postprocess Spack env -- the error message says so rather than
# letting matplotlib raise something opaque.
WRITER_BY_SUFFIX = {
    ".gif": "pillow",
    ".html": "html",
    ".mp4": "ffmpeg",
    ".webm": "ffmpeg",
}

# Backends that can only write files, and the window-capable ones to try in
# preference order. matplotlib.use() fails fast on a toolkit that is not
# installed, so probing costs nothing on the machines where it is absent.
FILE_ONLY_BACKENDS = {"agg", "cairo", "pdf", "pgf", "ps", "svg", "template"}
WINDOW_BACKENDS = ("macosx", "qtagg", "tkagg", "gtk4agg", "gtk3agg", "wxagg")


def ensure_window_backend() -> bool:
    """Secure a backend that can open a window; True if one took.

    matplotlib's own auto-resolution is conservative: in this project's
    postprocess env it settles on Agg even though the display is valid and
    TkAgg works, which would leave every interactive run silently drawing
    nothing. So when a window is actually wanted, probe rather than accept that
    answer -- and instantiate a canvas, since importing a backend module is not
    proof that it can talk to the display.
    """
    if matplotlib.get_backend().lower() not in FILE_ONLY_BACKENDS:
        return True
    if os.environ.get("MPLBACKEND"):
        # An explicit choice is a choice; do not probe past it.
        return False
    for candidate in WINDOW_BACKENDS:
        try:
            matplotlib.use(candidate, force=True)
            plt.close(plt.figure())
        except Exception:
            continue
        return True
    return False


# ---------------------------------------------------------------------------
# Selection: fixed indices on some axes, reducing the sample's dimension
# ---------------------------------------------------------------------------


@dataclass
class Selection:
    """Which axes are pinned to an index, and which survive to be plotted."""

    dimension: int
    fixed: dict[int, int]  # axis index -> point index
    labels: dict[int, str]  # axis index -> "z = 1.5708 (index 32)"
    remaining: list[int]  # axis indices left, in order

    def apply(self, data: np.ndarray) -> np.ndarray:
        index = tuple(
            self.fixed.get(axis, slice(None)) for axis in range(self.dimension)
        )
        return data[index]

    def describe(self) -> str:
        return ", ".join(self.labels[axis] for axis in sorted(self.labels))


def parse_axis_spec(spec: str, flag: str) -> tuple[str, str]:
    if "=" not in spec:
        raise SystemExit(f"{flag}: expected AXIS=VALUE, got '{spec}'.")
    axis, _, value = spec.partition("=")
    return axis.strip(), value.strip()


def resolve_selection(
    output: SimulationOutput, slice_specs: list[str], at_specs: list[str]
) -> Selection:
    """Turn --slice / --slice-at specs into pinned axis indices."""
    fixed: dict[int, int] = {}
    labels: dict[int, str] = {}

    def pin(axis_name: str, point_index: int) -> None:
        axis = output.axis_index(axis_name)
        if axis in fixed:
            raise SystemExit(f"axis '{axis_name}' is sliced more than once.")
        coordinates = output.coordinates(axis_name)
        if not 0 <= point_index < len(coordinates):
            raise SystemExit(
                f"--slice {axis_name}={point_index}: axis '{axis_name}' has "
                f"{len(coordinates)} points (0..{len(coordinates) - 1})."
            )
        fixed[axis] = point_index
        labels[axis] = (
            f"{axis_name} = {coordinates[point_index]:.6g} (index {point_index})"
        )

    for spec in slice_specs:
        axis_name, value = parse_axis_spec(spec, "--slice")
        count = len(output.coordinates(axis_name))
        keywords = {"mid": count // 2, "first": 0, "last": count - 1}
        if value in keywords:
            pin(axis_name, keywords[value])
        else:
            try:
                index = int(value)
            except ValueError as error:
                raise SystemExit(
                    f"--slice {spec}: expected an index or one of {sorted(keywords)}."
                ) from error
            # A negative index counts from the far end, as Python does.
            pin(axis_name, index + count if index < 0 else index)

    for spec in at_specs:
        axis_name, value = parse_axis_spec(spec, "--slice-at")
        try:
            coordinate = float(value)
        except ValueError as error:
            raise SystemExit(f"--slice-at {spec}: expected a coordinate.") from error
        coordinates = output.coordinates(axis_name)
        pin(axis_name, int(np.argmin(np.abs(coordinates - coordinate))))

    remaining = [axis for axis in range(output.dimension) if axis not in fixed]
    return Selection(
        dimension=output.dimension, fixed=fixed, labels=labels, remaining=remaining
    )


def close_periodic(
    coordinates: list[np.ndarray],
    names: list[str],
    frames: list[np.ndarray],
    periodic: set[str],
) -> tuple[list[np.ndarray], list[np.ndarray]]:
    """Re-attach the dropped seam point on every displayed periodic axis."""
    for position, name in enumerate(names):
        if name not in periodic:
            continue
        wrapped_coordinates = coordinates[position]
        wrapped_frames = []
        for data in frames:
            wrapped_coordinates, extended = close_periodic_axis(
                coordinates[position], data, position
            )
            wrapped_frames.append(extended)
        coordinates[position] = wrapped_coordinates
        frames = wrapped_frames
    return coordinates, frames


# ---------------------------------------------------------------------------
# Plot builders. Each returns (figure, update, frame_count) so the static and
# animated paths share one driver.
# ---------------------------------------------------------------------------


def title_for(step: TimeStep, selection: Selection) -> str:
    title = f"step {step.number}    t = {step.time:.4g}"
    if selection.labels:
        title += f"    [{selection.describe()}]"
    return title


def limits_for(frames, vmin, vmax) -> tuple[float, float]:
    """Fixed display limits over the whole series, with a small margin."""
    stacked = np.concatenate([np.ravel(frame) for frame in frames])
    finite = stacked[np.isfinite(stacked)]
    if finite.size == 0:
        return (0.0 if vmin is None else vmin, 1.0 if vmax is None else vmax)
    low = float(finite.min()) if vmin is None else vmin
    high = float(finite.max()) if vmax is None else vmax
    if vmin is None and vmax is None:
        margin = 0.05 * (high - low) if high > low else 0.5
        low, high = low - margin, high + margin
    return low, high


def build_probe_plot(series, steps, selection, args):
    """0D: the pinned point's value against time. Nothing to animate."""
    figure, axes = plt.subplots(figsize=(8, 4.5))
    times = np.array([step.time for step in steps])
    for name, frames in series.items():
        axes.plot(times, [float(frame) for frame in frames], marker="o", label=name)
    axes.set_xlabel("t")
    axes.set_ylabel("value")
    axes.grid(True, alpha=0.3)
    if len(series) > 1:
        axes.legend()
    axes.set_title(f"probe at {selection.describe()}")
    return figure, lambda _: [], 1


def build_line_plot(series, steps, selection, coordinates, axis_name, args):
    """1D: one line per field over the remaining axis, animated over steps."""
    names = list(series)
    if args.separate:
        figure, axis_grid = plt.subplots(
            len(names), 1, figsize=(8, 3.2 * len(names)), sharex=True, squeeze=False
        )
        target = {name: axis_grid[row][0] for row, name in enumerate(names)}
    else:
        figure, shared = plt.subplots(figsize=(8, 5))
        target = {name: shared for name in names}

    lines = {}
    for name in names:
        axes = target[name]
        (line,) = axes.plot(coordinates, series[name][0], label=name)
        lines[name] = line
        axes.grid(True, alpha=0.3)
        axes.set_ylabel(name if args.separate else "value")
        # Hold the limits fixed across the series, so the animation cannot
        # rescale under the solution and hide its real growth or decay. Sharing
        # one axes means sharing one range over every field drawn on it.
        drawn = (
            series[name]
            if args.separate
            else [frame for field in names for frame in series[field]]
        )
        axes.set_ylim(*limits_for(drawn, args.vmin, args.vmax))
    for axes in {id(a): a for a in target.values()}.values():
        axes.set_xlabel(axis_name)
    if not args.separate and len(names) > 1:
        target[names[0]].legend()

    title = figure.suptitle("")

    def update(frame_index: int):
        for name in names:
            lines[name].set_ydata(series[name][frame_index])
        title.set_text(title_for(steps[frame_index], selection))
        return list(lines.values()) + [title]

    return figure, update, len(steps)


def build_map_plot(series, steps, selection, coordinates, axis_names, args):
    """2D: one heatmap per field over the remaining two axes."""
    names = list(series)
    figure, axis_grid = plt.subplots(
        1, len(names), figsize=(1 + 5.0 * len(names), 4.6), squeeze=False
    )
    meshes = {}
    for column, name in enumerate(names):
        axes = axis_grid[0][column]
        low, high = limits_for(series[name], args.vmin, args.vmax)
        # Fields are row-major with axis 0 first; pcolormesh wants
        # (n_axis1, n_axis0), hence the transpose.
        mesh = axes.pcolormesh(
            coordinates[0],
            coordinates[1],
            series[name][0].T,
            shading="auto",
            cmap=args.cmap,
            vmin=low,
            vmax=high,
        )
        figure.colorbar(mesh, ax=axes)
        axes.set_xlabel(axis_names[0])
        axes.set_ylabel(axis_names[1])
        axes.set_title(name)
        meshes[name] = mesh

    title = figure.suptitle("")

    def update(frame_index: int):
        for name in names:
            meshes[name].set_array(series[name][frame_index].T)
        title.set_text(title_for(steps[frame_index], selection))
        return list(meshes.values()) + [title]

    return figure, update, len(steps)


# ---------------------------------------------------------------------------
# Driver
# ---------------------------------------------------------------------------


def writer_for(path: str) -> str:
    """The animation writer for a save path, resolved before anything renders."""
    suffix = os.path.splitext(path)[1].lower()
    writer = WRITER_BY_SUFFIX.get(suffix)
    if writer is None:
        raise SystemExit(
            f"--save {path}: unsupported extension '{suffix}' for an animation; "
            f"use one of {sorted(WRITER_BY_SUFFIX)} (or pin one step with --step)."
        )
    if not matplotlib.animation.writers.is_available(writer):
        hint = (
            " ffmpeg is not in the numerical_sandbox_postprocess env -- save a "
            ".gif instead."
            if writer == "ffmpeg"
            else ""
        )
        raise SystemExit(
            f"--save {path}: needs the '{writer}' writer, which is not available "
            f"(have {matplotlib.animation.writers.list()})." + hint
        )
    return writer


def save_output(figure, animation, writer, path: str, dpi: int) -> None:
    if animation is None:
        figure.savefig(path, dpi=dpi, bbox_inches="tight")
        print(f"Saved figure to {path}")
        return
    animation.save(path, writer=writer, dpi=dpi)
    print(f"Saved animation to {path}")


def parse_args(argv=None):
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("hdf5_file", help="output file written by a Case run")
    parser.add_argument(
        "--info", action="store_true", help="print what the file contains and exit"
    )
    parser.add_argument(
        "--field",
        action="append",
        default=[],
        metavar="NAME",
        help="field to plot; repeatable, or comma-separated (default: all)",
    )
    parser.add_argument(
        "--slice",
        action="append",
        default=[],
        metavar="AXIS=INDEX",
        help="pin an axis to a point index, or to mid/first/last; repeatable",
    )
    parser.add_argument(
        "--slice-at",
        action="append",
        default=[],
        metavar="AXIS=COORD",
        help="pin an axis to the point nearest a coordinate; repeatable",
    )
    parser.add_argument(
        "--periodic",
        default="",
        metavar="AXES",
        help="override the file's topology: treat exactly these comma-separated "
        "axes as periodic, drawing the seam point each one drops",
    )
    parser.add_argument(
        "--no-periodic",
        action="store_true",
        help="override the file's topology: draw only the stored points, leaving "
        "a periodic axis's seam open",
    )
    parser.add_argument(
        "--step", metavar="N", help="plot one step statically: a number, or first/last"
    )
    parser.add_argument(
        "--time",
        type=float,
        metavar="T",
        help="plot the one step nearest time T, statically",
    )
    parser.add_argument(
        "--separate",
        action="store_true",
        help="one subplot per field instead of overlaying them (1D only)",
    )
    parser.add_argument("--vmin", type=float, help="fix the low display limit")
    parser.add_argument("--vmax", type=float, help="fix the high display limit")
    parser.add_argument("--cmap", default="viridis", help="colormap for 2D maps")
    parser.add_argument(
        "--interval",
        type=int,
        default=120,
        help="milliseconds between animation frames (default: 120)",
    )
    parser.add_argument("--dpi", type=int, default=120, help="dots per inch on save")
    parser.add_argument(
        "--save",
        metavar="FILE",
        help="write to FILE (.gif/.html animated; .png/.pdf/... with --step)",
    )
    parser.add_argument(
        "--show", action="store_true", help="open a window even when --save is given"
    )
    return parser.parse_args(argv)


def selected_fields(output: SimulationOutput, requested: list[str]) -> list[str]:
    if not requested:
        return output.field_names
    names = [name for spec in requested for name in spec.split(",") if name]
    unknown = [name for name in names if name not in output.field_names]
    if unknown:
        raise SystemExit(
            f"no such field(s): {unknown}; this run wrote {output.field_names}."
        )
    return names


def chosen_step(output: SimulationOutput, args):
    if args.time is not None:
        return output.nearest_step(args.time)
    if args.step is None:
        return None
    if args.step == "first":
        return output.steps[0]
    if args.step == "last":
        return output.steps[-1]
    try:
        number = int(args.step)
    except ValueError as error:
        raise SystemExit(
            f"--step {args.step}: expected a step number, 'first' or 'last'."
        ) from error
    return output.step_by_number(number)


def run(args) -> int:
    with SimulationOutput(args.hdf5_file) as output:
        if args.info:
            print(output.summary())
            return 0

        # Settle the display question before any work: building an animation
        # that nothing will render both wastes the work and makes matplotlib
        # warn about deleting it unrendered.
        wants_window = args.show or not args.save
        have_window = ensure_window_backend() if wants_window else False
        if wants_window and not have_window:
            if not args.save:
                raise SystemExit(
                    "no display available -- matplotlib has only the file-only "
                    f"backend '{matplotlib.get_backend()}', so there is nothing "
                    "to draw on. Pass --save FILE: .gif or .html for an "
                    "animation, or --step N with .png for a single frame."
                )
            print(
                "note: --show ignored, no display available.", file=sys.stderr
            )

        # The file names its own periodic axes. The flags override that, for a
        # file written before topology was recorded, or to see raw stored points.
        if args.no_periodic:
            periodic = set()
        elif args.periodic:
            periodic = {name for name in args.periodic.split(",") if name}
            for name in periodic:
                output.axis_name(name)  # raises if the run has no such axis
        else:
            periodic = set(output.periodic_axes)

        slice_specs = list(args.slice)
        if not slice_specs and not args.slice_at and output.dimension > 2:
            # A 3D run cannot be drawn whole; take the mid-plane and say so.
            last_axis = output.axis_names[-1]
            slice_specs = [f"{last_axis}=mid"]
            print(
                f"note: {output.dimension}D run -- defaulting to --slice "
                f"{slice_specs[0]}; pass --slice to choose another plane."
            )

        selection = resolve_selection(output, slice_specs, args.slice_at)
        if len(selection.remaining) > 2:
            raise SystemExit(
                f"{len(selection.remaining)} axes remain after slicing "
                f"({[output.axis_names[a] for a in selection.remaining]}); "
                "pin more axes with --slice."
            )

        names = selected_fields(output, args.field)
        one_step = chosen_step(output, args)
        steps = [one_step] if one_step is not None else output.steps

        axis_names = [output.axis_names[axis] for axis in selection.remaining]
        coordinates = [output.coordinates(name) for name in axis_names]
        series = {}
        for name in names:
            frames = [selection.apply(output.field(name, step)) for step in steps]
            # Every field shares the grid, so the wrapped coordinates each pass
            # returns are identical; keeping the last is keeping all of them.
            coordinates, series[name] = close_periodic(
                [np.array(values) for values in coordinates],
                axis_names,
                frames,
                periodic,
            )

        if len(selection.remaining) == 0:
            figure, update, frame_count = build_probe_plot(
                series, steps, selection, args
            )
        elif len(selection.remaining) == 1:
            figure, update, frame_count = build_line_plot(
                series, steps, selection, coordinates[0], axis_names[0], args
            )
        else:
            figure, update, frame_count = build_map_plot(
                series, steps, selection, coordinates, axis_names, args
            )

        animation = None
        writer = None
        if frame_count > 1:
            # Resolve the writer first: an unusable --save target should fail
            # before an animation exists, or matplotlib warns on the way out
            # about one it never rendered.
            writer = writer_for(args.save) if args.save else None
            animation = FuncAnimation(
                figure, update, frames=frame_count, interval=args.interval, blit=False
            )
        else:
            update(0)

        if args.save:
            save_output(figure, animation, writer, args.save, args.dpi)
        if have_window:
            try:
                plt.show()
            except Exception as error:  # a backend can still fail at show time
                print(f"note: could not open a window ({error}).", file=sys.stderr)
    return 0


def main(argv=None) -> int:
    args = parse_args(argv)
    try:
        return run(args)
    except (OSError, OutputFormatError, KeyError, IndexError) as error:
        # KeyError stringifies with quotes around the message; args[0] is the
        # sentence the reader wrote.
        message = error.args[0] if error.args else str(error)
        print(f"error: {message}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
