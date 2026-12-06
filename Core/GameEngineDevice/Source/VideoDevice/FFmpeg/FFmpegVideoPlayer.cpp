/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 TheSuperHackers
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

////////////////////////////////////////////////////////////////////////////////
//																																						//
//  (c) 2001-2003 Electronic Arts Inc.																				//
//																																						//
////////////////////////////////////////////////////////////////////////////////

//////// FFmpegVideoPlayer.cpp ///////////////////////////
// Stephan Vedder, April 2025
/////////////////////////////////////////////////

//----------------------------------------------------------------------------
//         Includes
//----------------------------------------------------------------------------

#include "Lib/BaseType.h"
#include "VideoDevice/FFmpeg/FFmpegVideoPlayer.h"
#include "Common/AudioAffect.h"
#include "Common/GameAudio.h"
#include "Common/GameMemory.h"
#include "Common/GlobalData.h"
#include "Common/Registry.h"
#include "Common/FileSystem.h"

#include "VideoDevice/FFmpeg/FFmpegFile.h"

extern "C" {
	#include <libavcodec/avcodec.h>
	#include <libswscale/swscale.h>
}

#ifdef RTS_HAS_OPENAL
#include "OpenALAudioDevice/OpenALAudioManager.h"
#include "OpenALAudioDevice/OpenALAudioStream.h"
#endif

#include <chrono>

#include "WW3D2/GgcStartupTrace.h"

//----------------------------------------------------------------------------
//         Externals
//----------------------------------------------------------------------------



//----------------------------------------------------------------------------
//         Defines
//----------------------------------------------------------------------------
#define VIDEO_LANG_PATH_FORMAT "Data/%s/Movies/%s.%s"
#define VIDEO_PATH	"Data\\Movies"
#define VIDEO_EXT		"bik"



//----------------------------------------------------------------------------
//         Private Types
//----------------------------------------------------------------------------



//----------------------------------------------------------------------------
//         Private Data
//----------------------------------------------------------------------------



//----------------------------------------------------------------------------
//         Public Data
//----------------------------------------------------------------------------



//----------------------------------------------------------------------------
//         Private Prototypes
//----------------------------------------------------------------------------



//----------------------------------------------------------------------------
//         Private Functions
//----------------------------------------------------------------------------

namespace
{
	// TheSuperHackers @bugfix ubuntu-touch 06/12/2026 Movie timing runs on the monotonic clock: the
	// wall clock can jump (time synchronization), and a movie would then freeze or race.
	UnsignedInt64 MovieNowMs()
	{
		return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	}

	// Before its clock starts, a movie waits until its first picture has been drawn and the game has
	// then gone through this many frames, the last of them at a normal pace. With a render thread a
	// frame is drawn while the game prepares the next one, so the cost of drawing the first picture
	// (the driver finishing its shaders) shows up two frames after it was handed over.
	const Int kMovieSettleChecks = 3;
	const UnsignedInt64 kMovieSmoothFrameMs = 100;
	// ... but not longer than this, for a game that never runs at a normal pace (software rendering)
	const Int kMovieMaxWaitChecks = 12;
	const UnsignedInt64 kMovieMaxWaitMs = 5000;

	// A clock check this long after the previous one means the game stood still in between.
	const UnsignedInt64 kMovieStallMs = 200;
	const UnsignedInt64 kMovieNormalFrameMs = 34;
}


//----------------------------------------------------------------------------
//         Public Functions
//----------------------------------------------------------------------------


//============================================================================
// FFmpegVideoPlayer::FFmpegVideoPlayer
//============================================================================

FFmpegVideoPlayer::FFmpegVideoPlayer()
{

}

//============================================================================
// FFmpegVideoPlayer::~FFmpegVideoPlayer
//============================================================================

FFmpegVideoPlayer::~FFmpegVideoPlayer()
{
	deinit();
}

//============================================================================
// FFmpegVideoPlayer::init
//============================================================================

void	FFmpegVideoPlayer::init()
{
	// Need to load the stuff from the ini file.
	VideoPlayer::init();

	initializeBinkWithMiles();
}

//============================================================================
// FFmpegVideoPlayer::deinit
//============================================================================

void FFmpegVideoPlayer::deinit()
{
	TheAudio->releaseHandleForBink();
	VideoPlayer::deinit();
}

//============================================================================
// FFmpegVideoPlayer::reset
//============================================================================

