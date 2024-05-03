import argparse
import h5py
import numpy as np
import matplotlib.pyplot as plt

import argparse
parser = argparse.ArgumentParser()
parser.add_argument("filename")
args = parser.parse_args()

with h5py.File(args.filename, 'r') as f:
  vertices = np.array(f['vertices'][:])
  cell_centers = np.array(f['cell_centers'][:])
  test_values = np.array(f['test_value'][:])

with plt.xkcd():
  plt.plot(vertices, np.zeros(len(vertices)), '.')
  plt.plot(cell_centers, np.zeros(len(cell_centers)), '*')
  plt.plot(cell_centers, test_values)

plt.show()