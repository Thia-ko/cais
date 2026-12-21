#!/bin/bash
# Uso no Windows (Git Bash): ./run.sh art|pc|nro
MSYS_NO_PATHCONV=1 docker run --rm -v "$(cd "$(dirname "$0")" && pwd -W 2>/dev/null || pwd):/w" -w /w cais-build bash build.sh "$1"
