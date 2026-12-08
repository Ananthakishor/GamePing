# GamePing

GamePing is a real-time network monitoring tool built in C for Linux, designed to help gamers monitor network quality.

## Features

- Internet connectivity checking
- Real-time latency measurement
- Packet loss calculation
- Jitter calculation
- High latency detection
- Continuous network monitoring
- CSV history and logging
- Native ICMP socket programming
- Live terminal dashboard

## Technologies

- C programming
- Linux
- GCC
- ICMP and IPv4
- Socket programming
- File handling
- ANSI terminal escape codes

## Compilation

`gcc main.c -o gameping -lm`

## Usage

Run `./gameping`.

Press Ctrl+C to stop monitoring.

## Limitations

- Currently monitors Google's public DNS server (8.8.8.8).
- Uses a fixed 100 ms high-latency threshold.
- Failed probes are counted as packet loss.
- Requires Linux ICMP socket support and permissions.

## Author

Anantha Kishor S.