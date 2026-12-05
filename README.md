# fireplace-cli
Funny Christmas Lights/Fireplace app to bring joy for everyone during this jolly holiday season!

## Building

First, get the source:
```
git clone https://github.com/anteroul/fireplace-cli.git
cd fireplace-cli
```

You need a C11 compiler and the ncurses library.

### NixOS
```
nix-build
nix-env -i ./result
```
This installs `fireplace` into your user profile.

### Linux
Install a compiler and the ncurses development headers:

| Distro | Command |
| --- | --- |
| Debian / Ubuntu | `sudo apt install build-essential libncurses-dev` |
| Fedora | `sudo dnf install gcc ncurses-devel` |
| Arch | `sudo pacman -S base-devel ncurses` |

Then build:
```
./build-linux.sh
```
To use a different compiler, set `CC`, e.g. `CC=clang ./build-linux.sh`.

### macOS, FreeBSD and OpenBSD
macOS needs the Xcode Command Line Tools (`xcode-select --install`), which include ncurses.
FreeBSD and OpenBSD ship curses in the base system.

```
./build-macos.sh
```

### Windows
Install [MSYS2](https://www.msys2.org/), open the **MSYS2 MINGW64** shell and install the toolchain and ncurses:
```
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-ncurses mingw-w64-x86_64-pkgconf
```
Then build from the same shell:
```
./build-windows.sh
```
This produces `fireplace.exe`. It needs `libncursesw6.dll`, so run it from the MINGW64 shell,
or add `C:\msys64\mingw64\bin` to your `PATH`.

## Running
If you installed with Nix, run:
```
fireplace
```
If you built with one of the scripts, run it from the project folder:
```
./fireplace
```
On Windows, run `./fireplace.exe`.

Press `q` to quit.

#### Merry Christmas and may you all have a very happy New Year! See you guys in 2026!
