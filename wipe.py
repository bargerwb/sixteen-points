"""Frame-synchronous wipe between the triangle view and the finished film."""
import os
import subprocess as sp
import sys

WIDTH, HEIGHT = 1920, 1080
ROW = WIDTH * 4
SIZE = ROW * HEIGHT


def boundary(frame):
    t = frame / 24
    def ease(start, duration):
        u = min(1, max(0, (t - start) / duration))
        return u * u * (3 - 2 * u)
    if t < 2:
        return 1 - ease(.25, 1.5)
    return ease(2.3, 2.25) * (1 - ease(5.15, 2.2))


def section(first, last, offset):
    command = ['ffmpeg', '-nostdin', '-loglevel', 'error', '-ss', str(first / 24),
               '-i', 'web/sixteen-points.mp4', '-frames:v', str(last - first),
               '-f', 'rawvideo', '-pix_fmt', 'rgba', '-']
    with sp.Popen(command, stdout=sp.PIPE) as film, sp.Popen(
        ['./render', str(WIDTH), str(first), str(last)],
        env=dict(os.environ, MESH_VIEW='1'), stdout=sp.PIPE
    ) as mesh:
        for i in range(last - first):
            shaded = film.stdout.read(SIZE)
            edges = mesh.stdout.read(SIZE)
            if len(shaded) != SIZE or len(edges) != SIZE:
                raise RuntimeError(f'Incomplete frame {first + i}')
            split = 4 * round(WIDTH * boundary(offset + i))
            if split in (0, ROW):
                sys.stdout.buffer.write(edges if split else shaded)
                continue
            out = bytearray(shaded)
            for row in range(0, SIZE, ROW):
                out[row:row+split] = edges[row:row+split]
            sys.stdout.buffer.write(out)
        if mesh.wait() or film.wait():
            raise RuntimeError('Render or decode failed')


if __name__ == '__main__':
    section(24, 72, 0)
    section(228, 420, 48)
