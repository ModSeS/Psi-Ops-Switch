"""Extracts files from an Xbox (XDVDFS) disc image: python xiso.py <iso> <list|extract> [path] [dest]"""
import os
import struct
import sys

SECTOR = 2048


def read_dir(f, table_off, table_size, base_sector, path, out):
    data = f.read(0)
    f.seek(table_off)
    table = f.read(table_size)
    seen = set()

    def walk(off):
        if off in seen or off + 14 > len(table):
            return
        seen.add(off)
        left, right, start, size, attr, namelen = struct.unpack_from('<HHIIBB', table, off)
        name = table[off + 14:off + 14 + namelen].decode('latin-1')
        full = path + '/' + name
        out.append((full, start * SECTOR, size, attr))
        walk(left * 4)
        walk(right * 4)

    walk(0)


def walk_tree(f, sector, size, path, out):
    entries = []
    read_dir(f, sector * SECTOR, size, sector, path, entries)
    for full, off, sz, attr in entries:
        if attr & 0x10:
            walk_tree(f, off // SECTOR, sz, full, out)
        else:
            out.append((full, off, sz, attr))


def main():
    iso = sys.argv[1]
    mode = sys.argv[2]
    out = []
    with open(iso, 'rb') as f:
        f.seek(32 * SECTOR)
        vol = f.read(2048)
        if vol[:20] != b'MICROSOFT*XBOX*MEDIA':
            raise SystemExit('not an xdvdfs image')
        root_sector, root_size = struct.unpack_from('<II', vol, 0x14)
        walk_tree(f, root_sector, root_size, '', out)
        if mode == 'list':
            for full, off, sz, attr in out:
                print('%10d  %s' % (sz, full))
            return
        want = sys.argv[3].lower()
        dest = sys.argv[4]
        os.makedirs(dest, exist_ok=True)
        n = 0
        for full, off, sz, attr in out:
            if attr & 0x10 or not full.lower().startswith(want):
                continue
            name = os.path.join(dest, os.path.basename(full))
            f.seek(off)
            with open(name, 'wb') as g:
                left = sz
                while left:
                    chunk = f.read(min(left, 1 << 20))
                    if not chunk:
                        break
                    g.write(chunk)
                    left -= len(chunk)
            print('%-40s %8d bytes' % (os.path.basename(full), sz))
            n += 1
        print('extracted', n, 'file(s)')


if __name__ == '__main__':
    main()
