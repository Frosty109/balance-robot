#!/bin/sh
# Runs once inside a new container: points Claude's project memory at the copy shared with the host.
set -eu

readonly SHARED_MEMORY=/run/balance-car-memory

# Claude names a project's folder after its path, with every slash turned into a dash.
project_slug=$(pwd | tr '/' '-')
project_dir="$CLAUDE_CONFIG_DIR/projects/$project_slug"

if [ ! -d "$SHARED_MEMORY" ]; then
    echo "container-init: $SHARED_MEMORY is not mounted; memory stays inside the container"
    exit 0
fi

mkdir -p "$project_dir"
if [ -L "$project_dir/memory" ]; then
    echo "container-init: memory link already in place"
elif [ -e "$project_dir/memory" ]; then
    echo "container-init: $project_dir/memory exists and is not a link; left alone"
else
    ln -s "$SHARED_MEMORY" "$project_dir/memory"
    echo "container-init: memory linked to the host copy"
fi
