"""Reader for Numerical-Sandbox HDF5 simulation output.

The layout is the one written by ``Case<N>::OpenOutput`` / ``WriteTimeStep``
(``src/case/simulation_case.cppm``), which ``0_grid_with_field.cpp`` also
produces by hand::

    /grid/x                    coordinates along axis 0
    /grid/y                    ... axis 1, present only if the run is 2D or 3D
    /grid/z                    ... axis 2, present only if the run is 3D
    /grid/<axis>               attribute: topology ("bounded" | "periodic")
    /time_step/<n>/<field>     one N-dim sample per field, row-major (axis 0 = x)
    /time_step/<n>             attributes: time_step (uint), time (double)

Nothing in the file declares the spatial dimension, the field names or the
number of steps -- all three are discovered from what is present, which is what
lets one reader serve every case. The reader is deliberately strict about the
things it cannot discover safely: a step that is missing a field, or a field
whose shape disagrees with the grid, is an error rather than a silently short
animation.

Each axis dataset carries a ``topology`` attribute, because the coordinates
alone cannot express it: a periodic axis stores n unique points with the
duplicate seam point dropped, so it looks exactly like a bounded axis one point
short. Files written before that attribute existed read back as ``Bounded``.

What the format does *not* carry, and therefore neither does this reader:

* **Coordinate family.** Axis datasets are Cartesian-named by ``grid_io``;
  a spherical or cylindrical grid would bring its own names.
* **Units.**

Typical use::

    with SimulationOutput("periodic_advection.h5") as out:
        print(out.summary())
        for step, u in out.iter_field("u"):
            print(step.time, u.max())
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import Iterator, Mapping

import h5py
import numpy as np

# Cartesian axis names, matching the datasets grid_io writes under /grid. A
# sibling coordinate family would contribute its own set here.
AXIS_NAMES: tuple[str, ...] = ("x", "y", "z")

GRID_GROUP = "grid"
TIME_STEP_GROUP = "time_step"

TIME_ATTR = "time"
STEP_ATTR = "time_step"
TOPOLOGY_ATTR = "topology"

# Mirrors AxisTopology in src/grid/structured_grid.cppm. Bounded is the default
# for a file whose axes predate the attribute.
BOUNDED = "bounded"
PERIODIC = "periodic"


class OutputFormatError(RuntimeError):
    """The file does not match the layout this reader understands."""


@dataclass(frozen=True)
class TimeStep:
    """One written step: its position in the series, its number, and its time."""

    index: int  # 0-based position in the sorted series
    number: int  # the simulation's own step counter (the group name)
    time: float

    def __str__(self) -> str:
        return f"step {self.number} (t = {self.time:.6g})"


class SimulationOutput:
    """Read-only view of one output file. Also usable as a context manager."""

    def __init__(self, path):
        self.path = str(path)
        self._file = h5py.File(self.path, "r")
        try:
            self._axes = self._read_axes()
            self._steps = self._read_steps()
            self._field_names = self._read_field_names()
            self._check_field_shapes()
        except BaseException:
            self._file.close()
            raise

    # -- lifetime ----------------------------------------------------------

    def close(self) -> None:
        self._file.close()

    def __enter__(self) -> "SimulationOutput":
        return self

    def __exit__(self, *_) -> None:
        self.close()

    # -- discovery ---------------------------------------------------------

    def _read_axes(self) -> dict[str, np.ndarray]:
        if GRID_GROUP not in self._file:
            raise OutputFormatError(
                f"{self.path}: no '/{GRID_GROUP}' group -- this does not look like "
                "Numerical-Sandbox output."
            )
        grid = self._file[GRID_GROUP]
        axes: dict[str, np.ndarray] = {}
        self._topology: dict[str, str] = {}
        for name in AXIS_NAMES:
            if name not in grid:
                break
            dataset = grid[name]
            axes[name] = np.asarray(dataset[:], dtype=float)
            self._topology[name] = self._read_topology(dataset, name)
        if not axes:
            raise OutputFormatError(
                f"{self.path}: '/{GRID_GROUP}' holds none of the axis datasets "
                f"{AXIS_NAMES}."
            )
        # Axes are written x, then y, then z; a gap means the file is not what
        # grid_io writes and the dimension cannot be inferred.
        present = [name for name in AXIS_NAMES if name in grid]
        if present != list(axes):
            raise OutputFormatError(
                f"{self.path}: axis datasets {present} are not a prefix of "
                f"{AXIS_NAMES}; cannot infer the spatial dimension."
            )
        return axes

    def _read_topology(self, dataset, axis_name: str) -> str:
        """The axis's topology, defaulting to bounded for files without it."""
        if TOPOLOGY_ATTR not in dataset.attrs:
            return BOUNDED
        raw = dataset.attrs[TOPOLOGY_ATTR]
        # The C++ side writes a fixed-length null-terminated string, which h5py
        # hands back as bytes.
        value = raw.decode() if isinstance(raw, bytes) else str(raw)
        value = value.rstrip("\x00")
        if value not in (BOUNDED, PERIODIC):
            raise OutputFormatError(
                f"{self.path}: axis '{axis_name}' has topology '{value}'; "
                f"expected '{BOUNDED}' or '{PERIODIC}'."
            )
        return value

    def _read_steps(self) -> list[TimeStep]:
        if TIME_STEP_GROUP not in self._file:
            raise OutputFormatError(
                f"{self.path}: no '/{TIME_STEP_GROUP}' group -- the file holds a "
                "grid but no written steps."
            )
        group = self._file[TIME_STEP_GROUP]
        found: list[tuple[int, float]] = []
        for key in group:
            step_group = group[key]
            if not isinstance(step_group, h5py.Group):
                continue
            # The group name is the step number; the attribute is authoritative
            # when present, and a non-numeric name is only fatal without it.
            if STEP_ATTR in step_group.attrs:
                number = int(step_group.attrs[STEP_ATTR])
            else:
                try:
                    number = int(key)
                except ValueError as error:
                    raise OutputFormatError(
                        f"{self.path}: step group '{key}' has neither a numeric "
                        f"name nor a '{STEP_ATTR}' attribute."
                    ) from error
            time = float(step_group.attrs[TIME_ATTR]) if TIME_ATTR in step_group.attrs else float("nan")
            found.append((number, time))
        if not found:
            raise OutputFormatError(
                f"{self.path}: '/{TIME_STEP_GROUP}' contains no step groups."
            )
        # HDF5 iterates names alphabetically, so 100 sorts before 20 -- sort
        # numerically or every animation plays out of order.
        found.sort(key=lambda entry: entry[0])
        return [
            TimeStep(index=index, number=number, time=time)
            for index, (number, time) in enumerate(found)
        ]

    def _step_group(self, step: TimeStep) -> h5py.Group:
        return self._file[TIME_STEP_GROUP][str(step.number)]

    def _read_field_names(self) -> list[str]:
        first = self._step_group(self._steps[0])
        names = sorted(
            key for key in first if isinstance(first[key], h5py.Dataset)
        )
        if not names:
            raise OutputFormatError(
                f"{self.path}: step {self._steps[0].number} holds no field datasets."
            )
        expected = set(names)
        for step in self._steps[1:]:
            group = self._step_group(step)
            present = {key for key in group if isinstance(group[key], h5py.Dataset)}
            if present != expected:
                missing = sorted(expected - present)
                extra = sorted(present - expected)
                raise OutputFormatError(
                    f"{self.path}: step {step.number} does not carry the same "
                    f"fields as step {self._steps[0].number} "
                    f"(missing {missing}, unexpected {extra})."
                )
        return names

    def _check_field_shapes(self) -> None:
        expected = self.shape
        for step in self._steps:
            group = self._step_group(step)
            for name in self._field_names:
                shape = tuple(group[name].shape)
                if shape != expected:
                    raise OutputFormatError(
                        f"{self.path}: field '{name}' at step {step.number} has "
                        f"shape {shape}, but the grid is {expected}."
                    )

    # -- grid --------------------------------------------------------------

    @property
    def axis_names(self) -> list[str]:
        return list(self._axes)

    @property
    def dimension(self) -> int:
        return len(self._axes)

    @property
    def shape(self) -> tuple[int, ...]:
        """Per-axis point counts, in axis order -- the shape of every field."""
        return tuple(len(values) for values in self._axes.values())

    @property
    def axes(self) -> Mapping[str, np.ndarray]:
        return dict(self._axes)

    def coordinates(self, axis) -> np.ndarray:
        """Coordinates along `axis`, given either as a name ('y') or index (1)."""
        return self._axes[self.axis_name(axis)]

    def topology(self, axis) -> str:
        """'bounded' or 'periodic' for `axis`."""
        return self._topology[self.axis_name(axis)]

    def is_periodic(self, axis) -> bool:
        return self.topology(axis) == PERIODIC

    @property
    def periodic_axes(self) -> list[str]:
        """Names of the axes whose two ends are identified."""
        return [name for name in self._axes if self._topology[name] == PERIODIC]

    def axis_name(self, axis) -> str:
        """Normalize an axis given as a name or an index to its name."""
        if isinstance(axis, str):
            if axis not in self._axes:
                raise KeyError(
                    f"{self.path}: no axis '{axis}'; this run has {self.axis_names}."
                )
            return axis
        index = int(axis)
        if not 0 <= index < self.dimension:
            raise IndexError(
                f"{self.path}: axis index {index} is outside a "
                f"{self.dimension}D run."
            )
        return self.axis_names[index]

    def axis_index(self, axis) -> int:
        return self.axis_names.index(self.axis_name(axis))

    # -- steps -------------------------------------------------------------

    @property
    def steps(self) -> list[TimeStep]:
        return list(self._steps)

    @property
    def times(self) -> np.ndarray:
        return np.array([step.time for step in self._steps], dtype=float)

    def step_by_number(self, number: int) -> TimeStep:
        for step in self._steps:
            if step.number == number:
                return step
        raise KeyError(
            f"{self.path}: no step {number}; written steps are "
            f"{[step.number for step in self._steps]}."
        )

    def nearest_step(self, time: float) -> TimeStep:
        return self._steps[int(np.argmin(np.abs(self.times - time)))]

    # -- fields ------------------------------------------------------------

    @property
    def field_names(self) -> list[str]:
        return list(self._field_names)

    def field(self, name: str, step: TimeStep) -> np.ndarray:
        """One field sample, shaped `self.shape` (axis 0 = x, row-major)."""
        if name not in self._field_names:
            raise KeyError(
                f"{self.path}: no field '{name}'; this run wrote {self.field_names}."
            )
        return np.asarray(self._step_group(step)[name][...])

    def iter_field(self, name: str) -> Iterator[tuple[TimeStep, np.ndarray]]:
        """Walk one field over time, reading a step at a time."""
        for step in self._steps:
            yield step, self.field(name, step)

    def value_range(self, name: str) -> tuple[float, float]:
        """Min and max of a field over every written step, ignoring NaNs."""
        low, high = np.inf, -np.inf
        for _, data in self.iter_field(name):
            if np.isfinite(data).any():
                low = min(low, float(np.nanmin(data)))
                high = max(high, float(np.nanmax(data)))
        if not np.isfinite(low):
            return float("nan"), float("nan")
        return low, high

    # -- reporting ---------------------------------------------------------

    def summary(self) -> str:
        lines = [
            f"{self.path}",
            f"  dimension : {self.dimension}D, shape {self.shape} "
            f"({int(np.prod(self.shape))} points)",
        ]
        for name in self.axis_names:
            values = self._axes[name]
            spacing = float(values[1] - values[0]) if len(values) > 1 else float("nan")
            uniform = (
                len(values) < 3
                or bool(np.allclose(np.diff(values), spacing, rtol=1e-9, atol=0.0))
            )
            lines.append(
                f"  axis {name}    : {len(values)} points on "
                f"[{values[0]:.6g}, {values[-1]:.6g}], "
                + (f"h = {spacing:.6g}" if uniform else "non-uniform spacing")
                + f", {self._topology[name]}"
            )
        times = self.times
        lines.append(
            f"  steps     : {len(self._steps)} written, "
            f"numbers {self._steps[0].number}..{self._steps[-1].number}, "
            f"t in [{np.nanmin(times):.6g}, {np.nanmax(times):.6g}]"
        )
        lines.append(f"  fields    : {', '.join(self._field_names)}")
        for name in self._field_names:
            low, high = self.value_range(name)
            lines.append(f"    {name}: values in [{low:.6g}, {high:.6g}]")
        return "\n".join(lines)


def close_periodic_axis(
    coordinates: np.ndarray, data: np.ndarray, axis: int
) -> tuple[np.ndarray, np.ndarray]:
    """Re-attach the seam point a periodic axis drops.

    A periodic axis stores n unique points: the two ends are identified and the
    duplicate is not written, so a plot of the raw data leaves a visible gap of
    one cell between the last point and the first. This appends the wrapped
    point back -- coordinate ``x[-1] + h`` carrying the value at index 0 -- for
    display only.

    ``h`` is taken from the last stored interval, so this assumes the axis is
    uniform across the seam.
    """
    if len(coordinates) < 2:
        return coordinates, data
    spacing = float(coordinates[-1] - coordinates[-2])
    extended_coordinates = np.append(coordinates, coordinates[-1] + spacing)
    first = np.take(data, [0], axis=axis)
    extended_data = np.concatenate([data, first], axis=axis)
    return extended_coordinates, extended_data
