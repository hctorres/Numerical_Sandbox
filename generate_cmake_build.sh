#! /bin/bash

if [ ! -d "$NSB_DIR" ]; then
  echo "$NSB_DIR does not exist."
  exit 1
fi
 
cmake -S ${NSB_DIR}/src -B ${NSB_DIR}/build