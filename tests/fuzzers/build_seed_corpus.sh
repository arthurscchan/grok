#!/bin/bash

set -e

if [ "$OUT" == "" ]; then
    echo "OUT env var not defined"
    exit 1
fi


CONF_DIR=$SRC/grok-data/input/conformance
NR_DIR=$SRC/grok-data/input/nonregression

rm -f $OUT/grk_decompress_fuzzer_seed_corpus.zip $OUT/grk_decompress_mercury_fuzzer_seed_corpus.zip
zip $OUT/grk_decompress_fuzzer_seed_corpus.zip $CONF_DIR/*.jp2 $CONF_DIR/*.j2k $NR_DIR/*.jp2 $NR_DIR/*.j2k
cp $OUT/grk_decompress_fuzzer_seed_corpus.zip $OUT/grk_decompress_mercury_fuzzer_seed_corpus.zip

# Decompress option-matrix seeds: 4-byte option header + real image,
# curated in grok-test-data input/fuzz/decompress-options
OPT_DIR=$SRC/grok-data/input/fuzz/decompress-options
if [ -d "$OPT_DIR" ]; then
    rm -f $OUT/grk_decompress_options_fuzzer_seed_corpus.zip
    zip $OUT/grk_decompress_options_fuzzer_seed_corpus.zip $OPT_DIR/*.bin
    cp $(dirname $0)/grk_decompress_options_fuzzer.dict $OUT/grk_decompress_options_fuzzer.dict
fi

