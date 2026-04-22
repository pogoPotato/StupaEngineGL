# Linux
chmod +x setup_deps.sh && ./setup_deps.sh
mkdir build && cd build
cmake .. -DSTUPA_BUILD_EDITOR=ON -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel

# Windows
.\setup_deps.ps1
mkdir build; cd build
cmake .. -DSTUPA_BUILD_EDITOR=ON -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release --parallel