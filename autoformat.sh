#! /bin/bash

if [ ! -d "$NSB_DIR" ]; then
  echo "$NSB_DIR does not exist."
  exit 1
fi
 
find ${NSB_DIR}/src/ -iname '*.h' -o -iname '*.cc' | xargs clang-format -style=file:${NSB_DIR}/.clang-format -i --verbose
