#!/usr/bin/env bash
# Build and run the Document Indexer & Plagiarism Detection Engine.
#
#   ./run.sh                 build + interactive menu
#   ./run.sh --eval          build + full evaluation report
#   ./run.sh --test          build + run all automated tests
#   ./run.sh some/folder     build + menu on your own folder
set -e
cd "$(dirname "$0")"

FOLDER="samples/students"
MODE="menu"

case "${1:-}" in
    --eval|-e)  MODE="eval" ;;
    --test|-t)  MODE="test" ;;
    "")         ;;
    *)          FOLDER="$1" ;;
esac

echo "Building..."
g++ -std=c++17 -O2 -Wall -Wextra -Isrc src/main.cpp -o plag-detect

if [ "$MODE" = "test" ]; then
    g++ -std=c++17 -O2 -Wall -Wextra -Isrc \
        -DSAMPLES_DIR="\"samples/students\"" tests/test_all.cpp -o test_all
    echo "Running tests..."
    ./test_all
elif [ "$MODE" = "eval" ]; then
    echo "Running full report on: $FOLDER"
    ./plag-detect "$FOLDER" --eval
else
    echo "Starting menu. Folder: $FOLDER"
    ./plag-detect "$FOLDER"
fi
