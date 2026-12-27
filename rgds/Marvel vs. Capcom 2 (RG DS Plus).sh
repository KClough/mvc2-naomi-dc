#!/bin/sh
# Marvel vs. Capcom 2 for BananaOS on the RG DS Plus: everything is in mvc2-rgds/ (launch.sh)
exec sh "$(cd "$(dirname "$0")" && pwd)/mvc2-rgds/launch.sh" "$@"
