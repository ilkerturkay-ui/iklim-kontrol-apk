#!/bin/bash
# gunes.h'yi bilgisayarda derler ve calistirir (Arduino gerekmez).
set -e
cd "$(dirname "$0")"
g++ -O1 -Wall -Wextra -o /tmp/gunes_test gunes_test.cpp
/tmp/gunes_test "$@"
