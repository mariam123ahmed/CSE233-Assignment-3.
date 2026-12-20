#!/bin/bash
#
# demo_session.sh
#
# Replays a list of commands into minishell running on a pseudo-terminal,
# so the shell behaves exactly as if a person were typing: the prompt is
# shown and every typed line is echoed. Used to record the transcripts in
# logs/ and the screenshots.
#
# Usage:  bash tests/demo_session.sh tests/demo/02_basic_commands.txt
#
# A line containing only <CTRL-D> sends end-of-file (Ctrl-D).
# A line such as <WAIT 3> pauses for 3 seconds before the next command.
# Requires the "script" command (package util-linux).

cd "$(dirname "$0")/.." || exit 1
command_file="$1"

if [ ! -f "$command_file" ]; then
    echo "usage: bash tests/demo_session.sh COMMAND_FILE"
    exit 1
fi

{
    sleep 1.5
    while IFS= read -r line; do
        if [ "$line" == "<CTRL-D>" ]; then
            printf "\004"
        elif [[ "$line" =~ ^\<WAIT\ ([0-9]+)\>$ ]]; then
            sleep "${BASH_REMATCH[1]}"
            continue
        else
            printf '%s\n' "$line"
        fi
        sleep 0.8
    done < "$command_file"
    sleep 0.5
} | script -qfec ./minishell /dev/null
