# Third-party components of the Ubuntu Touch build

The port itself is licensed under the GNU GPL v3 or later with the additional terms of Electronic
Arts (see `LICENSE.md` in the repository root). The phone build also contains the components below.
The click package ships their license texts in its `licenses` folder.

| Component | Version | License | Linked | Source |
|---|---|---|---|---|
| SDL | 3.4.2 | zlib | shared (`libSDL3.so.0`) | https://github.com/libsdl-org/SDL/releases/tag/release-3.4.2 |
| OpenAL Soft | 1.24.2 | LGPL 2.0 or later | shared (`libopenal.so.1`) | https://github.com/kcat/openal-soft/releases/tag/1.24.2 |
| FFmpeg (avcodec, avformat, avutil, swscale) | 6.1.2, minimal LGPL build, see `build/build-ffmpeg-aarch64.sh` | LGPL 2.1 or later | shared | https://ffmpeg.org/releases/ffmpeg-6.1.2.tar.xz |
| bgfx, bx, bimg (via bgfx.cmake) | bgfx.cmake revision pinned in `cmake/bgfx.cmake` | BSD 2-Clause (bgfx.cmake: CC0) | static | https://github.com/bkaradzic/bgfx.cmake |
| GameMath | revision pinned in `cmake/gamemath.cmake` | BSD 2-Clause (FreeBSD msun) and FDLIBM notice, see its `LICENSE.md` | static | https://github.com/TheSuperHackers/GameMath |
| GameSpy SDK | revision pinned in `cmake/gamespy.cmake` | BSD 3-Clause | static | https://github.com/TheSuperHackers/GamespySDK |
| LZHL | 1.0, revision pinned in `cmake/lzhl.cmake` | "as is" notice by Sergey Ignatchenko (1998) in its sources | static | https://github.com/TheSuperHackers/lzhl-1.0 |
| stb | revision pinned in `cmake/stb.cmake` | MIT or public domain | static | https://github.com/TheSuperHackers/stb |

The shared libraries in the package can be replaced by other builds of the same libraries (for
example newer versions of FFmpeg or OpenAL Soft): put them in the package's `libs` folder.
