#!/bin/bash

SESSION="nsb"

if tmux has-session -t "$SESSION" 2>/dev/null; then
  echo "Session '$SESSION' already exists. Attaching..."
  if [[ -n "$TMUX" ]]; then
    tmux switch-client -t "$SESSION"
  else
    tmux attach-session -t "$SESSION"
  fi
  exit 0
fi

echo "Creating session '$SESSION'..."
tmux new-session -d -s "$SESSION" -n "claude" -c "$NSB_ROOT" claude
tmux new-window -n "nsb" -c "$NSB_ROOT"

tmux select-window -t "$SESSION:claude"

if [[ -n "$TMUX" ]]; then
  tmux switch-client -t "$SESSION"
else
  tmux attach-session -t "$SESSION"
fi
