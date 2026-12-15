#!/bin/bash

set -e

if [ "$OUT" == "" ]; then
    echo "OUT env var not defined"
    exit 1
fi


CONF_DIR=$SRC/grok-data/input/conformance
NR_DIR=$SRC/grok-data/input/nonregression
MJ2_DIR=$SRC/grok-data/input/mj2

rm -f $OUT/grk_decompress_fuzzer_seed_corpus.zip $OUT/grk_decompress_mercury_fuzzer_seed_corpus.zip
zip $OUT/grk_decompress_fuzzer_seed_corpus.zip $CONF_DIR/*.jp2 $CONF_DIR/*.j2k $NR_DIR/*.jp2 $NR_DIR/*.j2k
cp $OUT/grk_decompress_fuzzer_seed_corpus.zip $OUT/grk_decompress_mercury_fuzzer_seed_corpus.zip

# Motion JPEG 2000 container seeds (structurally valid files with embedded
# codestreams from the conformance and nonregression sets)
if [ -d "$MJ2_DIR" ]; then
    rm -f $OUT/grk_mj2_fuzzer_seed_corpus.zip
    zip $OUT/grk_mj2_fuzzer_seed_corpus.zip $MJ2_DIR/*.mj2
    cp $(dirname $0)/grk_mj2_fuzzer.dict $OUT/grk_mj2_fuzzer.dict
fi

