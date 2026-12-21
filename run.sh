#!/bin/bash
# Uso no Windows (Git Bash): ./run.sh art|pc|nro|win
IMG=cais-build; [ "$1" = win ] && IMG=cais-win
MSYS_NO_PATHCONV=1 docker run --rm -v "$(cd "$(dirname "$0")" && pwd -W 2>/dev/null || pwd):/w" -w /w $IMG bash build.sh "$1"
