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
 * Decompress option-matrix fuzzer.
 *
 * The input is a 4-byte option header followed by an image (JP2/J2K/MJ2).
 * The header drives the decompress parameter surface that no other fuzzer
 * exercises: partial (windowed) decompress, reduced-resolution windows,
 * single-tile decompress with a tile index, and the header-driven
 * post-processing switches force_rgb / apply_palette / upsample plus the
 * inline thread count. The seed corpus pairs each option combination with
 * real codestreams (tiled, HT-coded, palette, subsampled, sycc) from
 * grok-test-data.
 *
 * Dark code this exercises (20261214 reports): CodeStreamDecompress.cpp
 * (2011 dark @ 32.7 %), TileProcessor / tile-window paths, GrkImage.cpp/h
 * post-processing (2234 combined dark), PacketIter.cpp.
 */

#include <algorithm>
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
  if(len < 8)
    return 0;

  uint8_t b0 = buf[0];
  uint8_t b1 = buf[1];
  uint8_t b2 = buf[2];
  uint8_t b3 = buf[3];
  const uint8_t* image = buf + 4;
  size_t imageLen = len - 4;

  grk_header_info headerInfo = {};
  grk_decompress_parameters parameters = {};

  /* window on a 1024-wide reference grid; swap so the window is valid but
   * still let inverted windows through sometimes (the API must reject them
   * cleanly rather than misbehave) */
  parameters.dw_x0 = (b0 & 0x0F) * 64;
  parameters.dw_x1 = 1024 - ((b0 >> 4) & 0x0F) * 64;
  parameters.dw_y0 = (b1 & 0x0F) * 64;
  parameters.dw_y1 = 1024 - ((b1 >> 4) & 0x0F) * 64;
  if(parameters.dw_x1 <= parameters.dw_x0)
    std::swap(parameters.dw_x0, parameters.dw_x1);
  if(parameters.dw_y1 <= parameters.dw_y0)
    std::swap(parameters.dw_y0, parameters.dw_y1);
  parameters.dw_reduced = (b2 & 0x01) != 0;
  parameters.single_tile_decompress = (b2 & 0x02) != 0;
  parameters.tile_index = (uint16_t)(b3 & 0x3F);
  parameters.num_threads = ((b3 >> 6) & 0x03) + 1;

  /* client-set header switches (must be set before read_header) */
  headerInfo.force_rgb = (b2 & 0x04) != 0;
  headerInfo.apply_palette = (b2 & 0x08) != 0;
  headerInfo.upsample = (b2 & 0x10) != 0;

  grk_object* codec = nullptr;
  grk_stream_params stream_params = {};
  stream_params.buf = const_cast<uint8_t*>(image);
  stream_params.buf_len = imageLen;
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
