#!/bin/bash
# Build without installing anything except Docker.
cd "$(dirname "$0")"
docker build -t 3dash-ds-build . && docker run --rm -v "$PWD":/src 3dash-ds-build
