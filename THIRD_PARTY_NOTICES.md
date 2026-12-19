# Credits and redistribution

Telex++ for Windows © 2026 Cong Vinh Hoang (wDrag). Distributed under [GNU GPL version 3](LICENSE), without warranty. The original work is [OpenKey by Mai Vũ Tuyên](https://github.com/tuyenvm/OpenKey), © 2019 Mai Vũ Tuyên and its contributors. See the [source record](ORIGIN.md) and [dated changes](CHANGELOG.md).

On 19 December 2026 Cong Vinh Hoang added a guard for empty input and a word interface in the typing engine, and wrote the Windows application, tests, build and packaging tools. Original notices and the complete GPL text are preserved.

## Windows runtime components

The Windows x64 build uses [LLVM-MinGW UCRT 20261215](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215). Keep the applicable runtime copyright and license notices with the executable. The texts below are verbatim copies from that toolchain.

- [MinGW-w64 runtime and included notices](LICENSES/COPYING.MinGW-w64-runtime.txt)
- [winpthreads](LICENSES/COPYING.winpthreads.txt)
- [LLVM license and exceptions for embedded portions](LICENSES/LLVM-exceptions.txt)

Windows system components remain subject to their own terms. The source package does not include the compiler or Windows libraries.