void	FFmpegVideoPlayer::reset()
{
	VideoPlayer::reset();
}

//============================================================================
// FFmpegVideoPlayer::update
//============================================================================

void	FFmpegVideoPlayer::update()
{
	VideoPlayer::update();

}

//============================================================================
// FFmpegVideoPlayer::loseFocus
//============================================================================

void	FFmpegVideoPlayer::loseFocus()
{
	VideoPlayer::loseFocus();
}

//============================================================================
// FFmpegVideoPlayer::regainFocus
//============================================================================

void	FFmpegVideoPlayer::regainFocus()
{
	VideoPlayer::regainFocus();
}

//============================================================================
// FFmpegVideoPlayer::createStream
//============================================================================

VideoStreamInterface* FFmpegVideoPlayer::createStream( File* file )
{

	if ( file == nullptr )
	{
		return nullptr;
	}

	FFmpegFile* ffmpegHandle = NEW FFmpegFile();
	if(!ffmpegHandle->open(file))
	{
		delete ffmpegHandle;
		return nullptr;
	}

	FFmpegVideoStream *stream = NEW FFmpegVideoStream(ffmpegHandle);

	if ( stream )
	{

		stream->m_next = m_firstStream;
		stream->m_player = this;
		m_firstStream = stream;
	}

	return stream;
}

//============================================================================
// FFmpegVideoPlayer::open
//============================================================================

VideoStreamInterface*	FFmpegVideoPlayer::open( AsciiString movieTitle )
{
	VideoStreamInterface*	stream = nullptr;

	const Video* pVideo = getVideo(movieTitle);
	GgcStartupTrace::Log("movie: open %s", movieTitle.str());
	if (pVideo) {
		DEBUG_LOG(("FFmpegVideoPlayer::createStream() - About to open bink file"));

		if (TheGlobalData->m_modDir.isNotEmpty())
		{
			char filePath[ _MAX_PATH ];
			snprintf( filePath, ARRAY_SIZE(filePath), "%s%s\\%s.%s", TheGlobalData->m_modDir.str(), VIDEO_PATH, pVideo->m_filename.str(), VIDEO_EXT );
			File* file =  TheFileSystem->openFile(filePath);
			DEBUG_ASSERTLOG(!file, ("opened bink file %s", filePath));
			if (file)
			{
				return createStream( file );
			}
		}

		char localizedFilePath[ _MAX_PATH ];
		snprintf( localizedFilePath, ARRAY_SIZE(localizedFilePath), VIDEO_LANG_PATH_FORMAT, GetRegistryLanguage().str(), pVideo->m_filename.str(), VIDEO_EXT );
		File* file =  TheFileSystem->openFile(localizedFilePath);
		DEBUG_ASSERTLOG(!file, ("opened localized bink file %s", localizedFilePath));
		if (!file)
		{
			char filePath[ _MAX_PATH ];
			snprintf( filePath, ARRAY_SIZE(filePath), "%s\\%s.%s", VIDEO_PATH, pVideo->m_filename.str(), VIDEO_EXT );
			file = TheFileSystem->openFile(filePath);
			DEBUG_ASSERTLOG(!file, ("opened bink file %s", filePath));
		}

		DEBUG_LOG(("FFmpegVideoPlayer::createStream() - About to create stream"));
		stream = createStream( file );
	}

	return stream;
}

//============================================================================
// FFmpegVideoPlayer::load
//============================================================================

VideoStreamInterface*	FFmpegVideoPlayer::load( AsciiString movieTitle )
{
	return open(movieTitle); // load() used to have the same body as open(), so I'm combining them.  Munkee.
}

//============================================================================
//============================================================================
void FFmpegVideoPlayer::notifyVideoPlayerOfNewProvider( Bool nowHasValid )
{
	if (!nowHasValid) {
		TheAudio->releaseHandleForBink();
		//BinkSetSoundTrack(0, 0);
	} else {
		initializeBinkWithMiles();
	}
}

//============================================================================
//============================================================================
void FFmpegVideoPlayer::initializeBinkWithMiles()
{
	Int retVal = 0;
	void *driver = TheAudio->getHandleForBink();

	if ( driver )
	{
		//retVal = BinkSoundUseDirectSound(driver);
	}
	if( !driver || retVal == 0)
	{
		//BinkSetSoundTrack ( 0,0 );
	}
}

