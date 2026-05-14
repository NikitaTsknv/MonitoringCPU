Сборка клиента:
mkdir build_client && cd build_client
cmake ../client
make
./udp_client       # общая загрузка
./udp_client -p    # поядерная

Сборка сервера:
mkdir build_server && cd build_server
cmake ../server
make
./cpu_server