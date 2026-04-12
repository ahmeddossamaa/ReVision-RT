#!/bin/bash
set -e

ORT_VERSION="1.16.3"
ORT_FILE="onnxruntime-linux-x64-${ORT_VERSION}.tgz"
ORT_URL="https://github.com/microsoft/onnxruntime/releases/download/v${ORT_VERSION}/${ORT_FILE}"

mkdir -p libs
cd libs

if [ -d "onnxruntime-linux-x64-${ORT_VERSION}" ]; then
    echo "ONNX Runtime already exists."
else
    echo "Downloading ONNX Runtime ${ORT_VERSION}..."
    wget ${ORT_URL}
    
    echo "Extracting..."
    tar -xzvf ${ORT_FILE}
    rm ${ORT_FILE}
fi

# Create a generic symlink for easier CMake configuration
ln -sfn "onnxruntime-linux-x64-${ORT_VERSION}" onnxruntime

echo "ONNX Runtime setup complete in libs/onnxruntime"