//============================================================================
// FFmpegVideoStream::FFmpegVideoStream
//============================================================================

FFmpegVideoStream::FFmpegVideoStream(FFmpegFile* file)
: m_ffmpegFile(file)
{
	m_ffmpegFile->setFrameCallback(onFrame);
	m_ffmpegFile->setUserData(this);

#ifdef RTS_USE_OPENAL
	// Release the audio handle if it's already in use
	OpenALAudioStream* audioStream = (OpenALAudioStream*)TheAudio->getHandleForBink();
	audioStream->reset();

	// TheSuperHackers @bugfix bobtista 01/07/2026 Apply speech volume to movie audio; the Bink port left this unset so videos ignored the volume sliders.
	audioStream->setVolume(TheAudio->getVolume(AudioAffect_Speech));

	// TheSuperHackers @bugfix ubuntu-touch 06/12/2026 The decoded sound waits for the first picture,
	// see isFrameReady.
	audioStream->setHold(true);
#endif

	// Decode until we have our first video frame
	while (m_good && m_gotFrame == false)
		m_good = m_ffmpegFile->decodePacket();

	m_openedMs = MovieNowMs();
	m_startTime = m_openedMs;
	m_lastCheckMs = m_openedMs;
	GgcStartupTrace::Log("movie: first frame decoded (%dx%d, %d frames, %.1f ms per frame)",
		m_ffmpegFile->getWidth(), m_ffmpegFile->getHeight(), m_ffmpegFile->getNumFrames(), (double)m_ffmpegFile->getFrameTime());
}

//============================================================================
// FFmpegVideoStream::startClock
//============================================================================

void FFmpegVideoStream::startClock(UnsignedInt64 now)
{
	m_clockStarted = TRUE;

	// The picture on the screen is the one before the current frame: it is the one at "now".
	const Int shown = (frameIndex() > 0) ? frameIndex() - 1 : 0;
	m_startTime = now - (UnsignedInt64)(m_ffmpegFile->getFrameTime() * shown);

#ifdef RTS_USE_OPENAL
	OpenALAudioStream* audioStream = (OpenALAudioStream*)TheAudio->getHandleForBink();
	audioStream->setHold(false);
	audioStream->play();
#endif
	GgcStartupTrace::Log("movie: clock and sound start %u ms after the movie was opened",
		(unsigned)(now - m_openedMs));
}

//============================================================================
// FFmpegVideoStream::~FFmpegVideoStream
//============================================================================

FFmpegVideoStream::~FFmpegVideoStream()
{
#ifdef RTS_USE_OPENAL
	// TheSuperHackers @bugfix bobtista 13/07/2026 Cut this movie's audio immediately like BinkClose
	// did; otherwise up to a second of already queued audio keeps playing after the stream closes.
	if (TheAudio != NULL)
	{
		OpenALAudioStream* audioStream = (OpenALAudioStream*)TheAudio->getHandleForBink();
		if (audioStream != NULL)
		{
			audioStream->reset();
		}
	}
#endif
	av_freep(&m_audioBuffer);
	av_frame_free(&m_frame);
	sws_freeContext(m_swsContext);
	delete m_ffmpegFile;
}

void FFmpegVideoStream::onFrame(AVFrame *frame, int stream_idx, int stream_type, void *user_data)
{
	FFmpegVideoStream *videoStream = static_cast<FFmpegVideoStream *>(user_data);
	if (stream_type == AVMEDIA_TYPE_VIDEO) {
		av_frame_free(&videoStream->m_frame);
		videoStream->m_frame = av_frame_clone(frame);
		videoStream->m_gotFrame = true;
	}
#ifdef RTS_USE_OPENAL
	else if (stream_type == AVMEDIA_TYPE_AUDIO) {
		OpenALAudioStream* audioStream = (OpenALAudioStream*)TheAudio->getHandleForBink();
		audioStream->update();
		AVSampleFormat sampleFmt = static_cast<AVSampleFormat>(frame->format);
		const int bytesPerSample = av_get_bytes_per_sample(sampleFmt);
		const int frameSize = av_samples_get_buffer_size(nullptr, frame->ch_layout.nb_channels, frame->nb_samples, sampleFmt, 1);
		uint8_t* frameData = frame->data[0];
		// The format is planar - convert it to interleaved
		if (av_sample_fmt_is_planar(sampleFmt))
		{
			videoStream->m_audioBuffer = static_cast<uint8_t*>(av_realloc(videoStream->m_audioBuffer, frameSize));
			if (videoStream->m_audioBuffer == nullptr)
			{
				DEBUG_LOG(("Failed to allocate audio buffer"));
				return;
			}

			// Write the samples into our audio buffer
			for (int sample_idx = 0; sample_idx < frame->nb_samples; sample_idx++)
			{
				int byte_offset = sample_idx * bytesPerSample;
				for (int channel_idx = 0; channel_idx < frame->ch_layout.nb_channels; channel_idx++)
				{
					uint8_t* dst = &videoStream->m_audioBuffer[byte_offset * frame->ch_layout.nb_channels + channel_idx * bytesPerSample];
					uint8_t* src = &frame->data[channel_idx][byte_offset];
					memcpy(dst, src, bytesPerSample);
				}
			}
			frameData = videoStream->m_audioBuffer;
		}

		ALenum format = OpenALAudioManager::getALFormat(frame->ch_layout.nb_channels, bytesPerSample * 8);
		audioStream->bufferData(frameData, frameSize, format, frame->sample_rate);
	}
#endif
}


