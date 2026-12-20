#!/bin/sh
# Small helper program for testing: prints each argument on its own line
for argument in "$@"; do
    echo "argument: $argument"
done
