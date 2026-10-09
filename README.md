# Auto repair shop logbook

Require
- CMake
- Qt
- Boost

## Build

```bash
mkdir build
cd build
CMAKE_PREFIX_PATH="/path/to/your/Qt5Config.cmake" cmake ..
cmake --build . -j $(nproc)
```



For updating translations database:
```bash
cmake --build build --target arsl_lupdate
```