//============================================================================
// FFmpegVideoStream::update
//============================================================================

void FFmpegVideoStream::update()
{
#ifdef RTS_USE_OPENAL
	// TheSuperHackers @bugfix bobtista 13/07/2026 Service the audio stream instead of restarting it.
	// alSourcePlay on an already playing source rewinds it to the head of its queued buffers every
	// client frame, machine-gunning movie audio; update() unqueues played buffers and only restarts
	// a genuinely underrun source.
	OpenALAudioStream* audioStream = (OpenALAudioStream*)TheAudio->getHandleForBink();
	audioStream->update();
#endif
	//BinkWait( m_handle );
}

//============================================================================
// FFmpegVideoStream::isFrameReady
//============================================================================

Bool FFmpegVideoStream::isFrameReady()
{
	const UnsignedInt64 time = MovieNowMs();
	const UnsignedInt64 sinceLastCheck = time - m_lastCheckMs;
	m_lastCheckMs = time;

	if (!m_clockStarted)
	{
		// TheSuperHackers @bugfix ubuntu-touch 06/12/2026 The first picture goes into the video buffer
		// at once, but the clock and the sound wait until it has been drawn and the game runs at a
		// normal pace. Started together with the stream, the sound ran while the first frames of the
		// game were still being prepared (on a phone they take seconds): the start of the EA logo
		// speech played over the launch screen, then silence, then the rest of it with the picture.
		if (!m_firstFrameTaken)
		{
			m_firstFrameTaken = TRUE;
			return TRUE;
		}
		++m_waitChecks;
		const bool settled = m_waitChecks >= kMovieSettleChecks && sinceLastCheck <= kMovieSmoothFrameMs;
		const bool waitedEnough = m_waitChecks >= kMovieMaxWaitChecks || time - m_openedMs >= kMovieMaxWaitMs;
		if (!settled && !waitedEnough)
		{
			return FALSE;
		}
		startClock(time);
	}
	else if (sinceLastCheck > kMovieStallMs)
	{
		// TheSuperHackers @bugfix ubuntu-touch 06/12/2026 The game stood still for a moment, and the
		// sound stopped when its decoded part ran out: the picture waits too, instead of racing
		// through the frames it missed and leaving the sound behind.
		m_startTime += sinceLastCheck - kMovieNormalFrameMs;
		GgcStartupTrace::Log("movie: the game stood still for %u ms at frame %d, the movie waited",
			(unsigned)sinceLastCheck, frameIndex());
	}

	const bool ready = (time - m_startTime) >= m_ffmpegFile->getFrameTime() * frameIndex();
	if (ready && GgcStartupTrace::Enabled())
	{
		const double lateMs = (double)(time - m_startTime) - m_ffmpegFile->getFrameTime() * frameIndex();
		if (frameIndex() < 4 || lateMs > 150.0)
		{
			GgcStartupTrace::Log("movie: frame %d shown %.0f ms late", frameIndex(), lateMs);
		}
	}
	return ready;

	//return !BinkWait( m_handle );
}

//============================================================================
// FFmpegVideoStream::frameDecompress
//============================================================================

void FFmpegVideoStream::frameDecompress()
{
	//BinkDoFrame( m_handle );
}

//============================================================================
// FFmpegVideoStream::frameRender
//============================================================================

