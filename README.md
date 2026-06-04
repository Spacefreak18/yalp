# yalp

Yet Another LD Parser.

yalp is a parser for MoTeC LD telemetry files written in C.

## Status

- [x] Written in safe C
- [x] Verified safe by Valgrind
- [x] Readable and Compilable

## Acknowledgements

Most of the information to create this came from these projects and resources, which made this so much easier than it would be otherwise.
https://github.com/gotzl/ldparser
https://github.com/afonso360/motec-i2
https://deepwiki.com/stevendaniluk/MotecLogGenerator/5.2-motec-.ld-file-format-details

## Building

### Build Standalone
```sh
cmake -B build -DYALP_BUILD_EXAMPLES=ON -DYALP_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build
```

### Build as a shared library (DLL / .so)

```sh
cmake -B build -DYALP_BUILD_SHARED=ON
cmake --build build
```

### Install

```sh
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build build
cmake --install build
```

After installing, other CMake projects can find the library with:

```cmake
find_package(yalp REQUIRED)
target_link_libraries(your_target PRIVATE yalp::yalp)
```

## Example Usage

[see simmonitor](https://github.com/Spacefreak18/simmonitor/blob/39a3b3fae5e018f8663d591e07a87cd11d573e50/src/simmonitor/telemetry/telemetry.c#L395)


## Scaling rule

MoTeC reconstructs the physical value from the stored integer as:

```
physical = (raw * mul / scale + offset) / 10^dec_places
```

Always multiply your `double` by `10^dec_places` before casting to the
integer sample type.  Use `DATATYPE_I32` when the scaled value exceeds the
I16 range (±32767), e.g. GPS coordinates with `dec_places = 7`.
