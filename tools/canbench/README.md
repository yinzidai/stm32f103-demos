# canbench

Small Python CLI to send and watch CAN frames. The board side of the same
project lives in [`Blink/`](../../Blink/), the adapter used during development
was a CANable V2.0 with the slcan firmware.

## Install

```
python -m pip install -r requirements.txt
```

## Run

```
python canbench.py --port COM6 --bitrate 500000
```

The port is the one the adapter enumerates as, see Device Manager under
`Ports (COM & LPT)`. The bitrate has to match the board, 500 kbit/s in the
current CubeMX setup.

Send a single frame without entering the prompt:

```
python canbench.py --port COM6 --send 123:1122334455667788
```

## Commands

| Command | Effect |
| --- | --- |
| `send 123 1122334455667788` | send a standard frame, identifier and data in hex |
| `send 123` | send a frame without payload |
| `stats` | frames sent and received so far |
| `quit` | leave |

`send` also answers to `s`. Identifiers are always hex, the `0x` prefix is
optional.

## Output

One line per frame, `TX` for what this tool sent, `RX` for what the bus
delivered:

```
[12:34:56.789] RX 123  8  11 22 33 44 55 66 77 88
```

`time` is local wall clock with milliseconds, then direction, identifier,
payload length and payload.

## Note

The slcan firmware keeps the bus closed until it is opened; python-can opens
it together with the serial port. If the adapter sits at one end of the wire,
turn its 120 ohm switch on.

`input()` and the receive thread both write to the same console, so a frame
can land on top of the `>> ` prompt. Harmless, press Enter to get a fresh
prompt.

## Troubleshooting

If `python --version` prints nothing and returns to the prompt at once, the
Microsoft Store app alias is answering, not a real interpreter. That alias is
a zero byte reparse point under `%LOCALAPPDATA%\Microsoft\WindowsApps`, it
exits with code 9009 and produces no output at all.

Install Python from python.org with `Add python.exe to PATH` ticked, then fully
quit and reopen the editor. Reopening a terminal is not enough: the terminal
inherits the environment captured when the editor process started, so an
editor launched before the install keeps pointing at the alias. Confirm with
`where.exe python`, the first hit has to be the real interpreter, for example
`D:\Program\Python313\python.exe`.
