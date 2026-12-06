import struct
import zlib
from pathlib import Path

SECTOR_SHIFT = 3
SECTOR_SIZE = 512 << SECTOR_SHIFT
FILE_EXISTS = 0x80000000
FILE_COMPRESS = 0x00000200
ZLIB = 0x02
MASK = 0xFFFFFFFF
HEADER = struct.Struct('<4sIIHHIIII')
EMPTY = 0xFFFFFFFF


class MpqError(ValueError):
    pass


def crypt_table():
    table = [0] * 0x500
    seed = 0x00100001
    for first in range(0x100):
        index = first
        for _ in range(5):
            seed = (seed * 125 + 3) % 0x2AAAAB
            high = (seed & 0xFFFF) << 16
            seed = (seed * 125 + 3) % 0x2AAAAB
            table[index] = high | (seed & 0xFFFF)
            index += 0x100
    return table


TABLE = crypt_table()


def hash_string(text, kind):
    seed1, seed2 = 0x7FED7FED, 0xEEEEEEEE
    for char in text.upper().encode('ascii'):
        value = TABLE[(kind << 8) + char]
        seed1 = (value ^ (seed1 + seed2)) & MASK
        seed2 = (char + seed1 + seed2 + (seed2 << 5) + 3) & MASK
    return seed1


def encrypt(values, key):
    seed1, seed2 = key, 0xEEEEEEEE
    out = []
    for value in values:
        seed2 = (seed2 + TABLE[0x400 + (seed1 & 0xFF)]) & MASK
        out.append((value ^ (seed1 + seed2)) & MASK)
        seed1 = (((~seed1 << 0x15) + 0x11111111) | (seed1 >> 0x0B)) & MASK
        seed2 = (value + seed2 + (seed2 << 5) + 3) & MASK
    return out


def decrypt(values, key):
    seed1, seed2 = key, 0xEEEEEEEE
    out = []
    for value in values:
        seed2 = (seed2 + TABLE[0x400 + (seed1 & 0xFF)]) & MASK
        plain = (value ^ (seed1 + seed2)) & MASK
        out.append(plain)
        seed1 = (((~seed1 << 0x15) + 0x11111111) | (seed1 >> 0x0B)) & MASK
        seed2 = (plain + seed2 + (seed2 << 5) + 3) & MASK
    return out


def compress_file(data):
    sectors = []
    for start in range(0, len(data), SECTOR_SIZE):
        chunk = data[start:start + SECTOR_SIZE]
        packed = bytes([ZLIB]) + zlib.compress(chunk, 9)
        sectors.append(packed if len(packed) < len(chunk) else chunk)
    offsets = [4 * (len(sectors) + 1)]
    for sector in sectors:
        offsets.append(offsets[-1] + len(sector))
    return struct.pack(f'<{len(offsets)}I', *offsets) + b''.join(sectors)


def archive_bytes(files):
    body = bytearray()
    blocks = []
    for _, data in files:
        packed = compress_file(data)
        blocks.append((HEADER.size + len(body), len(packed), len(data), FILE_EXISTS | FILE_COMPRESS))
        body += packed

    size = 16
    while size < len(files) * 2:
        size *= 2
    hashes = [(MASK, MASK, 0xFFFF, 0xFFFF, EMPTY)] * size
    for block_index, (name, _) in enumerate(files):
        slot = hash_string(name, 0) & (size - 1)
        while hashes[slot][4] != EMPTY:
            slot = (slot + 1) & (size - 1)
        hashes[slot] = (hash_string(name, 1), hash_string(name, 2), 0, 0, block_index)

    hash_words = []
    for name_a, name_b, locale, platform, block_index in hashes:
        hash_words += [name_a, name_b, locale | (platform << 16), block_index]
    block_words = [word for block in blocks for word in block]
    hash_table = struct.pack(f'<{len(hash_words)}I', *encrypt(hash_words, hash_string('(hash table)', 3)))
    block_table = struct.pack(f'<{len(block_words)}I', *encrypt(block_words, hash_string('(block table)', 3)))

    hash_offset = HEADER.size + len(body)
    block_offset = hash_offset + len(hash_table)
    archive_size = block_offset + len(block_table)
    header = HEADER.pack(b'MPQ\x1a', HEADER.size, archive_size, 0, SECTOR_SHIFT, hash_offset, block_offset, size,
                         len(blocks))
    return header + bytes(body) + hash_table + block_table


def write(path, members):
    names = [name for name, _ in members]
    listfile = ''.join(f'{name}\r\n' for name in names).encode('ascii')
    Path(path).write_bytes(archive_bytes(list(members) + [('(listfile)', listfile)]))


def read(path, name):
    data = Path(path).read_bytes()
    if len(data) < HEADER.size:
        raise MpqError(f'{path}: too short for an MPQ header')
    magic, header_size, archive_size, version, shift, hash_offset, block_offset, hash_count, block_count = \
        HEADER.unpack_from(data)
    if magic != b'MPQ\x1a' or header_size != HEADER.size or version != 0 or archive_size != len(data):
        raise MpqError(f'{path}: not an MPQ v1 archive')
    hashes = decrypt(struct.unpack_from(f'<{hash_count * 4}I', data, hash_offset), hash_string('(hash table)', 3))
    blocks = decrypt(struct.unpack_from(f'<{block_count * 4}I', data, block_offset), hash_string('(block table)', 3))
    wanted = (hash_string(name, 1), hash_string(name, 2))
    slot = hash_string(name, 0) & (hash_count - 1)
    for _ in range(hash_count):
        name_a, name_b, _, block = hashes[slot * 4:slot * 4 + 4]
        if block == EMPTY:
            break
        if (name_a, name_b) == wanted:
            return member(data, blocks[block * 4:block * 4 + 4], 512 << shift, name)
        slot = (slot + 1) & (hash_count - 1)
    raise MpqError(f'{path}: {name} not found')


def member(data, block, sector, name):
    position, packed_size, size, flags = block
    if flags != FILE_EXISTS | FILE_COMPRESS:
        raise MpqError(f'{name}: unsupported flags {flags:#x}')
    count = (size + sector - 1) // sector
    offsets = struct.unpack_from(f'<{count + 1}I', data, position)
    if offsets[-1] != packed_size:
        raise MpqError(f'{name}: sector table does not match the packed size')
    out = bytearray()
    for index in range(count):
        chunk = data[position + offsets[index]:position + offsets[index + 1]]
        expected = min(sector, size - index * sector)
        if len(chunk) == expected:
            out += chunk
        elif chunk[:1] == bytes([ZLIB]):
            out += zlib.decompress(chunk[1:])
        else:
            raise MpqError(f'{name}: unsupported compression in sector {index}')
    return bytes(out)
