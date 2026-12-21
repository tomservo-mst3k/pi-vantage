# TKO Tommy - an original boxing game for 1943 hardware
# Copyright (C) 2026 TomServo
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

"""Graphics encoder for Capcom 1943 hardware, the exact reverse of
pi-VAntAGE's decoder (video.c with the layouts in 1943brd.h):

  pixel (x, y) of element n, plane p is bit
      (xoff[x] & 7) + (planeoff[p] & 7)
  of byte
      n * step + (planeoff[p] >> 3) + yoff[y] + (xoff[x] >> 3)

where yoff is in bytes.  Elements are given as rows of pixel values
img[y][x] in the decoder's own x/y; screen orientation is handled by the
callers (see screen_* helpers), checked on the emulator.
"""


def _rng(a, n):
    return [a + i for i in range(n)]


class Layout:
    def __init__(self, w, h, total, planeoffs, xoffs, yoffs, step, romsize):
        self.w, self.h, self.total = w, h, total
        self.planeoffs, self.xoffs, self.yoffs = planeoffs, xoffs, yoffs
        self.step, self.romsize = step, romsize

    def encode(self, elements):
        """elements: {index: img} with img[y][x] in 0..(2**planes - 1)"""
        rom = bytearray(self.romsize)
        for n, img in elements.items():
            assert 0 <= n < self.total, n
            assert len(img) == self.h and all(len(r) == self.w for r in img), (n, len(img))
            base = n * self.step
            for p, po in enumerate(self.planeoffs):
                for y in range(self.h):
                    row = img[y]
                    for x in range(self.w):
                        if (row[x] >> p) & 1:
                            b = base + (po >> 3) + self.yoffs[y] + (self.xoffs[x] >> 3)
                            rom[b] |= 1 << ((self.xoffs[x] & 7) + (po & 7))
        return rom


# characters: 2048 of 8x8, 2 bits (ROM 04, 0x8000)
CHARS = Layout(8, 8, 2048, [4, 0], [8, 9, 10, 11, 0, 1, 2, 3],
               [14, 12, 10, 8, 6, 4, 2, 0], 16, 0x8000)

# sprites: 2048 of 16x16, 4 bits (ROMs 06-13, 0x40000)
SPRITES = Layout(16, 16, 2048, [4, 0, 2048 * 64 * 8 + 4, 2048 * 64 * 8],
                 _rng(33 * 8, 4) + _rng(32 * 8, 4) + _rng(8, 4) + _rng(0, 4),
                 [i * 2 for i in range(15, -1, -1)], 64, 0x40000)

_TX = (_rng(193 * 8, 4) + _rng(192 * 8, 4) + _rng(129 * 8, 4) + _rng(128 * 8, 4) +
       _rng(65 * 8, 4) + _rng(64 * 8, 4) + _rng(8, 4) + _rng(0, 4))
_TY = [i * 2 for i in range(32)]

# background tiles: 128 of 32x32, 4 bits (ROMs 24-25, 0x10000)
BGTILES = Layout(32, 32, 128, [4, 0, 128 * 256 * 8 + 4, 128 * 256 * 8], _TX, _TY, 256, 0x10000)

# foreground tiles: 512 of 32x32, 4 bits (ROMs 15-22, 0x40000)
FGTILES = Layout(32, 32, 512, [4, 0, 512 * 256 * 8 + 4, 512 * 256 * 8], _TX, _TY, 256, 0x40000)


def split(rom, size):
    return [bytes(rom[i:i + size]) for i in range(0, len(rom), size)]
