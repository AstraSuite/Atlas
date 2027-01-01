#pragma once

// Keeps FFmpeg's log lines out of Atlas's output. KIO's thumbnail workers
// (ffmpegthumbs) and KFileMetaData's extractor log every quirk they meet in
// a video ("[mov,mp4,... @ 0x...] UDTA parsing failed retrying raw") to the
// stderr they share with Atlas, and nothing in Atlas can quiet them.

namespace atlas::stderrfilter {

// Routes stderr through a small child process that drops lines in libav's
// "[name @ 0x...]" form and passes the rest on. Call first thing in main(),
// before any threads start. Set ATLAS_FFMPEG_LOGS=1 to keep the lines.
void install();

} // namespace atlas::stderrfilter
