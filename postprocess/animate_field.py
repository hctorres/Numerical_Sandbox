import argparse
import os

import h5py
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation

parser = argparse.ArgumentParser(
    description="Animate time-dependent 1D field data from a Numerical-Sandbox HDF5 file."
)
parser.add_argument("hdf5_filename")
parser.add_argument(
    "--interval",
    type=int,
    default=100,
    help="Delay between frames in milliseconds (default: 100).",
)
parser.add_argument(
    "--save",
    type=str,
    default=None,
    metavar="FILE",
    help="Save animation to file (e.g. output.gif or output.mp4).",
)
args = parser.parse_args()

with h5py.File(args.hdf5_filename, "r") as f:
    x = f["grid/x"][:]

    ts_group = f["time_step"]
    step_keys = sorted(ts_group.keys(), key=int)

    # Find field dataset names from the first time step
    first = ts_group[step_keys[0]]
    field_names = [k for k in first.keys() if isinstance(first[k], h5py.Dataset)]

    frames = []
    for key in step_keys:
        grp = ts_group[key]
        t = grp.attrs["time"]
        data = {name: grp[name][:] for name in field_names}
        frames.append((int(key), t, data))

fig, ax = plt.subplots()
lines = {}
for name in field_names:
    (line,) = ax.plot(x, frames[0][2][name], label=name)
    lines[name] = line

ax.set_xlabel("x")
ax.set_ylabel("value")
if len(field_names) > 1:
    ax.legend()

# Fix y-axis limits across all frames to prevent jitter
all_vals = [v for _, _, data in frames for name in field_names for v in data[name]]
y_min, y_max = min(all_vals), max(all_vals)
margin = 0.05 * (y_max - y_min) if y_max > y_min else 0.5
ax.set_ylim(y_min - margin, y_max + margin)

title = ax.set_title("")


def update(frame_idx):
    step, t, data = frames[frame_idx]
    for name, line in lines.items():
        line.set_ydata(data[name])
    title.set_text(f"step {step}  t = {t:.4f}")
    return list(lines.values()) + [title]


anim = FuncAnimation(
    fig, update, frames=len(frames), interval=args.interval, blit=True
)

if args.save:
    anim.save(args.save)
    print(f"Saved animation to {args.save}")

plt.show()
