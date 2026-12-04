"""Fake Modbus gateway for the host tests: `fake_gateway.py tcp|rtu <port>`.

Answers FC01/FC03 with deterministic data and echoes FC05. Writes to certain
coils switch on a fault so the hub's error handling can be exercised:
  50 drop the connection      51 ignore this one request
  52 reads return exception 0x0B (gateway: target did not respond)
  54 reads go unanswered      53 clear 52/54
  98 exit                     99 exception 0x02
"""
import socket, struct, sys, time
mode, port = sys.argv[1], int(sys.argv[2])
def crc(b):
    c = 0xFFFF
    for x in b:
        c ^= x
        for _ in range(8): c = (c >> 1) ^ 0xA001 if c & 1 else c >> 1
    return struct.pack('<H', c)
def handle(pdu):
    """returns (response pdu or None for silence, action)"""
    global fault
    fc = pdu[0]; addr, val = struct.unpack('>HH', pdu[1:5])
    if fc in (1, 3) and fault == 'gw': return bytes([fc | 0x80, 0x0B]), None
    if fc in (1, 3) and fault == 'silent': return None, None
    if fc == 1:
        n = (val + 7) // 8; bits = bytearray(n)
        for i in range(val):
            if (addr + i) % 3 == 0: bits[i // 8] |= 1 << (i % 8)
        return bytes([1, n]) + bytes(bits), None
    if fc == 3:
        return bytes([3, val * 2]) + b''.join(struct.pack('>H', (addr + i) * 3 & 0xFFFF) for i in range(val)), None
    if fc == 5:
        if addr == 99: return bytes([0x85, 2]), None
        if addr == 51: return None, None
        if addr in (52, 53, 54): fault = {52: 'gw', 53: None, 54: 'silent'}[addr]
        return pdu, {50: 'drop', 98: 'exit'}.get(addr)
fault = None
def recvn(c, n):
    b = b''
    while len(b) < n:
        d = c.recv(n - len(b))
        if not d: raise ConnectionError
        b += d
    return b
s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1); s.bind(('127.0.0.1', port)); s.listen(1)
first = True
while True:
    c, _ = s.accept()
    try:
        while True:
            if mode == 'tcp':
                tid, pid, ln, unit = struct.unpack('>HHHB', recvn(c, 7)); pdu = recvn(c, ln - 1)
                assert pid == 0
            else:
                f = recvn(c, 8); assert crc(f[:6]) == f[6:], 'bad crc'; unit, pdu = f[0], f[1:6]
            r, act = handle(pdu)
            if r is not None:
                if mode == 'tcp':
                    out = b''
                    if first:  # stale reply from "an earlier request" ahead of the real one
                        out += struct.pack('>HHHB', 0xBEEF, 0, 4, unit) + bytes([3, 0, 0]); first = False
                    out += struct.pack('>HHHB', tid, 0, len(r) + 1, unit) + r
                    # split delivery to exercise partial reads
                    c.sendall(out[:5]); time.sleep(0.02); c.sendall(out[5:])
                else:
                    out = bytes([unit]) + r; out += crc(out)
                    c.sendall(out[:3]); time.sleep(0.02); c.sendall(out[3:])
            if act == 'drop': time.sleep(0.05); c.close(); break
            if act == 'exit': c.close(); sys.exit(0)
    except (ConnectionError, OSError): pass
