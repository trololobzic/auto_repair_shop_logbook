# Auto Repair Shop Logbook

A crossplatform lightweight desktop application designed to automate workflows for small auto repair shops. Built with **C++17** and **Qt 5**.

## Features

- **Client Management:** Quick search, addition, and editing of the customer database.
- **Vehicle Tracking:** Maintain detailed records including ownership history, VIN, and mileage logs.
- **Repair Control:** Track active repairs, service history, and job completion stages.
- **Local Storage:** Fast and reliable offline data storage powered by SQLite.

## Getting Started

### Prerequisites

To build the project from source, ensure you have the following installed:
- A C++17 compliant compiler (GCC, Clang, or MSVC)
- **Qt 5.12.12** (or compatible Qt 5.x version)
- **Boost** C++ Libraries
- **CMake**

### Building the Project

1. **Build using qmake (or CMake):**
   ```bash
    mkdir build
    cd build
    CMAKE_PREFIX_PATH="/path/to/your/Qt5Config.cmake" cmake ..
    cmake --build . -j $(nproc)
    ```

2. **For updating translations database:**
    ```bash
    cmake --build build --target arsl_lupdate
    ```
    Then you can open *.ts files in qt-linguist

## Credits & Third-Party Components

- **Qt 5 Framework** — Licensed under the [GNU LGPL v3](https://doc.qt.io/archives/qt-5.15/lgpl.html).
- **Boost C++ Libraries** — Licensed under the [Boost Software License v1.0](https://www.boost.org/LICENSE_1_0.txt).
- **SQLite** — Database engine in the [Public Domain](https://www.sqlite.org/copyright.html).
- **Icons** — Graphical assets provided by [Flaticon](https://www.flaticon.com).

## License

This project is open-source software distributed under the terms of the **MIT License**. See the [LICENSE](LICENSE) file for details.

---
© 2026 Trololobzic | Nizhny Novgorod, Russia
