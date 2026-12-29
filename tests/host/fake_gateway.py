"""Fake Modbus gateway for the host tests: `fake_gateway.py tcp|rtu <port>`.

Answers FC01/FC03 with deterministic data and echoes FC05. Writes to certain
coils switch on a fault so the hub's error handling can be exercised:
  50 drop the connection      51 ignore this one request
  52 reads return exception 0x0B (gateway: target did not respond)
  54 reads go unanswered      53 clear 52/54
  98 exit                     99 exception 0x02

Unit 2 is a Speeduino ignition module (read-only, registers 0-31, at most 29
per request). Writes to these unit 1 coils change how it behaves:
  60 unit 2 absent (tcp: gateway exception 0x0B, rtu: silence)
  61 unit 2 reports register map version 2
  62 clear 60/61

Unit 1 keeps a settings table: FC03 at 0x4B-0xE9 and at 1000-1158 read the same
159 values, FC06 at 1000-1158 writes one. Register 0x22 (engine state) reads 9,
Running. Coils that change this:
  70 FC06 is applied but not acknowledged (tcp: exception 0x0B, rtu: silence)
  71 FC06 is acknowledged but not applied
  72 clear 70/71              73 engine state reads 9 (Running)   74 Standby
  75 status coil 7 (generator on load) reads set                  76 clear 75
"""
import socket, struct, sys, time
mode, port = sys.argv[1], int(sys.argv[2])
def crc(b):
    c = 0xFFFF
    for x in b:
        c ^= x
        for _ in range(8): c = (c >> 1) ^ 0xA001 if c & 1 else c >> 1
    return struct.pack('<H', c)
def speeduino(fc, addr, qty):
    """the ignition module at unit 2"""
    global frames, replies
    if unit2 == 'absent': return bytes([fc | 0x80, 0x0B]) if mode == 'tcp' else None
    frames += 1
    assert fc in (3, 4), 'only reads may be sent to the ignition module'
    if qty == 0 or qty > 29: return bytes([fc | 0x80, 3])
    if addr + qty > 32: return bytes([fc | 0x80, 2])
    regs = [2 if unit2 == 'v2' else 1, 0b00000101, 0b010000, 1800, 98, 101, 0xFFF6, 35, 138, 0xFFFB, 3200, 4, 77,
            1000, 1500, 0, 1, 2, 0, 600, frames & 0xFFFF, replies & 0xFFFF, 0] + [0xDEAD] * 9
    replies += 1
    return bytes([fc, qty * 2]) + b''.join(struct.pack('>H', r) for r in regs[addr:addr + qty])
def handle(unit, pdu):
    """returns (response pdu or None for silence, action)"""
    global fault, unit2, cfgfault, engine_state, on_load
    fc = pdu[0]; addr, val = struct.unpack('>HH', pdu[1:5])
    if unit == 2 and not (fc in (1, 3) and fault): return speeduino(fc, addr, val), None
    if fc in (1, 3) and fault == 'gw': return bytes([fc | 0x80, 0x0B]), None
    if fc in (1, 3) and fault == 'silent': return None, None
    if fc == 1:
        n = (val + 7) // 8; bits = bytearray(n)
        for i in range(val):
            if (addr + i) % 3 == 0 or (on_load and addr + i == 7): bits[i // 8] |= 1 << (i % 8)
        return bytes([1, n]) + bytes(bits), None
    if fc == 3:
        if addr >= 1000 and addr + val > 1159: return bytes([0x83, 2]), None
        return bytes([3, val * 2]) + b''.join(struct.pack('>H', reg(addr + i)) for i in range(val)), None
    if fc == 6:
        if not 1000 <= addr <= 1158: return bytes([0x86, 2]), None
        if cfgfault != 'ignore': settings[addr - 1000] = val
        if cfgfault == 'noecho': return (bytes([0x86, 0x0B]) if mode == 'tcp' else None), None
        return pdu, None
    if fc == 5:
        if addr == 99: return bytes([0x85, 2]), None
        if addr == 51: return None, None
        if addr in (52, 53, 54): fault = {52: 'gw', 53: None, 54: 'silent'}[addr]
        if addr in (60, 61, 62): unit2 = {60: 'absent', 61: 'v2', 62: None}[addr]
        if addr in (70, 71, 72): cfgfault = {70: 'noecho', 71: 'ignore', 72: None}[addr]
        if addr in (73, 74): engine_state = 9 if addr == 73 else 0
        if addr in (75, 76): on_load = addr == 75
        return pdu, {50: 'drop', 98: 'exit'}.get(addr)
fault = None; unit2 = None; frames = replies = 0; cfgfault = None; engine_state = 9; settings = {}; on_load = False
def reg(a):
    """unit 1 holding register a"""
    if a == 0x22: return engine_state
    if a >= 1000: a = a - 1000 + 0x4B
    if 0x4B <= a <= 0xE9 and a - 0x4B in settings: return settings[a - 0x4B]
    return a * 3 & 0xFFFF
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
            r, act = handle(unit, pdu)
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
