#! /bin/bash

if [ ! -d "$NSB_DIR" ]; then
  echo "NSB_DIR does not exist."
  exit 1
fi

if [[ -z "${CXX}" ]]; then
  echo "CXX is not set."
  exit 1
fi
 
#cmake -S ${NSB_DIR}/src -B ${NSB_DIR}/build

cmake -D CMAKE_CXX_COMPILER=${CXX} -S ${NSB_DIR}/src -B ${NSB_DIR}/build
