# VCV Rack release builds

Homodyne uses the official VCV Rack Plugin Toolchain to cross-compile the same
source tree for Linux x64, Windows x64, macOS x64, and macOS arm64.

## One-time toolchain setup

1. Install and start Docker Desktop. In **Settings > Resources > Advanced**,
   allocate 24 GB of memory to Docker for the initial toolchain image build.
2. Clone the `v2` toolchain branch to
   `~/Development/rack-plugin-toolchain`.
3. Generate the exact `MacOSX12.3.sdk.tar.xz` requested by the toolchain and
   place it in the toolchain root.
4. Build the Docker image. This takes several hours on the first run:

   ```sh
   cd ~/Development/rack-plugin-toolchain
   JOBS=2 make docker-build
   ```

## Build and verify a release

From the repository root:

```sh
make
make toolchain JOBS=2
```

The four packages are written to
`~/Development/rack-plugin-toolchain/plugin-build/`. Before tagging a release,
check that the version in `vcv/plugin.json` is correct and test the x64 macOS
package in Rack on an Intel Mac. Windows and Linux should receive equivalent
Rack load and basic audio smoke tests.
