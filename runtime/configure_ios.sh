#!/bin/bash

if [[ "$OSTYPE" == "darwin"* ]]; then
    BUILD_DIR="build/ios"
    PLATFORM="iOS"
else
    echo "Unsupported platform: $OSTYPE"
    exit 1
fi

mkdir -p $BUILD_DIR
cd $BUILD_DIR

echo "Configuring for $PLATFORM..."
cmake -S ../.. -B . -G Xcode -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=16.0

echo "Complete! Xcode project is located in $BUILD_DIR"