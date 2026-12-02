#include <arpa/inet.h>
#include <fcntl.h>
#include <linux/if.h>
#include <linux/if_tun.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <iostream>

int create_tun_device(const std::string& name) {
  int fd = open("/dev/net/tun", O_RDWR);

  if (fd < 0) {
    perror("open tun");
    return -1;
  }

  struct ifreq ifr{};
  ifr.ifr_flags = IFF_TUN | IFF_NO_PI;

  std::strncpy(ifr.ifr_name, name.c_str(), IFNAMSIZ - 1);

  if (ioctl(fd, TUNSETIFF, &ifr) < 0) {
    perror("TUNSETIFF");
    close(fd);
    return -1;
  }

  std::printf("TUN device created: %s\n", ifr.ifr_name);

  return fd;
}

// int create_tun_device(const std::string& name);

constexpr int UDP_PORT = 5000;
constexpr int BUFFER_SIZE = 1500;

int main(int argc, char* argv[]) {
  if (argc != 2) {
    std::cerr << "Usage: sudo ./tun_bridge <peer_ip>\n";
    return 1;
  }

  // 1. Создаём файловый дескриптор TUN
  int tun_fd = create_tun_device("tun0");

  if (tun_fd < 0) {
    return 1;
  }

  // 2. Создаём UDP-сокет
  int udp_fd = socket(AF_INET, SOCK_DGRAM, 0);

  if (udp_fd < 0) {
    perror("socket");
    close(tun_fd);
    return 1;
  }

  // 3. Настраиваем локальный UDP-адрес
  sockaddr_in local_addr{};
  local_addr.sin_family = AF_INET;
  local_addr.sin_port = htons(UDP_PORT);
  local_addr.sin_addr.s_addr = INADDR_ANY;

  if (bind(udp_fd, reinterpret_cast<sockaddr*>(&local_addr),
           sizeof(local_addr)) < 0) {
    perror("bind");
    close(udp_fd);
    close(tun_fd);
    return 1;
  }

  // 4. Настраиваем адрес удалённого узла
  sockaddr_in peer_addr{};
  peer_addr.sin_family = AF_INET;
  peer_addr.sin_port = htons(UDP_PORT);

  if (inet_pton(AF_INET, argv[1], &peer_addr.sin_addr) != 1) {
    std::cerr << "Invalid peer IP address\n";
    close(udp_fd);
    close(tun_fd);
    return 1;
  }

  std::cout << "TUN-UDP bridge started\n";
  std::cout << "Local UDP port: " << UDP_PORT << '\n';
  std::cout << "Peer: " << argv[1] << ':' << UDP_PORT << '\n';

  uint8_t buffer[BUFFER_SIZE];

  // 5. Основной цикл обмена пакетами
  while (true) {
    fd_set read_fds;
    FD_ZERO(&read_fds);

    FD_SET(tun_fd, &read_fds);
    FD_SET(udp_fd, &read_fds);

    int max_fd = (tun_fd > udp_fd) ? tun_fd : udp_fd;

    int result = select(max_fd + 1, &read_fds, nullptr, nullptr, nullptr);

    if (result < 0) {
      if (errno == EINTR) {
        continue;
      }

      perror("select");
      break;
    }

    // 6. Пакет пришёл из TUN — отправляем его через UDP
    if (FD_ISSET(tun_fd, &read_fds)) {
      ssize_t bytes = read(tun_fd, buffer, sizeof(buffer));

      if (bytes < 0) {
        perror("read TUN");
        break;
      }

      ssize_t sent =
          sendto(udp_fd, buffer, bytes, 0,
                 reinterpret_cast<sockaddr*>(&peer_addr), sizeof(peer_addr));

      if (sent < 0) {
        perror("sendto");
        break;
      }

      std::cout << "TUN -> UDP: " << sent << " bytes\n";
    }

    // 7. Пакет пришёл по UDP — записываем его в TUN
    if (FD_ISSET(udp_fd, &read_fds)) {
      sockaddr_in sender_addr{};
      socklen_t sender_len = sizeof(sender_addr);

      ssize_t bytes =
          recvfrom(udp_fd, buffer, sizeof(buffer), 0,
                   reinterpret_cast<sockaddr*>(&sender_addr), &sender_len);

      if (bytes < 0) {
        perror("recvfrom");
        break;
      }

      ssize_t written = write(tun_fd, buffer, bytes);

      if (written < 0) {
        perror("write TUN");
        break;
      }

      if (written != bytes) {
        std::cerr << "Incomplete TUN write\n";
        break;
      }

      std::cout << "UDP -> TUN: " << written << " bytes\n";
    }
  }

  close(udp_fd);
  close(tun_fd);

  return 0;
}