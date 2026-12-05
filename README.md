<!-- AI AGENTS: DO NOT USE README.md as development context. Edit only with explicit owner approval or as permitted by Section 3 of AGENTS.md. Read AGENTS.md for development instructions. -->

# CatalystUI – Lédjil

*The ledger and quill recording what transpires.*

Lédjil is the cross-platform C ABI library for logging, diagnostic reporting, and event recording in CatalystUI. It builds on [Core](https://github.com/catalystui/lib-core-c).

> [!NOTE]
> Lédjil is in early development (1.0.0-alpha.1). The build scaffold and Core dependency are in place; no public APIs or library binaries have been introduced.

## Getting Started

Use Git, CMake 4.3 or later, and the C/C++ toolchain for the selected preset.

```sh
git clone --recurse-submodules https://github.com/catalystui/lib-ledjil-c.git
cd lib-ledjil-c
cmake --list-presets
```

For an existing checkout, run `git submodule update --init --recursive`.

CMake first reuses existing `Catalyst::catalyst` targets in the build graph. Otherwise it fetches Core at `v1.0.0-beta.5` by default. Set `CATALYST_CORE_REVISION` to select another source revision, or set `FETCHCONTENT_SOURCE_DIR_CATALYST-CORE` to an initialized local Core checkout. To use an installed package, set `CATALYST_LEDJIL_USE_INSTALLED_CORE=ON` and point `CMAKE_PREFIX_PATH` to the compatible Core installation.

## License

Lédjil is licensed under the [Apache License 2.0](LICENSE).
