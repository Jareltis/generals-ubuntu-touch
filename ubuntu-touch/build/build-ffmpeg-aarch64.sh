#!/bin/bash
# Cross-build a minimal FFmpeg for arm64: only what the game's movies need (Bink video and audio,
# plus a few common formats), shared libraries, LGPL (no --enable-gpl). Same feature set as
# scripts/build/linux/build-ffmpeg-minimal.sh.
# Output: $GGC_WORK/ffmpeg-aarch64   (GGC_WORK defaults to ~/.cache/generals-ut)
set -euo pipefail
WORK=${GGC_WORK:-$HOME/.cache/generals-ut}
prefix=${GGC_FFMPEG_PREFIX:-$WORK/ffmpeg-aarch64}
version=6.1.2
sha256=3b624649725ecdc565c903ca6643d41f33bd49239922e45c9b1442c63dca4e38
if [ -f "$prefix/lib/pkgconfig/libavcodec.pc" ]; then echo "FFmpeg already built in $prefix"; exit 0; fi
work=$WORK/ffmpeg-work
rm -rf "$work"; mkdir -p "$work"
curl -fsSL "https://ffmpeg.org/releases/ffmpeg-${version}.tar.xz" -o "$work/ffmpeg.tar.xz"
echo "${sha256}  $work/ffmpeg.tar.xz" | sha256sum -c -
tar -xf "$work/ffmpeg.tar.xz" -C "$work"
mkdir -p "$work/build" && cd "$work/build"
"$work/ffmpeg-${version}/configure" \
	--prefix="$prefix" \
	--enable-cross-compile --arch=aarch64 --target-os=linux --cross-prefix=aarch64-linux-gnu- \
	--enable-shared --disable-static \
	--enable-pic --disable-debug \
	--disable-programs --disable-doc --disable-htmlpages --disable-manpages \
	--disable-avdevice --disable-avfilter --disable-postproc --disable-network \
	--disable-everything \
	--enable-protocol=file \
	--enable-demuxer=bink,smacker,mov,avi,matroska,asf,mpegps,mpegts,ogg,wav,flv,h264,hevc,m4v \
	--enable-decoder=bink,binkaudio_dct,binkaudio_rdft,smackaud,smacker,h264,hevc,mpeg1video,mpeg2video,mpeg4,msmpeg4v1,msmpeg4v2,msmpeg4v3,wmv1,wmv2,wmv3,vc1,vp6,vp6a,vp6f,vp8,vp9,theora,flv,vorbis,aac,ac3,mp3,pcm_s16le,pcm_u8 \
	--enable-parser=h264,hevc,mpeg4video,mpegvideo,vp8,vp9,vorbis,aac,ac3 > "$work/configure.log" 2>&1 || { tail -30 "$work/configure.log"; exit 1; }
make -j"$(nproc)" > "$work/make.log" 2>&1 || { tail -40 "$work/make.log"; exit 1; }
make install > /dev/null
# keep the license next to the libraries: the click package ships it
mkdir -p "$prefix/share/licenses/ffmpeg"
cp "$work/ffmpeg-${version}/COPYING.LGPLv2.1" "$work/ffmpeg-${version}/LICENSE.md" "$prefix/share/licenses/ffmpeg/"
echo "FFmpeg ${version}: $prefix"
