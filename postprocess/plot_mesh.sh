#! /bin/bash

if [ ! -d "$NSB_DIR" ]; then
  echo "$NSB_DIR does not exist."
  exit 1
fi

python ${NSB_DIR}/postprocess/plot_mesh.py ${NSB_DIR}/build/examples/0_case.h5
