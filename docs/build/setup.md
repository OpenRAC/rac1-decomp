# Set up your computer

The compilers are old 32-bit Windows and Linux programs. The build container runs them the same way on every system, so
use it if you can. It needs [Podman](https://podman.io/) or [Docker](https://www.docker.com/), one of the two.

| System | With the container | Without it |
|---|---|---|
| Linux (x86-64) | yes | yes, with Wine |
| Windows 10 and 11 | yes, in WSL 2 | almost: four files still need the container |
| macOS, Apple Silicon | yes, emulated | no |
| macOS, Intel | should work, not tested | no |

You need about 10 GB of free disk space and an `.iso` file of your own disc. PAL v2.00 (SCES-50916) is the main version.

## 1. Install Podman or Docker

### Windows

1. Open PowerShell as administrator, run `wsl --install`, and restart. This installs Ubuntu inside Windows (WSL 2).
2. Open **Ubuntu** from the Start menu and choose a user name and password.
3. In the Ubuntu window:

   ```sh
   sudo apt update && sudo apt install -y git podman
   ```

Use this Ubuntu window for all other steps. If you have Docker Desktop, you can use it in place of Podman: turn on
Settings > Resources > WSL integration for Ubuntu.

Keep the repository in Ubuntu's own folders (`cd ~`), not under `/mnt/c`. Windows folders work too, but every file is
slow there. In the Windows Explorer you find Ubuntu's folders at `\\wsl.localhost\Ubuntu\home`.

### macOS

Install one of these and start it once:

- [Docker Desktop](https://www.docker.com/products/docker-desktop/) or [OrbStack](https://orbstack.dev/), or
- Podman: `brew install podman && podman machine init && podman machine start`

If Git is missing, `xcode-select --install` installs it. On Apple Silicon the container runs in an emulator (QEMU).
Rosetta cannot run 32-bit programs ([why](toolchain.md#running-it-on-macos-and-linux)). A full build takes less than a
minute on a fast Mac.

### Linux

```sh
sudo apt install git podman        # Debian, Ubuntu
sudo dnf install git podman        # Fedora
sudo pacman -S git podman          # Arch
```

With Docker, your user has to be in the `docker` group. Rootless Docker works too.

## 2. Get the code and build

These steps are the same on every system.

```sh
git clone https://git.openrac.dev/OpenRAC/rac1-decomp.git
cd rac1-decomp
```

Now copy the `.iso` file of your disc into the folder `baserom`. Its name does not matter. In WSL your `C:` drive is
`/mnt/c`, so for example `cp "/mnt/c/Users/YOU/Downloads/disc.iso" baserom/`. Then:

```sh
bash tools/docker/run.sh bash tools/setup.sh       # once: compilers, disc files, assembly
bash tools/docker/run.sh bash tools/build_sn.sh    # build and compare with the disc
```

It worked if you see:

```
every function is at its retail address
image matches retail outside the decompiled near-misses (0 bytes differ inside them)
```

Next: [building.md](building.md) for the other versions and the checks,
[workflow.md](../contributing/workflow.md) to work on a function.

## Without the container

### Linux

You need 32-bit Wine. On Ubuntu and Debian (tested on Ubuntu 26.04 with Wine 10):

```sh
sudo dpkg --add-architecture i386 && sudo apt update
sudo apt install git make gcc patch curl xz-utils python3-venv wine wine32:i386 libc6:i386
bash tools/setup.sh
bash tools/build_sn.sh
```

### Windows

Almost everything runs directly on Windows. Four source files need Linux compilers. For those the build starts the
container, so you need Podman or Docker here too.

1. Install [Git for Windows](https://gitforwindows.org/), [Python](https://www.python.org/) 3.10 or newer (tick "Add
   python.exe to PATH"), and GNU make: `winget install ezwinports.make`. The `make.exe` of the toolchain is from 1998
   and too old.
2. Open Git Bash. Clone the repository to a short path, `C:\rac1` for example, and put your disc image in `baserom`.
3. Run `bash tools/setup.sh` and `bash tools/build_sn.sh`.

## If something goes wrong

| Message | What to do |
|---|---|
| `neither podman nor docker found` | Do step 1. On Windows, use the Ubuntu window. |
| `'docker info' fails` or `'podman info' fails` | Start Docker Desktop or OrbStack, or run `podman machine start`. |
| `permission denied` for `docker.sock` | `sudo usermod -aG docker $USER`, then log out and in. |
| `not a Ratchet & Clank disc that this repository knows` | Your disc is another version, or the copy is damaged. See [versions.md](versions.md). |
| `Value too large for defined data type` | An old image, or a build without the container on a Windows folder. Use the container, or move the repository to Ubuntu's own folders. |
| `Python was not found; run without arguments to install from the Microsoft Store` | Run the Python installer again and tick "Add python.exe to PATH". |
| `$'\r': command not found` | Windows changed the line ends. Run `git config core.autocrlf false`, then clone again. |
| Files that belong to `root` | Made by an older `run.sh` with Docker. `sudo chown -R $USER .` |

How the container is made: [containers.md](containers.md).
