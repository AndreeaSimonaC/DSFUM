"""Serial console for either Lab 11 sketch."""
import argparse
import threading
import time

import serial


def listen(device, stopped):
    try:
        while not stopped.is_set():
            data = device.readline()
            if data:
                print(data.decode("utf-8", errors="replace"), end="", flush=True)
    except serial.SerialException as error:
        print(f"Connection lost: {error}")
        stopped.set()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", nargs="?", default="COM3")
    args = parser.parse_args()
    with serial.Serial(args.port, 9600, timeout=0.25, write_timeout=2) as device:
        stopped = threading.Event()
        reader = threading.Thread(target=listen, args=(device, stopped), daemon=True)
        reader.start()
        try:
            time.sleep(2)
            print("Player: MAKE | LIST | PLAY 0 | PLAY 1 | NEXT | PREV | STOP")
            print("Shell: ls cd mkdir rmdir echo cat find cp crc")
            print("Type EXIT to disconnect.")
            while not stopped.is_set():
                command = input().strip()
                if command.upper() == "EXIT":
                    break
                if command and not stopped.is_set():
                    device.write((command + "\n").encode("utf-8"))
        except (KeyboardInterrupt, EOFError):
            pass
        finally:
            stopped.set()
            reader.join(timeout=1)


if __name__ == "__main__":
    try:
        main()
    except serial.SerialException as error:
        raise SystemExit(f"Serial error: {error}")
