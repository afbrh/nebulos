#!/bin/bash
# Fills ios/App/ShipData (bundled into the app, never committed):
#   oot/  soh.o2r (game-independent assets) + the extractor files that turn your own ROM into oot.o2r on the first start
#   mm/   2ship.o2r + the extractor files for Majora's Mask (mm.o2r)
set -e
cd "$(dirname "$0")"
SRC=../../shipwright-src
TS=../../twoship-src
DEST=../ios/App/ShipData
rm -rf $DEST; mkdir -p $DEST/oot $DEST/mm
cp $SRC/soh.o2r $DEST/oot/soh.o2r
cp -R $SRC/build-mac/soh/assets $DEST/oot/assets
rm -rf $DEST/oot/assets/symbols
cp $TS/2ship.o2r $DEST/mm/2ship.o2r
mkdir -p $DEST/mm/assets
cp -R $TS/mm/assets/extractor $DEST/mm/assets/extractor
cp -R $TS/mm/assets/xml $DEST/mm/assets/xml
mkdir -p $DEST/mm/assets/extractor/symbols
cp $TS/OTRExporter/CFG/ActorList_MM.txt $TS/OTRExporter/CFG/ObjectList_MM.txt $TS/OTRExporter/CFG/SymbolMap_MM.txt $DEST/mm/assets/extractor/symbols/
du -sh $DEST/*