void FFmpegVideoStream::frameRender( VideoBuffer *buffer )
{
	if (buffer == nullptr) {
		return;
	}

	if (m_frame == nullptr) {
		return;
	}

	if (m_frame->data == nullptr) {
		return;
	}

	AVPixelFormat dst_pix_fmt;

	switch (buffer->format()) {
		case VideoBuffer::TYPE_R8G8B8:
			// TheSuperHackers @bugfix bobtista 13/07/2026 D3D R8G8B8 memory byte order is B,G,R
			// on little endian, which is FFmpeg BGR24; RGB24 rendered with red and blue swapped.
			dst_pix_fmt = AV_PIX_FMT_BGR24;
			break;
		case VideoBuffer::TYPE_X8R8G8B8:
			dst_pix_fmt = AV_PIX_FMT_BGR0;
			break;
		case VideoBuffer::TYPE_R5G6B5:
			dst_pix_fmt = AV_PIX_FMT_RGB565;
			break;
		case VideoBuffer::TYPE_X1R5G5B5:
			dst_pix_fmt = AV_PIX_FMT_RGB555;
			break;
		default:
			return;
	}

	m_swsContext = sws_getCachedContext(m_swsContext,
		width(),
		height(),
		static_cast<AVPixelFormat>(m_frame->format),
		buffer->width(),
		buffer->height(),
		dst_pix_fmt,
		SWS_BICUBIC,
		nullptr,
		nullptr,
		nullptr);

	uint8_t *buffer_data = static_cast<uint8_t *>(buffer->lock());
	if (buffer_data == nullptr) {
		DEBUG_LOG(("Failed to lock videobuffer"));
		return;
	}

	int dst_strides[] = { (int)buffer->pitch() };
	uint8_t *dst_data[] = { buffer_data };
	[[maybe_unused]] int result =
		sws_scale(m_swsContext, m_frame->data, m_frame->linesize, 0, height(), dst_data, dst_strides);
	DEBUG_ASSERTLOG(result >= 0, ("Failed to scale frame"));
	buffer->unlock();
}

//============================================================================
// FFmpegVideoStream::frameNext
//============================================================================

void FFmpegVideoStream::frameNext()
{
	m_gotFrame = false;
	// Decode until we have our next video frame
	while (m_good && m_gotFrame == false)
		m_good = m_ffmpegFile->decodePacket();
}

//============================================================================
// FFmpegVideoStream::frameIndex
//============================================================================

Int FFmpegVideoStream::frameIndex()
{
	// TheSuperHackers @bugfix bobtista 13/07/2026 Match the Bink contract: zero-based index while
	// playing (FFmpeg's frame_num is one-based) and 0 once the stream is exhausted, like Bink
	// wrapping FrameNum past the last frame. Callers depend on both: Display stops fullscreen
	// movies at frameCount()-1 and WindowVideoManager detects completion via frameIndex()==0
	// after frameNext.
	if (!m_good)
	{
		return 0;
	}

	Int index = m_ffmpegFile->getCurrentFrame() - 1;
	if (index < 0)
	{
		return 0;
	}
	return index;
}

//============================================================================
// FFmpegVideoStream::totalFrames
//============================================================================

Int	FFmpegVideoStream::frameCount()
{
	return m_ffmpegFile->getNumFrames();
}

//============================================================================
// FFmpegVideoStream::frameGoto
//============================================================================

void FFmpegVideoStream::frameGoto( Int index )
{
	// TheSuperHackers @bugfix bobtista 13/07/2026 Reset the stream state and rebase the pacing
	// clock after a seek, then prime the frame at the new position like BinkGoto did. Without the
	// rebase isFrameReady() compares against frameTime * index and stalls for the skipped span.
	m_ffmpegFile->seekFrame(index);
	m_good = true;
	m_gotFrame = false;
	frameNext();
	const UnsignedInt64 now = MovieNowMs();
	m_startTime = now - (UnsignedInt64)(m_ffmpegFile->getFrameTime() * frameIndex());
	m_lastCheckMs = now;
}

//============================================================================
// VideoStream::height
//============================================================================

Int		FFmpegVideoStream::height()
{
	return m_ffmpegFile->getHeight();
}

//============================================================================
// VideoStream::width
//============================================================================

Int		FFmpegVideoStream::width()
{
	return m_ffmpegFile->getWidth();
}


