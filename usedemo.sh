#!/bin/bash

DEMO_NAME=$1
if [ -z "$DEMO_NAME" ]; then
    printf "Usage: $0 <demo_name>\t\t--- Switch source code to a demo\n"
    printf "       $0 list\t\t--- List all available demos\n"
    exit -1
fi

if [ "$1" == "list" ]; then
    dirs=$(ls examples/)
    for dirpath in ${dirs[@]}
    do
        printf "  $0 $dirpath\n"
    done
    exit 0
fi

DEMO_DIR=./examples/$DEMO_NAME
if [ ! -d "$DEMO_DIR" ]; then
    echo "$DEMO_DIR is not a dir"
    exit -1
fi

rm -fv source/*.h
rm -fv source/*.c
rm -fv source/README.md

cp -fv $DEMO_DIR/*.h        source/
cp -fv $DEMO_DIR/*.c        source/
cp -fv $DEMO_DIR/README.md  source/

echo "----------"
echo " ALL DONE"
echo "----------"
