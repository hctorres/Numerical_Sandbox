#!/bin/bash

set -e
set -u
#set -x

#min_val=Infinity
#max_val=-Infinity
#for file in ${NSB_DIR}/build/examples/heat_equation*.hdf5; do
#  current_min=$(h5dump -d /T "$file" | grep -oP '\d+(\.\d+)?' | sort -n | head -1)
#  current_max=$(h5dump -d /T "$file" | grep -oP '\d+(\.\d+)?' | sort -nr | head -1)
#  
#  if (( $(echo "$current_min < $min_val" | bc -l) )); then
#    min_val=$current_min
#  fi
#  
#  if (( $(echo "$current_max > $max_val" | bc -l) )); then
#    max_val=$current_max
#  fi
#done

for file in ${NSB_DIR}/build/examples/heat_equation_*.h5; do
  python "${NSB_DIR}"/postprocess/plot_heat_equation.py "$file" --y_min 0 --y_max 1
done

# Create a movie from all the PNG files
ffmpeg -framerate 25 -pattern_type glob -i ${NSB_DIR}/build/examples/'heat_equation_*.png' -y -vcodec libx264 -crf 22 video.mp4
