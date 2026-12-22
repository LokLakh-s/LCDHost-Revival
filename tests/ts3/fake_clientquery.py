#!/usr/bin/env python3
"""A fake TeamSpeak 3 ClientQuery server (127.0.0.1:25639) that checks the
commands the LH_TS3 plugin sends.

  --key KEY   TeamSpeak 3.1.3 and later: expects "auth apikey=KEY", then
              the event registrations and the whoami, channellist and
              clientlist requests, then sends notifications (split across
              packets, and in the middle of a reply) that must each lead to
              one more round of requests, never to overlapping ones.
  (no --key)  A client that wants a key the plugin does not have: answers
              every command with error 1796; the plugin must stop after its
              registrations.

Exits 0 when the plugin behaved, 1 otherwise, listing what it received.
"""
import argparse
import socket
import sys
import time

EOL = b"\n\r"
OK = b"error id=0 msg=ok"
NOT_POSSIBLE = b"error id=1796 msg=currently\\snot\\spossible"
BANNER = [
    b"TS3 Client",
    b'Welcome to the TeamSpeak 3 ClientQuery interface, type "help" for a list of commands.',
    b'Use the "auth" command to authenticate yourself. See "help auth" for details.',
    b"selected schandlerid=1",
]
EVENTS = {
    "notifytalkstatuschange", "notifyconnectstatuschange",
    "notifyclientleftview", "notifycliententerview", "notifyclientupdated", "notifyclientmoved",
    "notifychannelcreated", "notifychanneledited", "notifychanneldeleted", "notifychannelmoved",
}
WHOAMI = b"clid=5 cid=2"
CHANNELS = (b"cid=1 pid=0 channel_order=0 channel_name=Lobby total_clients=0 channel_needed_subscribe_power=0"
            b"|cid=2 pid=0 channel_order=1 channel_name=Gaming\\sRoom total_clients=2 channel_needed_subscribe_power=0")
CLIENTS = (b"clid=5 cid=2 client_database_id=3 client_nickname=Tester client_type=0 client_flag_talking=0"
           b" client_input_muted=0 client_output_muted=0 client_input_hardware=1 client_output_hardware=1"
           b"|clid=6 cid=2 client_database_id=4 client_nickname=Friend client_type=0 client_flag_talking=0"
           b" client_input_muted=0 client_output_muted=0 client_input_hardware=1 client_output_hardware=1")
ROUND = ["whoami", "channellist", "clientlist -voice"]


class Session:
    def __init__(self, conn, deadline):
        self.conn = conn
        self.deadline = deadline
        self.buffer = b""
        self.received = []

    def send(self, *lines):
        self.conn.sendall(b"".join(line + EOL for line in lines))

    def next_command(self, quiet=None):
        """The next command, or None after `quiet` seconds of silence (or at
        the deadline)."""
        end = self.deadline if quiet is None else min(self.deadline, time.monotonic() + quiet)
        while b"\n" not in self.buffer:
            left = end - time.monotonic()
            if left <= 0:
                return None
            self.conn.settimeout(left)
            try:
                data = self.conn.recv(4096)
            except socket.timeout:
                return None
            if not data:
                return None
            self.buffer += data
        line, self.buffer = self.buffer.split(b"\n", 1)
        command = line.decode("utf-8", "replace").strip()
        self.received.append(command)
        return command

    def expect(self, expected):
        command = self.next_command()
        if command != expected:
            raise AssertionError(f"expected {expected!r}, got {command!r}")

    def expect_registrations(self, reply):
        seen = set()
        for _ in EVENTS:
            command = self.next_command()
            prefix = "clientnotifyregister schandlerid=0 event="
            if not command or not command.startswith(prefix):
                raise AssertionError(f"expected an event registration, got {command!r}")
            seen.add(command[len(prefix):])
            self.send(reply)
        if seen != EVENTS:
            raise AssertionError(f"registered {sorted(seen)}, expected {sorted(EVENTS)}")

    def round(self, notify_in_whoami=None):
        """Answers one whoami, channellist and clientlist round. With
        notify_in_whoami, sends that notification between the whoami reply and
        its result line."""
        self.expect("whoami")
        if notify_in_whoami:
            self.send(WHOAMI, notify_in_whoami, OK)
        else:
            self.send(WHOAMI, OK)
        self.expect("channellist")
        self.send(CHANNELS, OK)
        self.expect("clientlist -voice")
        self.send(CLIENTS, OK)

    def expect_silence(self, seconds):
        command = self.next_command(quiet=seconds)
        if command is not None:
            raise AssertionError(f"unexpected command {command!r}")


def run(session, key):
    session.send(*BANNER)
    if key is None:
        session.expect_registrations(NOT_POSSIBLE)
        session.expect_silence(3)
        return
    session.expect(f"auth apikey={key}")
    session.send(OK)
    session.expect_registrations(OK)
    session.round()
    # A notification split across two packets.
    note = b"notifycliententerview schandlerid=1 reasonid=0 ctid=2 clid=7 client_nickname=Newcomer" + EOL
    session.conn.sendall(note[:20])
    time.sleep(0.5)
    session.conn.sendall(note[20:])
    # This round's whoami reply carries a notification: the plugin finishes the
    # round, then makes exactly one more.
    session.round(notify_in_whoami=b"notifyclientmoved schandlerid=1 ctid=1 reasonid=0 clid=6")
    session.round()
    session.send(b"notifytalkstatuschange schandlerid=1 status=1 isreceivedwhisper=0 clid=6")
    session.expect_silence(3)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--key")
    parser.add_argument("--timeout", type=float, default=60)
    parser.add_argument("--ready", help="file created once the server listens")
    args = parser.parse_args()

    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind(("127.0.0.1", 25639))
    server.listen(1)
    if args.ready:
        open(args.ready, "w").close()
    deadline = time.monotonic() + args.timeout
    server.settimeout(args.timeout)
    try:
        conn, _ = server.accept()
    except socket.timeout:
        print("FAIL: the plugin never connected")
        return 1
    session = Session(conn, deadline)
    try:
        run(session, args.key)
    except AssertionError as error:
        print(f"FAIL: {error}")
        print("received:", *session.received, sep="\n  ")
        return 1
    finally:
        conn.close()
        server.close()
    print(f"OK: {len(session.received)} commands as expected")
    return 0


if __name__ == "__main__":
    sys.exit(main())
