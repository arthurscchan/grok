/*
 *    Copyright (C) 2016-2026 Grok Image Compression Inc.
 *
 *    This source code is free software: you can redistribute it and/or  modify
 *    it under the terms of the GNU Affero General Public License, version 3,
 *    as published by the Free Software Foundation.
 *
 *    This source code is distributed in the hope that it will be useful,
 *    but WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *    GNU Affero General Public License for more details.
 *
 *    You should have received a copy of the GNU Affero General Public License
 *    along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

/*
 * Motion JPEG 2000 container fuzzer.
 *
 * Drives the ISO-BMFF/MJ2 box readers (FileFormatMJ2Decompress) through the
 * same buffer-based decompress API as grk_decompress_fuzzer: the format is
 * auto-detected from the 12-byte signature plus the ftyp major brand, so
 * inputs whose brand starts with "mj" exercise the MJ2 track/sample machinery
 * (mvhd/tkhd/mdhd/hdlr/vmhd/dref/stsd/stts/stsc/stsz/stco + per-sample j2k
 * decompression), while everything else falls through to the JP2/J2K readers.
 * The dedicated seed corpus (input/mj2 in grok-test-data) provides
 * structurally valid MJ2 files that mutation alone would not produce.
 */

#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "grok.h"

extern "C" int LLVMFuzzerInitialize(int* argc, char*** argv);
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* buf, size_t len);
struct Initializer
{
  Initializer()
  {
    grk_initialize(nullptr, 0, nullptr);
  }
};
int LLVMFuzzerInitialize(int* argc, char*** argv)
{
  static Initializer init;
  return 0;
}
int LLVMFuzzerTestOneInput(const uint8_t* buf, size_t len)
{
  grk_header_info headerInfo = {};
  grk_decompress_parameters parameters = {};
  // bound the decoded area so a huge declared canvas cannot OOM the fuzzer
  parameters.dw_x1 = 1024;
  parameters.dw_y1 = 1024;
  grk_object* codec = nullptr;
  grk_stream_params stream_params = {};
  stream_params.buf = const_cast<uint8_t*>(buf);
  stream_params.buf_len = len;
  codec = grk_decompress_init(&stream_params, &parameters);
  if(!codec)
    goto cleanup;
  if(!grk_decompress_read_header(codec, &headerInfo))
    goto cleanup;
  if(!grk_decompress(codec, nullptr))
    goto cleanup;
cleanup:
  grk_object_unref(codec);

  return 0;
}
