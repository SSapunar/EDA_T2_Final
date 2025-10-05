# borrar cualquier build viejo
rm -rf cpp/build

# crear de nuevo el build y configurar CMake
cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Release

# compilar el test
cmake --build cpp/build -j --target test

# ejecutar el test desde la carpeta del build
cd cpp/build
./test
