import argparse
import os
import h5py
import matplotlib.pyplot as plt

parser = argparse.ArgumentParser(
    description="Plot 1D fields from a Numerical-Sandbox HDF5 file."
)
parser.add_argument("hdf5_filename")
parser.add_argument(
    "--overlay",
    action="store_true",
    help="Plot all fields on a single axes with a legend.",
)
parser.add_argument(
    "--save",
    action="store_true",
    help="Also save PNG(s) next to the input file.",
)
args = parser.parse_args()

fields = {}
with h5py.File(args.hdf5_filename, "r") as f:
    def collect(name, obj):
        if isinstance(obj, h5py.Dataset) and obj.ndim == 1:
            fields[name] = obj[:]
    f.visititems(collect)

if not fields:
    raise SystemExit(f"No 1D datasets found in {args.hdf5_filename}")

base, _ = os.path.splitext(args.hdf5_filename)

if args.overlay:
    fig, ax = plt.subplots()
    for name, data in fields.items():
        ax.plot(data, label=name)
    ax.set_xlabel("index")
    ax.set_ylabel("value")
    ax.legend()
    ax.set_title(os.path.basename(args.hdf5_filename))
    if args.save:
        fig.savefig(f"{base}.png")
else:
    for name, data in fields.items():
        fig, ax = plt.subplots()
        ax.plot(data)
        ax.set_xlabel("index")
        ax.set_ylabel("value")
        ax.set_title(name)
        if args.save:
            safe = name.replace("/", "_")
            fig.savefig(f"{base}_{safe}.png")

plt.show()
