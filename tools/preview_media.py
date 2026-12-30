"""Optional, read-only local artwork for the loopback preview.

The renderer asks for named ranges. No directory listing or file endpoint
is exposed to the browser. PyAV is optional, and is only used for video.
"""
import ctypes as ct
from pathlib import Path

Reader = ct.CFUNCTYPE(ct.c_size_t, ct.c_void_p, ct.c_char_p, ct.c_uint64,
                      ct.c_void_p, ct.c_size_t)
Decode = ct.CFUNCTYPE(ct.c_int, ct.c_int, ct.c_void_p, ct.c_uint, ct.c_int, ct.c_int, ct.c_void_p)


def install_video(preview):
    try:
        import av
    except ImportError:
        return False
    # A current and an incoming stream per game, with independent clocks.
    codecs = [None] * 4

    @Decode
    def decode(channel, data, n, pts, target, destination):
        codec = codecs[channel]
        try:
            if pts == -1:
                codec = av.CodecContext.create('h264', 'r')
                codec.thread_count = 1
                codec.extradata = ct.string_at(data, n)
                codecs[channel] = codec
                return 1
            packet = av.Packet(ct.string_at(data, n))
            packet.pts = pts
            for image in codec.decode(packet):
                if image.pts < target:
                    continue
                if (image.width, image.height) != (1280, 720):
                    return -1
                plane = image.reformat(format='rgba').planes[0]
                if plane.line_size != 1280 * 4 or plane.buffer_size < 1280 * 720 * 4:
                    return -1
                ct.memmove(destination, plane.buffer_ptr, 1280 * 720 * 4)
                return 1
            return 0
        except (av.error.FFmpegError, ValueError, TypeError, OverflowError):
            codecs[channel] = None
            return -1

    preview.decoder = decode
    preview.lib.set_decoder(decode)
    return True


def mount(preview, romfs=None, aoc=None):
    roots = {key: Path(path).resolve() for key, path in (('', romfs), ('aoc', aoc)) if path}

    @Reader
    def read(_, name, offset, destination, size):
        try:
            prefix, _, rel = name.decode().rpartition(':')
            if prefix not in roots or not rel:
                return 0
            path = (roots[prefix] / rel).resolve()
            if not path.is_relative_to(roots[prefix]) or not path.is_file():
                return 0
            length = path.stat().st_size
            if not destination:
                return length
            if offset + size > length:
                return 0
            with path.open('rb') as source:
                source.seek(offset)
                data = source.read(size)
            if len(data) != size:
                return 0
            ct.memmove(destination, data, size)
            return size
        except (OSError, ValueError, RuntimeError):
            return 0

    preview.reader = read
    preview.lib.set_source(read)
    return install_video(preview)
