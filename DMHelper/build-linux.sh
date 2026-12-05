#!/bin/bash
set -e

REPO_ROOT="$(cd "$(dirname "$0")" && git rev-parse --show-toplevel)"
# Same VLC build as src/vlclinux (4.0.0-dev-38629-gb5757a20da); see K24 in docs-project/KNOWN-ISSUES.md
VLC_SNAP_BUILD="4.0.0-dev-38629-gb5757a20da"
VLC_SNAP_FILE="vlc_${VLC_SNAP_BUILD}_amd64.snap"
VLC_SNAP_URL="https://artifacts.videolan.org/vlc/nightly-snap/20260820-0422/${VLC_SNAP_FILE}"
VLC_SNAP_SHA256="91703895f663a915469e45c11462032e7b14962a768dcb21afaed20a98cc44cc"
VLC_SNAP_DIR="$HOME/.cache/dmhelper/vlc-snap-${VLC_SNAP_BUILD}"

echo "=== Installing dependencies ==="
sudo apt-get update
sudo apt-get install -y \
  libgl1-mesa-dev \
  libxkbcommon-dev \
  build-essential \
  cmake \
  squashfs-tools \
  yt-dlp

echo "=== Fixing VLC symlinks (git stores them as text files on Windows) ==="
cd "$REPO_ROOT/DMHelper/src/vlclinux"
rm -f libvlc.so libvlc.so.12 libvlccore.so libvlccore.so.9
ln -s libvlc.so.12.0.0 libvlc.so
ln -s libvlc.so.12.0.0 libvlc.so.12
ln -s libvlccore.so.9.0.0 libvlccore.so
ln -s libvlccore.so.9.0.0 libvlccore.so.9

echo "=== Building DMHelper ==="
cd "$REPO_ROOT"
rm -rf build-release
cmake -S DMHelper/src -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --config Release -j$(nproc)

echo "=== Deploying resources ==="
cd build-release
cp -r "$REPO_ROOT/DMHelper/src/resources" .
cp -r "$REPO_ROOT/DMHelper/src/doc" .
mkdir -p resources
cp "$REPO_ROOT/DMHelper/src/bestiary/"*.xml resources/

echo "=== Deploying VLC 4 libraries ==="
mkdir -p lib
cp "$REPO_ROOT/DMHelper/src/vlclinux/libvlc.so.12.0.0" lib/
cp "$REPO_ROOT/DMHelper/src/vlclinux/libvlccore.so.9.0.0" lib/
cd lib
ln -sf libvlc.so.12.0.0 libvlc.so.12
ln -sf libvlc.so.12.0.0 libvlc.so
ln -sf libvlccore.so.9.0.0 libvlccore.so.9
ln -sf libvlccore.so.9.0.0 libvlccore.so
cd ..

echo "=== Deploying VLC 4 plugins ==="
# Cached per VLC build, so a new pin downloads again instead of reusing stale plugins.
if [ ! -d "$VLC_SNAP_DIR/squashfs-root/usr/lib/vlc/plugins" ]; then
    echo "Downloading VLC 4 snap ${VLC_SNAP_BUILD} (one-time download)..."
    mkdir -p "$VLC_SNAP_DIR"
    cd "$VLC_SNAP_DIR"
    wget -q "$VLC_SNAP_URL"
    echo "${VLC_SNAP_SHA256}  ${VLC_SNAP_FILE}" | sha256sum -c -
    rm -rf squashfs-root
    unsquashfs -q "$VLC_SNAP_FILE"
    rm -f "$VLC_SNAP_FILE"
    cd "$REPO_ROOT/build-release"
fi
mkdir -p lib/vlc/plugins
cp -r "$VLC_SNAP_DIR/squashfs-root/usr/lib/vlc/plugins/"* lib/vlc/plugins/

echo "=== Checking the MediaMTX sidecar (Share on network) ==="
# Placed in build-release/mediamtx/ by the CMake build (cmake/MediaMTX.cmake)
test -x mediamtx/mediamtx || { echo "ERROR: mediamtx/mediamtx missing from the build"; exit 1; }

echo "=== Creating launcher script ==="
cat > DMHelper.sh << 'LAUNCHER'
#!/bin/bash
HERE="$(cd "$(dirname "$0")" && pwd)"
export VLC_PLUGIN_PATH="${HERE}/lib/vlc/plugins"
export LD_LIBRARY_PATH="${HOME}/Qt/6.6.0/gcc_64/lib:${HERE}/lib:${LD_LIBRARY_PATH}"
exec "${HERE}/DMHelper" "$@"
LAUNCHER
chmod +x DMHelper.sh

echo ""
echo "=== Build complete! ==="
echo ""
echo "Run with:"
echo "  cd $REPO_ROOT/build-release && ./DMHelper.sh"
