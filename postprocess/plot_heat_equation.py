import argparse
import h5py
import numpy as np
import matplotlib.pyplot as plt
import os

import argparse
parser = argparse.ArgumentParser()
parser.add_argument("hdf5_filename")
parser.add_argument("--outfile", help="Name of output file to save the plot")
parser.add_argument("--y_min", type=float, help="Hard set the minimum value of the y-axis")
parser.add_argument("--y_max", type=float, help="Hard set the maximum value of the y-axis")
args = parser.parse_args()

if args.outfile is None:
    args.outfile = os.path.splitext(args.hdf5_filename)[0] + '.png'

with h5py.File(args.hdf5_filename, 'r') as f:
  vertices = np.array(f['vertices'][:])
  cell_centers = np.array(f['cell_centers'][:])
  T = np.array(f['T'][:])

with plt.xkcd():
  #plt.plot(vertices, np.zeros(len(vertices)), '.')
  #plt.plot(cell_centers, np.zeros(len(cell_centers)), '*')
  plt.plot(cell_centers, T, label='T')

#if args.y_min is not None or args.y_max is not None:
#    plt.ylim(args.y_min, args.y_max)

# Get the current y-axis limits
y_min, y_max = plt.ylim()

# Set y-axis limits if specified
if args.y_min is not None:
    y_min = args.y_min
if args.y_max is not None:
    y_max = args.y_max

# Set y-axis limits
plt.ylim(y_min, y_max)

plt.legend()

plt.savefig(args.outfile)
#plt.show()
