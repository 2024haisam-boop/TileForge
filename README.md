# TileForge

TileForge renders a terrain map with several processes. A supervisor splits the map into tiles, picks the next one with a CPU scheduling policy, and sends it to one of up to four worker processes over pipes. If a worker dies, its tile is retried. If the program stops, the next run picks up from the tiles already saved.

It is an Operating Systems lab project in C++17 for Ubuntu.

## Build and test

```sh
sudo apt update && sudo apt install -y g++ cmake make
cmake -S . -B build
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure -j"$(nproc)"
```

On Windows, use WSL or this container:

```sh
docker run --rm -it -v "$PWD:/src" -w /src ubuntu:24.04 bash
```

The container runs as root and has no `sudo`, so install the tools there with `apt update && apt install -y g++ cmake make`.

Add `-DTILEFORGE_SANITIZE=ON` to the first `cmake` command to build with AddressSanitizer and UBSan. CI runs both builds on every pull request.

## Status

The build, tests and shared interfaces are in place. The modules land in separate pull requests, listed in the [team plan](docs/team-plan.md).

## Documents

- [Requirements](docs/requirements.md)
- [Architecture and shared interfaces](docs/architecture.md)
- [Team plan](docs/team-plan.md)
- [Contributing](CONTRIBUTING.md)
- [Test results](docs/test-results.md)
