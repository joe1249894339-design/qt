"""聊天室协议的脚本客户端：用于并发与异常场景的自动化测试。

用法：
    python test_burst.py --host 127.0.0.1 --port 8899 --name burst --count 30
    python test_burst.py --host 127.0.0.1 --port 8899 --name probe --offline-private nobody

协议与应用层一致：4 字节大端长度前缀 + UTF-8 JSON。
"""
import argparse
import json
import socket
import struct
import sys
import time

HEADER = struct.Struct(">I")


class ChatConnection:
    def __init__(self, host, port, name, timeout=5.0):
        self.name = name
        self.sock = socket.create_connection((host, port), timeout=timeout)
        self.sock.settimeout(0.2)
        self.buffer = b""
        self.send({"type": "login", "name": name})

    def send(self, obj):
        payload = json.dumps(obj, ensure_ascii=False).encode("utf-8")
        self.sock.sendall(HEADER.pack(len(payload)) + payload)

    def poll(self, deadline):
        """收集在 deadline 之前收到的所有帧"""
        frames = []
        while time.monotonic() < deadline:
            try:
                chunk = self.sock.recv(65536)
                if not chunk:
                    break
                self.buffer += chunk
            except socket.timeout:
                continue
            while len(self.buffer) >= 4:
                (length,) = HEADER.unpack(self.buffer[:4])
                if len(self.buffer) < 4 + length:
                    break
                payload = self.buffer[4:4 + length]
                self.buffer = self.buffer[4 + length:]
                frames.append(json.loads(payload.decode("utf-8")))
        return frames

    def close(self):
        try:
            self.send({"type": "logout"})
            self.sock.close()
        except OSError:
            pass


def wait_login(conn):
    deadline = time.monotonic() + 3.0
    for frame in conn.poll(deadline):
        if frame.get("type") == "login_fail":
            raise SystemExit(f"登录失败：{frame.get('reason')}")
        if frame.get("type") == "login_ok":
            return
    raise SystemExit("登录超时")


def test_burst(args):
    conn = ChatConnection(args.host, args.port, args.name)
    wait_login(conn)

    start = time.monotonic()
    for index in range(1, args.count + 1):
        conn.send({"type": "chat", "text": f"压力测试消息 #{index}"})
    send_done = time.monotonic()

    echoes = []
    deadline = time.monotonic() + 4.0
    while time.monotonic() < deadline and len(echoes) < args.count:
        for frame in conn.poll(min(deadline, time.monotonic() + 0.2)):
            if frame.get("type") == "chat" and frame.get("from") == args.name:
                echoes.append(frame.get("text"))

    texts = [text for text in echoes if text.startswith("压力测试消息 #")]
    unique = set(texts)
    expected = {f"压力测试消息 #{i}" for i in range(1, args.count + 1)}

    print(f"发送条数        : {args.count}")
    print(f"发送耗时        : {(send_done - start) * 1000:.1f} ms")
    print(f"收到回显条数    : {len(texts)}")
    print(f"去重后条数      : {len(unique)}")
    print(f"丢失            : {sorted(expected - unique) or '无'}")
    print(f"重复            : {args.count - len(unique) if len(unique) < len(texts) else 0}")
    conn.close()

    ok = len(texts) == args.count and len(unique) == args.count
    print("结论            :", "通过" if ok else "不通过")
    return 0 if ok else 1


def test_offline_private(args):
    conn = ChatConnection(args.host, args.port, args.name)
    wait_login(conn)
    conn.send({"type": "private", "to": args.offline_private, "text": "给不在线用户发私聊"})
    deadline = time.monotonic() + 2.0
    reply = None
    for frame in conn.poll(deadline):
        if frame.get("type") == "system":
            reply = frame.get("text")
    conn.close()
    print("服务器响应      :", reply or "（无响应）")
    ok = bool(reply and args.offline_private in reply)
    print("结论            :", "通过" if ok else "不通过")
    return 0 if ok else 1


def main(argv=None):
    parser = argparse.ArgumentParser(description="聊天室脚本测试客户端")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8899)
    parser.add_argument("--name", default="burst")
    parser.add_argument("--count", type=int, default=30)
    parser.add_argument("--offline-private", nargs="?", const="nobody", default=None,
                        metavar="NAME", help="测试给离线用户发私聊")
    args = parser.parse_args(argv)

    if args.offline_private:
        return test_offline_private(args)
    return test_burst(args)


if __name__ == "__main__":
    sys.exit(main())
