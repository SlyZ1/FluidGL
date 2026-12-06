cmake -S . -B build -DPython_EXECUTABLE=$(which python) -DBUILD_TEST=OFF -DFLUIDGL_HEADLESS=ON
cmake --build build -j8
PYTHONPATH=python pybind11-stubgen fluidgl -o python