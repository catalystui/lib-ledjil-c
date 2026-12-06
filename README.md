<!-- AI AGENTS: DO NOT USE README.md as development context. Edit only with explicit owner approval or as permitted by Section 3 of AGENTS.md. This file is intended for human readers only. -->

<h1 align="center">CatalystUI – Lédjil</h1>
<p align="center"><strong>The ledger and quill recording what transpires.</strong></p>
<p align="center">
  <em>A cross-platform C ABI project for logging, diagnostic reporting, and event recording.</em>
</p>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-Apache--2.0-blue?style=flat-square&amp;logo=apache&amp;logoColor=white" alt="License: Apache-2.0"></a>
  <img src="https://img.shields.io/badge/Interface-C%20ABI-00599C?style=flat-square&amp;logo=c&amp;logoColor=white" alt="Interface: C ABI">
  <img src="https://img.shields.io/badge/Build-CMake%204.3%2B-064F8C?style=flat-square&amp;logo=cmake&amp;logoColor=white" alt="Build: CMake 4.3+">
  <a href="https://github.com/catalystui/lib-ledjil-c/commits/main"><img src="https://img.shields.io/github/last-commit/catalystui/lib-ledjil-c/main?style=flat-square&amp;logo=github&amp;logoColor=white" alt="Last commit"></a>
</p>

## About Lédjil

Lédjil is CatalystUI’s logging project. It is intended to record events and diagnostics, using the foundational representations and operations provided by Core.

Lédjil builds on [CatalystUI Core](https://github.com/catalystui/lib-core-c) and follows the applicable [Foundational Definitions Specification (FDEFSPEC)](https://catalystui.org/specifications/languages/fdefspec/) and [Foundational Relations Specification (FRELSPEC)](https://catalystui.org/specifications/languages/frelspec/).

## Development Status

> [!NOTE]
> Lédjil is in early development (1.0.0-alpha.1). LEDJLIB provides synchronous scoped Result logging, level filtering, and ordered routing to caller-provided sinks. The source build produces separate static and shared libraries; there are no prebuilt packages yet.

See the [documentation](docs/lang/en-US/index.md), [design assumptions](docs/lang/en-US/assumptions/index.md), and [API reference](docs/lang/en-US/api-reference/index.md).

## Getting Started

### Building from Source

The repository uses **CMake 4.3 or later**, Git, and a C/C++ toolchain appropriate for the selected build preset.

Clone the repository along with its shared build infrastructure:

```powershell
git clone --recurse-submodules https://github.com/catalystui/lib-ledjil-c.git
Set-Location lib-ledjil-c
cmake --list-presets
```

If the repository has already been cloned, initialize its submodule with:

```powershell
git submodule update --init --recursive
```

Choose a configure and build preset appropriate for your host and toolchain. For example, on Apple Silicon with the required Xcode toolchain:

```powershell
cmake --preset aclang17-darwin24.6-arm64
cmake --build --preset aclang17-darwin24.6-arm64-release
```

Preset availability depends on the host and installed toolchain; it does not establish verified runtime support.

## Core Dependency

CMake reuses the parent project's `Catalyst::catalyst` target if available. Otherwise it fetches Core at `v1.0.0-beta.6` by default. Set `CATALYST_CORE_REVISION` to select a different source revision.

To use a compatible installed Core package instead, configure with `-DCATALYST_LEDJIL_USE_INSTALLED_CORE=ON` and set `CMAKE_PREFIX_PATH` to the installation prefix.

## AI-Assisted Development

Lédjil is developed with AI assistance under human direction. AI coding agents assist with implementation and repository maintenance, while the project owner defines the model, requirements, and design decisions.

AI-assisted contributions are subject to the same expectations for correctness, maintainability, attribution, and licensing as human-written contributions. Their presence does not imply independent line-by-line human review.

## License

The original source code and documentation in this repository are licensed under the [Apache License 2.0](LICENSE).
