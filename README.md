# ShapeDb — Qt/C++ + SQLite

Сборка (Qt 5.15+ или Qt 6, нужны модули Widgets и Sql с драйвером QSQLITE):

    cmake -S . -B build
    cmake --build build
    ./build/ShapeDb

БД `shapes.db` создаётся в AppData-каталоге приложения.
